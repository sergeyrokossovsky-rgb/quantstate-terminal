# All 388 functions

The list is printed by the program itself. With a search it is on the site: [terminal.quantstate.pro/features](https://terminal.quantstate.pro/features?f=github). [По-русски](FEATURES.ru.md)

## Panels (22)

| | |
|---|---|
| Chart | Candles, clusters, 92 indicators, 20 layers, trading from the chart |
| QS Analytics | Gathers the structure of five timeframes, range, readiness, options and flow, and writes the conclusion in words. |
| Whole market | The state of a coin with reasons for and against, a market map, links to other instruments and hours of the day. |
| MicroFlow | A bounce off a wall of orders: the same logic as in the NinjaTrader robot, moved to crypto. |
| Options | Gamma by strike, open interest, smile and expirations |
| Options lab | Dealer assumptions, hedging flow, volatility rank and an options strategy builder. |
| Smart DOM | A combined book of all connected exchanges with order changes and traded volume. |
| Order by order (MBO) | A book where every order is visible separately: its size, place in the queue and how long it has been there. |
| Smart Tape | A tape of large trades from all exchanges. |
| Trading | Orders from the chart, the order book and the panel on the paper account, on the Binance test network or on a real account. |
| Report and journal | The result of your trading: profit, drawdown, Sharpe ratio, equity curve, journal, calendar and a review of habits. |
| Positions | Open positions of all accounts in one table |
| Portfolio | All your accounts and exchanges together: funds, the share of each coin, the return without deposits, and baskets. |
| My account | Balance, positions and orders of your exchange accounts, the share of the largest position, the distance to liquidation. |
| Scripts | Your own indicators and strategies in a language compatible with Pine Script. |
| AI assistant | Answers questions about what is on the screen, builds alerts and translates code |
| Market scanner | Up to 200 largest Binance coins at once: change, RSI, relative volume, buyer imbalance, breakouts, squeeze, funding rate. |
| News and posts | Feeds of regulators and media, posts of the US president from an open archive, X accounts on your own key |
| Site: X, Threads, Telegram | Post to X, Threads or Telegram and read them without leaving the window |
| Instruments | Your coins and futures with prices and turnover |
| Exchanges by asset | Price, premium, funding and depth of one asset on every exchange |
| Data quality | Freshness, gaps and checks of every data stream |

## Indicators (92)

| | |
|---|---|
| Moving average | SMA, EMA, WMA, HMA or volume-weighted |
| MA ribbon | Six EMAs: the wider they spread, the stronger the trend |
| Bollinger Bands | Average and standard deviation |
| Keltner Channel | EMA and ATR |
| Donchian Channel | Highest and lowest price of the period |
| Supertrend | ATR trailing line |
| Ichimoku | Cloud, Tenkan and Kijun |
| Parabolic SAR | Stop and reverse points |
| VWAP with bands | Volume-weighted average price from the start of the day, week or month |
| Previous day and week levels | High, low and close; today's open |
| Pivot points | Classic P, R1-R3, S1-S3 from the previous UTC day |
| Volume | Volume columns colored by delta or by candle |
| Delta | Aggressive buying minus aggressive selling per bar |
| CVD | Cumulative delta |
| Average trade size | Bar volume divided by number of trades: a rise means larger players |
| Effort vs result | Delta per unit of movement: a tall column on a small move is absorption |
| OBV | On-balance volume |
| MFI | Money Flow Index |
| RSI | Relative Strength Index |
| MACD | Moving average convergence divergence |
| Stochastic RSI | Where RSI sits within its own range |
| CCI | Commodity Channel Index |
| ATR | Average true range, % of price |
| ADX | Trend strength and DI direction |
| Realized volatility | Annualized close-to-close volatility, with Deribit DVOL for comparison |
| Open interest | Binance, in base coin: 500 points of history plus the live value |
| Open interest change | OI added per bar: green - positions opening, red - closing |
| Funding | Binance rate per period, % |
| Long/short: all accounts | Ratio of Binance account counts |
| Long/short: top accounts | Position ratio of the top 20 % of Binance accounts |
| COT | CFTC positioning report: net positions of large speculators, hedgers and small traders. Shown from the day of publication, Friday evening |
| DVOL | Deribit implied volatility index |
| QS Readiness | Probability (0-100) that a large move starts in the next 30 minutes: 30 % of the usual daily range within 4 hours without a pullback |
| Adaptive moving average | DEMA, TEMA, ZLEMA, KAMA, ALMA, regression, T3, SMMA, McGinley, VIDYA: less lag or self-adjusting speed |
| Envelopes | Average and an offset in percent |
| Regression channel | Straight line through the last bars and the deviation of residuals |
| ATR stop | Trailing stop: from the close (ATR Trailing) or from the edge of the range (Chandelier) |
| Alligator and fractals | Three smoothed averages shifted forward and Bill Williams fractals |
| ZigZag | Swing highs and lows after a reversal of the given number of ATRs; the last point can still move |
| Aroon | How many bars have passed since the period high and low |
| Vortex | Positive and negative movement relative to true range |
| TRIX | Rate of change of a triple-smoothed average, basis points |
| Choppiness Index | Above 61.8 - sideways, below 38.2 - trend |
| Efficiency ratio | Kaufman: net move over the path travelled. 1 is a straight line, 0 is going nowhere |
| Regression slope and R² | Slope of the line, % of price per bar, and how close the move is to a straight line |
| Deviation from the mean, σ | Z-score of the close |
| Hurst exponent | Above 0.5 moves tend to continue, below they tend to revert. A rough estimate: the error is about 0.05-0.1 |
| Link to BTC | Correlation of returns with BTC on Binance over the period |
| Strength vs BTC | Coin price in BTC, change since the first loaded bar, % |
| Stochastic | Position of the close within the period range: %K and %D |
| Williams %R | Same as the stochastic, but measured from the high |
| Awesome Oscillator | Difference of the 5 and 34 averages of bar midpoints; color shows rising or falling |
| Rate of change | ROC, %: how far price has moved over the period |
| TSI | Double-smoothed momentum |
| Ultimate Oscillator | Buying pressure over three periods at once |
| PPO | MACD in percent of price, so coins can be compared |
| DPO | Price with the trend removed: cycles become visible |
| Fisher Transform | Sharp turns in the position within the range |
| Connors RSI | Average of three: RSI(3), streak RSI and the rank of the change over 100 bars |
| Wave trend | WaveTrend: channel and average of the typical price |
| Stochastic Momentum | SMI: distance to the middle of the range, double smoothed |
| KST | Sum of four smoothed rates of change |
| Coppock Curve | Long-term momentum: for daily and weekly bars |
| Relative Vigor Index | RVGI: the bar's move relative to its range |
| Schaff Trend Cycle | Stochastic of MACD: shows a trend change earlier than MACD itself |
| Squeeze and momentum | Bollinger Bands inside the Keltner Channel mean a squeeze. The columns show where momentum points |
| Band width and %B | Bollinger width, % of price; its rank among past values; position of price within the bands |
| OHLC volatility | Parkinson, Garman-Klass, Rogers-Satchell, Yang-Zhang: annualized, more precise than close-to-close on the same number of bars |
| ATR: rank in history | Where the current ATR stands among past values, 0-100 |
| Ulcer Index | Depth and duration of drawdowns from the period high |
| Mass Index | Range expansion: above 27 and back below 26.5 often precedes a reversal |
| Chaikin Money Flow | Volume weighted by where the bar closes |
| Accumulation/Distribution | A/D and the Chaikin oscillator |
| Elder Force Index | Price move multiplied by volume |
| Elder bulls and bears | How far the bar's extremes are from the EMA |
| Price Volume Trend | PVT: cumulative volume weighted by percent change |
| Ease of Movement | Midpoint move per unit of volume: zero on heavy volume means a sticky market |
| Klinger oscillator | Difference of volume averages, signed by the typical price |
| Relative volume by hour | How many times the bar's volume exceeds the average for the same time of day |
| CVD candles | Cumulative delta as candles: divergence from price is easy to see |
| Delta, % of volume | Aggressor imbalance regardless of bar size |
| Rolling VWAP | Volume-weighted price over the last N bars with bands |
| VWAP from extremes | Two VWAPs: from the last high and the last low of N bars |
| Period opens | Opening price of the day, week and month |
| Pivot points: variants | Fibonacci, Camarilla, Woodie, CPR from the previous UTC day |
| Initial balance | Range of the first hour of the day or session and its extensions |
| Fair value gaps (FVG) | Zones price crossed in three bars without coming back; filled ones disappear |
| Equal highs and lows | Swing highs and lows at the same price: stops usually sit behind them |
| Cluster search | Marks prices where volume, delta or one side exceeds a threshold. You can add several searches with different conditions |
| Perpetual premium to spot | Binance perpetual to Binance spot, %: above zero, buyers hold the leverage |
| Coinbase premium | Coinbase price (dollars at the USDT rate) to Binance spot, %: demand from the US |
| Regime: price and open interest | Background: new longs, shorts closing, new shorts, longs closing |

## Drawing tools (17)

Trend line, Ray, Extended line, Horizontal level, Horizontal ray, Vertical line, Channel, Rectangle, Fibonacci levels, Ruler: price, time, volume, Volume profile of a segment, VWAP from a point, Plan of a long, Plan of a short, Text, Brush, Arrow

## Chart layers (20)

| | |
|---|---|
| QS Structure | Confirmed highs and lows, a break (BOS), a change of character (CHoCH), balance and the nearest unbroken levels. Shows who controls the market now |
| QS Daily Range | Forecast of the full range of the UTC day: the inner zone is the median, the outer one is 90 %. On days that were not in training it is 5-24 % more accurate than ordinary quantiles |
| QS Absorption | Large aggressive volume at the edge of a bar that did not move the price. Calculated from loaded trades, visible in clusters |
| Option levels | Call and put walls, gamma flip, max pain and the largest strikes. Open interest is an exchange fact, dealer gamma is a model |
| Options profile at the scale | Gamma, open interest or volume by strike |
| Expected move | The ±1σ and ±2σ range ahead from options implied volatility (model) |
| Order book heatmap | Limit orders by price since launch, once a second |
| Large trades | Circles sized by trade |
| Liquidations | Forced closures on Binance since launch. The exchange reports only the last one per second, not all of them |
| My trades | Entries and exits of the selected account with each trade's result |
| Current book next to the last bar | Limit orders right now |
| Daily profiles | Volume by price for each UTC day, POC and the 70 % area. Estimated from M5 bars |
| Market Profile (TPO) | How many half hours price spent at each level: letters or blocks, time POC, 70 % area, initial balance, single prints and weak extremes |
| Visible range profile | Volume by price for what is on screen now |
| Untested daily POCs | The highest-volume price of a past day that the market has not returned to yet. Estimated from M5 bars |
| Higher timeframe frames | Each frame is one bar of the higher timeframe: the body is filled, the wicks outlined. Shows where volume went inside the large bar |
| Trading sessions | Asia, Europe and US: high and low of each session |
| Stacked imbalances | Several prices in a row where one side is stronger than its diagonal neighbour. The zone extends until price passes through it |
| Bar statistics | Delta, volume and number of trades under the clusters |
| Grid | Horizontal price lines |

## Kinds of bars and chart styles (25)

Seconds, from one, Minutes, Hours, Days, Weeks, By number of trades, By volume, By delta, Range, Reversal, Renko, Candles, Hollow candles, Bars, Line, Area, Heikin Ashi, Volume candles, High and low, Step line, HLC area, Columns, Baseline, Volume heat, Delta heat

## Templates (27)

| | |
|---|---|
| Candles with volume profile | Daily profile, VWAP and volume below the chart |
| Footprint | Sells and buys at each price, imbalances and bar delta |
| Volume heat | The most traded prices glow at any zoom, large trades as circles |
| Delta heat | Where buyers prevailed and where sellers did |
| Liquidity map | Limit orders over time, large trades and the current book |
| Liquidity map with trading | The same map with the trading panel on the right |
| Order flow | Delta inside bars, stacked imbalances, cumulative delta |
| Imbalances | Prices where one side is three times stronger, and zones from them |
| TPO market profile | Half-hour letters, initial balance, single prints |
| Two timeframes at once | Hourly frames with five-minute volume heat inside |
| Volume histogram in the bar | The volume shape of each bar and its main price |
| COT | Weekly positions of large players from the CFTC report: indices, metals, oil, bitcoin |
| QuantState analytics | Structure, daily range, option walls and expected move |
| Full | Orders, volume traded at price, changes over two seconds |
| Limit order tracking | Wide columns: where orders are added and where they are pulled |
| Compact | Only price and orders, large rows |
| Cumulative volume | How many orders stand from price to each level |
| With notes | Your own marks at prices. To write one: right-click a price or click the column |
| Order by order (MBO) | Each cell is one order: whether it is large or a hundred small ones, old or just placed |
| Common tape | Trades of all exchanges in a row, large ones highlighted |
| Buys and sells apart | Two columns: shows which side hits harder |
| Trading panel | One-click orders, position, stop and targets |
| Positions | Margin, leverage, liquidation, funding and quick actions |
| Report and journal | Metrics, equity curve, mistakes, calendar |
| Scalping | Liquidity map, book, tape and trading panel |
| Day trading | Volume heat, higher timeframe, trading panel and positions |
| Trade review | Report on the left, chart with your entries on the right |

## Option strategies (13)

Long call, Long put, Bull call spread, Bear put spread, Straddle, Strangle, Iron condor, Butterfly, Calendar spread, Covered call, Protective put, Collar, Ratio backspread

## Orders (18)

Market order, Limit order, Stop order, Linked pair, OCO, Post only, Reduce only, Good till cancelled, IOC, FOK, day, Stop with several targets, Trailing stop, Breakeven with commission, Reverse of the position, Closing by shares: 25, 50, 75, 100%, TWAP, VWAP, Iceberg, Baskets of coins, Copying to other accounts, Kill switch

## Personal limits (15)

Loss per trade, Loss per day, Loss per month, Loss of all accounts together, Size of an order, Size of a position, Sum of all positions, Leverage, Trades a day, Losses in a row, Pause after a loss, Trading hours, No entry without a stop, Lock for hours, Contracts of futures

## Checks of the journal (24)

Revenge trading, Larger size after a loss, Losing streak, Large size after wins, Burst of trades, Overloaded days, Entry without a stop, Stop moved away, Averaging down, Chasing the price, Against the H1 trend, Outside your hours, Trades that are too short, Trading without a break, Entry outside the system, Sitting in losers, Profit smaller than loss, Profit turned into a loss, Early exit, One trade spoils everything, Commissions, Size jumps around, Daily profit is given back, Worst time of day

## Measures for alerts (19)

| | |
|---|---|
| Price | Last price of the Binance perpetual contract |
| Price change | Over the window |
| Price range | From low to high over the window |
| Volume versus usual | Volume over the window divided by the day's average volume of the same window |
| Perpetual imbalance | Market buys minus sells, share of volume over the window |
| Spot imbalance | Market buys minus sells on the spot of all exchanges |
| Open interest change | In dollars, across all connected exchanges |
| Long liquidations | Longs closed by force over the window; counted while the terminal is open |
| Short liquidations | Shorts closed by force over the window; counted while the terminal is open |
| Funding rate | Average across exchanges, weighted by open interest |
| Coinbase premium | Coinbase spot to Binance spot |
| Price gap between exchanges | Between the most expensive and the cheapest exchange |
| Book imbalance | Bids minus asks within 0.5 % of the price, Binance |
| RSI 14 | On closed bars, the window is the timeframe |
| Distance to EMA 200 | Price to the average, the window is the timeframe |
| Daily range used | QS Range: 100 % is a usual day, model |
| QS Readiness | Above what percentage of usual hours, model |
| To the gamma flip | Price to the Gamma flip level, model |
| DVOL | Deribit implied volatility, BTC and ETH |

## Signs of the scanner (11)

Breakout up (close above 20 bars), Breakout down (close below 20 bars), Volatility squeeze, Volume 3 times above normal, RSI 75 or more, RSI 25 or less, Buyer imbalance 15 % or more, Seller imbalance 15 % or more, Uptrend (EMA 20 and 50), Downtrend (EMA 20 and 50), Funding 0.05 % or more

## News sources (14)

Federal Reserve, SEC, CFTC, White House, US economy, BEA, US statistics, Census, Truth Social posts of the US president, open archive, CoinDesk, Cointelegraph, The Block, Decrypt, Bitcoin Magazine, Coinbase outages, Kraken outages

## AI providers (9)

| | |
|---|---|
| OpenRouter | Dozens of free models from different companies. Connects with one button: sign in to your account, and the terminal gets the key by itself. |
| Google Gemini | A strong model with a generous free tier. You need a Google account, no card. |
| Qwen (Alibaba Cloud) | A million tokens for each model free for the first 90 days. You need an Alibaba Cloud account, Singapore region. |
| Groq | The fastest to answer. Free, no card needed. |
| NVIDIA | More than a hundred open models, about 40 requests a minute. |
| A model on this computer (Ollama) | Nothing goes to the internet and there are no limits. You need a video card with 8 GB or more, otherwise answers take long. |
| A model on this computer (LM Studio) | Nothing goes to the internet and there are no limits. You need a video card with 8 GB or more, otherwise answers take long. |
| Claude (Anthropic) | The most accurate market reviews and code conversion. Pay as you go. |
| OpenAI | GPT models. Pay as you go. |

## Exchanges and data (10)

Binance: spot, futures, options, Bybit: spot, futures, OKX: spot, futures, Coinbase: spot, Kraken: spot, Hyperliquid: futures, Deribit: futures, options, Bitstamp: every order, Bitfinex: every order, CME through NinjaTrader 8

## Hotkeys (44)

| | |
|---|---|
| Find a coin or command | Ctrl+K |
| Lock the screen | Ctrl+L |
| Settings | Ctrl+, |
| Chart layers and indicators | Ctrl+I |
| Clusters or candles | Shift+C |
| Heatmap | Shift+H |
| Option levels | Shift+O |
| QS Structure | Shift+S |
| QS Range | Shift+R |
| To the last bar, auto scale | End |
| Panel over the whole workspace | Shift+F |
| Timeframe M1 | 1 |
| Timeframe M5 | 2 |
| Timeframe M15 | 3 |
| Timeframe H1 | 4 |
| Timeframe H4 | 5 |
| Timeframe D1 | 6 |
| Trend line | Alt+T |
| Horizontal level | Alt+H |
| Vertical line | Alt+V |
| Rectangle | Alt+R |
| Fibonacci levels | Alt+F |
| Segment profile | Alt+P |
| VWAP from a point | Alt+W |
| Measure | Alt+M |
| Undo a drawing or a change of panels | Ctrl+Z |
| Assistant: ask about what is on the screen | Alt+A |
| Copy object | Ctrl+D |
| Delete object | Delete |
| Window picture | F2 |
| Full screen | F11 |
| Data quality | F9 |
| Test smoothness | Ctrl+Shift+B |
| How to use the tools | F1 |
| Publish a chart picture | Shift+F2 |
| Template gallery | Ctrl+G |
| Report and journal | Ctrl+J |
| Trading panel on the chart | Ctrl+T |
| Buy at market | Ctrl+Shift+Up |
| Sell at market | Ctrl+Shift+Down |
| Stop to breakeven | Ctrl+Shift+H |
| Close the position | Ctrl+Shift+End |
| Reverse the position | Ctrl+Shift+R |
| Cancel orders of this instrument | Ctrl+Shift+Delete |

## Languages of the interface (8)

English, Russian, Spanish, Portuguese, German, French, Turkish, Simplified Chinese
