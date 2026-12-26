#include "order_book.h"
#include <cassert>
#include <iostream>

void testCancelRemovesEmptyLevel() {
    // Add an order at 1003 and one at 1002
    SellBook book;
    book.add(1, 1003, 1);
    book.add(2, 1002, 1);


    // Assert the best price is 1002
    assert(book.bestPrice() == 1002);

    // Cancel the 1002 order
    bool canceled = book.cancel(2);
    assert(canceled);

    // Assert the best price is now 1003
    assert(book.bestPrice() == 1003);
}

int main() {
    testCancelRemovesEmptyLevel();
    std::cout << "all tests passed\n";
}