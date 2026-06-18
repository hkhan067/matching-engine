#pragma once

#include "Order.h"
#include "Trade.h"

#include <iostream>
#include <vector>
#include <fstream>
#include <map>
#include <unordered_map>

class OrderBook
{
    public:
        // Basic functions 
        OrderBook();

        void addOrder(const Order& order);
        
        void loadOrdersFromCsv(const std::ifstream& filePath);
        void writeStatsToFile(const std::string& filePath) const;
        
        void runEngine();

        friend std::ostream & operator<<(std::ostream& os, const Trade& trade);
        friend std::ostream & operator<<(std::ostream& os, const Order& order);
    private:
        std::unordered_map<int, Order> ordersByID; // ID fast lookup
        // key: price value: vector of same orders with price also keeps higher price easy acces with std::greater<double>     
        std::unordered_map<double, std::vector<Order>, std::greater<double>> buyOrders; 
        std::unordered_map<double, std::vector<Order>> sellOrders; // key: price value: vector of same orders with price
       
        std::vector<Trade> trades; // stores all completed trade information

        int tradeIDCounter;

        void matchOrder();
        void addTrade(const Order& order1, const Order& order2); // gets used inside matchOrder();

};