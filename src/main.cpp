#include "OrderBook.h"
#include "Trade.h"
#include "Order.h"

#include <chrono>
#include <iostream>

int main()
{
    // generate orders using python script

    std::chrono::high_resolution_clock::time_point overallStart =
        std::chrono::high_resolution_clock::now();

    // create the order book
    OrderBook book;
   
    // load orders in from csv
    book.loadOrdersFromCsvIntoOrder("../data/orders.csv");
    
    std::cout << "Orders Before: " << std::endl;
    std::cout << book;
    
    // run engine
    std::chrono::high_resolution_clock::time_point matchStart =
        std::chrono::high_resolution_clock::now();

    book.runEngine();

    std::chrono::high_resolution_clock::time_point matchEnd =
        std::chrono::high_resolution_clock::now();
    
    // print results
    book.writeStatsToFile("../data/stats.txt");
    
    std::cout << "Orders After: " << std::endl;
    std::cout << book;

    std::chrono::high_resolution_clock::time_point overallEnd =
        std::chrono::high_resolution_clock::now();

    std::chrono::duration<double, std::milli> matchTime = matchEnd - matchStart;
    std::chrono::duration<double, std::milli> overallTime = overallEnd - overallStart;

    std::cout << std::endl;
    std::cout << "Matching time: " << matchTime.count() << " ms" << std::endl;
    std::cout << "Overall time: " << overallTime.count() << " ms" << std::endl;
}