#include "order_book.h"
#include <iterator>

bool OrderBook::addOrder(int id, Side side, int price, int quantity) {
    if (price <= 0 || quantity <= 0) { return false; } // bad price or quantity

    auto it = index_.find(id);
    if (it != index_.end()) { // index already exists
        return false;
    }

    auto& orders = (side == Side::Buy) ? bids_[price] : asks_[price];
    orders.push_back({id, quantity});
    index_[id] = {side, price, std::prev(orders.end())};

    return true;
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