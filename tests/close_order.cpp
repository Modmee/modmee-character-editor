#include "core/close_order.hpp"
#include <cassert>
#include <cstdio>

int main() {
    modmee::CloseOrder order;
    assert(order.take(true, false, true)); // opening is immediate
    assert(!order.take(true, true, true)); // apply the queued selection first
    assert(order.take(false, true, false));
    assert(!order.take(false, false, false));
    assert(order.take(true, true, false));
    assert(!order.take(true, true, true));
    assert(!order.take(false, false, false)); // another action already closed it
    assert(order.take(true, false, false));
    // The fitting gate must see the close only after the queued pick changed
    // the fitted state; it can then defer the close for streaming.
    bool fitted = true, waiting = false;
    auto gate = [&](bool asked) {
        if (asked && !fitted) { waiting = true; return false; }
        if (waiting && fitted) { waiting = false; return true; }
        return asked;
    };
    assert(!gate(order.take(true, true, true)));
    fitted = false; // processing the queued selection starts streaming
    assert(!gate(order.take(false, true, false)) && waiting);
    fitted = true;
    assert(gate(order.take(false, true, false)) && !waiting);
    modmee::CloseVisit visit;
    visit.begin(2, 2, 100, 7);
    assert(visit.matches(2, 2, 2, 2, 100, 7, true));
    assert(!visit.matches(2, 2, 2, 3, 100, 7, true)); // native changed
    assert(!visit.matches(2, 2, 2, 2, 101, 7, true)); // recycled body
    assert(!visit.matches(2, 2, 2, 2, 100, 8, true)); // load
    assert(!visit.matches(2, 3, 2, 2, 100, 7, true)); // other copy
    assert(!visit.matches(2, 2, 2, 2, 100, 7, false));
    assert(modmee::CloseVisit::commit(false, true, true)); // kept pick survived a relook
    assert(!modmee::CloseVisit::commit(true, true, false)); // no change
    visit.begin(2, 3, 100, 7);
    assert(!visit.matches(2, 2, 2, 2, 100, 7, true));
    std::puts("PASS close follows queued panel input");
}
