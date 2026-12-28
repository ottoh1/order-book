#pragma once
#include <optional>
#include <vector>

enum class Side { Buy, Sell };

struct Order {
    int id;
    Side side;
    int price, quantity;
    int prev, next; // indicates neighboring Order
};

struct Level {
    int head = -1;
    int tail = -1;
};

struct Trade {
    int buyId, sellId;
    int price, quantity;
    bool operator==(const Trade&) const = default;
};

class OrderBook {
public:
    explicit OrderBook(size_t expectedOrders = 0, int minPrice = 1, int maxPrice = 20000, int maxId =1000000);    

    std::optional<std::vector<Trade>> addOrder(int id, Side side, int price, int quantity);
    std::optional<std::vector<Trade>> addMarketOrder(int id, Side side, int quantity);
    bool cancel(int id);
    std::optional<int> bestBid() const;
    std::optional<int> bestAsk() const;
    int quantityAt(Side side, int price) const;

private:
    std::vector<Trade> match(int id, Side side, int price, int& quantity);
    Level& level(Side side, int price); // returns list of orders at a given price

    int newSlot();
    void freeSlot(int slot);
    void pushBack(Level& lvl, int slot);
    void unlink(Level& lvl, int slot);
    bool canUseId(int id) const;

    int minPrice_, maxPrice_;
    int bestBid_; // minPrice_ - 1 indicates 0 bids
    int bestAsk_; // maxPrice_ + 1 indicates 0 asks
    std::vector<Level> bids_, asks_;
    std::vector<Order> pool_;
    int freeHead_ = -1;
    std::vector<int> index_; // slot in pool indexed by id
};