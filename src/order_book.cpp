#include "order_book.h"
#include <iterator>
#include <algorithm>
#include <limits>

OrderBook::OrderBook(size_t expectedOrders, int minPrice, int maxPrice) :
    minPrice_(minPrice),
    maxPrice_(maxPrice),
    bestBid_(minPrice - 1),
    bestAsk_(maxPrice + 1),
    bids_(maxPrice - minPrice + 1),
    asks_(maxPrice - minPrice + 1) {
        index_.reserve(expectedOrders);
}

std::list<Order>& OrderBook::level(Side side, int price) {
    return (side == Side::Buy) ? bids_[price - minPrice_] : asks_[price - minPrice_];
}

std::optional<std::vector<Trade>> OrderBook::addOrder(int id, Side side, int price, int quantity) {
    if (price < minPrice_ || price > maxPrice_ || quantity <= 0) { return std::nullopt; } // bad price or quantity

    if (index_.contains(id)) return std::nullopt; // id already exists

    std::vector<Trade> trades = match(id, side, price, quantity);

    if (quantity > 0) {
        auto& orders = level(side, price);
        orders.push_back({id, quantity});
        index_[id] = {side, price, std::prev(orders.end())};
        
        if (side == Side::Buy) {
            bestBid_ = std::max(bestBid_, price);
        } else {
            bestAsk_ = std::min(bestAsk_, price);
        }
    }

    return trades;
}

std::optional<std::vector<Trade>> OrderBook::addMarketOrder(int id, Side side, int quantity) {
    if (quantity <= 0) { return std::nullopt; } // bad quantity

    if (index_.contains(id)) return std::nullopt; // id already exists

    int p = (side == Side::Buy) ? std::numeric_limits<int>::max() : 0; // paying inf or selling for 0
    return match(id, side, p, quantity);
}

std::vector<Trade> OrderBook::match(int id, Side side, int price, int& quantity) {
    std::vector<Trade> trades;
    if (side == Side::Buy) { // buying if ask <= buy price
        while (quantity > 0 && bestAsk_ <= maxPrice_ && bestAsk_ <= price) {
            Order& order = level(Side::Sell, bestAsk_).front();

            int quantity_sold = std::min(order.quantity, quantity);

            trades.push_back({
                .buyId = id,
                .sellId = order.id,
                .price = bestAsk_,
                .quantity = quantity_sold
            });

            if (order.quantity <= quantity) {
                cancel(order.id);
            } else {
                order.quantity -= quantity_sold;
            }

            quantity -= quantity_sold;
        }
    } else { // selling if bid >= sell price
        while (quantity > 0 && bestBid_ >= minPrice_ && bestBid_ >= price) {
            Order& order = level(Side::Buy, bestBid_).front();

            int quantity_sold = std::min(order.quantity, quantity);

            trades.push_back({
                .buyId = order.id,
                .sellId = id,
                .price = bestBid_,
                .quantity = quantity_sold
            });

            if (order.quantity <= quantity) {
                cancel(order.id);
            } else {
                order.quantity -= quantity_sold;
            }

            quantity -= quantity_sold;
        }
    }
    return trades;
}

bool OrderBook::cancel(int id) {
    auto it = index_.find(id);
    if (it == index_.end()) {
        return false;
    }
    Location& loc = it->second;

    level(loc.side, loc.price).erase(loc.it);

    if (loc.side == Side::Buy) {
        while (bestBid_ >= minPrice_ && level(Side::Buy, bestBid_).empty()) {
            bestBid_ --;
        }
    } else {
        while (bestAsk_ <= maxPrice_ && level(Side::Sell, bestAsk_).empty()) {
            bestAsk_ ++;
        }
    }

    index_.erase(it);

    return true;
}

std::optional<int> OrderBook::bestBid() const {
    if (bestBid_ < minPrice_) { // side is empty
        return std::nullopt;
    }
    return bestBid_;
}

std::optional<int> OrderBook::bestAsk() const {
    if (bestAsk_ > maxPrice_) { // side is empty
        return std::nullopt;
    }
    return bestAsk_;
}

int OrderBook::quantityAt(Side side, int price) const {
    if (price < minPrice_ || price > maxPrice_) { return 0; }

    const auto& orders = (side == Side::Buy) ? bids_[price - minPrice_] : asks_[price - minPrice_];

    int total = 0;
    for (const auto& o : orders) {
        total += o.quantity;
    }

    return total;
}