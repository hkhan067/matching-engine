# C++ Limit Order Book Matching Engine

A C++ matching engine that implements a basic limit order book using price-time priority.

## Planned Features

- Limit buy and sell orders
- Price-time priority
- Partial fills
- Order cancellations
- Execution reports
- Python-generated synthetic order flow
- Latency benchmarking with p50, p95, and p99 metrics

## Current Status

Project setup in progress.
# C++ Limit Order Book Matching Engine

A C++ matching engine that implements a basic limit order book using price-time priority.

This project is a systems/backend project focused on order book data structures, matching logic, file input/output, and clean C++ project organization.

## Current Version: V1 Runnable Matching Engine

The current version loads generated limit orders from a CSV file, stores them in a buy/sell order book, matches compatible orders, records trades, and writes trade results to an output file.

## What V1 Does

- Loads limit orders from a CSV file.
- Separates buy and sell orders into an order book.
- Uses price priority: highest buy prices match first, lowest sell prices match first.
- Uses time priority within each price level using FIFO order with `std::deque`.
- Matches orders when the best buy price is greater than or equal to the best sell price.
- Supports partial fills when one order has more quantity than the other.
- Removes fully filled orders from the book.
- Removes empty price levels after all orders at that price are filled.
- Records each trade with buy order ID, sell order ID, price, and quantity.
- Outputs trade history to a stats/report file.
- Prints remaining buy and sell order counts after matching.

## Data Structures

- `std::map<int, std::deque<Order>, std::greater<int>>` stores buy orders by price from highest to lowest.
- `std::map<int, std::deque<Order>>` stores sell orders by price from lowest to highest.
- `std::deque<Order>` stores orders at the same price level in FIFO order.
- `std::vector<Trade>` stores completed trades.
- `std::unordered_map<int, Order>` stores loaded orders by ID for future lookup/cancellation support.

## Project Structure

```text
matching-engine/
  CMakeLists.txt
  README.md
  include/
    Order.h
    OrderBook.h
    Trade.h
  src/
    main.cpp
    OrderBook.cpp
    Trade.cpp
  scripts/
    generate_orders.py
  data/
    orders.csv
    stats.txt
```

## Planned Features

- Order cancellation by ID
- Real CSV trade output
- Remaining order book output
- More detailed summary statistics
- Unit tests
- Benchmarking with larger synthetic order files
- Latency measurements with p50, p95, and p99 metrics
- README build/run instructions with example input and output

## Status

V1 is runnable. Core CSV loading, price-time priority matching, partial fills, trade recording, and stats output are working.