"""QuantState Terminal API for Python. One file, standard library only, Python 3.9 or newer.

    import quantstate as qs

    class Cross(qs.Strategy):
        fast = qs.param(9, 2, 200)
        slow = qs.param(21, 2, 400)

        def on_start(self):
            self.f, self.s = qs.EMA(self.fast), qs.EMA(self.slow)

        def on_bar(self, bar):
            f, s = self.f(bar.close), self.s(bar.close)
            if self.f.crossed_over(self.s):
                self.buy(sl=bar.close * 0.99, tp=bar.close * 1.02)
            elif self.f.crossed_under(self.s):
                self.flat()
            self.plot("fast", f)
            self.plot("slow", s)

    if __name__ == "__main__":
        qs.run(Cross, asset="BTC", tf="M15", bars=10000)

The same class runs on history (mode="test") and live (mode="live"). Orders are filled, checked and
limited by the terminal, so every language gets the same fills, fees and risk limits.
"""
from __future__ import annotations

import json
import math
import os
import queue
import socket
import sys
import threading
import time
from collections import deque
from typing import Any, Callable, Dict, Iterable, List, NamedTuple, Optional, Sequence

__version__ = "1.0"
__all__ = ["connect", "run", "param", "Strategy", "Terminal", "Bar", "Bars", "Error", "SMA", "EMA", "RSI", "ATR", "Highest", "Lowest", "VWAP"]


class Error(Exception):
    """The terminal refused the request. The text says why."""


class Bar(NamedTuple):
    """A bar. time is the open time in milliseconds UTC, buy is the volume of aggressive buyers (nan if the exchange does not report it)."""
    time: int
    open: float
    high: float
    low: float
    close: float
    volume: float
    buy: float = math.nan
    trades: float = math.nan
    closed: bool = True

    @property
    def delta(self) -> float:
        """Aggressive buying minus aggressive selling."""
        return 2 * self.buy - self.volume


class Bars(Sequence):
    """History as columns: time, open, high, low, close, volume, buy, trades. The last bar may still be forming (live=True)."""

    def __init__(self, d: Dict[str, Any]):
        f = lambda k: [math.nan if x is None else x for x in d[k]]
        self.asset, self.tf, self.live = d.get("asset", ""), d.get("tf", ""), bool(d.get("live"))
        self.time, self.open, self.high, self.low, self.close = d["t"], f("o"), f("h"), f("l"), f("c")
        self.volume, self.buy, self.trades = f("v"), f("b"), f("n")

    def __len__(self) -> int:
        return len(self.time)

    def __getitem__(self, i):
        if isinstance(i, slice):
            return [self[k] for k in range(*i.indices(len(self)))]
        i = i + len(self) if i < 0 else i
        return Bar(self.time[i], self.open[i], self.high[i], self.low[i], self.close[i], self.volume[i], self.buy[i], self.trades[i], not (self.live and i == len(self) - 1))

    def df(self):
        """pandas DataFrame indexed by UTC time. Needs pandas."""
        import pandas as pd
        return pd.DataFrame({k: getattr(self, k) for k in ("open", "high", "low", "close", "volume", "buy", "trades")}, index=pd.to_datetime(self.time, unit="ms", utc=True))


def _find() -> Dict[str, Any]:
    paths = [os.environ["QS_API"]] if os.environ.get("QS_API") else [
        os.path.join(b, "QuantState", "Terminal", "api.json") for b in (
            os.environ.get("APPDATA", ""), os.path.expanduser("~/Library/Application Support"), os.path.expanduser("~/.config")) if b]
    for p in paths:
        try:
            with open(p, encoding="utf-8-sig") as f:
                return json.load(f)
        except OSError:
            continue
    raise Error("QuantState Terminal is not running, or own code is switched off: Settings, Own code")


