#include "order_book.h"
#include <iterator>
#include <stdexcept>

void SellBook::add(int id, int price, int quantity) {
    auto& orders = levels_[price];
    orders.push_back({id, quantity});
    index_[id] = {price, std::prev(orders.end())};
}

bool SellBook::cancel(int id) {
    auto it = index_.find(id);
    if (it == index_.end()) {
        return false;
    }
    Location& loc = it->second;

    auto& orders = levels_[loc.price];
    orders.erase(loc.it);
    if (orders.empty()) {
        levels_.erase(loc.price);
    }

    index_.erase(it);

    return true;
}

int SellBook::bestPrice() const {
    if (levels_.empty()) { throw std::invalid_argument("book is empty"); }
    return levels_.begin()->first;
}