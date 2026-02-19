#include "lob.h"

namespace lob {

int64_t LimitOrderBook::add_order(const std::string& ticker, Side side, int64_t quantity, int64_t price) {
    auto order = std::make_unique<Order>();
    order->id = next_id_++;
    order->ticker = ticker;
    order->side = side;
    order->quantity = quantity;
    order->price = price;
    order->time = std::chrono::steady_clock::now();

    Order* raw = order.get();
    orders_.emplace(order->id, std::move(order));

    auto& book = books_[ticker];
    if (side == Side::Buy) {
        auto& level = book.bids[price];
        level.queue.push_back(raw);
        level.total_qty += quantity;
    } else {
        auto& level = book.asks[price];
        level.queue.push_back(raw);
        level.total_qty += quantity;
    }
    return raw->id;
}

void LimitOrderBook::cancel_order(int64_t order_id) {
    auto it = orders_.find(order_id);
    if (it == orders_.end()) return;
    Order* o = it->second.get();
    auto book_it = books_.find(o->ticker);
    if (book_it != books_.end()) {
        auto& tb = book_it->second;
        if (o->side == Side::Buy) {
            auto lvl_it = tb.bids.find(o->price);
            if (lvl_it != tb.bids.end()) lvl_it->second.total_qty -= o->quantity;
        } else {
            auto lvl_it = tb.asks.find(o->price);
            if (lvl_it != tb.asks.end()) lvl_it->second.total_qty -= o->quantity;
        }
    }
    o->active = false; // lazy removal from level
}

void LimitOrderBook::execute_orders() {
    for (auto& entry : books_) {
        auto& bids = entry.second.bids;
        auto& asks = entry.second.asks;

        clean_best(bids);
        clean_best(asks);

        while (!bids.empty() && !asks.empty()) {
            auto bid_it = bids.begin();
            auto ask_it = asks.begin();
            if (bid_it->first < ask_it->first) break; // market not crossed

            PriceLevel& bid_level = bid_it->second;
            PriceLevel& ask_level = ask_it->second;

            Order* buy = front_active(bid_level);
            Order* sell = front_active(ask_level);
            if (!buy || !sell) {
                clean_best(bids);
                clean_best(asks);
                continue;
            }

            int64_t traded = std::min(buy->quantity, sell->quantity);
            buy->quantity -= traded;
            sell->quantity -= traded;

            bid_level.total_qty -= traded;
            ask_level.total_qty -= traded;

            if (buy->quantity == 0) {
                buy->active = false;
                pop_front_if_inactive(bid_level);
            }
            if (sell->quantity == 0) {
                sell->active = false;
                pop_front_if_inactive(ask_level);
            }

            clean_best(bids);
            clean_best(asks);
        }
    }
}

const Order* LimitOrderBook::get_order(int64_t order_id) const {
    auto it = orders_.find(order_id);
    if (it == orders_.end()) return nullptr;
    return it->second.get();
}

LimitOrderBook::BestLevel LimitOrderBook::best_bid(const std::string& ticker) const {
    BestLevel out;
    auto book_it = books_.find(ticker);
    if (book_it == books_.end()) return out;
    for (const auto& kv : book_it->second.bids) {
        const PriceLevel& lvl = kv.second;
        if (lvl.total_qty <= 0) continue;
        for (Order* o : lvl.queue) {
            if (o->active && o->quantity > 0) {
                out.exists = true;
                out.price = kv.first;
                out.qty = lvl.total_qty;
                return out;
            }
        }
    }
    return out;
}

LimitOrderBook::BestLevel LimitOrderBook::best_ask(const std::string& ticker) const {
    BestLevel out;
    auto book_it = books_.find(ticker);
    if (book_it == books_.end()) return out;
    for (const auto& kv : book_it->second.asks) {
        const PriceLevel& lvl = kv.second;
        if (lvl.total_qty <= 0) continue;
        for (Order* o : lvl.queue) {
            if (o->active && o->quantity > 0) {
                out.exists = true;
                out.price = kv.first;
                out.qty = lvl.total_qty;
                return out;
            }
        }
    }
    return out;
}

Order* LimitOrderBook::front_active(PriceLevel& level) {
    while (!level.queue.empty()) {
        Order* o = level.queue.front();
        if (o->active && o->quantity > 0) return o;
        level.queue.pop_front();
    }
    return nullptr;
}

void LimitOrderBook::pop_front_if_inactive(PriceLevel& level) {
    while (!level.queue.empty()) {
        Order* o = level.queue.front();
        if (o->active && o->quantity > 0) break;
        level.queue.pop_front();
    }
}

void LimitOrderBook::clean_best(std::map<int64_t, PriceLevel, std::greater<int64_t>>& book) {
    while (!book.empty()) {
        auto it = book.begin();
        pop_front_if_inactive(it->second);
        if (it->second.queue.empty() || it->second.total_qty <= 0) {
            book.erase(it);
        } else {
            break;
        }
    }
}

void LimitOrderBook::clean_best(std::map<int64_t, PriceLevel, std::less<int64_t>>& book) {
    while (!book.empty()) {
        auto it = book.begin();
        pop_front_if_inactive(it->second);
        if (it->second.queue.empty() || it->second.total_qty <= 0) {
            book.erase(it);
        } else {
            break;
        }
    }
}

} // namespace lob