class Terminal:
    """A connection to the terminal. Calls are synchronous; events come to the callbacks in a background thread."""

    def __init__(self, name: str = "", task: str = "", params: Optional[List[dict]] = None, lang: str = "python"):
        a = _find()
        try:
            self._s = socket.create_connection((a["host"], a["port"]), 5)
        except OSError as e:
            raise Error("QuantState Terminal is not answering: start it and try again") from e
        self._s.settimeout(None)
        self._s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        self._r = self._s.makefile("rb", 1 << 16)
        self._w, self._n, self._lock = threading.Lock(), 0, threading.Lock()
        self._wait: Dict[int, queue.SimpleQueue] = {}
        self._subs: Dict[str, List[Callable]] = {}
        self._steps: "queue.SimpleQueue[Optional[dict]]" = queue.SimpleQueue()
        self.closed = threading.Event()
        self.name = name or os.path.splitext(os.path.basename(sys.argv[0] or "program"))[0] or "program"
        self._events: "queue.SimpleQueue[Optional[dict]]" = queue.SimpleQueue()
        threading.Thread(target=self._read, daemon=True).start()
        threading.Thread(target=self._call_back, daemon=True).start()  # callbacks may call the terminal, so they do not run in the reading thread
        q = {"v": 1, "token": a["token"], "name": self.name, "lang": lang, "sdk": __version__}
        if task:
            q["run"] = task
        self.info = self.call("hello", **q)

    # --- transport
    def _send(self, o: dict) -> None:
        b = json.dumps(o, separators=(",", ":"), allow_nan=False).encode() + b"\n"
        try:
            with self._w:
                self._s.sendall(b)
        except OSError as e:
            raise Error("the connection to the terminal is closed") from e

    def _read(self) -> None:
        try:
            for line in self._r:
                m = json.loads(line)
                ev = m.get("ev")
                if ev is None:
                    q = self._wait.pop(m.get("id"), None)
                    if q:
                        q.put(m)
                elif ev in ("step", "report", "stop"):
                    self._steps.put(m)
                else:
                    self._events.put(m)
        except (OSError, ValueError):
            pass
        self.closed.set()
        self._steps.put(None)
        self._events.put(None)
        for q in list(self._wait.values()):
            q.put({"ok": False, "err": "the connection to the terminal is closed"})

    def _call_back(self) -> None:
        while True:
            m = self._events.get()
            if m is None:
                return
            for f in list(self._subs.get(m["ev"], ())):
                try:
                    f(m)
                except Error as e:
                    print(f"{m['ev']}: {e}", file=sys.stderr)
                except Exception as e:  # a mistake in a callback must not stop the data
                    print(f"{m['ev']}: {type(e).__name__}: {e}", file=sys.stderr)

    def call(self, do: str, timeout: float = 90, **q) -> dict:
        """Any command of the protocol; raises Error with the reason if the terminal refuses."""
        with self._lock:
            self._n += 1
            i = self._n
        w = self._wait[i] = queue.SimpleQueue()
        self._send({"id": i, "do": do, **{k: v for k, v in q.items() if v is not None}})
        try:
            m = w.get(timeout=timeout)
        except queue.Empty:
            self._wait.pop(i, None)
            raise Error(f"{do}: no answer in {timeout:.0f} s") from None
        if not m.get("ok"):
            raise Error(m.get("err") or do)
        return m

    def close(self) -> None:
        self.closed.set()
        try:
            self._s.shutdown(socket.SHUT_RDWR)
        except OSError:
            pass
        self._s.close()

    def wait(self) -> None:
        """Keep the program alive until the terminal closes or Ctrl+C is pressed."""
        try:
            while not self.closed.wait(0.5):
                pass
        except KeyboardInterrupt:
            self.close()

    def __enter__(self) -> "Terminal":
        return self

    def __exit__(self, *_) -> None:
        self.close()

    # --- market data
    def assets(self) -> List[dict]:
        """Connected instruments: asset, key, venue, market, tick, last."""
        return self.call("assets")["list"]

    def use(self, asset: str) -> None:
        """Connect one more coin: any Binance USDT perpetual."""
        self.call("use", asset=asset)

    def bars(self, asset: str = "BTC", tf: str = "M15", n: int = 1000, end: Optional[int] = None) -> Bars:
        """Up to 50 000 bars. tf is M1, M5, M15, M30, H1, H4, D1 or any other whole period."""
        return Bars(self.call("bars", asset=asset, tf=tf, n=n, end=end))

    def quote(self, asset: str = "BTC") -> dict:
        """last, bid, ask; for perpetuals also mark, funding and oi."""
        return self.call("quote", asset=asset)

    def book(self, asset: str = "BTC", depth: int = 20) -> dict:
        """bids and asks: lists of [price, quantity], best first. asset may be a key of one venue."""
        return self.call("book", asset=asset, depth=depth)

    def on(self, event: str, f: Callable[[dict], None]) -> None:
        """Listen to an event: trades, quote, book, bar, liq, fill."""
        self._subs.setdefault(event, []).append(f)

    def _sub(self, what: str, ev: str, f: Callable, **q) -> int:
        self.on(ev, f)
        return self.call("sub", what=what, **q)["sub"]

    def on_trades(self, f: Callable[[dict], None], asset: str = "BTC", all_venues: bool = False) -> int:
        """Every trade, in batches about 40 times a second: lists t, p, q and b (1 if the buyer was the aggressor)."""
        return self._sub("trades", "trades", lambda m: m["asset"] == asset and f(m), asset=asset, key="all" if all_venues else None)

    def on_quote(self, f: Callable[[dict], None], asset: str = "BTC", ms: int = 200) -> int:
        return self._sub("quote", "quote", lambda m: m["asset"] == asset and f(m), asset=asset, ms=ms)

    def on_book(self, f: Callable[[dict], None], asset: str = "BTC", depth: int = 20, ms: int = 200) -> int:
        return self._sub("book", "book", lambda m: m["asset"] == asset and f(m), asset=asset, depth=depth, ms=ms)

    def on_bar(self, f: Callable[[Bar], None], asset: str = "BTC", tf: str = "M1", ms: int = 500, closed_only: bool = True) -> int:
        """Bars as they close; with closed_only=False also the forming one."""
        def g(m: dict) -> None:
            if m["asset"] == asset and m["tf"] == tf and (m["closed"] or not closed_only):
                f(_bar(m, m["closed"]))
        return self._sub("bars", "bar", g, asset=asset, tf=tf, ms=ms)

    def on_liquidation(self, f: Callable[[dict], None], asset: str = "BTC") -> int:
        return self._sub("liq", "liq", lambda m: m["asset"] == asset and f(m), asset=asset)

    def on_fill(self, f: Callable[[dict], None]) -> None:
        """Fills of the orders of this program."""
        self.on("fill", f)

    def off(self, sub: int) -> None:
        self.call("unsub", sub=sub)

    # --- drawing on the chart
    def plot(self, name: str, t: Iterable[int], v: Iterable[float], asset: str = "BTC", tf: str = "M15", color: str = "#2DD4BF", width: float = 1.6, own_pane: bool = False, hist: bool = False, dash: bool = False) -> None:
        """A line over the bars. A point with the same time replaces the old one, so a live bar is updated by sending it again."""
        t, v = [int(x) for x in t], [None if x is None or x != x or math.isinf(x) else float(x) for x in v]
        for i in range(0, max(1, len(t)), 20000):
            self.call("plot", name=name, asset=asset, tf=tf, color=color, width=width, pane="own" if own_pane else "price", kind="hist" if hist else "line", dash=dash, t=t[i:i + 20000], v=v[i:i + 20000])

    def level(self, name: str, price: float, asset: str = "BTC", tf: str = "M15", text: str = "", color: str = "#C8A46A") -> None:
        self.call("draw", kind="level", name=name, asset=asset, tf=tf, p1=price, text=text, color=color)

    def zone(self, name: str, t1: int, low: float, t2: int, high: float, asset: str = "BTC", tf: str = "M15", text: str = "", color: str = "#38BDF8") -> None:
        """A rectangle. t2=0 stretches it to the right edge."""
        self.call("draw", kind="zone", name=name, asset=asset, tf=tf, t1=t1, p1=high, t2=t2, p2=low, text=text, color=color)

    def mark(self, name: str, t: int, price: float, text: str = "", shape: str = "dot", asset: str = "BTC", tf: str = "M15", color: str = "#F59E0B") -> None:
        """shape: up, down, dot or text."""
        self.call("draw", kind=shape, name=name, asset=asset, tf=tf, t1=t, p1=price, text=text, color=color)

    def clear(self, name: Optional[str] = None, asset: Optional[str] = None) -> None:
        """Remove one line by name, or everything this program has drawn."""
        self.call("clear", name=name, asset=asset)

    # --- orders. Without acc they go to the paper account of the terminal
    def accounts(self) -> List[dict]:
        return self.call("accounts")["list"]

    def account(self, acc: Optional[str] = None) -> dict:
        """equity, balance, day, positions and orders of this program."""
        return self.call("account", acc=acc)

    def position(self, asset: str = "BTC", acc: Optional[str] = None) -> float:
        """Signed size: above zero is long, below zero is short."""
        return next((p["qty"] for p in self.account(acc)["positions"] if p["asset"] == asset), 0.0)

    def order(self, side: str, asset: str = "BTC", qty: Optional[float] = None, usd: Optional[float] = None, limit: Optional[float] = None, stop: Optional[float] = None, sl: Optional[float] = None, tp: Optional[float] = None, reduce: bool = False, post: bool = False, acc: Optional[str] = None) -> dict:
        """side is buy or sell. Size is qty in coins or usd. Without limit and stop it is a market order. sl and tp are prices."""
        kind, price = ("limit", limit) if limit else ("stop", stop) if stop else ("market", None)
        return self.call("place", side=side, asset=asset, qty=qty, usd=usd, type=kind, price=price, sl=sl, tp=tp, reduce=reduce or None, post=post or None, acc=acc)

    def buy(self, asset: str = "BTC", **k) -> dict:
        return self.order("buy", asset, **k)

    def sell(self, asset: str = "BTC", **k) -> dict:
        return self.order("sell", asset, **k)

    def move(self, order: int, price: float, qty: Optional[float] = None, asset: str = "BTC", acc: Optional[str] = None) -> None:
        self.call("move", order=order, price=price, qty=qty, asset=asset, acc=acc)

    def cancel(self, order: Optional[int] = None, asset: str = "BTC", acc: Optional[str] = None) -> None:
        """One order, or all orders of this program for the asset."""
        self.call("cancel", order=order, asset=asset, acc=acc)

    def flat(self, asset: str = "BTC", share: float = 1, acc: Optional[str] = None) -> None:
        """Close the position or a share of it."""
        self.call("close", asset=asset, share=share, acc=acc)

    def protect(self, asset: str = "BTC", sl: float = 0, tp: float = 0, acc: Optional[str] = None) -> None:
        """Move the stop and the target of the open position. 0 removes."""
        self.call("protect", asset=asset, sl=sl, tp=tp, acc=acc)

    # --- the rest
    def alert(self, text: str) -> None:
        """A message in the terminal, and in Telegram if it is connected."""
        self.call("alert", text=text)

    def log(self, text: Any) -> None:
        """A line in the log of the program inside the terminal."""
        self._send({"do": "log", "text": str(text)})


