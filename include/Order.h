#pragma once

enum OrderType
{
    Buy,
    Sell
};

struct Order
{
    int id;
    double price;
    int quantit;
};
