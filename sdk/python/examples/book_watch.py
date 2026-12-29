"""Raw market data: watches the book and marks a price where the size is far above the usual."""
import statistics
import quantstate as qs

t = qs.connect("Big orders")


def look(m):
    for side, color in (("bids", "#10B981"), ("asks", "#E2654B")):
        sizes = [q for _, q in m[side]]
        if len(sizes) > 20:
            price, size = max(m[side], key=lambda x: x[1])
            if size > 12 * statistics.median(sizes):
                t.level("big " + side, price, asset="BTC", tf="M1", text=f"{size:.1f} BTC", color=color)


t.on_book(look, "BTC", depth=200, ms=1000)
t.wait()
