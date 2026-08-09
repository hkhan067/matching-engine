#pragma once

#include "Order.h"
#include "Trade.h"

#include <cstddef>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <ostream>
#include <string>
#include <unordered_map>
#include <vector>

class OrderBook
{
public:
    OrderBook();
    OrderBook(const OrderBook&) = delete;
    OrderBook& operator=(const OrderBook&) = delete;
    OrderBook(OrderBook&&) = delete;
    OrderBook& operator=(OrderBook&&) = delete;

    bool addOrder(Order order);
    const Order* findOrder(int orderID) const;
    bool cancelOrder(int orderID);

    int getTotalOrderCount() const;
    int getBuyOrderCount() const;
    int getSellOrderCount() const;

    void loadOrdersFromCsvIntoOrder(const std::string& filePath);

    void writeStatsToFile(
        const std::string& filePath,
        int beforeBuyCount,
        int beforeSellCount,
        int afterBuyCount,
        int afterSellCount,
        double matchTime,
        double loadToMatchTime) const;

    void runEngine();

    friend std::ostream& operator<<(std::ostream& os, const OrderBook& orders);

private:
    struct PriceLevel
    {
        std::deque<Order> orders;
        std::size_t firstLiveIndex = 0;
        std::size_t liveOrderCount = 0;
    };

    using BuyPriceLevels = std::map<int, PriceLevel*, std::greater<int>>;
    using SellPriceLevels = std::map<int, PriceLevel*, std::less<int>>;

    std::vector<std::unique_ptr<PriceLevel>> priceLevelStorage;
    std::unordered_map<int, Order*> ordersByID;
    BuyPriceLevels buyOrders;
    SellPriceLevels sellOrders;
    std::vector<Trade> trades;
    std::size_t liveBuyOrderCount = 0;
    std::size_t liveSellOrderCount = 0;

    static constexpr int INITIAL_ID_CAPACITY = 100'000;

    static void advanceToNextLiveOrder(PriceLevel& level);
    void matchOrders();
    void addTrade(
        const Order& buyOrder,
        const Order& sellOrder,
        int tradeQuantity,
        int tradePrice);
    std::string formatNumberWithCommas(long long number) const;
};
