#include "order_book.h"
#include "slow_book.h"
#include <chrono>
#include <iostream>
#include <random>

bool sameBook(const OrderBook& fast, const SlowBook& slow) {
    if (fast.bestBid() != slow.bestBid()) return false;
    if (fast.bestAsk() != slow.bestAsk()) return false;
    for (int price = 95; price <= 105; price++) {
        if (fast.quantityAt(Side::Buy, price) != slow.quantityAt(Side::Buy, price)) return false;
        if (fast.quantityAt(Side::Sell, price) != slow.quantityAt(Side::Sell, price)) return false;
    }
    return true;
}

bool runSeed(int seed) {
    std::mt19937 rng(seed);
    auto random = [&](int low, int high) {
        return std::uniform_int_distribution<int>(low, high)(rng);
    };

    OrderBook fast;
    SlowBook slow;

    for (int id = 1; id <= 300; id++) {
        int action = random(1, 10);
        Side side = (random(0, 1) == 0) ? Side::Buy : Side::Sell;
        int price = random(95, 105);
        int quantity = random(1, 20);
        bool same = true;

        if (action <= 6) {
            same = fast.addLimitOrder(id, side, price, quantity) == slow.addLimitOrder(id, side, price, quantity);
        } else if (action == 7) {
            same = fast.addMarketOrder(id, side, quantity) == slow.addMarketOrder(id, side, quantity);
        } else {
            int target = random(1, id);
            same = fast.cancel(target) == slow.cancel(target);
        }

        if (!same || !sameBook(fast, slow)) {
            std::cout << "mismatch: seed " << seed << ", step " << id << ", action " << action << "\n";
            return false;
        }
    }
    return true;
}

template <typename Book>
double timeBook() {
    Book book;
    std::mt19937 rng(1);
    auto start = std::chrono::steady_clock::now();

    for (int id = 1; id <= 10000; id++) {
        Side side = (rng() % 2 == 0) ? Side::Buy : Side::Sell;
        int price = 95 + rng() % 11;
        int quantity = 1 + rng() % 20;
        book.addLimitOrder(id, side, price, quantity);
    }

    auto end = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(end - start).count();
}

int main() {
    for (int seed = 1; seed <= 100; seed++) {
        if (!runSeed(seed)) return 1;
    }
    std::cout << "all random tests passed\n";

    double fast = timeBook<OrderBook>();
    double slow = timeBook<SlowBook>();

    std::cout << "OrderBook: " << fast << " ms\n";
    std::cout << "SlowBook:  " << slow << " ms\n";
    std::cout << "OrderBook is " << slow / fast << " times faster than SlowBook\n";
}