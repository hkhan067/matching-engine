#include "OrderBook.h"
#include "Trade.h"
#include "Order.h"

#include <chrono>
#include <iostream>
#include <string>

int main(int argc, char* argv[])
{
    using BenchmarkClock = std::chrono::steady_clock;

    const std::string ordersPath = argc > 1 ? argv[1] : "data/orders.csv";
    const std::string statsPath = argc > 2 ? argv[2] : "data/benchmark_stats.txt";

    auto overallStart =
        BenchmarkClock::now();

    OrderBook book;

    book.loadOrdersFromCsvIntoOrder(ordersPath);

    int beforeBuy = book.getBuyOrderCount();
    int beforeSell = book.getSellOrderCount();

    auto matchStart =
        BenchmarkClock::now();

    book.runEngine();

    auto matchEnd =
        BenchmarkClock::now();

    int afterBuy = book.getBuyOrderCount();
    int afterSell = book.getSellOrderCount();

    auto overallEnd =
        BenchmarkClock::now();

    std::chrono::duration<double, std::milli> matchTime = matchEnd - matchStart;
    std::chrono::duration<double, std::milli> loadToMatchTime =
        overallEnd - overallStart;

    book.writeStatsToFile(statsPath, beforeBuy, beforeSell,
        afterBuy, afterSell, matchTime.count(), loadToMatchTime.count());
}
