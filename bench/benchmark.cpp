#include "order_book.h"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <random>
#include <vector>

using Clock = std::chrono::steady_clock;

enum class Type { Limit, Market, Cancel };

struct Action {
    Type type;
    int id;
    Side side;
    int price, quantity;
};

std::vector<Action> makeActions(int count) {
    std::mt19937 rng(87);
    auto random = [&](int low, int high) {
        return std::uniform_int_distribution<int>(low, high)(rng);
    };

    std::vector<Action> actions;
    std::vector<int> limitIds;

    for (int id = 1; id <= count; id++) {
        int roll = random(1, 100);
        Side side = (random(0, 1) == 0) ? Side::Buy : Side::Sell;
        int price = (side == Side::Buy) ? random(9950, 10005) : random(9995, 10050);
        int quantity = random(1, 100);

        if (roll <= 55) { // 55% Limit Orders
            actions.push_back({Type::Limit, id, side, price, quantity});
            limitIds.push_back(id);
        } else if (roll <= 60) { // 5% Market Orders
            actions.push_back({Type::Market, id, side, 0, quantity});
        } else if (!limitIds.empty()) { // 40% Cancels
            int i = random(0, limitIds.size() - 1);
            actions.push_back({Type::Cancel, limitIds[i], side, 0, 0});
            limitIds[i] = limitIds.back();
            limitIds.pop_back();
        }
    }
    return actions;
}

size_t apply(OrderBook& book, const Action& a) {
    if (a.type == Type::Limit) {
        return book.addOrder(a.id, a.side, a.price, a.quantity)->size();
    } else if (a.type == Type::Market) {
        return book.addMarketOrder(a.id, a.side, a.quantity)->size();
    } else {
        return book.cancel(a.id);
    }
}

// TODO 1: time all the actions together on a new book, return actions per second.
// Add what apply returns to total.
double actionsPerSecond(const std::vector<Action>& actions, size_t& total) {
    OrderBook book(200000);
    int total_actions = actions.size();

    auto start = Clock::now();

    for (const Action& a : actions) {
        total += apply(book, a);
    }

    auto end = Clock::now();

    double seconds = std::chrono::duration<double>(end - start).count();

    return total_actions / seconds;
}

// TODO 2: time each action on its own on a new book, return every time in nanoseconds
std::vector<long long> measureEach(const std::vector<Action>& actions, size_t& total) {
    std::vector<long long> times;
    times.reserve(actions.size());

    OrderBook book(200000);

    for (const Action& a : actions) {
        auto start = Clock::now();
        total += apply(book, a);
        auto end = Clock::now();

        long long ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
        times.push_back(ns);
    }

    return times;
}

// TODO 3: p is 0 to 100. For p = 50, return the value halfway through the sorted vector
long long percentile(const std::vector<long long>& sorted, double p) {
    int i = (sorted.size() - 1) * (p / 100);
    return sorted[i];
}

int main() {
    std::vector<Action> actions = makeActions(1000000);
    size_t total = 0;

    for (int run = 1; run <= 5; run++) {
        std::cout << "run " << run << ": " << actionsPerSecond(actions, total) / 1e6 << " million per second\n";
    }

    std::vector<long long> times = measureEach(actions, total);
    if (times.empty()) return 0;
    std::sort(times.begin(), times.end());

    std::cout << "median: " << percentile(times, 50) << " ns\n";
    std::cout << "99th percentile: " << percentile(times, 99) << " ns\n";
    std::cout << "slowest: " << times.back() << " ns\n";
    std::cout << "(total " << total << ")\n";
}