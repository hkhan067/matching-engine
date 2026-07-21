#include "OrderBook.h"
#include "Order.h"

#include <limits>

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

std::string OrderBook::formatNumberWithCommas(long long number) const
{
    std::string digits = std::to_string(number);
    std::string result;

    std::size_t count = 0;

    for (std::size_t i = digits.size(); i > 0; --i)
    {
        result.push_back(digits[i - 1]);
        ++count;

        if (count % 3 == 0 && i != 1)
        {
            result.push_back(',');
        }
    }

    std::reverse(result.begin(), result.end());

    return result;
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

void OrderBook::writeStatsToFile(
    const std::string &filePath,
    int beforeBuyCount,
    int beforeSellCount,
    int afterBuyCount,
    int afterSellCount,
    double matchTime,
    double loadToMatchTime) const
{
    std::ofstream outputFile(filePath);
    if (!outputFile.is_open())
    {
        std::cout << "Could not open output file: " << filePath << std::endl;
        return;
    }
    
    int userInput = 0;
    
    while (true)
    {
        std::cout << "Please select report type: " << std::endl;
        std::cout << "1. Summary only" << std::endl;
        std::cout << "2. Full trade report" << std::endl;
        std::cout << "3. Benchmark only" << std::endl;
        std::cout << "4. Order book snapshot" << std::endl;
        std::cout << "Enter choice: ";
        
        std::cin >> userInput;
        
        if (std::cin.fail())
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

            std::cout << "Invalid input. Please enter a number from 1 to 4." << std::endl;
        }
        else if (userInput < 1 || userInput > 4)
        {
            std::cout << "Invalid choice. Please enter a number from 1 to 4." << std::endl;
        }
        else
        {
            break;
        }
    }

    if (userInput == 1)
    {
        std::cout << "Summary only selected." << std::endl;

        outputFile << "SUMMARY REPORT" << std::endl << std::endl;

        outputFile << "Orders loaded: " << ordersByID.size() << std::endl;
        outputFile << "Buy orders before: " << beforeBuyCount << std::endl;
        outputFile << "Sell orders before: " << beforeSellCount << std::endl << std::endl;
        
        outputFile << "Buy orders after: " << afterBuyCount << std::endl;
        outputFile << "Sell orders after: " << afterSellCount << std::endl;

        outputFile << "Matching time: " << matchTime << " ms" << std::endl;
        outputFile << "Load-to-match completion time: "
                   << loadToMatchTime << " ms" << std::endl;
    }
    else if (userInput == 2)
    {
        std::cout << "Full trade report selected." << std::endl;

        outputFile << "FULL TRADE REPORT" << std::endl << std::endl;

        for (size_t i = 0; i < trades.size(); ++i)
        {
            outputFile << (i + 1) << ". Buy order ID: " << trades[i].buyOrderID 
                   << " | Sell order ID: " << trades[i].sellOrderID 
                   << " | Price: " << trades[i].price 
                   << " | Quantity: " << trades[i].quantity << std::endl;
        }
    }
    else if (userInput == 3)
    {
        double matchingSeconds = matchTime / 1000.0;

        long long ordersLoaded = static_cast<long long>(getTotalOrderCount());
        long long tradesExecuted = static_cast<long long>(trades.size());

        long long ordersPerSec = 0;
        long long tradesPerSec = 0;

        if (matchingSeconds > 0.0)
        {
            ordersPerSec = static_cast<long long>(
                (static_cast<double>(ordersLoaded) / matchingSeconds) + 0.5);
            tradesPerSec = static_cast<long long>(
                (static_cast<double>(tradesExecuted) / matchingSeconds) + 0.5);
        }

        std::cout << "Benchmark only selected." << std::endl;

        outputFile << "BENCHMARK REPORT" << std::endl << std::endl;

        outputFile << "Preloaded orders: "
                   << formatNumberWithCommas(ordersLoaded) << std::endl;
        outputFile << "Trade executions: "
                   << formatNumberWithCommas(tradesExecuted) << std::endl;
        outputFile << "Matching time: " << matchTime << " ms" << std::endl;
        outputFile << "Input orders per matching second: "
                   << formatNumberWithCommas(ordersPerSec) << std::endl;
        outputFile << "Trade executions per second: "
                   << formatNumberWithCommas(tradesPerSec) << std::endl;
    }
    else if (userInput == 4)
    {
        std::cout << "Order book snapshot selected." << std::endl;

        outputFile << "ORDER BOOK SNAPSHOT" << std::endl << std::endl;

        outputFile << "Remaining buy side: " << std::endl;

        std::map<int, std::deque<Order>, std::greater<int>>::const_iterator buyIt;
        for (buyIt = buyOrders.cbegin(); buyIt != buyOrders.cend(); ++buyIt)
        {
            int totalQuantity = 0;
            std::deque<Order>::const_iterator it;
            for (it = buyIt->second.begin(); it != buyIt->second.end(); ++it)
            {
                totalQuantity += it->quantity;
            }
            outputFile << "Price " << buyIt->first 
                      << " | Orders: " << static_cast<int>(buyIt->second.size())
                      << " | Total Quantity: " << totalQuantity
                      << std::endl;
        }

        outputFile << std::endl << "Remaining sell side: " << std::endl;

        std::map<int, std::deque<Order>, std::less<int>>::const_iterator sellIt;
        for (sellIt = sellOrders.cbegin(); sellIt != sellOrders.cend(); ++sellIt)
        {
            int totalQuantity = 0;
            std::deque<Order>::const_iterator it;
            for (it = sellIt->second.begin(); it != sellIt->second.end(); ++it)
            {
                totalQuantity += it->quantity;
            }
            outputFile << "Price " << sellIt->first
                       << " | Orders: " << static_cast<int>(sellIt->second.size())
                       << " | Total Quantity: " << totalQuantity
                       << std::endl;
        }
    }
}


void OrderBook::runEngine()
{
    matchOrders();
}

int OrderBook::getTotalOrderCount() const
{
    return static_cast<int>(ordersByID.size());
}

int OrderBook::getBuyOrderCount() const
{
    int numBuyOrders = 0;
    std::map<int, std::deque<Order>, std::greater<int>>::const_iterator buyIt;
    for (buyIt = buyOrders.begin(); buyIt != buyOrders.end(); ++buyIt)
    {
        numBuyOrders += buyIt->second.size();
    }
    return numBuyOrders;
}

int OrderBook::getSellOrderCount() const
{
    int numSellOrders = 0;
    std::map<int, std::deque<Order>, std::less<int>>::const_iterator sellIt;
    for (sellIt = sellOrders.begin(); sellIt != sellOrders.end(); ++sellIt)
    {
        numSellOrders += sellIt->second.size();
    }
    return numSellOrders;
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
    os << "Number of orders: " << orders.getTotalOrderCount() << "\nNumber of buy orders: " <<
    orders.getBuyOrderCount() << "\nNumber of sell orders: " << orders.getSellOrderCount() << "\n";
    return os;
}