def connect(name: str = "") -> Terminal:
    return Terminal(name)


def _bar(m: dict, closed: bool = True) -> Bar:
    g = lambda k: math.nan if m.get(k) is None else m[k]
    return Bar(m["t"], g("o"), g("h"), g("l"), g("c"), g("v"), g("b"), g("n"), closed)


# --- indicators that keep their own state: call them once per bar
class _Ind:
    def __init__(self) -> None:
        self.value, self.prev = math.nan, math.nan

    def _set(self, v: float) -> float:
        self.prev, self.value = self.value, v
        return v

    def crossed_over(self, other: "_Ind") -> bool:
        return self.prev <= other.prev and self.value > other.value

    def crossed_under(self, other: "_Ind") -> bool:
        return self.prev >= other.prev and self.value < other.value


class SMA(_Ind):
    def __init__(self, n: float):
        super().__init__()
        self._q, self._n, self._s = deque(), max(1, int(n)), 0.0

    def __call__(self, x: float) -> float:
        self._q.append(x)
        self._s += x
        if len(self._q) > self._n:
            self._s -= self._q.popleft()
        return self._set(self._s / self._n if len(self._q) == self._n else math.nan)


class EMA(_Ind):
    """Starts from the average of the first n values, like in the terminal."""

    def __init__(self, n: float):
        super().__init__()
        self._n, self._k, self._c, self._s = max(1, int(n)), 2 / (max(1, int(n)) + 1), 0, 0.0

    def __call__(self, x: float) -> float:
        self._c += 1
        if self._c <= self._n:
            self._s += x
            return self._set(self._s / self._n if self._c == self._n else math.nan)
        return self._set(self.value + self._k * (x - self.value))


