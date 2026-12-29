# Open protocol

TCP, `127.0.0.1`, port from `api.json` (`%APPDATA%\QuantState\Terminal`, on Mac `~/Library/Application Support/QuantState/Terminal`). One JSON object per line, UTF-8.

First line: `{"id":1,"do":"hello","v":1,"token":"...","name":"My tool","lang":"rust"}`. Every request with an `id` gets `{"id":1,"ok":true,...}` or `{"id":1,"ok":false,"err":"reason"}`. Lines with `ev` are events.

| do | Fields | Answer |
|---|---|---|
| `assets`, `use` | `asset` | connected instruments; connect one more |
| `bars` | `asset`, `tf`, `n`, `end` | columns `t o h l c v b n`; `live` if the last bar is forming |
| `quote`, `book` | `asset`, `depth` | prices; levels `[price, quantity]` |
| `sub`, `unsub` | `what`: trades, quote, book, bars, liq; `asset`, `tf`, `depth`, `ms` | `sub` number, then events |
| `plot` | `asset`, `tf`, `name`, `t[]`, `v[]`, `color`, `width`, `kind`: line or hist, `pane`: price or own | |
| `draw` | `kind`: level, zone, line, up, down, dot, text; `name`, `t1`, `p1`, `t2`, `p2`, `text`, `color`; `off` removes | |
| `clear` | `name`, `asset` | |
| `account`, `accounts` | `acc` | equity, positions, orders |
| `place` | `asset`, `side`, `type`: market, limit, stop; `qty` or `usd`, `price`, `sl`, `tp`, `reduce`, `post`, `acc` | `order` |
| `move`, `cancel`, `close`, `protect` | `order`, `price`, `qty`; `share`; `sl`, `tp` | |
| `alert`, `log` | `text` | |
| `run` | `mode`: test or live, `asset`, `tf`, `bars`, `capital`, `qty`, `qty_type`, `fee`, `slip` | then `step` events |

A strategy answers every `step` with `{"do":"next","a":[...]}`: `["entry", id, 1 or -1, qty, limit, stop]`, `["exit", id, entry id, stop, target, trail]`, `["close", id, share]`, `["cancel", id]`, `["plot", name, value]`, `["mark", text, price]`; unused values are `null`. At the end comes `report` or `stop` with the reason.

Libraries for Python, C# and C++ in [`sdk/`](../sdk) are small and readable: they show every message in use.
