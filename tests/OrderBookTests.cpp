#include "OrderBook.h"

#include <stdexcept>

namespace
{
void check(bool condition, const char* message)
{
    if (!condition)
    {
        throw std::runtime_error(message);
    }
}

void testLookupAndDuplicateIDs()
{
    OrderBook book;
    check(book.addOrder({1, Side::Buy, 100, 10}), "first ID should be accepted");

    const Order* original = book.findOrder(1);
    check(original != nullptr, "live order should be found");
    check(original->buyOrSell == Side::Buy, "lookup should preserve side");
    check(original->price == 100, "lookup should preserve price");
    check(original->quantity == 10, "lookup should preserve quantity");

    check(!book.addOrder({1, Side::Sell, 90, 99}), "duplicate ID should be rejected");
    check(book.findOrder(1) == original, "duplicate should not replace live order");
    check(original->buyOrSell == Side::Buy, "duplicate should not change side");
    check(original->price == 100, "duplicate should not change price");
    check(original->quantity == 10, "duplicate should not change quantity");
    check(book.getBuyOrderCount() == 1, "duplicate should not add a buy order");
    check(book.getSellOrderCount() == 0, "duplicate should not add a sell order");
    check(!book.addOrder({2, Side::Buy, 100, 0}), "zero quantity should be rejected");
    check(!book.addOrder({3, Side::Buy, 100, -1}), "negative quantity should be rejected");
    check(book.getTotalOrderCount() == 1, "rejected orders should not change live count");
}

void testPartialAndExactFillsUpdateLiveIndex()
{
    OrderBook book;
    check(book.addOrder({1, Side::Buy, 100, 10}), "buy should be accepted");
    check(book.addOrder({2, Side::Sell, 100, 4}), "sell should be accepted");

    const Order* buy = book.findOrder(1);
    book.runEngine();

    check(book.findOrder(1) == buy, "partial fill should preserve canonical order");
    check(buy->quantity == 6, "partial fill should update canonical quantity");
    check(book.findOrder(2) == nullptr, "filled sell should leave live index");
    check(book.cancelOrder(1), "partially filled order should cancel");
    check(book.findOrder(1) == nullptr, "canceled residual should leave live index");
    check(book.getTotalOrderCount() == 0, "residual cancellation should empty the book");

    OrderBook exactBook;
    check(exactBook.addOrder({10, Side::Buy, 100, 6}), "exact buy should be accepted");
    check(exactBook.addOrder({11, Side::Sell, 100, 6}), "exact sell should be accepted");
    exactBook.runEngine();

    check(exactBook.findOrder(10) == nullptr, "exact buy should leave live index");
    check(exactBook.findOrder(11) == nullptr, "exact sell should leave live index");
    check(exactBook.getTotalOrderCount() == 0, "exact fill should empty the live book");
    check(!exactBook.addOrder({10, Side::Buy, 100, 1}), "used ID should not be reusable");
}

void testFIFOAfterMiddleCancellation()
{
    OrderBook book;
    check(book.addOrder({1, Side::Buy, 100, 5}), "first buy should be accepted");
    check(book.addOrder({2, Side::Buy, 100, 5}), "second buy should be accepted");
    check(book.addOrder({3, Side::Buy, 100, 5}), "third buy should be accepted");
    check(book.addOrder({4, Side::Buy, 100, 5}), "fourth buy should be accepted");
    check(book.cancelOrder(2), "middle order should cancel");
    check(book.cancelOrder(4), "tail order should cancel");
    check(book.addOrder({5, Side::Sell, 99, 7}), "sell should be accepted");

    const Order* third = book.findOrder(3);
    book.runEngine();

    check(book.findOrder(1) == nullptr, "oldest buy should fill first");
    check(book.findOrder(2) == nullptr, "canceled order should stay absent");
    check(book.findOrder(3) == third, "next live buy should retain identity");
    check(third->quantity == 3, "next live buy should receive residual fill");
    check(book.findOrder(4) == nullptr, "tail cancellation should stay absent");
    check(book.findOrder(5) == nullptr, "sell should be fully filled");
}

void testBuyCancellationAndEmptyLevelCleanup()
{
    OrderBook book;
    check(book.addOrder({1, Side::Buy, 101, 5}), "best buy should be accepted");
    check(book.addOrder({2, Side::Buy, 100, 5}), "second buy should be accepted");
    check(book.cancelOrder(1), "best buy should cancel");
    check(!book.cancelOrder(1), "repeated cancellation should fail");
    check(!book.cancelOrder(999), "unknown cancellation should fail");
    check(book.addOrder({3, Side::Sell, 101, 5}), "sell should be accepted");

    book.runEngine();

    check(book.findOrder(2) != nullptr, "lower buy should remain live");
    check(book.findOrder(3) != nullptr, "non-crossing sell should remain live");
    check(book.getBuyOrderCount() == 1, "one buy should remain");
    check(book.getSellOrderCount() == 1, "one sell should remain");
}

void testSellCancellationAndEmptyLevelCleanup()
{
    OrderBook book;
    check(book.addOrder({1, Side::Sell, 99, 5}), "best sell should be accepted");
    check(book.cancelOrder(1), "best sell should cancel");
    check(book.addOrder({2, Side::Sell, 100, 5}), "head sell should be accepted");
    check(book.addOrder({3, Side::Sell, 100, 5}), "next sell should be accepted");
    check(book.cancelOrder(2), "head order should cancel");
    check(book.addOrder({4, Side::Buy, 100, 3}), "buy should be accepted");

    const Order* nextSell = book.findOrder(3);
    book.runEngine();

    check(book.findOrder(2) == nullptr, "canceled head should stay absent");
    check(book.findOrder(3) == nextSell, "next sell should retain identity");
    check(nextSell->quantity == 2, "next sell should receive the partial fill");
    check(book.findOrder(4) == nullptr, "buy should be fully filled");
    check(book.getBuyOrderCount() == 0, "no buy should remain");
    check(book.getSellOrderCount() == 1, "one sell should remain");
}

void testLookupSurvivesStorageGrowth()
{
    OrderBook book;
    check(book.addOrder({1, Side::Buy, 100, 5}), "first growth order should be accepted");
    const Order* first = book.findOrder(1);

    for (int orderID = 2; orderID <= 150'000; ++orderID)
    {
        int price = orderID <= 2'048 ? 100 + orderID : 100;
        check(
            book.addOrder({orderID, Side::Buy, price, 5}),
            "growth order should be accepted");
    }

    check(book.findOrder(1) == first, "growth should preserve lookup pointer stability");
    check(first->quantity == 5, "growth should preserve canonical order data");
    check(book.getTotalOrderCount() == 150'000, "growth should preserve live count");
}
}

int main()
{
    testLookupAndDuplicateIDs();
    testPartialAndExactFillsUpdateLiveIndex();
    testFIFOAfterMiddleCancellation();
    testBuyCancellationAndEmptyLevelCleanup();
    testSellCancellationAndEmptyLevelCleanup();
    testLookupSurvivesStorageGrowth();
}
