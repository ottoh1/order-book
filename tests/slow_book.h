#pragma once
#include "order_book.h"
#include <algorithm>
#include <limits>
#include <optional>
#include <vector>

struct SlowOrder {
    int id;
    Side side;
    int price, quantity;
};

class SlowBook {
public:
    std::optional<std::vector<Trade>> addLimitOrder(int id, Side side, int price, int quantity) {
        if (price <= 0 || quantity <= 0 || findId(id) != -1) return std::nullopt;

        std::vector<Trade> trades = match(id, side, price, quantity);

        if (quantity > 0) {
            orders_.push_back({id, side, price, quantity});
        }
        
        return trades;
    }

    std::optional<std::vector<Trade>> addMarketOrder(int id, Side side, int quantity) {
        if (quantity <= 0 || findId(id) != -1) return std::nullopt;

        int price = (side == Side::Buy) ? std::numeric_limits<int>::max() : 0;

        return match(id, side, price, quantity);
    }

    std::optional<int> bestBid() const { return bestPrice(Side::Buy); }
    std::optional<int> bestAsk() const { return bestPrice(Side::Sell); }

    int quantityAt(Side side, int price) const {
        int total = 0;
        for (const auto& so : orders_) {
            if (so.side == side && so.price == price) {
                total += so.quantity;
            }
        }
        return total;
    }

    bool cancel(int id) {
        int i = findId(id);

        if (i == -1) return false;

        orders_.erase(orders_.begin() + i);
        return true;
    }

private:
    std::vector<SlowOrder> orders_;   // oldest first

    // index of the order with this id, or -1
    int findId(int id) const {
        for (size_t i = 0; i < orders_.size(); i++) {
            if (orders_[i].id == id) return static_cast<int>(i);
        }
        return -1;
    }

    int findBest(Side side) const {
        int best_price = (side == Side::Sell) ? std::numeric_limits<int>::max() : 0;
        int best_index = -1;
        for (size_t i = 0; i < orders_.size(); i++) {
            if (orders_[i].side == side) {
                if (side == Side::Sell && orders_[i].price < best_price) {
                    best_price = orders_[i].price;
                    best_index = i;
                } else if (side == Side::Buy && orders_[i].price > best_price) {
                    best_price = orders_[i].price;
                    best_index = i;
                }
            }
        }
        return best_index;
    }

    std::optional<int> bestPrice(Side side) const {
        int i = findBest(side);
        if (i == -1) return std::nullopt;
        return orders_[i].price;
    }

    // Same rules as OrderBook::match, but searches every order
    std::vector<Trade> match(int id, Side side, int price, int& quantity) {
        std::vector<Trade> trades;

        if (side == Side::Buy) { // buying if ask <= buy price
            while (quantity > 0 && bestPrice(Side::Sell).has_value() && bestPrice(Side::Sell) <= price) {
                int best_ind = findBest(Side::Sell);
                SlowOrder& order = orders_[best_ind];

                int quantity_sold = std::min(order.quantity, quantity);

                trades.push_back({
                    .buyId = id,
                    .sellId = order.id,
                    .price = order.price,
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
            while (quantity > 0 && bestPrice(Side::Buy).has_value() && bestPrice(Side::Buy) >= price) {
                int best_ind = findBest(Side::Buy);
                SlowOrder& order = orders_[best_ind];

                int quantity_sold = std::min(order.quantity, quantity);

                trades.push_back({
                    .buyId = order.id,
                    .sellId = id,
                    .price = order.price,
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
};