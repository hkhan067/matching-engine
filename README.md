# C++ Limit Order Book Matching Engine

A single-threaded C++20 batch matching engine that loads limit orders from CSV,
organizes them by best-price/FIFO priority, executes crossed orders with partial-fill
support, and records every trade.

This project focuses on order-book data structures, matching semantics, reproducible
workload generation, and honest performance measurement. All orders are loaded before
the matching pass begins; this is not a networked or continuous exchange.

## Highlights

- Maintains the highest bid and lowest ask with side-specific ordered price maps.
- Preserves FIFO priority within each price level with `std::deque`.
- Matches orders while the best bid is greater than or equal to the best ask.
- Supports exact fills, partial fills, and in-place residual-quantity updates.
- Owns each live order once and provides expected `O(1)` read-only lookup by ID.
- Cancels resting buy or sell orders by ID and removes empty price levels.
- Removes filled orders and empty price levels automatically.
- Records each execution with buy order ID, sell order ID, price, and quantity.
- Generates deterministic synthetic datasets and reports p50, p95, and p99 batch timings.
- Produces summary, full-trade, benchmark, and two-sided order-book snapshot reports.

## Development Progression (V1-V5)

These labels describe architectural stages rather than the repository's formal release
tags. All five stages are represented in the current or historical implementation.

### V1 — Vector-backed prototype (superseded)

- Sketched flat order storage with `std::vector<Order>`.
- Established the core `Order`, `Trade`, and `OrderBook` types.
- Defined the basic buy/sell matching requirements before adding indexed price levels.

### V2 — `std::map` price-level book (completed)

- Organized orders into price levels.
- Sorted buy prices from highest to lowest.
- Sorted sell prices from lowest to highest.
- Made the best bid and best ask available at the beginning of each map.

### V3 — FIFO queues at each price level (completed)

- Stores canonical orders in per-level `std::deque<Order>` queues.
- Preserved price-time priority through FIFO insertion order.
- Executed the oldest order first when multiple orders share a price.
- Added partial fills and residual-quantity updates.
- Removed filled orders and cleaned up empty price levels.

### V4 — Order lookup and cancellation (completed)

- Kept one canonical `Order` in its price-level FIFO instead of duplicating it in the ID
  index.
- Made `ordersByID` an expected `O(1)` pointer index into canonical FIFO storage.
- Added expected `O(1)` read-only lookup of live orders by ID.
- Added cancellation of resting buy and sell orders by ID.
- Made filled and canceled IDs unavailable to live lookup and cleaned up empty price levels.

### V5 — CSV I/O and benchmarking (completed)

- Added a Python synthetic-order generator and C++ CSV loader.
- Added trade, summary, benchmark, and order-book snapshot reports.
- Benchmarked 10K, 100K, and 1M-order workloads during development.
- Established a reproducible one-million-order Release benchmark with matching-time,
  throughput, p50, p95, and p99 reporting.

## Matching Model

1. CSV row order determines FIFO priority among orders at the same price.
2. The descending buy map exposes the highest bid; the ascending sell map exposes the
   lowest ask.
3. When `bestBid >= bestAsk`, the front order from each price level is eligible to trade.
4. Execution quantity is `min(buyRemaining, sellRemaining)`, and partial fills update the
   canonical live orders in place.
5. The execution price is the current ask price.
6. Filled orders are marked inactive and skipped by their FIFO queues, empty price levels
   are removed from the active maps, and matching stops when the best prices no longer
   cross.

## Core Data Structures

| Structure | Purpose | Relevant cost |
|---|---|---|
| `std::deque<Order>` | Canonical FIFO storage within one price level | `O(1)` append and amortized `O(1)` front advancement |
| `std::unordered_map<int, Order*>` | Non-owning ID index into canonical orders | Expected `O(1)` insert and lookup |
| `std::map<int, PriceLevel*, std::greater<int>>` | Active buy levels from highest to lowest price | `O(log P)` insertion, lookup, and erase |
| `std::map<int, PriceLevel*>` | Active sell levels from lowest to highest price | `O(log P)` insertion, lookup, and erase |
| `std::vector<std::unique_ptr<PriceLevel>>` | Stable lifetime storage for active and inactive levels | Amortized `O(1)` append |
| `std::vector<Trade>` | Completed trade records | Amortized `O(1)` append |

`P` is the number of active price levels. Accessing either map's first element gives the
current best price in constant time. Cancellation costs expected `O(1)` for ID lookup plus
`O(log P)` to find and, when necessary, erase its active price level. Canonical order
addresses remain stable as FIFO queues grow. Filled and canceled entries remain as
inactive records so matching avoids duplicate storage, queue-wide cancellation scans, and
mass hash-node deallocation; the live-order counts and public lookup exclude them.

## Live-Order API

```cpp
OrderBook book;
book.addOrder({1, Side::Buy, 101, 50});

const Order* order = book.findOrder(1);
bool canceled = book.cancelOrder(1);
```

