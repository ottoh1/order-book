#include "order_book.h"
#include <cassert>
#include <iostream>

// ---------- storing orders ----------

void testEmptyBook() {
    OrderBook book;
    assert(!book.bestBid().has_value());
    assert(!book.bestAsk().has_value());
}

void testBestPrices() {
    OrderBook book;
    book.addOrder(1, Side::Buy, 999, 10);
    book.addOrder(2, Side::Buy, 1000, 80);
    book.addOrder(3, Side::Sell, 1003, 100);
    book.addOrder(4, Side::Sell, 1002, 50);

    assert(book.bestBid() == 1000);
    assert(book.bestAsk() == 1002);
}

void testQuantityAt() {
    OrderBook book;
    book.addOrder(1, Side::Sell, 1002, 50);
    book.addOrder(2, Side::Sell, 1002, 40);

    assert(book.quantityAt(Side::Sell, 1002) == 90);
    assert(book.quantityAt(Side::Buy, 1002) == 0);
}

void testRejectsBadOrders() {
    OrderBook book;
    book.addOrder(1, Side::Sell, 1000, 50);

    assert(!book.addOrder(1, Side::Buy, 1000, 20).has_value());
    assert(!book.addOrder(2, Side::Sell, 1000, 0).has_value());
    assert(!book.addOrder(3, Side::Sell, 0, 10).has_value());

    assert(book.quantityAt(Side::Sell, 1000) == 50);
    assert(!book.bestBid().has_value());
}

// ---------- matching ----------

void testNoMatchWaits() {
    OrderBook book;
    book.addOrder(1, Side::Sell, 1003, 100);
    auto trades = book.addOrder(2, Side::Buy, 1000, 80);

    assert(trades.has_value());
    assert(trades->empty());
    assert(book.bestBid() == 1000);
    assert(book.bestAsk() == 1003);
}

void testBuyMatchesBestPriceFirst() {
    OrderBook book;
    book.addOrder(3, Side::Sell, 1003, 100);
    book.addOrder(1, Side::Sell, 1002, 50);
    book.addOrder(2, Side::Sell, 1002, 40);

    auto trades = book.addOrder(5, Side::Buy, 1003, 120);
    assert(trades.has_value());
    assert(trades->size() == 3);

    const auto& t = *trades;
    assert(t[0].buyId == 5 && t[0].sellId == 1 && t[0].price == 1002 && t[0].quantity == 50);
    assert(t[1].buyId == 5 && t[1].sellId == 2 && t[1].price == 1002 && t[1].quantity == 40);
    assert(t[2].buyId == 5 && t[2].sellId == 3 && t[2].price == 1003 && t[2].quantity == 30);

    assert(book.quantityAt(Side::Sell, 1003) == 70);
    assert(!book.bestBid().has_value());
}

void testBuyLeftoverWaits() {
    OrderBook book;
    book.addOrder(3, Side::Sell, 1003, 100);
    book.addOrder(1, Side::Sell, 1002, 50);
    book.addOrder(2, Side::Sell, 1002, 40);

    auto trades = book.addOrder(5, Side::Buy, 1002, 120);
    assert(trades.has_value());
    assert(trades->size() == 2);

    assert(book.bestBid() == 1002);
    assert(book.quantityAt(Side::Buy, 1002) == 30);
    assert(book.bestAsk() == 1003);
    assert(book.quantityAt(Side::Sell, 1003) == 100);
}

void testFilledOrderLeavesBook() {
    OrderBook book;
    book.addOrder(1, Side::Sell, 1002, 50);
    book.addOrder(2, Side::Buy, 1002, 50);

    assert(!book.bestAsk().has_value());
    assert(!book.bestBid().has_value());
    assert(book.addOrder(1, Side::Sell, 1005, 10).has_value());
}

void testSellMatchesHighestBuyFirst() {
    OrderBook book;
    book.addOrder(1, Side::Buy, 1000, 80);
    book.addOrder(2, Side::Buy, 1001, 30);

    auto trades = book.addOrder(3, Side::Sell, 1000, 50);
    assert(trades.has_value());
    assert(trades->size() == 2);

    const auto& t = *trades;
    assert(t[0].buyId == 2 && t[0].sellId == 3 && t[0].price == 1001 && t[0].quantity == 30);
    assert(t[1].buyId == 1 && t[1].sellId == 3 && t[1].price == 1000 && t[1].quantity == 20);

    assert(book.quantityAt(Side::Buy, 1000) == 60);
    assert(!book.bestAsk().has_value());
}

void testSellFillsLastBuy() {
    OrderBook book;
    book.addOrder(1, Side::Buy, 1002, 50);
    book.addOrder(2, Side::Sell, 1002, 50);

    assert(!book.bestBid().has_value());
    assert(!book.bestAsk().has_value());
}

int main() {
    testEmptyBook();
    testBestPrices();
    testQuantityAt();
    testRejectsBadOrders();
    testNoMatchWaits();
    testBuyMatchesBestPriceFirst();
    testBuyLeftoverWaits();
    testFilledOrderLeavesBook();
    testSellMatchesHighestBuyFirst();
    testSellFillsLastBuy();
    std::cout << "all tests passed\n";
}