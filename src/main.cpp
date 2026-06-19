#include "OrderBook.h"
#include "Trade.h"
#include "Order.h"

#include <iostream>

int main()
{
    // generate orders using python script

    // create the order book
    OrderBook book;
    // load orders in from csv
    book.loadOrdersFromCsvIntoOrder("../data/orders.csv");
    // run engine
    book.runEngine();
    // print results
    book.writeStatsToFile("data/stats");

    std::cout << book;
}