`addOrder` returns `false` for a duplicate ID or non-positive quantity without changing
the book. IDs cannot be reused after fill or cancellation. `findOrder` returns `nullptr`
when an ID is not live and otherwise returns a read-only pointer that callers should use
only while the order remains live. `cancelOrder` returns `false` for an ID that is unknown,
already filled, or already canceled.

## Requirements

- CMake 3.20 or newer
- A C++20 compiler
- Python 3.9 or newer

## Quick Start

Configure and build an optimized executable:

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --parallel
```

Run the automated correctness suite:

```bash
ctest --test-dir build-release --output-on-failure
```

Run the included five-order example:

```bash
./build-release/matching_engine data/sample_orders.csv data/sample_stats.txt
```

The executable prompts for one of four report types and writes the selected report to the
output path.

Generate the canonical one-million-order workload and run the engine:

```bash
python3 scripts/generate_orders.py
./build-release/matching_engine data/orders.csv data/stats.txt
```

The generator is configurable. For example, this command keeps one million orders but
expands the price range to one million integer levels:

```bash
python3 scripts/generate_orders.py --orders 1000000 --max-price 1000000 --seed 42
```

## CSV Format

```csv
id,side,price,quantity
1,Buy,101,50
2,Sell,99,20
```

The current parser expects integer IDs, prices, and quantities, plus the exact side values
`Buy` or `Sell`.

## Report Modes

1. **Summary:** loaded and remaining order counts, matching time, and load-to-match
   completion time.
2. **Full trade report:** every execution's buy ID, sell ID, price, and quantity.
3. **Benchmark:** preloaded-order count, trade-execution count, matching time, and derived
   matching rates.
4. **Order-book snapshot:** remaining quantity and order count at every buy and sell price.

## Reproducible Release Benchmark

Generate the seeded workload, build in Release mode, and run the benchmark harness:

```bash
python3 scripts/generate_orders.py \
  --orders 1000000 \
  --min-price 1 \
  --max-price 1000 \
  --min-quantity 1 \
  --max-quantity 100 \
  --seed 42

cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --parallel

python3 scripts/benchmark.py
```

### Methodology

- **Workload:** 1,000,000 orders; uniformly generated buy/sell sides, prices from 1 to
  1,000, and quantities from 1 to 100.
- **Reproducibility:** Python `random.Random(42)`; generated CSV SHA-256
  `bcbdc762d729408624efa0f755438be933663e17afcf2010a9e0e499f7dffd28`.
- **Build:** CMake Release with AppleClang flags `-O3 -DNDEBUG`; C++20.
- **Runs:** five warmups followed by 100 measured fresh-process runs.
- **Percentiles:** nearest-rank p50, p95, and p99 values over the 100 complete matching
  passes.
- **Timing boundary:** only `runEngine()` is timed. CSV generation, CSV parsing, order-book
  loading, pre/post-match counting, and report I/O are excluded.
- **Execution:** single-threaded.

### Result

| Preloaded orders | Trade executions | p50 | p95 | p99 |
|---:|---:|---:|---:|---:|
| 1,000,000 | 495,311 | 4.508 ms | 4.869 ms | 4.961 ms |

Measured August 9, 2026, on an Apple M5 Pro MacBook Pro (15-core CPU, 48 GB memory),
macOS 26.6, AppleClang 21.0.0.

Each percentile describes the duration of a complete batch matching pass over an
already-loaded book. These values are not per-order latency, CSV ingestion throughput,
network throughput, or a cross-machine performance guarantee.

## Project Structure

```text
matching-engine/
  CMakeLists.txt
  README.md
  CHANGELOG.md
  data/
    sample_orders.csv
  include/
    Order.h
    OrderBook.h
    Trade.h
  scripts/
    benchmark.py
    generate_orders.py
  src/
    main.cpp
    Order.cpp
    OrderBook.cpp
    Trade.cpp
  tests/
    OrderBookTests.cpp
```

Generated order files, reports, and build directories are intentionally ignored by Git.

## Current Limitations

- Batch matching rather than continuous matching on order arrival.
- Limit orders only; no market orders, replacement/amendment, or time-in-force instructions.
- FIFO priority comes from CSV insertion order rather than stored timestamps.
- Execution price is always the current ask price.
- CSV parsing has limited validation: malformed numeric fields can fail, and non-`Buy`
  side values are treated as sells.
- Duplicate IDs and non-positive quantities are safely rejected, but the CSV loader does
  not yet report rejected rows; non-positive prices are not rejected.
- Canonical accepted-order records are retained until the book is destroyed; a long-running
  continuous engine would need a reclamation policy for inactive records.
- No concurrency, networking, persistence, recovery, or self-trade prevention.

## Roadmap

- Expand tests for CSV validation, reporting modes, and larger randomized workloads.
- Validate CSV structure, side values, prices, and quantities with explicit error reporting.
- Add continuous order submission and order replacement/amendment.
- Add inactive-record reclamation for a long-running continuous engine.
- Measure end-to-end ingestion and per-order latency separately from batch matching time.
