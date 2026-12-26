#include "order_book.h"
#include <cassert>
#include <iostream>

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

    bool addedRepeatID = book.addOrder(1, Side::Buy, 1000, 20);
    assert(!addedRepeatID);

    bool addedQuantityZero = book.addOrder(2, Side::Sell, 1000, 0);
    assert(!addedQuantityZero);

    bool addedPriceZero = book.addOrder(3, Side::Sell, 0, 10);
    assert(!addedPriceZero);

    assert(book.quantityAt(Side::Sell, 1000) == 50);
    assert(!book.bestBid().has_value());
}

int main() {
    testEmptyBook();
    testBestPrices();
    testQuantityAt();
    testRejectsBadOrders();
    std::cout << "all tests passed\n";
}