#pragma once
#include <list>
#include <optional>
#include <unordered_map>
#include <vector>

enum class Side { Buy, Sell };

struct Order {
    int id, quantity;
};

struct Location {
    Side side;
    int price;
    std::list<Order>::iterator it;
};

struct Trade {
    int buyId, sellId;
    int price, quantity;
    bool operator==(const Trade&) const = default;
};

class OrderBook {
public:
    explicit OrderBook(size_t expectedOrders = 0, int minPrice = 1, int maxPrice = 20000);    

    std::optional<std::vector<Trade>> addOrder(int id, Side side, int price, int quantity);
    std::optional<std::vector<Trade>> addMarketOrder(int id, Side side, int quantity);
    bool cancel(int id);
    std::optional<int> bestBid() const;
    std::optional<int> bestAsk() const;
    int quantityAt(Side side, int price) const;

private:
    std::vector<Trade> match(int id, Side side, int price, int& quantity);
    std::list<Order>& level(Side side, int price); // returns list of orders at a given price

    int minPrice_, maxPrice_;
    int bestBid_; // minPrice_ - 1 indicates 0 bids
    int bestAsk_; // maxPrice_ + 1 indicates 0 asks
    std::vector<std::list<Order>> bids_, asks_; // orders indexed by price
    std::unordered_map<int, Location> index_; // id -> location
};