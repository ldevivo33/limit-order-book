#include <cassert>
#include "lob.h"

using namespace lob;

static void test_match_partial_fill() {
    LimitOrderBook book;
    auto bid = book.add_order("AAPL", Side::Buy, 100, 10000);
    auto ask = book.add_order("AAPL", Side::Sell, 40, 9900);
    book.execute_orders();

    const Order* b = book.get_order(bid);
    const Order* a = book.get_order(ask);
    assert(b);
    assert(a);
    assert(b->quantity == 60);
    assert(a->quantity == 0);
    assert(!a->active);
}

static void test_price_time_priority() {
    LimitOrderBook book;
    auto b1 = book.add_order("MSFT", Side::Buy, 50, 25000);
    auto b2 = book.add_order("MSFT", Side::Buy, 50, 25000);
    auto s1 = book.add_order("MSFT", Side::Sell, 70, 24000);
    (void)s1;
    book.execute_orders();

    const Order* first = book.get_order(b1);
    const Order* second = book.get_order(b2);
    assert(first && second);
    assert(first->quantity == 0);   // earlier order filled first
    assert(!first->active);
    assert(second->quantity == 30); // later order retains remainder
}

static void test_cancel_prevents_match() {
    LimitOrderBook book;
    auto bid = book.add_order("GOOG", Side::Buy, 100, 100000);
    book.cancel_order(bid);
    auto ask = book.add_order("GOOG", Side::Sell, 50, 99000);
    book.execute_orders();

    const Order* b = book.get_order(bid);
    const Order* a = book.get_order(ask);
    assert(b && a);
    assert(b->quantity == 100);
    assert(!b->active);      // cancelled stays inactive
    assert(a->quantity == 50); // sell remains untouched
    assert(a->active);
}

int main() {
    test_match_partial_fill();
    test_price_time_priority();
    test_cancel_prevents_match();
    return 0;
}
