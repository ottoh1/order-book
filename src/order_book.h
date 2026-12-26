#pragma once   // include guard, replaces #ifndef/#define/#endif
#include <list>
#include <map>
#include <unordered_map>

struct Order {
    int id, quantity;
};

struct Location {
    int price;
    std::list<Order>::iterator it;
};

class SellBook {
public:
    void add(int id, int price, int quantity);
    bool cancel(int id);
    int bestPrice() const;

private:
    std::map<int, std::list<Order>> levels_; // price -> orders
    std::unordered_map<int, Location> index_; // id -> location
};