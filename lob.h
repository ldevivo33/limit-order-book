#pragma once

#include <chrono>
#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>

namespace lob {

enum class Side { Buy, Sell };

struct Order {
    int64_t id;
    bool active{true};
    std::string ticker;
    Side side;
    int64_t quantity;
    int64_t price; // integer ticks
    std::chrono::steady_clock::time_point time;
};

struct PriceLevel {
    std::deque<Order*> queue; // FIFO at this price
    int64_t total_qty{0};
};

class LimitOrderBook {
public:
    struct BestLevel {
        bool exists{false};
        int64_t price{0};
        int64_t qty{0};
    };

    int64_t add_order(const std::string& ticker, Side side, int64_t quantity, int64_t price);
    void cancel_order(int64_t order_id);
    void execute_orders();

    const Order* get_order(int64_t order_id) const;
    BestLevel best_bid(const std::string& ticker) const;
    BestLevel best_ask(const std::string& ticker) const;

private:
    struct TickerBook {
        std::map<int64_t, PriceLevel, std::greater<int64_t>> bids; // highest price first
        std::map<int64_t, PriceLevel, std::less<int64_t>> asks;    // lowest price first
    };

    static Order* front_active(PriceLevel& level);
    static void pop_front_if_inactive(PriceLevel& level);
    void clean_best(std::map<int64_t, PriceLevel, std::greater<int64_t>>& book);
    void clean_best(std::map<int64_t, PriceLevel, std::less<int64_t>>& book);

    int64_t next_id_{0};
    std::unordered_map<std::string, TickerBook> books_;
    std::unordered_map<int64_t, std::unique_ptr<Order>> orders_;
};

} // namespace lob
