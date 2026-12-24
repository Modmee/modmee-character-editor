#include "core/close_receipt.hpp"
#include <cassert>
#include <cstdio>

int main() {
    modmee::CloseOwner owner{1, 2, 3, 4, 5, 6, 7.0};
    modmee::CloseReceipt receipt{owner, 10.0};
    assert(receipt.step(owner, true, 10.2) == receipt.Wait);
    assert(receipt.step(owner, true, 10.5) == receipt.Inspect);
    assert(receipt.step(owner, true, 14.0) == receipt.Expired);
    assert(receipt.step(owner, false, 10.5) == receipt.Cancel);
    assert(receipt.step(owner, true, 9.0) == receipt.Cancel);
    modmee::StableReadback stable;
    assert(!stable.observe(true, 10.5));
    assert(!stable.observe(false, 10.7)); // the game dressed again
    assert(!stable.observe(true, 11.0));
    assert(!stable.observe(true, 11.2));
    assert(stable.observe(true, 11.4));
    assert(!stable.observe(true, 9.0)); // clock reset
    for (int field = 0; field < 7; ++field) {
        auto changed = owner;
        switch (field) {
        case 0: ++changed.actor; break;
        case 1: ++changed.who; break;
        case 2: ++changed.load; break;
        case 3: ++changed.revision; break;
        case 4: ++changed.epoch; break;
        case 5: ++changed.look; break;
        case 6: ++changed.kick; break;
        }
        assert(receipt.step(changed, true, 10.5) == receipt.Cancel);
    }
    std::puts("PASS close readback waits, expires and rejects changed owners");
}
