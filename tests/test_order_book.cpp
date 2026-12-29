#include "order_book.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <stdexcept>

void testRejectsBadOrders() {
    OrderBook book;
    book.addLimitOrder(1, Side::Sell, 1000, 50);

    assert(!book.addLimitOrder(1, Side::Buy, 1000, 20).has_value());
    assert(!book.addMarketOrder(1, Side::Buy, 20).has_value());
    assert(!book.addMarketOrder(2, Side::Buy, 0).has_value());
    assert(book.quantityAt(Side::Sell, 1000) == 50);
}

void testLimitBuyLeftoverWaits() {
    OrderBook book;
    book.addLimitOrder(1, Side::Sell, 1002, 50);
    book.addLimitOrder(2, Side::Sell, 1003, 100);

    auto trades = book.addLimitOrder(3, Side::Buy, 1002, 80);
    assert(trades.has_value());
    assert(trades->size() == 1);
    assert(book.quantityAt(Side::Buy, 1002) == 30);
    assert(book.bestAsk() == 1003);
}

void testLimitSellFillsLastBuy() {
    OrderBook book;
    book.addLimitOrder(1, Side::Buy, 1002, 50);
    book.addLimitOrder(2, Side::Sell, 1002, 50);

    assert(!book.bestBid().has_value());
    assert(!book.bestAsk().has_value());
}

void testMarketBuyTakesAnyPrice() {
    OrderBook book;
    book.addLimitOrder(1, Side::Sell, 1002, 50);
    book.addLimitOrder(2, Side::Sell, 1010, 40);

    auto trades = book.addMarketOrder(3, Side::Buy, 70);
    assert(trades.has_value());
    assert(trades->size() == 2);
    assert((*trades)[0].price == 1002 && (*trades)[0].quantity == 50);
    assert((*trades)[1].price == 1010 && (*trades)[1].quantity == 20);
    assert(book.quantityAt(Side::Sell, 1010) == 20);
}

void testMarketSellTakesAnyPrice() {
    OrderBook book;
    book.addLimitOrder(1, Side::Buy, 1000, 30);
    book.addLimitOrder(2, Side::Buy, 900, 30);

    auto trades = book.addMarketOrder(3, Side::Sell, 40);
    assert(trades.has_value());
    assert(trades->size() == 2);
    assert((*trades)[0].price == 1000 && (*trades)[0].quantity == 30);
    assert((*trades)[1].price == 900 && (*trades)[1].quantity == 10);
    assert(book.quantityAt(Side::Buy, 900) == 20);
}

void testMarketLeftoverIsDropped() {
    OrderBook book;
    book.addLimitOrder(1, Side::Sell, 1002, 50);

    auto trades = book.addMarketOrder(2, Side::Buy, 80);
    assert(trades.has_value());
    assert(trades->size() == 1);
    assert(!book.bestAsk().has_value());
    assert(!book.bestBid().has_value());
}

void testMarketOnEmptyBook() {
    OrderBook book;
    auto trades = book.addMarketOrder(1, Side::Sell, 10);
    assert(trades.has_value());
    assert(trades->empty());
    assert(!book.bestAsk().has_value());
}

void testCancelFromMiddle() {
    OrderBook book;
    book.addLimitOrder(1, Side::Sell, 1002, 10);
    book.addLimitOrder(2, Side::Sell, 1002, 10);
    book.addLimitOrder(3, Side::Sell, 1002, 10);

    bool cancelled = book.cancel(2);
    assert(cancelled);
    assert(book.quantityAt(Side::Sell, 1002) == 20);

    auto trades = book.addLimitOrder(4, Side::Buy, 1002, 20);
    assert(trades.has_value());
    assert(trades->size() == 2);
    assert((*trades)[0].sellId == 1);
    assert((*trades)[1].sellId == 3);
}

void testCancelReturnsFalse() {
    OrderBook book;
    book.addLimitOrder(1, Side::Sell, 1002, 10);
    book.addLimitOrder(2, Side::Buy, 1002, 10);
    book.addLimitOrder(3, Side::Buy, 1000, 10);

    bool neverAdded = book.cancel(99);
    bool alreadyFilled = book.cancel(1);
    bool firstCancel = book.cancel(3);
    bool secondCancel = book.cancel(3);

    assert(!neverAdded);
    assert(!alreadyFilled);
    assert(firstCancel);
    assert(!secondCancel);
    assert(!book.bestBid().has_value());
}

