#pragma once
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>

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
    OrderBook() = default;
    explicit OrderBook(size_t expectedOrders) { index_.reserve(expectedOrders); }
    std::optional<std::vector<Trade>> addOrder(int id, Side side, int price, int quantity);
    std::optional<std::vector<Trade>> addMarketOrder(int id, Side side, int quantity);
    bool cancel(int id);
    std::optional<int> bestBid() const;
    std::optional<int> bestAsk() const;
    int quantityAt(Side side, int price) const;

private:
    std::vector<Trade> match(int id, Side side, int price, int& quantity);
    std::map<int, std::list<Order>, std::greater<int>> bids_; // price -> bid orders (highest first)
    std::map<int, std::list<Order>> asks_; // price -> ask orders (lowest first)
    std::unordered_map<int, Location> index_; // id -> location
};