// QuantState Terminal API for C#. One file, no packages, .NET 8 or newer.
//
//   using QuantState;
//   Api.Run<EmaCross>("BTC", "M15", bars: 10000);
//
//   class EmaCross : Strategy
//   {
//       [Param(2, 200)] public int Fast = 9;
//       [Param(3, 400)] public int Slow = 21;
//       Ema f = null!, s = null!;
//       public override void OnStart() => (f, s) = (new(Fast), new(Slow));
//       public override void OnBar(Bar b)
//       {
//           f.Add(b.Close); s.Add(b.Close);
//           if (f.CrossedOver(s)) Buy(sl: b.Close * 0.99, tp: b.Close * 1.02);
//           else if (f.CrossedUnder(s)) Flat();
//           Plot("fast", f.Value); Plot("slow", s.Value);
//       }
//   }
//
// The same class runs on history (mode "test") and live (mode "live"). Orders are filled, checked and limited by the terminal,
// so every language gets the same fills, fees and risk limits.
#nullable enable
using System.Collections.Concurrent;
using System.Net.Sockets;
using System.Reflection;
using System.Text;
using System.Text.Json;
using System.Text.Json.Nodes;

namespace QuantState;

/// <summary>The terminal refused the request. The message says why.</summary>
public sealed class ApiException(string why) : Exception(why);

/// <summary>A bar. Time is the open time in milliseconds UTC, Buy is the volume of aggressive buyers (NaN if the exchange does not report it).</summary>
public readonly record struct Bar(long Time, double Open, double High, double Low, double Close, double Volume, double Buy, double Trades, bool Closed = true)
{
    public double Delta => 2 * Buy - Volume;
    public DateTime Utc => DateTimeOffset.FromUnixTimeMilliseconds(Time).UtcDateTime;
}
public readonly record struct Fill(string Id, bool Buy, double Qty, double Price);
/// <summary>A setting of the strategy: the terminal and Run(parameters:) can change it.</summary>
[AttributeUsage(AttributeTargets.Field | AttributeTargets.Property)]
public sealed class ParamAttribute(double low = double.MinValue, double high = double.MaxValue) : Attribute
{
    public double Low => low; public double High => high;
}

/// <summary>A connection to the terminal. Calls are synchronous; events come to the handlers in a background thread.</summary>
public sealed class Terminal : IDisposable
{
    private readonly TcpClient _tcp; private readonly NetworkStream _net; private readonly ConcurrentDictionary<long, TaskCompletionSource<JsonObject>> _wait = []; private readonly BlockingCollection<JsonObject> _events = []; internal readonly BlockingCollection<JsonObject> Steps = []; private long _n; private readonly object _w = new();
    public string Name { get; } public JsonObject Info { get; } public ManualResetEventSlim Closed { get; } = new();
    public event Action<JsonObject>? Trades, Quote, Book, Liquidation, Filled; public event Action<string, string, Bar>? BarEvent;

