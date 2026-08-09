# Changelog

All notable changes to this project will be documented in this file.

The README's V1-V5 labels are architectural milestones, not semantic-version releases.
The release entries below preserve the repository's recorded history.

## [Unreleased]

### Added

* Completed the V4 live-order lookup and cancellation stage.
* Exposed `addOrder(Order)`, `findOrder(int) const`, and `cancelOrder(int)`.
* Added automated coverage for duplicate IDs, live lookup, partial and exact fills,
  removal of filled orders from the active book and live lookup, head/middle/tail
  cancellation, active-level cleanup, FIFO preservation, and storage/index growth.

### Changed

* Kept one canonical `Order` in each price-level FIFO and changed `ordersByID` into a
  pointer index over that storage.
* Tracked active order counts separately while retaining filled and canceled canonical
  records as inactive entries.
* Replaced duplicated ID-index `Order` values with non-owning `Order*` entries.
* Made filled and canceled orders unavailable through live lookup and removed empty levels
  from the active price maps.
* Preserved preloaded-order reporting separately from the live-order count.
* Split the reusable matching-engine core from the command-line executable so CTest can
  exercise the order-book API directly.
* Standardized CMake, test, and benchmark commands on the single `build/` directory.
* Consolidated the default benchmark report path as `data/benchmark_stats.txt`.
* Aligned the README's V1-V5 architectural milestones with the completed V4 implementation.
* Simplified the benchmark runner to use the repository's canonical build, generated-order,
  and report paths without command-line configuration.
* Replaced raw timing and median/range output with nearest-rank p50, p95, and p99 batch
  matching times over 100 measured runs after five warmups.

### Fixed

* Eliminated stale duplicated ID-index values by pointing the index at canonical FIFO
  orders.

### Verified Release Benchmark

The canonical one-million-order workload produced p50, p95, and p99 matching-pass times of
4.508 ms, 4.869 ms, and 4.961 ms, respectively, over 100 measured runs after five warmups.
Each value measures only `runEngine()` on an already-loaded order book; CSV generation,
parsing and loading, report I/O, per-order latency, and network latency are excluded.

---

## [v1.2.0]

### Added

* Added configurable, deterministic synthetic-order generation with a default seed of 42.
* Added a benchmark harness with warmups, repeated fresh-process runs, median/range output,
  raw timings, and a dataset SHA-256 checksum.
* Added a small tracked CSV workload for quick manual runs.
* Added documented build, run, input, report, and benchmark instructions.

### Changed

* Isolated the benchmark timer around `runEngine()` and switched to a monotonic clock.
* Replaced the historical unoptimized benchmark table with a seeded CMake Release benchmark.
* Added command-line input and output paths to remove build-directory assumptions.
* Lowered the minimum CMake version to 3.20 and enabled portable warning flags.
* Clarified benchmark labels so input-equivalent rate is distinct from trade-execution rate.

### Fixed

* Corrected the generator's off-by-one error so `--orders 1000000` emits exactly one million
  data rows.
* Added the sell side to the order-book snapshot report.
* Corrected summary-report wording and removed stray console output.

### Verified Release Benchmark

The canonical seed-42 workload contains 1,000,000 preloaded orders and produces 495,311
trade executions. On an Apple M5 Pro, 30 measured runs after three warmups produced a
3.748 ms median matching time with a 3.608-4.390 ms observed range.

The benchmark values in older release entries are retained as historical default-build
results and are not directly comparable to the v1.2.0 Release benchmark.

---

## [v1.1.0]

### Added

* Added expanded stats reporting through `writeStatsToFile`.
* Added benchmark report output for measuring matching engine performance.
* Added helper functions for retrieving order book counts:

  * `getTotalOrderCount() const`
  * `getBuyOrderCount() const`
  * `getSellOrderCount() const`
* Added `formatNumberWithCommas(long long number) const` to improve readability of large output values.
* Added benchmark throughput calculations:

  * Orders per second
  * Trades per second
* Added formatted benchmark output for:

  * Orders loaded
  * Trades executed
  * Matching time
  * Orders per second
  * Trades per second

### Changed

* Improved `writeStatsToFile` so it generates cleaner report-style output instead of only writing basic raw stats.
* Updated large benchmark values to display as full comma-formatted numbers instead of scientific notation.
* Changed throughput values from raw `double` output to rounded whole-number output using `long long`.
* Improved readability of generated stats files for GitHub documentation and README benchmarking.

### Example Output

```text
BENCHMARK REPORT

Orders loaded: 1,000,000
Trades executed: 495,839
Matching time: 31.498 ms
Orders per second: 31,748,000
Trades per second: 15,741,900
```

### Notes

This release improves reporting and benchmarking visibility, making the matching engine’s performance easier to read, compare, and document.

---

## [v1.0.0]

### Added

* Built the first working version of the C++ limit order book matching engine.
* Added core `Order` structure for storing:

  * Order ID
  * Side
  * Price
  * Quantity
* Added core `Trade` structure for recording executed trades.
* Added `OrderBook` class to manage buy orders, sell orders, matching logic, and trade records.
* Added buy-side order book using `std::map<int, std::deque<Order>, std::greater<int>>`.
* Added sell-side order book using `std::map<int, std::deque<Order>>`.
* Added price-time priority behavior:

  * Best buy price is matched first.
  * Best sell price is matched first.
  * Orders at the same price are processed in FIFO order using `std::deque`.
* Added limit order matching logic using best bid and best ask.
* Added support for partial fills.
* Added support for removing fully filled orders from active price-level queues.
* Added trade recording for each matched buy/sell pair.
* Added CSV order loading through file input.
* Added Python script for generating synthetic order flow.
* Added benchmark testing with generated order datasets.
* Added basic stats output to a file.
* Added CMake build setup.
* Added project folder structure using separate `include/`, `src/`, `scripts/`, and `data/` directories.

### Implemented

* Matching condition:

  * Buy orders match sell orders when the best buy price is greater than or equal to the best sell price.
* Trade execution:

  * Trade quantity is based on the smaller remaining quantity between the buy and sell order.
  * Filled quantities are subtracted from both orders.
  * Fully filled orders are removed from their active price-level queue.
  * Empty price levels are removed from the active order book.
* CSV parsing:

  * Reads generated orders from `orders.csv`.
  * Converts each CSV row into an `Order`.
  * Adds each order into the correct side of the book.
* Benchmark timing:

  * Measures matching engine runtime.
  * Supports testing on larger generated order files.

### Example Benchmark Results

```text
10,000 orders: ~0.56 ms matching time
100,000 orders: ~3.48 ms matching time
1,000,000 orders: ~32.8 ms matching time
```

### Notes

This release establishes the core matching engine architecture. The project now supports loading synthetic order flow, matching buy and sell orders using price-time priority, recording trades, handling partial fills, and benchmarking performance.
