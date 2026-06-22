#include "OrderBook.h"
#include "Trade.h"
#include "Order.h"

#include <chrono>
#include <iostream>

int main()
{
    // generate orders using python script

    auto overallStart =
        std::chrono::high_resolution_clock::now();

    // create the order book
    OrderBook book;
   
    // load orders in from csv
    book.loadOrdersFromCsvIntoOrder("../data/orders.csv");
    
    
    // run engine
    auto matchStart =
        std::chrono::high_resolution_clock::now();

    int beforeBuy = book.getBuyOrderCount();
    int beforeSell = book.getSellOrderCount();

    book.runEngine();

    int afterBuy = book.getBuyOrderCount();
    int afterSell = book.getSellOrderCount();

    auto matchEnd =
        std::chrono::high_resolution_clock::now();

    auto overallEnd =
        std::chrono::high_resolution_clock::now();

    std::chrono::duration<double, std::milli> matchTime = matchEnd - matchStart;
    std::chrono::duration<double, std::milli> overallTime = overallEnd - overallStart;

    // print results
    book.writeStatsToFile("../data/stats.txt", beforeBuy, beforeSell, 
        afterBuy, afterSell, matchTime.count(), overallTime.count());
    std::cout << "hi";
}