#include "order_book.h"
#include <cassert>
#include <iostream>

void testRejectsBadOrders() {
    OrderBook book;
    book.addOrder(1, Side::Sell, 1000, 50);

    assert(!book.addOrder(1, Side::Buy, 1000, 20).has_value());
    assert(!book.addMarketOrder(1, Side::Buy, 20).has_value());
    assert(!book.addMarketOrder(2, Side::Buy, 0).has_value());
    assert(book.quantityAt(Side::Sell, 1000) == 50);
}

void testLimitBuyLeftoverWaits() {
    OrderBook book;
    book.addOrder(1, Side::Sell, 1002, 50);
    book.addOrder(2, Side::Sell, 1003, 100);

    auto trades = book.addOrder(3, Side::Buy, 1002, 80);
    assert(trades.has_value());
    assert(trades->size() == 1);
    assert(book.quantityAt(Side::Buy, 1002) == 30);
    assert(book.bestAsk() == 1003);
}

void testLimitSellFillsLastBuy() {
    OrderBook book;
    book.addOrder(1, Side::Buy, 1002, 50);
    book.addOrder(2, Side::Sell, 1002, 50);

    assert(!book.bestBid().has_value());
    assert(!book.bestAsk().has_value());
}

void testMarketBuyTakesAnyPrice() {
    OrderBook book;
    book.addOrder(1, Side::Sell, 1002, 50);
    book.addOrder(2, Side::Sell, 1010, 40);

    auto trades = book.addMarketOrder(3, Side::Buy, 70);
    assert(trades.has_value());
    assert(trades->size() == 2);
    assert((*trades)[0].price == 1002 && (*trades)[0].quantity == 50);
    assert((*trades)[1].price == 1010 && (*trades)[1].quantity == 20);
    assert(book.quantityAt(Side::Sell, 1010) == 20);
}

void testMarketSellTakesAnyPrice() {
    OrderBook book;
    book.addOrder(1, Side::Buy, 1000, 30);
    book.addOrder(2, Side::Buy, 900, 30);

    auto trades = book.addMarketOrder(3, Side::Sell, 40);
    assert(trades.has_value());
    assert(trades->size() == 2);
    assert((*trades)[0].price == 1000 && (*trades)[0].quantity == 30);
    assert((*trades)[1].price == 900 && (*trades)[1].quantity == 10);
    assert(book.quantityAt(Side::Buy, 900) == 20);
}

void testMarketLeftoverIsDropped() {
    OrderBook book;
    book.addOrder(1, Side::Sell, 1002, 50);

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
    book.addOrder(1, Side::Sell, 1002, 10);
    book.addOrder(2, Side::Sell, 1002, 10);
    book.addOrder(3, Side::Sell, 1002, 10);

    bool cancelled = book.cancel(2);
    assert(cancelled);
    assert(book.quantityAt(Side::Sell, 1002) == 20);

    auto trades = book.addOrder(4, Side::Buy, 1002, 20);
    assert(trades.has_value());
    assert(trades->size() == 2);
    assert((*trades)[0].sellId == 1);
    assert((*trades)[1].sellId == 3);
}

void testCancelReturnsFalse() {
    OrderBook book;
    book.addOrder(1, Side::Sell, 1002, 10);
    book.addOrder(2, Side::Buy, 1002, 10);
    book.addOrder(3, Side::Buy, 1000, 10);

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
    std::cout << "all tests passed\n";
}