    public Terminal(string name = "", string task = "")
    {
        var a = Find();
        Name = name.Length > 0 ? name : Assembly.GetEntryAssembly()?.GetName().Name ?? "program";
        try { _tcp = new((string)a["host"]!, (int)a["port"]!) { NoDelay = true }; }
        catch (SocketException) { throw new ApiException("QuantState Terminal is not answering: start it and try again"); }
        _net = _tcp.GetStream();
        new Thread(Read) { IsBackground = true }.Start();
        new Thread(CallBack) { IsBackground = true }.Start(); // handlers may call the terminal, so they do not run in the reading thread
        var q = new JsonObject { ["v"] = 1, ["token"] = (string)a["token"]!, ["name"] = Name, ["lang"] = "csharp", ["sdk"] = "1.0" };
        if (task.Length > 0)
            q["run"] = task;
        Info = Call("hello", q);
    }
    private static JsonObject Find()
    {
        var env = Environment.GetEnvironmentVariable("QS_API");
        string f = string.IsNullOrEmpty(env) ? Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "QuantState", "Terminal", "api.json") : env;
        return File.Exists(f) ? JsonNode.Parse(File.ReadAllText(f))!.AsObject() : throw new ApiException("QuantState Terminal is not running, or own code is switched off: Settings, Own code");
    }
    private void Read()
    {
        try
        {
            using var r = new StreamReader(_net, new UTF8Encoding(false), false, 1 << 16);
            while (r.ReadLine() is { } line)
            {
                var m = JsonNode.Parse(line)!.AsObject();
                switch ((string?)m["ev"])
                {
                    case null:
                        if (_wait.TryRemove((long)m["id"]!, out var t))
                            t.TrySetResult(m);
                        break;
                    case "step" or "report" or "stop":
                        Steps.Add(m);
                        break;
                    default:
                        _events.Add(m);
                        break;
                }
            }
        }
        catch (Exception e) when (e is IOException or ObjectDisposedException or JsonException) { }
        Closed.Set();
        Steps.CompleteAdding();
        _events.CompleteAdding();
        foreach (var t in _wait.Values)
            t.TrySetException(new ApiException("the connection to the terminal is closed"));
    }
    private void CallBack()
    {
        foreach (var m in _events.GetConsumingEnumerable())
            try
            {
                switch ((string)m["ev"]!)
                {
                    case "trades": Trades?.Invoke(m); break;
                    case "quote": Quote?.Invoke(m); break;
                    case "book": Book?.Invoke(m); break;
                    case "liq": Liquidation?.Invoke(m); break;
                    case "fill": Filled?.Invoke(m); break;
                    case "bar": BarEvent?.Invoke((string)m["asset"]!, (string)m["tf"]!, ToBar(m, (bool)m["closed"]!)); break;
                }
            }
            catch (Exception e) { Console.Error.WriteLine($"{m["ev"]}: {e.Message}"); } // a mistake in a handler must not stop the data
    }
    internal void Send(JsonObject o)
    {
        var b = Encoding.UTF8.GetBytes(o.ToJsonString() + "\n");
        try { lock (_w) _net.Write(b); }
        catch (Exception e) when (e is IOException or ObjectDisposedException) { throw new ApiException("the connection to the terminal is closed"); }
    }
    /// <summary>Any command of the protocol; throws ApiException with the reason if the terminal refuses.</summary>
    public JsonObject Call(string what, JsonObject? q = null, int timeoutSec = 90)
    {
        long id = Interlocked.Increment(ref _n);
        q ??= [];
        (q["id"], q["do"]) = (id, what);
        var t = _wait[id] = new(TaskCreationOptions.RunContinuationsAsynchronously);
        Send(q);
        if (!t.Task.Wait(TimeSpan.FromSeconds(timeoutSec)))
            throw new ApiException($"{what}: no answer in {timeoutSec} s");
        var m = t.Task.Result;
        return (bool)m["ok"]! ? m : throw new ApiException((string?)m["err"] ?? what);
    }
    internal static double D(JsonNode? n) => n is null ? double.NaN : n.GetValue<double>();
    internal static Bar ToBar(JsonObject m, bool closed = true) => new((long)m["t"]!, D(m["o"]), D(m["h"]), D(m["l"]), D(m["c"]), D(m["v"]), D(m["b"]), D(m["n"]), closed);
    private static JsonObject Q(params (string K, object? V)[] l)
    {
        var o = new JsonObject();
        foreach (var (k, v) in l)
            if (v is not (null or "" or false or double.NaN))
                o[k] = v switch { string s => s, int i => i, long i => i, bool b => b, double d => d, JsonNode n => n, _ => v.ToString() };
        return o;
    }

    // --- market data
    public JsonArray Assets() => Call("assets")["list"]!.AsArray();
    /// <summary>Connect one more coin: any Binance USDT perpetual.</summary>
    public void Use(string asset) => Call("use", Q(("asset", asset)));
    /// <summary>Up to 50 000 bars. The last one may still be forming: Closed is false.</summary>
    public List<Bar> Bars(string asset = "BTC", string tf = "M15", int n = 1000, long end = 0)
    {
        var m = Call("bars", Q(("asset", asset), ("tf", tf), ("n", n), ("end", end > 0 ? end : null)));
        JsonArray A(string k) => m[k]!.AsArray();
        var (t, o, h, l, c, v, b, x) = (A("t"), A("o"), A("h"), A("l"), A("c"), A("v"), A("b"), A("n"));
        bool live = (bool)m["live"]!;
        var r = new List<Bar>(t.Count);
        for (int i = 0; i < t.Count; i++)
            r.Add(new((long)t[i]!, D(o[i]), D(h[i]), D(l[i]), D(c[i]), D(v[i]), D(b[i]), D(x[i]), !(live && i == t.Count - 1)));
        return r;
    }
    /// <summary>last, bid, ask; for perpetuals also mark, funding and oi.</summary>
    public JsonObject GetQuote(string asset = "BTC") => Call("quote", Q(("asset", asset)));
    public JsonObject GetBook(string asset = "BTC", int depth = 20) => Call("book", Q(("asset", asset), ("depth", depth)));
    /// <summary>Subscribe: trades, quote, book, bars or liq. Data comes to the events of this class.</summary>
    public long Subscribe(string what, string asset = "BTC", string tf = "M1", int depth = 20, int ms = 200, bool allVenues = false) => (long)Call("sub", Q(("what", what), ("asset", asset), ("tf", tf), ("depth", depth), ("ms", ms), ("key", allVenues ? "all" : null)))["sub"]!;
    public void Unsubscribe(long sub) => Call("unsub", Q(("sub", sub)));

    // --- drawing on the chart
    /// <summary>A line over the bars. A point with the same time replaces the old one, so a live bar is updated by sending it again.</summary>
    public void Plot(string name, IEnumerable<long> t, IEnumerable<double> v, string asset = "BTC", string tf = "M15", string color = "#2DD4BF", double width = 1.6, bool ownPane = false, bool hist = false, bool dash = false)
    {
        var (tl, vl) = (t.ToArray(), v.ToArray());
        for (int i = 0; i < Math.Max(1, tl.Length); i += 20_000)
            Call("plot", Q(("name", name), ("asset", asset), ("tf", tf), ("color", color), ("width", width), ("pane", ownPane ? "own" : "price"), ("kind", hist ? "hist" : "line"), ("dash", dash),
                ("t", new JsonArray([.. tl.Skip(i).Take(20_000).Select(x => (JsonNode)x)])), ("v", new JsonArray([.. vl.Skip(i).Take(20_000).Select(x => double.IsFinite(x) ? (JsonNode)x : null)]))));
    }
    public void Level(string name, double price, string asset = "BTC", string tf = "M15", string text = "", string color = "#C8A46A") => Call("draw", Q(("kind", "level"), ("name", name), ("asset", asset), ("tf", tf), ("p1", price), ("text", text), ("color", color)));
    /// <summary>A rectangle. t2 = 0 stretches it to the right edge.</summary>
    public void Zone(string name, long t1, double low, long t2, double high, string asset = "BTC", string tf = "M15", string text = "", string color = "#38BDF8") => Call("draw", Q(("kind", "zone"), ("name", name), ("asset", asset), ("tf", tf), ("t1", t1), ("p1", high), ("t2", t2), ("p2", low), ("text", text), ("color", color)));
    /// <summary>shape: up, down, dot or text.</summary>
    public void Mark(string name, long t, double price, string text = "", string shape = "dot", string asset = "BTC", string tf = "M15", string color = "#F59E0B") => Call("draw", Q(("kind", shape), ("name", name), ("asset", asset), ("tf", tf), ("t1", t), ("p1", price), ("text", text), ("color", color)));
    public void Clear(string name = "", string asset = "") => Call("clear", Q(("name", name), ("asset", asset)));

    // --- orders. Without acc they go to the paper account of the terminal
    public JsonArray Accounts() => Call("accounts")["list"]!.AsArray();
    /// <summary>equity, balance, day, positions and orders of this program.</summary>
    public JsonObject Account(string acc = "") => Call("account", Q(("acc", acc)));
    /// <summary>Signed size: above zero is long, below zero is short.</summary>
    public double Position(string asset = "BTC", string acc = "") => Account(acc)["positions"]!.AsArray().Where(p => (string)p!["asset"]! == asset).Select(p => D(p!["qty"])).FirstOrDefault();
    /// <summary>Size is qty in coins or usd. Without limit and stop it is a market order. sl and tp are prices.</summary>
    public long Order(bool buy, string asset = "BTC", double qty = double.NaN, double usd = double.NaN, double limit = double.NaN, double stop = double.NaN, double sl = double.NaN, double tp = double.NaN, bool reduce = false, bool post = false, string acc = "") =>
        (long)Call("place", Q(("side", buy ? "buy" : "sell"), ("asset", asset), ("qty", qty), ("usd", usd), ("type", double.IsFinite(limit) ? "limit" : double.IsFinite(stop) ? "stop" : "market"), ("price", double.IsFinite(limit) ? limit : stop), ("sl", sl), ("tp", tp), ("reduce", reduce), ("post", post), ("acc", acc)))["order"]!;
    public void Move(long order, double price, double qty = double.NaN, string asset = "BTC", string acc = "") => Call("move", Q(("order", order), ("price", price), ("qty", qty), ("asset", asset), ("acc", acc)));
    /// <summary>One order, or all orders of this program for the asset.</summary>
    public void Cancel(long order = 0, string asset = "BTC", string acc = "") => Call("cancel", Q(("order", order > 0 ? order : null), ("asset", asset), ("acc", acc)));
    public void Flat(string asset = "BTC", double share = 1, string acc = "") => Call("close", Q(("asset", asset), ("share", share), ("acc", acc)));
    /// <summary>Move the stop and the target of the open position. 0 removes.</summary>
    public void Protect(string asset = "BTC", double sl = 0, double tp = 0, string acc = "") => Call("protect", Q(("asset", asset), ("sl", sl), ("tp", tp), ("acc", acc)));

    // --- the rest
    /// <summary>A message in the terminal, and in Telegram if it is connected.</summary>
    public void Alert(string text) => Call("alert", Q(("text", text)));
    public void Log(object? text) => Send(new() { ["do"] = "log", ["text"] = text?.ToString() ?? "" });
    /// <summary>Keep the program alive until the terminal closes.</summary>
    public void Wait() => Closed.Wait();
    public void Dispose()
    {
        _tcp.Dispose();
        Closed.Set();
    }
}

