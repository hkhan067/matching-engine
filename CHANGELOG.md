# Changelog

All notable changes to this project will be documented in this file.

## [Unreleased]

### Added

* Added expanded stats reporting through `writeStatsToFile`.
* Added report-style output for benchmark results.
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

* Improved `writeStatsToFile` so it can generate cleaner report output instead of only writing basic raw stats.
* Updated benchmark output to display large values as full comma-formatted numbers instead of scientific notation.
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

This update makes the matching engine’s benchmark output easier to read, easier to compare across runs, and more useful for documenting performance results.
