"""An indicator of your own: cumulative delta of the day in a separate pane, updated with every bar."""
import quantstate as qs

t = qs.connect("Day delta")
bars = t.bars("BTC", "M5", 2000)
day, total, line = None, 0.0, []


def step(b):
    global day, total
    if b.time // 86_400_000 != day:
        day, total = b.time // 86_400_000, 0.0
    total += b.delta if b.delta == b.delta else 0.0
    return total


closed = [b for b in bars if b.closed]
t.plot("Day delta", [b.time for b in closed], [step(b) for b in closed], asset="BTC", tf="M5", own_pane=True, color="#38BDF8")
t.on_bar(lambda b: t.plot("Day delta", [b.time], [step(b)], asset="BTC", tf="M5", own_pane=True, color="#38BDF8"), "BTC", "M5")
t.wait()
