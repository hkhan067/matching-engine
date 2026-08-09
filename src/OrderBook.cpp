#include "OrderBook.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <utility>

OrderBook::OrderBook()
{
    ordersByID.reserve(INITIAL_ID_CAPACITY);
}

bool OrderBook::addOrder(Order order)
{
    if (order.quantity <= 0)
    {
        return false;
    }

    const int orderID = order.id;
    auto [orderIt, inserted] = ordersByID.emplace(orderID, nullptr);
    if (!inserted)
    {
        return false;
    }

    auto addToSide = [this, &order, orderIt](auto& priceLevels, std::size_t& sideCount)
    {
        auto levelIt = priceLevels.find(order.price);
        bool insertedLevel = levelIt == priceLevels.end();

        if (insertedLevel)
        {
            auto newLevel = std::make_unique<PriceLevel>();
            PriceLevel* level = newLevel.get();
            priceLevelStorage.push_back(std::move(newLevel));
            try
            {
                levelIt = priceLevels.emplace(order.price, level).first;
            }
            catch (...)
            {
                priceLevelStorage.pop_back();
                throw;
            }
        }

        PriceLevel& level = *levelIt->second;
        try
        {
            level.orders.push_back(std::move(order));
        }
        catch (...)
        {
            if (insertedLevel)
            {
                priceLevels.erase(levelIt);
                priceLevelStorage.pop_back();
            }
            throw;
        }

        orderIt->second = &level.orders.back();
        ++level.liveOrderCount;
        ++sideCount;
    };

    try
    {
        if (order.buyOrSell == Side::Buy)
        {
            addToSide(buyOrders, liveBuyOrderCount);
        }
        else
        {
            addToSide(sellOrders, liveSellOrderCount);
        }
    }
    catch (...)
    {
        ordersByID.erase(orderIt);
        throw;
    }

    return true;
}

const Order* OrderBook::findOrder(int orderID) const
{
    auto orderIt = ordersByID.find(orderID);
    if (orderIt == ordersByID.end() || orderIt->second->quantity == 0)
    {
        return nullptr;
    }

    return orderIt->second;
}

bool OrderBook::cancelOrder(int orderID)
{
    auto orderIt = ordersByID.find(orderID);
    if (orderIt == ordersByID.end() || orderIt->second->quantity == 0)
    {
        return false;
    }

    Order* order = orderIt->second;
    auto cancelFromSide = [order](auto& priceLevels, std::size_t& sideCount)
    {
        auto levelIt = priceLevels.find(order->price);
        if (levelIt == priceLevels.end())
        {
            return false;
        }

        PriceLevel& level = *levelIt->second;
        order->quantity = 0;
        --level.liveOrderCount;
        --sideCount;
        advanceToNextLiveOrder(level);

        if (level.liveOrderCount == 0)
        {
            priceLevels.erase(levelIt);
        }

        return true;
    };

    return order->buyOrSell == Side::Buy
        ? cancelFromSide(buyOrders, liveBuyOrderCount)
        : cancelFromSide(sellOrders, liveSellOrderCount);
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
    std::getline(inputFile, line);
    while (std::getline(inputFile, line))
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
        
        addOrder(std::move(currentOrder));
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

        outputFile << "Orders loaded: "
                   << beforeBuyCount + beforeSellCount << std::endl;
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

        for (std::size_t i = 0; i < trades.size(); ++i)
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

        long long ordersLoaded = static_cast<long long>(beforeBuyCount)
            + static_cast<long long>(beforeSellCount);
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

        for (const auto& [price, levelPointer] : buyOrders)
        {
            int totalQuantity = 0;
            const PriceLevel& level = *levelPointer;
            for (std::size_t i = level.firstLiveIndex; i < level.orders.size(); ++i)
            {
                totalQuantity += level.orders[i].quantity;
            }
            outputFile << "Price " << price
                      << " | Orders: " << level.liveOrderCount
                      << " | Total Quantity: " << totalQuantity
                      << std::endl;
        }

        outputFile << std::endl << "Remaining sell side: " << std::endl;

        for (const auto& [price, levelPointer] : sellOrders)
        {
            int totalQuantity = 0;
            const PriceLevel& level = *levelPointer;
            for (std::size_t i = level.firstLiveIndex; i < level.orders.size(); ++i)
            {
                totalQuantity += level.orders[i].quantity;
            }
            outputFile << "Price " << price
                       << " | Orders: " << level.liveOrderCount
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
    return static_cast<int>(liveBuyOrderCount + liveSellOrderCount);
}

int OrderBook::getBuyOrderCount() const
{
    return static_cast<int>(liveBuyOrderCount);
}

int OrderBook::getSellOrderCount() const
{
    return static_cast<int>(liveSellOrderCount);
}

void OrderBook::advanceToNextLiveOrder(PriceLevel& level)
{
    while (level.firstLiveIndex < level.orders.size()
        && level.orders[level.firstLiveIndex].quantity == 0)
    {
        ++level.firstLiveIndex;
    }
}

void OrderBook::matchOrders()
{
    while (!buyOrders.empty() && !sellOrders.empty())
    {
        auto buyIt = buyOrders.begin();
        auto sellIt = sellOrders.begin();

        int topBuyOrder = buyIt->first;
        int topSellOrder = sellIt->first;

        if (topBuyOrder < topSellOrder)
        {
            break;
        }

        PriceLevel& buyLevel = *buyIt->second;
        PriceLevel& sellLevel = *sellIt->second;
        Order& buyOrder = buyLevel.orders[buyLevel.firstLiveIndex];
        Order& sellOrder = sellLevel.orders[sellLevel.firstLiveIndex];

        int tradeQuantity = std::min(buyOrder.quantity, sellOrder.quantity);

        addTrade(buyOrder, sellOrder, tradeQuantity, sellOrder.price);

        buyOrder.quantity -= tradeQuantity;
        sellOrder.quantity -= tradeQuantity;

        if (buyOrder.quantity == 0)
        {
            --buyLevel.liveOrderCount;
            --liveBuyOrderCount;
            advanceToNextLiveOrder(buyLevel);
        }

        if (sellOrder.quantity == 0)
        {
            --sellLevel.liveOrderCount;
            --liveSellOrderCount;
            advanceToNextLiveOrder(sellLevel);
        }

        if (buyLevel.liveOrderCount == 0)
        {
            buyOrders.erase(buyIt);
        }

        if (sellLevel.liveOrderCount == 0)
        {
            sellOrders.erase(sellIt);
        }
    }
}

void OrderBook::addTrade(
    const Order& buyOrder,
    const Order& sellOrder,
    int tradeQuantity,
    int tradePrice)
{
    Trade trade;
    trade.buyOrderID = buyOrder.id;
    trade.sellOrderID = sellOrder.id;
    trade.quantity = tradeQuantity;
    trade.price = tradePrice;
    trades.push_back(trade);
}

std::ostream& operator<<(std::ostream& os, const OrderBook& orders)
{
    os << "Number of live orders: " << orders.getTotalOrderCount()
       << "\nNumber of buy orders: " << orders.getBuyOrderCount()
       << "\nNumber of sell orders: " << orders.getSellOrderCount() << "\n";
    return os;
}
