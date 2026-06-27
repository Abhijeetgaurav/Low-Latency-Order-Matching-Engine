# Low-Latency Order Matching Engine

A C++17 mini exchange-style matching engine. It accepts buy and sell orders, maintains price-time-priority order books, executes trades when prices cross, records latency, writes structured trade logs, and includes benchmark and GTest coverage.

This project is designed as a trading systems / fintech learning project and demonstrates modern C++ data structures, order-book design, fast order lookup, deterministic matching, asynchronous logging, immutable trade-event fanout, CMake, and unit tests.

## Features

- Limit orders and market orders
- Buy and sell order books
- Price-time priority matching
- Fast order cancellation using `std::unordered_map<OrderId, OrderLocation>`
- Order modification as cancel + resubmit
- Structured trade records
- Trade execution logs written to `outputs/trades.log`
- Asynchronous trade logging with a background worker thread
- Immutable trade-event fanout using `std::shared_ptr<const Trade>`
- Latency measurement with `std::chrono`
- Benchmark executable for high-volume order streams
- GTest unit tests
- CMake-based Linux / WSL build

## Architecture

```text
main.cpp
  Creates MatchingEngine
  Registers a sample trade listener
  Submits demo orders
  Prints trades and remaining book state

MatchingEngine
  Public API for submitting, cancelling, and modifying orders
  Owns the buy book and sell book
  Routes incoming orders to matchBuyOrder or matchSellOrder
  Stores completed Trade records
  Publishes immutable trade events to listeners
  Sends trades to the async logger queue

OrderBookSide<PriceComparator>
  Generic order-book side used for both buy and sell books
  Uses std::map for sorted price levels
  Uses std::list for FIFO orders at the same price
  Uses std::unordered_map for fast order lookup by ID

BuyOrderBook
  Alias for OrderBookSide<std::greater<Price>>
  Best buy is the highest price

SellOrderBook
  Alias for OrderBookSide<std::less<Price>>
  Best sell is the lowest price

Trade
  Structured execution record
  Stores trade ID, buy order ID, sell order ID, price, quantity, and latency

ITradeListener
  Interface for consumers of immutable trade events
  Receives std::shared_ptr<const Trade>

Async Trade Logger
  Background thread drains a queue of completed trades
  Writes structured lines to outputs/trades.log

Benchmark
  Generates a large stream of orders
  Measures total runtime and average nanoseconds per order

GTest Tests
  Validate matching, market orders, cancellation, and trade-event fanout
```

## Matching Rules

The engine follows price-time priority.

For buy orders:

```text
Highest price first
Same price -> oldest order first
```

For sell orders:

```text
Lowest price first
Same price -> oldest order first
```

Trade price is the resting order price.

Example:

```text
Resting SELL 50 @ 249
Incoming BUY 100 @ 250

BUY price >= SELL price, so a trade executes.
Trade price = 249
Trade quantity = 50
```

## Order Flow

```text
submitOrder(order)
  validates quantity and price
  captures start timestamp
  if BUY:
    match against best SELL orders
    rest remaining LIMIT quantity in buy book
  if SELL:
    match against best BUY orders
    rest remaining LIMIT quantity in sell book
  record each trade
  publish trade event
  enqueue async trade log
```

Market orders consume available liquidity immediately and never rest in the book.

Limit orders only trade when prices cross. Any remaining quantity rests in the correct book.

## Data Structures

Each side of the book uses:

```cpp
std::map<Price, std::list<Order>, PriceComparator>
```

Why:

- `std::map` keeps price levels sorted
- `begin()` gives the best price level
- `std::list` preserves FIFO time priority within a price level
- list iterators remain stable for indexed cancellation

For cancellation and modification:

```cpp
std::unordered_map<OrderId, OrderLocation>
```

This maps an order ID directly to its location in the book, avoiding a full scan.

## Build On Linux / WSL

Install dependencies:

```bash
sudo apt update
sudo apt install -y build-essential cmake libgtest-dev
```

Build:

```bash
Clone the repository: 
git clone https://github.com/Abhijeetgaurav/Low-Latency-Order-Matching-Engine.git
Create a build directory and compile:
mkdir -p build
cd build
cmake ..
cmake --build .
```

## Run Demo

```bash
cd build
./order_matching_engine
```

Example output:

```text
EVENT tradeId=1 quantity=30
EVENT tradeId=2 quantity=40
EVENT tradeId=3 quantity=10
TRADES
id=1 buyOrderId=1 sellOrderId=3 price=255 quantity=30 latencyNs=...
BUY BOOK
id=6 type=LIMIT price=252 quantity=50
SELL BOOK
id=3 type=LIMIT price=253 quantity=20
```

## Trade Logs

Trade logs are written to:

```text
outputs/trades.log
```

Example:

```text
id=1,buyOrderId=1,sellOrderId=3,price=255,quantity=30,latencyNs=1232
```

The logger runs on a background thread so file I/O does not happen directly in the matching loop.

## Benchmark

Run:

```bash
cd Low-Latency-Order-Matching-Engine/build
./order_matching_benchmark
```

Example output:

```text
orders=100000
trades=49999
elapsedNs=536749305
avgNsPerOrder=5367
```

The benchmark disables file logging so the timing focuses on matching performance.

## Tests

Run:

```bash
cd Low-Latency-Order-Matching-Engine/build
ctest --output-on-failure
```

The tests cover:

- sell order matching resting buy orders
- market buy consuming best sell
- cancellation preventing future match
- immutable trade-event fanout to listeners

You can also run the GTest binary directly:

```bash
./matching_engine_tests
```

## Current Limitations

- The engine currently models one instrument/symbol
- No network protocol or client/server layer
- No persistence for resting orders
- No authentication, risk checks, or account balances
- Matching is deterministic and single-threaded; async logging is multithreaded
- Benchmark uses generated orders instead of loading a large external order file

## Possible Next Improvements

- Add `SymbolId` and support multiple instruments
- Add an order input parser for CSV or text files
- Add more edge-case tests for partial fills and modification priority
- Add a network gateway for submitting orders over TCP
- Add risk checks before orders enter the book
- Add a richer benchmark report with percentiles
