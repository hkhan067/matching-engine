#pragma once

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
