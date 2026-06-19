#pragma once

#include "Order.h"
#include "Trade.h"

#include <iostream>
#include <vector>
#include <map>
#include <unordered_map>
#include <algorithm>
#include <string>
#include <functional>
#include <deque>
#include <sstream>
#include <fstream>

class OrderBook
{
    public:
        // Basic functions 
        OrderBook();
        
        void loadOrdersFromCsvIntoOrder(const std::string& filePath); // read in file path
        void writeStatsToFile(const std::string& filePath);
        
        void runEngine();

        friend std::ostream & operator<<(std::ostream& os, const OrderBook& orders);
    private:
        std::unordered_map<int, Order> ordersByID; // ID fast lookup
        // key: price value: vector of same orders with price also keeps higher price easy acces with std::greater<double>     
        std::map<int, std::deque<Order>, std::greater<int>> buyOrders; 
        std::map<int, std::deque<Order>, std::less<int>> sellOrders; // key: price value: vector of same orders with price
       
        std::vector<Trade> trades; // stores all completed trade information

        int tradeIDCounter;
        static constexpr int MAX_CAPACITY = 100000;

        void matchOrders();
        void addTrade(const Order& order1, const Order& order2, int tradeQuant, int tradePrice); // gets used inside matchOrder();
        void addOrder(const Order& order); // add orders into data structures
};