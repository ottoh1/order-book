#include "order_book.h"
#include <algorithm>
#include <limits>

int OrderBook::newSlot() {
    // free list is empty: pool_.push_back({}) and return the new last index
    // otherwise: take freeHead_, and move freeHead_ to that slot's next
    if (freeHead_ == -1) {
        pool_.push_back({});
        return pool_.size() - 1;
    }

    int slot = freeHead_;
    freeHead_ = pool_[freeHead_].next;
    return slot;
}

void OrderBook::freeSlot(int slot) {
    // put slot at the front of the free list
    pool_[slot].next = freeHead_;
    freeHead_ = slot;
}

void OrderBook::pushBack(Level& lvl, int slot) {
    // slot goes after lvl.tail. What if the level was empty?
    pool_[slot].prev = lvl.tail;
    pool_[slot].next = -1;
    if (lvl.tail == -1) {
        lvl.head = slot;
    } else {
        pool_[lvl.tail].next = slot;
    }
    lvl.tail = slot;
}

void OrderBook::unlink(Level& lvl, int slot) {
    // connect its two neighbors to each other.
    // What if it was the head? The tail? Both?
    int prev = pool_[slot].prev;
    int next = pool_[slot].next;
    if (prev == -1) {
        lvl.head = next;
    } else {
        pool_[prev].next = next;
    }
    if (next == -1) {
        lvl.tail = prev;
    } else {
        pool_[next].prev = prev;
    }
}

bool OrderBook::canUseId(int id) const {
    if (id < 0 || id >= static_cast<int>(index_.size()) || index_[id] != -1) {
        return false;
    }
    return true;
}

OrderBook::OrderBook(size_t expectedOrders, int minPrice, int maxPrice, int maxId) :
    minPrice_(minPrice),
    maxPrice_(maxPrice),
    bestBid_(minPrice - 1),
    bestAsk_(maxPrice + 1),
    bids_(maxPrice - minPrice + 1),
    asks_(maxPrice - minPrice + 1),
    index_(maxId + 1, -1) { // vector with maxId+1 elements each set to -1)
        pool_.reserve(expectedOrders);
}

Level& OrderBook::level(Side side, int price) {
    return (side == Side::Buy) ? bids_[price - minPrice_] : asks_[price - minPrice_];
}

std::optional<std::vector<Trade>> OrderBook::addOrder(int id, Side side, int price, int quantity) {
    if (price < minPrice_ || price > maxPrice_ || quantity <= 0) { return std::nullopt; } // bad price or quantity

    if (!canUseId(id)) return std::nullopt; // id already exists

    std::vector<Trade> trades = match(id, side, price, quantity);

    if (quantity > 0) {
        int slot = newSlot();
        pool_[slot] = {id, side, price, quantity, -1, -1};
        pushBack(level(side, price), slot);
        index_[id] =slot;
        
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

    if (!canUseId(id)) return std::nullopt; // id already exists

    int p = (side == Side::Buy) ? std::numeric_limits<int>::max() : 0; // paying inf or selling for 0
    return match(id, side, p, quantity);
}

std::vector<Trade> OrderBook::match(int id, Side side, int price, int& quantity) {
    std::vector<Trade> trades;
    if (side == Side::Buy) { // buying if ask <= buy price
        while (quantity > 0 && bestAsk_ <= maxPrice_ && bestAsk_ <= price) {
            Order& order = pool_[level(Side::Sell, bestAsk_).head];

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
            Order& order = pool_[level(Side::Buy, bestBid_).head];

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
    if (id < 0 || id >= static_cast<int>(index_.size()) || index_[id] == -1) {
        return false;
    }

    int slot = index_[id];
    Side side = pool_[slot].side;
    int price = pool_[slot].price;
    Level& lvl = level(side, price);

    unlink(lvl, slot);
    freeSlot(slot);

    if (side == Side::Buy) {
        while (bestBid_ >= minPrice_ && level(Side::Buy, bestBid_).head == -1) {
            bestBid_ --;
        }
    } else {
        while (bestAsk_ <= maxPrice_ && level(Side::Sell, bestAsk_).head == -1) {
            bestAsk_ ++;
        }
    }

    index_[id] = -1;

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
    for (int slot = orders.head; slot != -1; slot = pool_[slot].next) {
        total += pool_[slot].quantity;
    }

    return total;
}