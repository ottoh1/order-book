#include "order_book.h"
#include <iterator>
#include <algorithm>

bool OrderBook::cancel(int id) {
    auto it = index_.find(id);
    if (it == index_.end()) {
        return false;
    }
    Location& loc = it->second;

    auto& orders = (loc.side == Side::Buy) ? bids_[loc.price] : asks_[loc.price];
    orders.erase(loc.it);

    if (orders.empty()) {
        if (loc.side == Side::Buy) {
            bids_.erase(loc.price);
        } else {
            asks_.erase(loc.price);
        }
    }

    index_.erase(it);

    return true;
}

std::optional<std::vector<Trade>> OrderBook::addOrder(int id, Side side, int price, int quantity) {
    if (price <= 0 || quantity <= 0) { return std::nullopt; } // bad price or quantity

    auto it = index_.find(id);
    if (it != index_.end()) { // index already exists
        return std::nullopt;
    }

    std::vector<Trade> trades;
    
    int quantity_remaining = quantity;
    if (side == Side::Buy) { // buying if ask <= buy price
        while (quantity_remaining > 0 && !asks_.empty() && asks_.begin()->first <= price) {
            int best_ask = asks_.begin()->first;
            Order& order = asks_.begin()->second.front();

            int quantity_sold = std::min(order.quantity, quantity_remaining);

            trades.push_back({
                .buyId = id,
                .sellId = order.id,
                .price = best_ask,
                .quantity = quantity_sold
            });

            if (order.quantity <= quantity_remaining) {
                cancel(order.id);
            } else {
                order.quantity -= quantity_sold;
            }

            quantity_remaining -= quantity_sold;
        }
    } else { // selling if bid >= sell price
        while (quantity_remaining > 0 && !bids_.empty() && bids_.begin()->first >= price) {
            int best_bid = bids_.begin()->first;
            Order& order = bids_.begin()->second.front();

            int quantity_sold = std::min(order.quantity, quantity_remaining);

            trades.push_back({
                .buyId = order.id,
                .sellId = id,
                .price = best_bid,
                .quantity = quantity_sold
            });

            if (order.quantity <= quantity_remaining) {
                cancel(order.id);
            } else {
                order.quantity -= quantity_sold;
            }

            quantity_remaining -= quantity_sold;
        }
    }

    if (quantity_remaining > 0) {
        auto& orders = (side == Side::Buy) ? bids_[price] : asks_[price];
        orders.push_back({id, quantity_remaining});
        index_[id] = {side, price, std::prev(orders.end())};
    }

    return trades;
}

std::optional<int> OrderBook::bestBid() const {
    if (bids_.empty()) { // side is empty
        return std::nullopt;
    }
    return bids_.begin()->first;
}

std::optional<int> OrderBook::bestAsk() const {
    if (asks_.empty()) { // side is empty
        return std::nullopt;
    }
    return asks_.begin()->first;
}

int OrderBook::quantityAt(Side side, int price) const {
    const std::list<Order>* orders = nullptr;

    if (side == Side::Buy) { // bids_
        auto it = bids_.find(price);
        if (it == bids_.end()) {
            return 0;
        }
        orders = &(it->second);
    } else { // asks_
        auto it = asks_.find(price);
        if (it == asks_.end()) {
            return 0;
        }
        orders = &(it->second);
    }
    int total = 0;
    for (const auto& o : *orders) {
        total += o.quantity;
    }
    return total;
}