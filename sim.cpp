#include <algorithm>
#include <iostream>
#include <random>
#include <vector>
#include "lob.h"

using lob::LimitOrderBook;
using lob::Side;

struct QuoteTracker {
    int64_t id;
    int64_t initial_qty;
    Side side;
    int64_t price;
};

void run_arbitrage_demo() {
    std::cout << "== Arbitrage Demo ==\n";
    LimitOrderBook venueA;
    LimitOrderBook venueB;

    // Seed books
    venueA.add_order("XYZ", Side::Buy, 100, 10100);
    venueA.add_order("XYZ", Side::Sell, 80, 10300);
    venueB.add_order("XYZ", Side::Buy, 120,  9800);
    venueB.add_order("XYZ", Side::Sell, 90,   9900);

    auto bidA = venueA.best_bid("XYZ");
    auto askB = venueB.best_ask("XYZ");

    if (bidA.exists && askB.exists && bidA.price > askB.price) {
        int64_t qty = std::min(bidA.qty, askB.qty);
        int64_t spread = bidA.price - askB.price;
        int64_t profit_ticks = spread * qty;
        std::cout << "Crossed market detected: buy on B @" << askB.price
                  << " sell on A @" << bidA.price << " qty " << qty
                  << " -> profit (ticks): " << profit_ticks << "\n";
    } else {
        std::cout << "No arbitrage opportunity.\n";
    }
    std::cout << "\n";
}

void run_market_maker_demo(int steps = 8) {
    std::cout << "== Market Making Demo ==\n";
    LimitOrderBook book;
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> uni(0.0, 1.0);

    int64_t mid = 10000; // cents
    int64_t spread = 20;
    int64_t size = 50;
    int64_t inventory = 0;
    int64_t cash = 0;

    for (int t = 0; t < steps; ++t) {
        // Market maker posts
        int64_t bid_px = mid - spread / 2;
        int64_t ask_px = mid + spread / 2;
        QuoteTracker bid{book.add_order("XYZ", Side::Buy, size, bid_px), size, Side::Buy, bid_px};
        QuoteTracker ask{book.add_order("XYZ", Side::Sell, size, ask_px), size, Side::Sell, ask_px};

        // Incoming taker order
        double p = uni(rng);
        if (p < 0.45) { // buy aggressor
            book.add_order("XYZ", Side::Buy, size, ask_px + 5);
        } else if (p < 0.90) { // sell aggressor
            book.add_order("XYZ", Side::Sell, size, bid_px - 5);
        } // else: no trade this round

        book.execute_orders();

        // Compute fills on our quotes
        std::vector<QuoteTracker> quotes{bid, ask};
        for (auto& q : quotes) {
            const auto* o = book.get_order(q.id);
            int64_t remaining = o ? o->quantity : 0;
            int64_t filled = q.initial_qty - remaining;
            if (filled > 0) {
                if (q.side == Side::Buy) {
                    inventory += filled;
                    cash -= filled * q.price;
                } else {
                    inventory -= filled;
                    cash += filled * q.price;
                }
            }
            // Cancel leftover to avoid stacking quotes
            if (o && o->active && o->quantity > 0) {
                book.cancel_order(q.id);
            }
        }

        auto bid_view = book.best_bid("XYZ");
        auto ask_view = book.best_ask("XYZ");
        std::cout << "Step " << t << " inv=" << inventory << " cash=" << cash;
        if (bid_view.exists) std::cout << " bestBid=" << bid_view.price << "x" << bid_view.qty;
        if (ask_view.exists) std::cout << " bestAsk=" << ask_view.price << "x" << ask_view.qty;
        std::cout << "\n";
    }

    int64_t mtm = cash + inventory * mid;
    std::cout << "Final inventory=" << inventory << " cash=" << cash
              << " mtm=" << mtm << " (ticks)\n\n";
}

int main() {
    run_arbitrage_demo();
    run_market_maker_demo();
    return 0;
}
