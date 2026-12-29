#pragma once
#include <optional>
#include <vector>

enum class Side { Buy, Sell };

// A single waiting order. Orders at the same price are in a linked list
struct Order {
    int id;
    Side side;
    int price; // price in cents
    int quantity;
    int prev, next;
};

// All the orders at one price
struct Level {
    int head = -1; // oldest order, trades first
    int tail = -1; // newest order
};

struct Trade {
    int buyId, sellId;
    int price, quantity;
    bool operator==(const Trade&) const = default;
};

// Order book that matches bids & asks by best price, then oldest order
// 
// Each side (bids_ & asks_) is an array of levels indexed by price
// Orders are in a preallocated pool (pool_) and are linked by slot number
// Another array (index_) maps each id to its slot
class OrderBook {
public:
    // expectedOrders reserves space up front in the pool
    // Throws std::invalid_argument if range is invalid
    explicit OrderBook(size_t expectedOrders = 0, int minPrice = 1, int maxPrice = 20000, int maxId = 1000000);    

    // Trades at the given price or better
    // Any unfilled quantity waits as an order in the book
    // Returns nullopt if rejected
    std::optional<std::vector<Trade>> addLimitOrder(int id, Side side, int price, int quantity);

    // Trades at any price
    // Any unfilled quantity is dropped
    // Returns nullopt if rejected
    std::optional<std::vector<Trade>> addMarketOrder(int id, Side side, int quantity);

    // Removes a waiting order
    // Returns false if id isn't in the book
    bool cancel(int id);

    // Highest buy price
    // Returns nullopt if there are no bids
    std::optional<int> bestBid() const;

    // Lowest sell price
    // Returns nullopt if there are no asks
    std::optional<int> bestAsk() const;

    // Total shares waiting at this price
    int quantityAt(Side side, int price) const;

private:
    // Trades with the other side
    // Lowers quantity to however much is unfilled
    std::vector<Trade> match(int id, Side side, int price, int& quantity);

    // The level at this price
    Level& level(Side side, int price);

    // True if id is in range and not already in the book
    bool canUseId(int id) const;

    // Returns an unused pool slot
    int newSlot();

    // Marks a slot as free to use
    void freeSlot(int slot);

    // Adds an order to the end of a level
    void pushBack(Level& lvl, int slot);

    // Removes an order from its level
    void unlink(Level& lvl, int slot);

    int minPrice_, maxPrice_;
    int bestBid_; // minPrice_ - 1 indicates 0 bids
    int bestAsk_; // maxPrice_ + 1 indicates 0 asks

    std::vector<Level> bids_, asks_; // indexed by price - minPrice_
    std::vector<Order> pool_;
    int freeHead_ = -1; // first free slot (or -1)
    std::vector<int> index_; // order id -> pool slot
};