void testRejectsPriceOutsideRange() {
    OrderBook book(0, 900, 1100);
    assert(!book.addLimitOrder(1, Side::Buy, 899, 10).has_value());
    assert(!book.addLimitOrder(2, Side::Sell, 1101, 10).has_value());
    assert(book.addLimitOrder(3, Side::Buy, 900, 10).has_value());
    assert(book.addLimitOrder(4, Side::Sell, 1100, 10).has_value());
    assert(book.quantityAt(Side::Buy, 5000) == 0);
}

void testBestPriceSkipsGaps() {
    OrderBook book(0, 900, 1100);
    book.addLimitOrder(1, Side::Sell, 1002, 10);
    book.addLimitOrder(2, Side::Sell, 1050, 10);
    book.addLimitOrder(3, Side::Buy, 1000, 10);
    book.addLimitOrder(4, Side::Buy, 950, 10);
    book.cancel(1);
    book.cancel(3);
    assert(book.bestAsk() == 1050);
    assert(book.bestBid() == 950);
    book.addLimitOrder(5, Side::Sell, 1001, 10);
    assert(book.bestAsk() == 1001);
}

void testBestPriceWhenSideEmpties() {
    OrderBook book(0, 900, 1100);
    book.addLimitOrder(1, Side::Sell, 1100, 10);
    book.addMarketOrder(2, Side::Buy, 30);
    assert(!book.bestAsk().has_value());
    book.addLimitOrder(3, Side::Buy, 900, 10);
    book.cancel(3);
    assert(!book.bestBid().has_value());
    book.addLimitOrder(4, Side::Sell, 1005, 10);
    assert(book.bestAsk() == 1005);
}

void testRejectsIdOutsideRange() {
    OrderBook book(0, 900, 1100, 50);
    assert(!book.addLimitOrder(-1, Side::Buy, 1000, 10).has_value());
    assert(!book.addLimitOrder(51, Side::Buy, 1000, 10).has_value());
    assert(!book.addMarketOrder(51, Side::Buy, 10).has_value());
    assert(book.addLimitOrder(0, Side::Buy, 1000, 10).has_value());
    assert(book.addLimitOrder(50, Side::Buy, 1000, 10).has_value());
    assert(book.quantityAt(Side::Buy, 1000) == 20);
}

void testCancelIdOutsideRange() {
    OrderBook book(0, 900, 1100, 50);
    bool negative = book.cancel(-1);
    bool tooBig = book.cancel(51);
    assert(!negative);
    assert(!tooBig);
}

void testIdFreedAfterFill() {
    OrderBook book(0, 900, 1100, 50);
    book.addLimitOrder(1, Side::Sell, 1002, 10);
    book.addLimitOrder(2, Side::Buy, 1002, 10);
    bool cancelled = book.cancel(1);
    assert(!cancelled);
    assert(book.addLimitOrder(1, Side::Sell, 1005, 10).has_value());
    assert(book.bestAsk() == 1005);
}

bool constructorThrows(int minPrice, int maxPrice, int maxId) {
    try {
        OrderBook book(0, minPrice, maxPrice, maxId);
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

void testConstructorRejectsBadRanges() {
    const int smallest = std::numeric_limits<int>::min();
    const int largest = std::numeric_limits<int>::max();

    assert(constructorThrows(200, 100, 50));
    assert(constructorThrows(1, 100, -1));
    assert(constructorThrows(1, 100, largest));
    assert(constructorThrows(1, largest, 50));
    assert(constructorThrows(smallest, 100, 50));
    assert(constructorThrows(-2000000000, 2000000000, 50));
    assert(!constructorThrows(100, 100, 0));
}

int main() {
    testRejectsBadOrders();
    testLimitBuyLeftoverWaits();
    testLimitSellFillsLastBuy();
    testMarketBuyTakesAnyPrice();
    testMarketSellTakesAnyPrice();
    testMarketLeftoverIsDropped();
    testMarketOnEmptyBook();
    testCancelFromMiddle();
    testCancelReturnsFalse();
    testRejectsPriceOutsideRange();
    testBestPriceSkipsGaps();
    testBestPriceWhenSideEmpties();
    testRejectsIdOutsideRange();
    testCancelIdOutsideRange();
    testIdFreedAfterFill();
    testConstructorRejectsBadRanges();

    std::cout << "all tests passed\n";
}