class RSI(_Ind):
    def __init__(self, n: float = 14):
        super().__init__()
        self._n, self._c, self._u, self._d, self._x = max(1, int(n)), 0, 0.0, 0.0, math.nan

    def __call__(self, x: float) -> float:
        if self._x != self._x:
            self._x = x
            return self._set(math.nan)
        u, d = max(0.0, x - self._x), max(0.0, self._x - x)
        self._x, self._c = x, self._c + 1
        k = min(self._c, self._n)
        self._u, self._d = self._u + (u - self._u) / k, self._d + (d - self._d) / k
        return self._set(math.nan if self._c < self._n else 100.0 if self._d == 0 else 100 - 100 / (1 + self._u / self._d))


class ATR(_Ind):
    def __init__(self, n: float = 14):
        super().__init__()
        self._n, self._c, self._a, self._x = max(1, int(n)), 0, 0.0, math.nan

    def __call__(self, bar: Bar) -> float:
        p = self._x
        r = bar.high - bar.low if p != p else max(bar.high, p) - min(bar.low, p)
        self._x, self._c = bar.close, self._c + 1
        self._a += (r - self._a) / min(self._c, self._n)
        return self._set(math.nan if self._c < self._n else self._a)


class Highest(_Ind):
    _f = staticmethod(max)

    def __init__(self, n: float):
        super().__init__()
        self._q = deque(maxlen=max(1, int(n)))

    def __call__(self, x: float) -> float:
        self._q.append(x)
        return self._set(type(self)._f(self._q) if len(self._q) == self._q.maxlen else math.nan)