/// <summary>Indicators that keep their own state: add one value per bar.</summary>
public abstract class Ind
{
    public double Value { get; private set; } = double.NaN; public double Prev { get; private set; } = double.NaN;
    protected double Set(double v)
    {
        (Prev, Value) = (Value, v);
        return v;
    }
    public bool CrossedOver(Ind o) => Prev <= o.Prev && Value > o.Value;
    public bool CrossedUnder(Ind o) => Prev >= o.Prev && Value < o.Value;
}
public sealed class Sma(int n) : Ind
{
    private readonly Queue<double> _q = new(); private double _s;
    public double Add(double x)
    {
        _q.Enqueue(x);
        _s += x;
        if (_q.Count > n)
            _s -= _q.Dequeue();
        return Set(_q.Count == n ? _s / n : double.NaN);
    }
}
/// <summary>Starts from the average of the first n values, like in the terminal.</summary>
public sealed class Ema(int n) : Ind
{
    private int _c; private double _s;
    public double Add(double x)
    {
        if (++_c > n)
            return Set(Value + 2.0 / (n + 1) * (x - Value));
        _s += x;
        return Set(_c == n ? _s / n : double.NaN);
    }
}
public sealed class Rsi(int n = 14) : Ind
{
    private int _c; private double _u, _d, _x = double.NaN;
    public double Add(double x)
    {
        if (double.IsNaN(_x))
        {
            _x = x;
            return Set(double.NaN);
        }
        double u = Math.Max(0, x - _x), d = Math.Max(0, _x - x), k = Math.Min(++_c, n);
        _x = x;
        _u += (u - _u) / k;
        _d += (d - _d) / k;
        return Set(_c < n ? double.NaN : _d == 0 ? 100 : 100 - 100 / (1 + _u / _d));
    }
}
public sealed class Atr(int n = 14) : Ind
{
    private int _c; private double _a, _x = double.NaN;
    public double Add(Bar b)
    {
        double r = double.IsNaN(_x) ? b.High - b.Low : Math.Max(b.High, _x) - Math.Min(b.Low, _x);
        _x = b.Close;
        _a += (r - _a) / Math.Min(++_c, n);
        return Set(_c < n ? double.NaN : _a);
    }
}
public sealed class Highest(int n) : Ind
{
    private readonly Queue<double> _q = new();
    public double Add(double x)
    {
        _q.Enqueue(x);
        if (_q.Count > n)
            _q.Dequeue();
        return Set(_q.Count == n ? _q.Max() : double.NaN);
    }
}
public sealed class Lowest(int n) : Ind
{
    private readonly Queue<double> _q = new();
    public double Add(double x)
    {
        _q.Enqueue(x);
        if (_q.Count > n)
            _q.Dequeue();
        return Set(_q.Count == n ? _q.Min() : double.NaN);
    }
}

