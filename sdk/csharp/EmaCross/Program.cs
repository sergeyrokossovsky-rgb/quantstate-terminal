using QuantState;

Api.Run<EmaCross>("BTC", "M15", bars: 10_000);

/// <summary>Two moving averages. The same class is tested on history and trades live.</summary>
public sealed class EmaCross : Strategy
{
    [Param(2, 200)] public int Fast = 9;
    [Param(3, 400)] public int Slow = 21;
    [Param(0.2, 20)] public double Risk = 1.5;
    private Ema _f = null!, _s = null!; private Atr _atr = null!;

    public override void OnStart() => (_f, _s, _atr) = (new(Fast), new(Slow), new(14));
    public override void OnBar(Bar b)
    {
        _f.Add(b.Close);
        _s.Add(b.Close);
        double a = _atr.Add(b);
        if (_f.CrossedOver(_s))
            Buy(sl: b.Close - Risk * a, tp: b.Close + 2 * Risk * a);
        else if (_f.CrossedUnder(_s))
            Sell(sl: b.Close + Risk * a, tp: b.Close - 2 * Risk * a);
        Plot("fast", _f.Value);
        Plot("slow", _s.Value);
    }
}
