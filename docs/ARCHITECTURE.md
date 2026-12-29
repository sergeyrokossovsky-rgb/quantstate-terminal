# How it is built

The source code of the terminal is not public. This page explains the decisions behind it.

```mermaid
flowchart LR
  subgraph EX["Exchanges"]
    A["Binance · Bybit · OKX<br/>Coinbase · Kraken<br/>Hyperliquid · Deribit"]
    N["CME through NinjaTrader 8"]
  end
  subgraph PC["Your computer"]
    V["Adapters: snapshots,<br/>sequence numbers, checksums"]
    H["Hub: books, trades, bars,<br/>options, derivatives"]
    W["Window: panels, charts, journal<br/>drawn by the graphics card"]
    M["Models: range, readiness,<br/>structure, gamma"]
    S["Local interface for programs<br/>Python · C# · C++ · any"]
    X["Executor: a separate process<br/>with its own key and limits"]
  end
  C["QuantState service<br/>accounts · signed updates · phone alerts"]
  P["Phone app"]
  A --> V --> H --> W
  N --> H
  H --> M --> W
  H <--> S
  W -->|requests| X -->|orders| A
  W --- C --- P
  A --> P
```

## Data that can be trusted

Every exchange has its own rules for a snapshot, for the numbers of updates and for checksums. The adapter of each exchange applies all of them and drives the book through explicit states: waiting, valid, broken, rebuilding. A book that is not valid is never shown as if it were: the panel prints a dash, and the common book of several exchanges leaves it out.

A bar built by the exchange is always better than a bar built from an incomplete tape. Where trades are missing, the cluster says which share of them is known. Every number on the screen can tell whether it is a fact, an estimate or a model, how old it is and how complete the data behind it is.

## A window that does not wait

One frame of a heavy screen costs the processor about one millisecond. Layers that do not change are recorded once and replayed by the graphics card, the network never touches the drawing thread, and calculations work on copies of columns, so a slow script cannot stop the tape.

## Orders in another process

The window has no trading keys. It sends requests to an executor: the same program started as a separate process, with its own encrypted storage, its own limits and a channel that accepts only our own file. The executor

- places the stop and the targets as soon as the entry is filled, on the exchange, not in the memory of the program;
- never repeats an order after a lost answer before it has asked the exchange what really happened;
- compares the account with the exchange after every reconnect and allows new orders only after that.

It was tested against a model of the exchange that loses answers, breaks connections and fills orders in parts: 102,000 random actions, no difference between the account and the exchange.

## One strategy, four languages

Python, C#, C++ and the built-in Pine-compatible language only decide. Orders are filled by one broker inside the terminal: a market order at the open of the next bar, then the path of the price inside the bar, commission and slippage. So the same rule gives the same trades in every language, on history and on the paper account.

## Own models

A model gets on the chart only after a test on days it has not seen, with the rules of the test written down before the data is opened. The accuracy is printed next to the number, for each coin separately. Models describe the size and the moment of a move; they do not promise its side.

## Updates

A release is signed with a key that is never online. The terminal checks the signature and the checksum, keeps the previous file and returns to it when the new one cannot work for a minute.

## How we check a release

- 406 automatic tests of the terminal and 91 of the server;
- a robot opens every window and presses every button, menu and switch with a real mouse, in two languages, on a crypto and on a futures instrument: 28,953 presses without an error in the last full run (version 0.6.1);
- installation from a downloaded file, a repeated installation, an update from the previous version and removal on Windows 11;
- the phone app in a real browser: sign-in, every screen, eight languages, no connection;
- after publication the files of this page are downloaded again and started on clean Windows and Mac computers of GitHub ([workflow](../.github/workflows/check-release.yml)).
