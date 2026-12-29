#include "../src/order_book.h"
#include <emscripten/bind.h>

using emscripten::val; // a JS value (number, object, array)

class WebBook {
public:
    val addLimit(bool buy, int price, int quantity) {
        if (price < 1 || price > 20000 || quantity < 1) return val::null();
        while (true) {
            int id = takeId();
            auto trades = book_.addLimitOrder(id, side(buy), price, quantity);
            if (trades) return result(id, *trades);
        }
    }

    val addMarket(bool buy, int quantity) {
        if (quantity < 1) return val::null();
        while (true) {
            int id = takeId();
            auto trades = book_.addMarketOrder(id, side(buy), quantity);
            if (trades) return result(id, *trades);
        }
    }

    bool cancel(int id) {
        return book_.cancel(id);
    }

    val levels(bool buy, int count) const {
        val list = val::array();
        std::optional<int> best = (buy) ? book_.bestBid() : book_.bestAsk();
        if (!best) return list;

        int step = (buy) ? -1 : 1;
        int found = 0;
        for (int price = *best; price >=1 && price <= 20000 && found < count; price += step) {
            int quantity = book_.quantityAt(side(buy), price);
            if (quantity == 0) continue;

            val level = val::object();
            level.set("price", price);
            level.set("quantity", quantity);
            list.call<void>("push", level);
            found++;
        }
        return list;
    }


private:
    OrderBook book_;
    int nextId_ = 1;

    static Side side(bool buy) { return (buy) ? Side::Buy : Side::Sell; }

    int takeId() {
        int id = nextId_;
        nextId_ = (nextId_ == 1000000) ? 1 : nextId_ + 1;
        return id;
    }

    static val result(int id, const std::vector<Trade>& trades) {
        val list = val::array();
        for (const auto&t : trades) {
            val trade = val::object();
            trade.set("buyId", t.buyId);
            trade.set("sellId", t.sellId);
            trade.set("price", t.price);
            trade.set("quantity", t.quantity);
            list.call<void>("push", trade);
        }
        val answer = val::object();
        answer.set("id", id);
        answer.set("trades", list);
        return answer;
    }
};

EMSCRIPTEN_BINDINGS(order_book) {
    emscripten::class_<WebBook>("WebBook")
        .constructor<>()
        .function("addLimit", &WebBook::addLimit)
        .function("addMarket", &WebBook::addMarket)
        .function("cancel", &WebBook::cancel)
        .function("levels", &WebBook::levels);
}