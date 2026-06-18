#include "OrderBook.h"

OrderBook::OrderBook()
{
    
}

void OrderBook::addOrder(const Order &order)
{
}

void OrderBook::loadOrdersFromCsv(const std::ifstream &filePath)
{
}

void OrderBook::writeStatsToFile(const std::string &filePath) const
{
}

void OrderBook::runEngine()
{
}

void OrderBook::matchOrder()
{
}

void OrderBook::addTrade(const Order &order1, const Order &order2)
{
}

std::ostream &operator<<(std::ostream &os, const Trade &trade)
{
    // TODO: insert return statement here
}

std::ostream &operator<<(std::ostream &os, const Order &order)
{
    // TODO: insert return statement here
}