/// <summary>Derive from it and write OnBar. Orders given on a closed bar are filled at the open of the next one.</summary>
public abstract class Strategy
{
    internal JsonArray Acts = []; public Terminal Terminal { get; internal set; } = null!;
    /// <summary>Signed size of the open position, its average price, equity, number of the bar from zero.</summary>
    public double Position { get; internal set; } public double EntryPrice { get; internal set; } = double.NaN; public double Equity { get; internal set; } public int Index { get; internal set; } = -1;
    public string Asset { get; internal set; } = "BTC"; public string Tf { get; internal set; } = "M15"; public bool Live { get; internal set; }
    public virtual void OnStart() { }
    public abstract void OnBar(Bar bar);
    public virtual void OnFill(Fill fill) { }
    public virtual void OnStop(Report? report) { }
    private static JsonNode? N(double v) => double.IsFinite(v) ? v : null;
    /// <summary>Go long: a short is closed first. sl and tp are prices, trail is a distance in price.</summary>
    protected void Buy(double sl = double.NaN, double tp = double.NaN, double qty = double.NaN, double limit = double.NaN, double stop = double.NaN, double trail = double.NaN, string id = "L") => Enter(id, 1, sl, tp, qty, limit, stop, trail);
    /// <summary>Go short: a long is closed first.</summary>
    protected void Sell(double sl = double.NaN, double tp = double.NaN, double qty = double.NaN, double limit = double.NaN, double stop = double.NaN, double trail = double.NaN, string id = "S") => Enter(id, -1, sl, tp, qty, limit, stop, trail);
    private void Enter(string id, int side, double sl, double tp, double qty, double limit, double stop, double trail)
    {
        Acts.Add(new JsonArray("entry", id, side, N(qty), N(limit), N(stop)));
        if (double.IsFinite(sl) || double.IsFinite(tp) || double.IsFinite(trail))
            Exit(id, sl, tp, trail);
    }
    /// <summary>Change the stop and the target of the open position; id is the entry they belong to, empty for all.</summary>
    protected void Exit(string id = "", double sl = double.NaN, double tp = double.NaN, double trail = double.NaN) => Acts.Add(new JsonArray("exit", "x" + id, id, N(sl), N(tp), N(trail)));
    /// <summary>Close the position at the open of the next bar.</summary>
    protected void Flat(string id = "", double share = 1) => Acts.Add(new JsonArray("close", id, share));
    protected void Cancel(string id = "") => Acts.Add(new JsonArray("cancel", id));
    /// <summary>A value for this bar; the terminal draws the line on the chart after the run.</summary>
    protected void Plot(string name, double value)
    {
        if (double.IsFinite(value))
            Acts.Add(new JsonArray("plot", name, value));
    }
    protected void Mark(string text, double price = double.NaN) => Acts.Add(new JsonArray("mark", text, N(price)));
    protected void Log(object? text) => Terminal.Log(text);
}
public sealed record Report(int Bars, int Trades, double Net, double NetPct, double WinRate, double ProfitFactor, double Average, double CiLow, double CiHigh, double MaxDrawdownPct, double Sharpe, double Fees, double BuyHoldPct, JsonArray List)
{
    public override string ToString() => FormattableString.Invariant($"net {Net:0.00} $ ({NetPct:0.00} %)   buy and hold {BuyHoldPct:0.00} %   trades {Trades}   win rate {WinRate:0} %\nprofit factor {ProfitFactor:0.00}   max drawdown {MaxDrawdownPct:0.00} %   Sharpe {Sharpe:0.00}   fees {Fees:0.00} $\naverage trade {Average:0.00} $, 95 % interval from {CiLow:0.00} to {CiHigh:0.00} $");
}

