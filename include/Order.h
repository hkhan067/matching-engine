#pragma once

#include <ostream>

enum class Side
{
    Buy,
    Sell
};

struct Order
{
    int id;
    Side buyOrSell;
    int price;
    int quantity;
};

std::ostream& operator<<(std::ostream& os, const Order& order);