class Lowest(Highest):
    _f = staticmethod(min)


class VWAP(_Ind):
    """Volume weighted average price that starts again every UTC day."""

    def __init__(self) -> None:
        super().__init__()
        self._d, self._pv, self._v = None, 0.0, 0.0

    def __call__(self, bar: Bar) -> float:
        d = bar.time // 86_400_000
        if d != self._d:
            self._d, self._pv, self._v = d, 0.0, 0.0
        self._pv += (bar.high + bar.low + bar.close) / 3 * bar.volume
        self._v += bar.volume
        return self._set(self._pv / self._v if self._v > 0 else math.nan)


# --- strategies
class _Param:
    def __init__(self, v: float, lo: Optional[float], hi: Optional[float], label: str):
        self.v, self.lo, self.hi, self.label = v, lo, hi, label


def param(value: float, low: Optional[float] = None, high: Optional[float] = None, label: str = "") -> Any:
    """A setting of the strategy: the terminal and run(..., params={...}) can change it."""
    return _Param(value, low, high, label)


class Strategy:
    """Derive from it and write on_bar. Orders given on a closed bar are filled at the open of the next one."""
    position = 0.0          # signed size of the open position
    entry_price = math.nan  # its average price
    equity = math.nan
    index = -1              # number of the bar, from zero
    asset, tf, live = "BTC", "M15", False

    def on_start(self) -> None: ...
    def on_bar(self, bar: Bar) -> None: ...
    def on_fill(self, fill: dict) -> None: ...
    def on_stop(self, report: Optional[dict]) -> None: ...

    def buy(self, sl: Optional[float] = None, tp: Optional[float] = None, qty: Optional[float] = None, limit: Optional[float] = None, stop: Optional[float] = None, trail: Optional[float] = None, id: str = "L") -> None:
        """Go long: a short is closed first. sl and tp are prices, trail is a distance in price."""
        self._enter(id, 1, sl, tp, qty, limit, stop, trail)

    def sell(self, sl: Optional[float] = None, tp: Optional[float] = None, qty: Optional[float] = None, limit: Optional[float] = None, stop: Optional[float] = None, trail: Optional[float] = None, id: str = "S") -> None:
        """Go short: a long is closed first."""
        self._enter(id, -1, sl, tp, qty, limit, stop, trail)

    def _enter(self, id, side, sl, tp, qty, limit, stop, trail) -> None:
        self._a.append(["entry", id, side, qty, limit, stop])
        if sl is not None or tp is not None or trail is not None:
            self._a.append(["exit", "x" + id, id, sl, tp, trail])

    def exit(self, id: str = "", sl: Optional[float] = None, tp: Optional[float] = None, trail: Optional[float] = None) -> None:
        """Change the stop and the target of the open position; id is the entry they belong to, empty for all."""
        self._a.append(["exit", "x" + id, id, sl, tp, trail])

    def flat(self, id: str = "", share: float = 1) -> None:
        """Close the position at the open of the next bar."""
        self._a.append(["close", id, share])

    def cancel(self, id: str = "") -> None:
        self._a.append(["cancel", id])

    def plot(self, name: str, value: float) -> None:
        """A value for this bar; the terminal draws the line on the chart after the run."""
        if value is not None and value == value and not math.isinf(value):
            self._a.append(["plot", name, value])

    def mark(self, text: str, price: Optional[float] = None) -> None:
        self._a.append(["mark", text, price])

    def log(self, text: Any) -> None:
        self.terminal.log(text)

    def _make(self, terminal: Terminal, over: Dict[str, float]) -> None:
        self.terminal, self._a = terminal, []
        for k in dir(type(self)):
            p = getattr(type(self), k)
            if isinstance(p, _Param):
                v = over.get(k, p.v)
                v = max(v, p.lo) if p.lo is not None else v
                setattr(self, k, type(p.v)(min(v, p.hi) if p.hi is not None else v))


