#pragma once

#include <ostream>

struct Trade
{
    int buyOrderID;
    int sellOrderID;
    double price;
    int quantity;
};

std::ostream & operator<<(std::ostream& os, const Trade& trade);
