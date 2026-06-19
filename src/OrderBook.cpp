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
    std::ofstream outputFile(filePath);
    if (!outputFile.is_open())
    {
        std::cout << "Could not open output file: " << filePath << std::endl;
        return;
    }

    outputFile << "Trade information: " << std::endl;
    for (size_t i = 0; i < trades.size(); ++i)
    {
        outputFile << (i + 1) << ". Buy order ID: " << trades[i].buyOrderID 
                   << " | Sell order ID: " << trades[i].sellOrderID 
                   << " | Price: " << trades[i].price 
                   << " | Quantity: " << trades[i].quantity << std::endl;
    }
}


void OrderBook::runEngine()
{
    matchOrders();
}

void OrderBook::matchOrders()
{
    while (!buyOrders.empty() && !sellOrders.empty())
    {
        std::map<int, std::deque<Order>, std::greater<int>>::iterator buyIt = buyOrders.begin();
        std::map<int, std::deque<Order>, std::less<int>>::iterator sellIt = sellOrders.begin();

        int topBuyOrder = buyIt->first;
        int topSellOrder = sellIt->first;

        if (topBuyOrder < topSellOrder)
        {
            break;
        }

        Order& buyOrder = buyIt->second.front();
        Order& sellOrder = sellIt->second.front();

        int tradeQuantity = std::min(buyOrder.quantity, sellOrder.quantity);

        buyOrder.quantity -= tradeQuantity;
        sellOrder.quantity -= tradeQuantity;

        addTrade(buyOrder, sellOrder, tradeQuantity, sellOrder.price);

        if (buyOrder.quantity == 0)
        {
            buyIt->second.pop_front();
        }

        if (sellOrder.quantity == 0)
        {
            sellIt->second.pop_front();
        }

        if (buyIt->second.empty())
        {
            buyOrders.erase(buyIt);
        }

        if (sellIt->second.empty())
        {
            sellOrders.erase(sellIt);
        }
    }
}

void OrderBook::addTrade(const Order &buyOrder, const Order &sellOrder, int tradeQuant, int tradePrice)
{
    Trade trade;
    trade.buyOrderID = buyOrder.id;
    trade.sellOrderID = sellOrder.id;
    trade.quantity = tradeQuant;
    trade.price = tradePrice;
    trades.push_back(trade);
    ++tradeIDCounter;
}

std::ostream &operator<<(std::ostream &os, const OrderBook &orders)
{
    int numOfBuyOrders = 0;
    std::map<int, std::deque<Order>, std::greater<int>>::const_iterator buyIt;
    for (buyIt = orders.buyOrders.begin(); buyIt != orders.buyOrders.end(); ++buyIt)
    {
        numOfBuyOrders += buyIt->second.size();
    }
    int numOfSellOrders = 0;
    std::map<int, std::deque<Order>, std::less<int>>::const_iterator sellIt;
    for (sellIt = orders.sellOrders.begin(); sellIt != orders.sellOrders.end(); ++sellIt)
    {
        numOfSellOrders += sellIt->second.size();
    }
    os << "Number of orders: " << orders.ordersByID.size() << "\nNumber of buy orders: " <<
    numOfBuyOrders << "\nNumber of sell orders: " << numOfSellOrders << "\n";
    return os;
}
