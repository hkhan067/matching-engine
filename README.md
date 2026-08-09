# C++ Limit Order Book Matching Engine

A single-threaded C++20 batch limit-order matching engine with price-time priority,
partial fills, live order lookup and cancellation, CSV workloads, and repeatable
matching-only benchmarks. Orders are preloaded before `runEngine()`; this is not a
continuous or networked exchange.

## Highlights

- Maintains best bid and ask with descending buy and ascending sell price maps.
- Preserves FIFO priority within each price level using `std::deque<Order>`.
- Supports exact and partial fills with in-place residual-quantity updates.
- Stores each accepted order once and provides expected `O(1)` read-only lookup by ID.
- Cancels resting orders by ID and removes empty levels from the active price maps.
- Marks filled and canceled orders inactive, excluding them from the active book and live
  lookup while retaining their canonical records.
- Generates deterministic CSV workloads, records trades, produces four report types, and
  reports p50, p95, and p99 matching-pass times.

## Architecture Milestones (V1-V5)

These labels describe design milestones, not semantic-version releases.

- **V1 — Vector prototype:** Established the core types with flat order storage; later
  superseded.
- **V2 — Ordered price levels:** Added descending buy and ascending sell `std::map`
  indexes for constant-time best-price access.
- **V3 — FIFO and partial fills:** Added per-level `std::deque<Order>` storage,
  insertion-order priority, and residual-quantity updates.
- **V4 — Live lookup and cancellation:** Added a non-owning pointer index for expected
  `O(1)` lookup and ID cancellation while retaining one canonical accepted-order record.
- **V5 — CSV and benchmarking:** Added deterministic workload generation, CSV loading,
  reports, and the documented one-million-order matching benchmark.

## Matching Model

1. Insertion order determines FIFO priority; for CSV workloads, this is row order.
2. The descending buy map exposes the highest bid; the ascending sell map exposes the
   lowest ask.
3. When `bestBid >= bestAsk`, the oldest live order at each best price is eligible to trade.
4. Execution quantity is `min(buyRemaining, sellRemaining)`, and partial fills update the
   canonical live orders in place.
5. The execution price is the current ask price.
6. Filled orders are marked inactive and advanced past; empty levels leave the active
   maps, while canonical records remain allocated. Matching stops when either side is
   empty or the best prices no longer cross.

## Core Data Structures

| Structure | Purpose | Relevant cost |
|---|---|---|
| `std::deque<Order>` | Canonical FIFO storage within one price level | `O(1)` append and amortized `O(1)` front advancement |
| `std::unordered_map<int, Order*>` | Non-owning ID index into canonical orders | Expected `O(1)` insert and lookup |
| `std::map<int, PriceLevel*, std::greater<int>>` | Active buy levels from highest to lowest price | `O(log P)` insertion, lookup, and erase |
| `std::map<int, PriceLevel*>` | Active sell levels from lowest to highest price | `O(log P)` insertion, lookup, and erase |
| `std::vector<std::unique_ptr<PriceLevel>>` | Stable lifetime storage for active and inactive levels | Amortized `O(1)` append |
| `std::vector<Trade>` | Completed trade records | Amortized `O(1)` append |

`P` is the number of active price levels. Best-price access is constant time. Cancellation
combines expected `O(1)` ID lookup with `O(log P)` active-level lookup. Filled and canceled
records remain allocated with quantity zero until the book is destroyed; active maps,
live counts, and `findOrder()` exclude them.

## Live-Order API

```cpp
OrderBook book;
book.addOrder({1, Side::Buy, 101, 50});

const Order* order = book.findOrder(1);
bool canceled = book.cancelOrder(1);
```

`addOrder` rejects non-positive quantities and any previously accepted ID; IDs are not
reused. `findOrder` returns only live orders. `cancelOrder` marks a live order inactive and
returns `false` for unknown or inactive IDs.

## Requirements

- CMake 3.20 or newer
- A C++20 compiler
- Python 3.9 or newer

## Quick Start

Configure and build an optimized executable:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Run the automated correctness suite:

```bash
ctest --test-dir build --output-on-failure
```

Run the included five-order example:

```bash
./build/matching_engine data/sample_orders.csv data/benchmark_stats.txt
```

The executable prompts for one of four report types and writes the selected report to the
output path.

## CSV Format

```csv
id,side,price,quantity
1,Buy,101,50
2,Sell,99,20
```

The documented format uses integer fields and `Buy` or `Sell` side values. Validation is
intentionally limited; see [Current Limitations](#current-limitations).

## Report Modes

1. **Summary:** loaded and remaining order counts, matching time, and load-to-match
   completion time.
2. **Full trade report:** every execution's buy ID, sell ID, price, and quantity.
3. **Benchmark:** preloaded-order count, trade-execution count, matching time, and derived
   matching rates.
4. **Order-book snapshot:** remaining quantity and order count at every buy and sell price.

## Reproducible 1M-Order Release Benchmark

This benchmark measures only `runEngine()` on an already-loaded order book. It excludes
CSV generation, parsing and loading, report I/O, per-order latency, and network latency.

Generate the seeded workload, build in Release mode, and run the harness:

```bash
python3 scripts/generate_orders.py \
  --orders 1000000 \
  --min-price 1 \
  --max-price 1000 \
  --min-quantity 1 \
  --max-quantity 100 \
  --seed 42

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel

python3 scripts/benchmark.py
```

### Methodology

- **Workload:** 1,000,000 orders; uniformly generated buy/sell sides, prices from 1 to
  1,000, and quantities from 1 to 100.
- **Dataset identity:** Python `random.Random(42)`; expected generated CSV SHA-256
  `bcbdc762d729408624efa0f755438be933663e17afcf2010a9e0e499f7dffd28`.
- **Build:** CMake Release with AppleClang flags `-O3 -DNDEBUG`; C++20.
- **Runs:** five warmups followed by 100 measured fresh-process runs.
- **Percentiles:** nearest-rank p50, p95, and p99 values over the 100 complete matching
  passes.
- **Execution:** single-threaded.

### Result

| Preloaded orders | Trade executions | p50 | p95 | p99 |
|---:|---:|---:|---:|---:|
| 1,000,000 | 495,311 | 4.508 ms | 4.869 ms | 4.961 ms |

Measured August 9, 2026, on an Apple M5 Pro MacBook Pro (15-core CPU, 48 GB memory),
macOS 26.6, AppleClang 21.0.0.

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

- Batch, single-threaded matching only; no continuous submission, networking, persistence,
  or recovery.
- Limit orders only; no market orders, amendment, time-in-force instructions, or self-trade
  prevention.
- FIFO uses insertion order rather than stored timestamps, and executions use the current
  ask price.
- CSV validation is limited: malformed numeric fields can fail, non-`Buy` sides become
  sells, duplicate IDs and non-positive quantities are rejected silently, and non-positive
  prices are accepted.
- Filled and canceled records remain allocated, and accepted IDs are not reused.

## Roadmap

- Strengthen CSV validation and add report/CSV regression tests.
- Add continuous submission and order amendment.
- Add inactive-record reclamation and an explicit ID-lifecycle policy.
- Measure end-to-end ingestion and per-order latency separately.
