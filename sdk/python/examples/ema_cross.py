"""Two moving averages. The same file is tested on history and trades live."""
import quantstate as qs


class EmaCross(qs.Strategy):
    fast = qs.param(9, 2, 200, "Fast EMA")
    slow = qs.param(21, 3, 400, "Slow EMA")
    risk = qs.param(1.5, 0.2, 20, "Stop, ATR")

    def on_start(self):
        self.f, self.s, self.atr = qs.EMA(self.fast), qs.EMA(self.slow), qs.ATR(14)

    def on_bar(self, bar):
        f, s, a = self.f(bar.close), self.s(bar.close), self.atr(bar)
        if self.f.crossed_over(self.s):
            self.buy(sl=bar.close - self.risk * a, tp=bar.close + 2 * self.risk * a)
        elif self.f.crossed_under(self.s):
            self.sell(sl=bar.close + self.risk * a, tp=bar.close - 2 * self.risk * a)
        self.plot("fast", f)
        self.plot("slow", s)


if __name__ == "__main__":
    qs.run(EmaCross, asset="BTC", tf="M15", bars=10000)