def run(strategy: Any, asset: str = "BTC", tf: str = "M15", mode: str = "test", bars: int = 10000, capital: float = 10000, qty: float = 100, qty_type: str = "percent_of_equity", fee: float = 0.05, slip: float = 1, pyramiding: int = 0, params: Optional[Dict[str, float]] = None, name: str = "", quiet: bool = False) -> Optional[dict]:
    """Test on history and return the report, or trade live with mode="live". qty_type: percent_of_equity, cash or fixed.
    fee is in percent of the turnover, slip is in ticks. Started from the terminal, it takes the task from there."""
    cls = strategy if isinstance(strategy, type) else type(strategy)
    task = os.environ.pop("QS_RUN", "")
    t = Terminal(name or cls.__name__, task)
    job = t.info.get("run") if task else t.call("run", mode=mode, asset=asset, tf=tf, bars=bars, capital=capital, qty=qty, qty_type=qty_type, fee=fee, slip=slip, pyramiding=pyramiding)["run"]
    s: Strategy = cls() if isinstance(strategy, type) else strategy
    s._make(t, {**(job.get("params") or {}), **(params or {})})
    s.asset, s.tf, s.live = job["asset"], job["tf"], job["mode"] == "live"
    report: Optional[dict] = None
    started = False
    dumps = json.dumps
    try:
        while True:
            m = t._steps.get()
            if m is None:
                break
            if m["ev"] == "report":
                report = m
                break
            if m["ev"] == "stop":
                raise Error(m["err"])
            if not started:
                started = True
                s.on_start()
            s.index, s.position, s.equity = m["i"], m["pos"], m["eq"]
            s.entry_price = math.nan if m["avg"] is None else m["avg"]
            s._a = []
            try:
                for f in m.get("fills", ()):
                    s.on_fill(f)
                s.on_bar(_bar(m))
            except Exception as e:
                t._send({"do": "next", "err": f"{type(e).__name__}: {e}"})
                raise
            t._send({"do": "next", "a": s._a})
        s.on_stop(report)
    except KeyboardInterrupt:
        pass
    finally:
        t.close()
    if report and not quiet:
        g = lambda k, f="{:.2f}": "-" if report.get(k) is None else f.format(report[k])
        print(f"{cls.__name__}  {s.asset} {s.tf}  {g('bars', '{:.0f}')} bars")
        print(f"net {g('net')} $ ({g('net_pct')} %)   buy and hold {g('buy_hold_pct')} %   trades {g('trades', '{:.0f}')}   win rate {g('win_rate', '{:.0f}')} %")
        print(f"profit factor {g('profit_factor')}   max drawdown {g('max_dd_pct')} %   Sharpe {g('sharpe')}   fees {g('fees')} $")
        print(f"average trade {g('avg')} $, 95 % interval from {g('ci_lo')} to {g('ci_hi')} $")
    return report