public static class Api
{
    /// <summary>Test on history and return the report, or trade live with mode "live". qtyType: percent_of_equity, cash or fixed.
    /// fee is in percent of the turnover, slip is in ticks. Started from the terminal, it takes the task from there.</summary>
    public static Report? Run<T>(string asset = "BTC", string tf = "M15", string mode = "test", int bars = 10_000, double capital = 10_000, double qty = 100, string qtyType = "percent_of_equity", double fee = 0.05, double slip = 1, int pyramiding = 0, Dictionary<string, double>? parameters = null, bool quiet = false) where T : Strategy, new()
    {
        string task = Environment.GetEnvironmentVariable("QS_RUN") ?? "";
        using var t = new Terminal(typeof(T).Name, task);
        var job = (task.Length > 0 ? t.Info["run"] : t.Call("run", new() { ["mode"] = mode, ["asset"] = asset, ["tf"] = tf, ["bars"] = bars, ["capital"] = capital, ["qty"] = qty, ["qty_type"] = qtyType, ["fee"] = fee, ["slip"] = slip, ["pyramiding"] = pyramiding })["run"])!.AsObject();
        var s = new T { Terminal = t, Asset = (string)job["asset"]!, Tf = (string)job["tf"]!, Live = (string)job["mode"]! == "live" };
        var over = (job["params"]?.AsObject() ?? []).ToDictionary(k => k.Key.ToLowerInvariant(), k => Terminal.D(k.Value));
        foreach (var (k, v) in parameters ?? [])
            over[k.ToLowerInvariant()] = v;
        foreach (var m in typeof(T).GetMembers(BindingFlags.Public | BindingFlags.Instance))
            if (m.GetCustomAttribute<ParamAttribute>() is { } p && over.TryGetValue(m.Name.ToLowerInvariant(), out double v))
            {
                v = Math.Clamp(v, p.Low, p.High);
                if (m is FieldInfo f)
                    f.SetValue(s, Convert.ChangeType(v, f.FieldType));
                else if (m is PropertyInfo q)
                    q.SetValue(s, Convert.ChangeType(v, q.PropertyType));
            }
        Report? rep = null;
        bool started = false;
        foreach (var m in t.Steps.GetConsumingEnumerable())
        {
            string ev = (string)m["ev"]!;
            if (ev == "stop")
                throw new ApiException((string)m["err"]!);
            if (ev == "report")
            {
                double D(string k) => Terminal.D(m[k]);
                rep = new((int)D("bars"), (int)D("trades"), D("net"), D("net_pct"), D("win_rate"), D("profit_factor"), D("avg"), D("ci_lo"), D("ci_hi"), D("max_dd_pct"), D("sharpe"), D("fees"), D("buy_hold_pct"), m["list"]!.DeepClone().AsArray());
                break;
            }
            if (!started)
            {
                started = true;
                s.OnStart();
            }
            (s.Index, s.Position, s.EntryPrice, s.Equity, s.Acts) = ((int)m["i"]!, Terminal.D(m["pos"]), Terminal.D(m["avg"]), Terminal.D(m["eq"]), []);
            try
            {
                foreach (var f in m["fills"]?.AsArray() ?? [])
                    s.OnFill(new((string)f!["id"]!, (bool)f["buy"]!, Terminal.D(f["q"]), Terminal.D(f["p"])));
                s.OnBar(Terminal.ToBar(m));
            }
            catch (Exception e)
            {
                t.Send(new() { ["do"] = "next", ["err"] = $"{e.GetType().Name}: {e.Message}" });
                throw;
            }
            t.Send(new() { ["do"] = "next", ["a"] = s.Acts });
        }
        s.OnStop(rep);
        if (rep != null && !quiet)
            Console.WriteLine($"{typeof(T).Name}  {s.Asset} {s.Tf}  {rep.Bars} bars\n{rep}");
        return rep;
    }
}
