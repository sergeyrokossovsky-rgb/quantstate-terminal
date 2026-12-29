# Your own code in QuantState Terminal

Python, C#, C++ and any other language. A program gets trades, order books and bars from the terminal, draws on its chart and trades through its risk checks. The same strategy class is tested on history and then works live.

Switch it on in the terminal: **Settings, Own code**. This folder is opened from there.

| Folder | What is inside | How to start |
|---|---|---|
| `python` | `quantstate.py` and examples. Python 3.9 or newer, no packages needed | put your `.py` file next to it, it appears in the terminal; or run it from your editor |
| `csharp` | `QuantState.cs` and an example project. .NET 8 or newer | one folder with a `.csproj` for every program |
| `cpp` | `quantstate.hpp`, one header, C++17, no dependencies | build with any compiler, keep the program in this folder |

## A strategy

```python
import quantstate as qs

class Cross(qs.Strategy):
    fast = qs.param(9, 2, 200)

    def on_start(self):
        self.f, self.s = qs.EMA(self.fast), qs.EMA(21)

    def on_bar(self, bar):
        self.f(bar.close); self.s(bar.close)
        if self.f.crossed_over(self.s):
            self.buy(sl=bar.close * 0.99, tp=bar.close * 1.02)
        elif self.f.crossed_under(self.s):
            self.flat()

if __name__ == "__main__":
    qs.run(Cross, asset="BTC", tf="M15", bars=10000)      # history
    # qs.run(Cross, asset="BTC", tf="M15", mode="live")   # live, on the paper account
```

`on_bar` is called on closed bars only. A market order is filled at the open of the next bar, then the path inside the bar is open, nearest edge, far edge, close. Commission and slippage are set in `run`. These are the rules of the terminal itself, so a strategy gives the same trades in Pine, Python, C# and C++.

## Data, drawing, orders

```python
t = qs.connect("My tool")
bars = t.bars("BTC", "H1", 5000)          # up to 50 000 bars; bars.df() gives a pandas table
t.on_trades(print, "BTC")                 # every trade
t.on_book(print, "BTC", depth=50, ms=200)
t.plot("My line", bars.time, bars.close, asset="BTC", tf="H1", color="#38BDF8")
t.level("support", 60000, text="buyers", asset="BTC", tf="H1")
t.buy("BTC", usd=500, sl=59000, tp=64000) # paper account of the terminal
t.alert("Done")                           # terminal and Telegram
t.wait()
```

C# and C++ have the same calls: see the comments in the libraries.

## Orders and safety

- Without `acc` an order goes to the paper account. A real account needs your permission for this very program: Settings, Own code, switch "exchange".
- Every order passes the risk limits of the account. At most 20 orders a second and 300 a minute per program.
- Programs never see exchange keys. Only programs of this computer can connect, and only with the key from `api.json`, which is new after every start of the terminal.

## Any other language

See the [open protocol](PROTOCOL.md).
