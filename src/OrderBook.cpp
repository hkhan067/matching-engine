#include "OrderBook.h"
#include "Order.h"

#include <sstream>
#include <fstream>

OrderBook::OrderBook() 
    : tradeIDCounter(1)
{
    ordersByID.reserve(MAX_CAPACITY);
}

void OrderBook::addOrder(const Order &order)
{
    ordersByID[order.id] = order;
    if (order.buyOrSell == Side::Buy)
    {
        buyOrders[order.price].push_back(order);
    }
    else if (order.buyOrSell == Side::Sell)
    {
        sellOrders[order.price].push_back(order);
    }
}

void OrderBook::loadOrdersFromCsvIntoOrder(const std::string& filePath)
{
    std::ifstream inputFile(filePath); 
    
    if (!inputFile.is_open())
    {
        std::cout << "Could not open file: " << filePath << std::endl;
        return;
    }

    std::string line;
    std::getline(inputFile, line); // skips first line, "id,side,price,quantity"
    while (std::getline(inputFile, line)) // reads data in line by line
    {
        Order currentOrder;
        std::stringstream ss(line);

        std::string idString;
        std::string sideString;
        std::string priceString;
        std::string quantityString;

        std::getline(ss, idString,',');
        std::getline(ss, sideString,',');
        std::getline(ss, priceString,',');
        std::getline(ss, quantityString,',');

        currentOrder.id = std::stoi(idString);
        currentOrder.price = std::stoi(priceString);
        currentOrder.quantity = std::stoi(quantityString);
        if (sideString == "Buy")
            currentOrder.buyOrSell = Side::Buy;
        else
            currentOrder.buyOrSell = Side::Sell;
        
        addOrder(currentOrder);
    }
    inputFile.close();
}

void OrderBook::writeStatsToFile(const std::string &filePath)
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

std::ostream &operator<<(std::ostream &os, const OrderBook &orders)
{
    int numOfBuyOrders = 0;
    std::map<int, std::vector<Order>, std::greater<int>>::const_iterator buyIt;
    for (buyIt = orders.buyOrders.begin(); buyIt != orders.buyOrders.end(); ++buyIt)
    {
        numOfBuyOrders += buyIt->second.size();
    }
    int numOfSellOrders = 0;
    std::map<int, std::vector<Order>, std::less<int>>::const_iterator sellIt;
    for (sellIt = orders.sellOrders.begin(); sellIt != orders.sellOrders.end(); ++sellIt)
    {
        numOfSellOrders += sellIt->second.size();
    }
    os << "Number of orders: " << orders.ordersByID.size() << "\nNumber of buy orders: " <<
    numOfBuyOrders << "\nNumber of sell orders: " << numOfSellOrders;
    return os;
}
