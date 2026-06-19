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
    
    std::cout << "Orders Before: " << std::endl;
    std::cout << book;
    
    // run engine
    book.runEngine();
    
    // print results
    book.writeStatsToFile("../data/stats.txt");
    
    std::cout << "Orders After: " << std::endl;
    std::cout << book;
}