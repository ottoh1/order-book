#include "order_book.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

// Throws if the ranges can't be used, otherwise returns minPrice
static int checkRanges(int minPrice, int maxPrice, int maxId) {
    const int smallest = std::numeric_limits<int>::min();
    const int largest = std::numeric_limits<int>::max();

    if (maxPrice < minPrice) throw std::invalid_argument("maxPrice is less than minPrice");
    if (maxId < 0) throw std::invalid_argument("maxId is negative");

    if (minPrice == smallest || maxPrice == largest || maxId == largest ||
    static_cast<long long>(maxPrice) - minPrice >= largest) {
        throw std::invalid_argument("price or id range is too large");
    }
    return minPrice;
}

OrderBook::OrderBook(size_t expectedOrders, int minPrice, int maxPrice, int maxId) :
    minPrice_(checkRanges(minPrice, maxPrice, maxId)),
    maxPrice_(maxPrice),
    bestBid_(minPrice - 1),
    bestAsk_(maxPrice + 1),
    bids_(maxPrice - minPrice + 1),
    asks_(maxPrice - minPrice + 1),
    index_(maxId + 1, -1) { // -1 means the id isn't in the book
        pool_.reserve(expectedOrders);
}

std::optional<std::vector<Trade>> OrderBook::addLimitOrder(int id, Side side, int price, int quantity) {
    if (price < minPrice_ || price > maxPrice_ || quantity <= 0) { return std::nullopt; }

    if (!canUseId(id)) return std::nullopt;

    // match lowers quantity to whatever is left unfilled
    std::vector<Trade> trades = match(id, side, price, quantity);

    if (quantity > 0) {
        int slot = newSlot();
        pool_[slot] = {id, side, price, quantity, -1, -1};
        pushBack(level(side, price), slot);
        index_[id] = slot;

        if (side == Side::Buy) {
            bestBid_ = std::max(bestBid_, price);
        } else {
            bestAsk_ = std::min(bestAsk_, price);
        }
    }

    return trades;
}

std::optional<std::vector<Trade>> OrderBook::addMarketOrder(int id, Side side, int quantity) {
    if (quantity <= 0) { return std::nullopt; }

    if (!canUseId(id)) return std::nullopt;

    int p = (side == Side::Buy) ? std::numeric_limits<int>::max() : 0;
    return match(id, side, p, quantity);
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

    // if that emptied the best level, find next best price with orders
    if (side == Side::Buy) {
        while (bestBid_ >= minPrice_ && level(Side::Buy, bestBid_).head == -1) {
            bestBid_--;
        }
    } else {
        while (bestAsk_ <= maxPrice_ && level(Side::Sell, bestAsk_).head == -1) {
            bestAsk_++;
        }
    }

    index_[id] = -1;

    return true;
}

std::optional<int> OrderBook::bestBid() const {
    if (bestBid_ < minPrice_) {
        return std::nullopt;
    }
    return bestBid_;
}

std::optional<int> OrderBook::bestAsk() const {
    if (bestAsk_ > maxPrice_) {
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

std::vector<Trade> OrderBook::match(int id, Side side, int price, int& quantity) {
    std::vector<Trade> trades;
    if (side == Side::Buy) {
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
    } else {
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

Level& OrderBook::level(Side side, int price) {
    return (side == Side::Buy) ? bids_[price - minPrice_] : asks_[price - minPrice_];
}

bool OrderBook::canUseId(int id) const {
    if (id < 0 || id >= static_cast<int>(index_.size()) || index_[id] != -1) {
        return false;
    }
    return true;
}

int OrderBook::newSlot() {
    if (freeHead_ == -1) { // no freed slots
        pool_.push_back({});
        return pool_.size() - 1;
    }

    int slot = freeHead_;
    freeHead_ = pool_[freeHead_].next;
    return slot;
}

void OrderBook::freeSlot(int slot) {
    pool_[slot].next = freeHead_;
    freeHead_ = slot;
}

void OrderBook::pushBack(Level& lvl, int slot) {
    pool_[slot].prev = lvl.tail;
    pool_[slot].next = -1;
    if (lvl.tail == -1) { // level was empty
        lvl.head = slot;
    } else {
        pool_[lvl.tail].next = slot;
    }
    lvl.tail = slot;
}

void OrderBook::unlink(Level& lvl, int slot) {
    // connect the two neighbors to each other
    int prev = pool_[slot].prev;
    int next = pool_[slot].next;
    if (prev == -1) { // slot was the head
        lvl.head = next;
    } else {
        pool_[prev].next = next;
    }
    if (next == -1) { // slot was the tail
        lvl.tail = prev;
    } else {
        pool_[next].prev = prev;
    }
}