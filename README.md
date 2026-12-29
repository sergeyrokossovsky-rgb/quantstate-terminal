<p align="center"><img src="images/logo.png" alt="QuantState Terminal" width="420"></p>

<h3 align="center">The chart everyone sees, and the market behind it</h3>

<p align="center">
Order flow of seven crypto exchanges, options, own models, an AI assistant and your code in one window.<br>
Orders go to Binance Futures straight from the chart.<br>
Windows · Mac · Android · iPhone
</p>

<p align="center">
<a href="https://terminal.quantstate.pro/download?f=github"><b>Download</b></a> ·
<a href="https://terminal.quantstate.pro/?f=github">Website</a> ·
<a href="docs/FEATURES.md">All 388 functions</a> ·
<a href="docs/SDK.md">Write your own code</a> ·
<a href="README.ru.md">По-русски</a>
</p>

![Overview: structure, forecast of the day, option levels, analytics and tape](images/overview.jpg)

## Download

| System | File | Needs |
|---|---|---|
| **Windows** 10, 11 | [QuantState-Terminal-Setup-0.6.1.exe](https://github.com/sergeyrokossovsky-rgb/quantstate-terminal/releases/download/v0.6.1/QuantState-Terminal-Setup-0.6.1.exe) | 64-bit, 8 GB of memory, no administrator rights |
| **Mac**, Apple chip | [QuantState-Terminal-0.6.1-macOS-arm64.zip](https://github.com/sergeyrokossovsky-rgb/quantstate-terminal/releases/download/v0.6.1/QuantState-Terminal-0.6.1-macOS-arm64.zip) | macOS 12 or newer, beta |
| **Mac**, Intel | [QuantState-Terminal-0.6.1-macOS-x64.zip](https://github.com/sergeyrokossovsky-rgb/quantstate-terminal/releases/download/v0.6.1/QuantState-Terminal-0.6.1-macOS-x64.zip) | macOS 12 or newer, beta |
| **Android, iPhone** | [terminal.quantstate.pro/app](https://terminal.quantstate.pro/app?f=github) | Android 8 with Chrome 92, iOS 15.4 |

Thirty days with everything open, no card. After that the Free plan stays: charts, clusters, the liquidity heatmap, a common order book and tape, 92 indicators, a paper account and a trade journal.

**First start:** open the file, press Install, sign in through the browser. The chart is live in about three minutes, and no exchange key is needed. [Step by step](docs/INSTALL.md), [how to check the file](docs/INSTALL.md#check-the-file).

## What is inside

### An assistant that looks at the same market as you

![Question about BTC and an answer built on the open window](images/ai.jpg)

Ask in your own words. The answer is built on the chart, the order book, the tape, options and indicators in front of you. The terminal compares every number of the answer with its own data and shows exactly what was sent to the model.

- Alerts from one sentence: *"Tell me if ETH open interest grew by 3% in an hour while the price hardly changed."*
- Code from NinjaScript, MQL, EasyLanguage and thinkScript is translated, compiled and run on real bars, errors go back to the model.
- OpenRouter, Gemini, Qwen, Groq and NVIDIA have free limits, Ollama and LM Studio run on your own computer, Claude and OpenAI work on your key.
- The assistant has no access to orders and accounts.

### Your code inside a live market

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

qs.run(Cross, asset="BTC", tf="M15", bars=10000)      # history, with commission and slippage
qs.run(Cross, asset="BTC", tf="M15", mode="live")     # the live market, paper account
```

Python, C#, C++ and a language compatible with Pine Script versions 2 to 6 give the same trades, because the terminal fills the orders for all of them. Any other language connects through an [open protocol](docs/PROTOCOL.md). Libraries and examples are in [`sdk/`](sdk).

![Trades of a Python strategy on the chart](images/code.jpg)

### Order flow

| | |
|---|---|
| ![Clusters, order book and tape](images/flow.jpg) | ![Every order separately](images/mbo.jpg) |
| Clusters, one order book and one tape for seven exchanges, a liquidity heatmap, volume heat, profiles and TPO | Every single order of Bitstamp and Bitfinex: size, place in the queue, age |

### Options and own models

| | |
|---|---|
| ![Gamma by strike next to the chart](images/options.jpg) | ![Three assumptions about dealers](images/state.jpg) |
| Deribit and Binance options: gamma, walls, the flip, max pain, the smile, 13 strategies | The state of a coin in words, with reasons for and against, over all connected exchanges |

- **QS Range** forecasts the range of the day: 79% of 539 days it had never seen fell into the 10-90% band.
- **QS Readiness** estimates the chance of a large move in the next 30 minutes: AUC 0.71 on the data of 2026.
- **QS Structure** marks confirmed highs, lows and breaks on five timeframes and never moves a mark afterwards.

### Trading and a journal that names the habit

| | |
|---|---|
| ![Trading panel and orders on the chart](images/panel.jpg) | ![Review of mistakes with their cost](images/mistakes.jpg) |
| Orders on Binance Futures from the chart, the book and the keyboard. Size from risk, TWAP, VWAP, iceberg, copying between accounts, limits per trade, day and month | 24 checks find revenge trades, averaging down, entries without a stop and show what each habit costs |

### Phone

![Chart, order map and options on a phone](images/phones.jpg)

Charts with delta, a live order map, option levels, news and price alerts that arrive when the computer is off. Orders stay on the computer.

## In numbers

| | |
|---|---|
| Exchanges | Binance, Bybit, OKX, Coinbase, Kraken, Hyperliquid, Deribit; Bitstamp and Bitfinex order by order; CME futures through NinjaTrader 8 |
| Tools | 22 kinds of panels, 92 indicators, 20 chart layers, 17 drawing tools, 27 templates, 13 option strategies |
| Languages of the interface | English, Russian, Spanish, Portuguese, German, French, Turkish, Chinese |
| Code | about 47,000 lines of C#, 3,300 of Python on the server, 2,600 for the site and the phone, without tests and blank lines |
| Tests | 406 automatic tests of the terminal, 91 of the server; a robot presses every button of every window with a real mouse: 28,953 presses, 0 errors |
| Data checks | 1,220,195 comparisons of the order book with the exchange in one run, 0 errors; after a break of 268 seconds all 30,148 missed trades were recovered |

How it is built: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Plans

| Free | Pro, $39 a month or $299 a year | Trader, $69 a month or $599 a year |
|---|---|---|
| Charts, clusters, heatmap, common book and tape, 92 indicators, paper account, journal, news | Own models, options, the whole market and scanner, own code, AI assistant, recording, portfolio, phone | Orders on Binance Futures, execution in parts, copying to other accounts, one risk limit for all, order by order data |

One account is one computer, one Android phone and one iPhone. [Compare line by line](https://terminal.quantstate.pro/pricing?f=github)

## Safety

- Exchange keys are encrypted on your computer. A key that can withdraw money is refused.
- Orders leave from a separate process with its own limits, stops stand on the exchange even when the terminal is closed.
- Updates are signed; a version that does not start is rolled back.
- [What leaves your computer, line by line](https://terminal.quantstate.pro/security?f=github). To report a vulnerability see [SECURITY.md](SECURITY.md).

## Help

[Questions and ideas](https://github.com/sergeyrokossovsky-rgb/quantstate-terminal/issues) · support@quantstate.pro · [Telegram](https://t.me/QuantStatePro)

## Licence

The terminal is a commercial program: its [licence](https://quantstate.pro/license.html) applies, and its source code is not in this repository. Libraries and examples in [`sdk/`](sdk) are free to use in your own programs under the [MIT licence](sdk/LICENSE).

<sub>Trading crypto-assets and futures involves a substantial risk of loss and is not suitable for every investor. QuantState Terminal is software for analysis and automation, not investment advice. Names of exchanges and platforms belong to their owners; QuantState LLC is not affiliated with them.</sub>
