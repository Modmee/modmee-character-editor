#include "core/force_clothing.hpp"
#include <cassert>
#include <cstdio>

int main() {
    using F = modmee::ForceClothing;
    assert(F::owner(true, true, 2, 2, 2, 2, true, true));
    assert(!F::owner(false, true, 2, 2, 2, 2, true, true));
    assert(!F::owner(true, false, 2, 2, 2, 2, true, true));
    assert(!F::owner(true, true, 2, 3, 2, 2, true, true));
    assert(!F::owner(true, true, 2, 2, 3, 2, true, true));
    assert(!F::owner(true, true, 2, 2, 2, 3, true, true));
    assert(!F::owner(true, true, 2, 2, 2, 2, false, true));
    assert(!F::owner(true, true, 2, 2, 2, 2, true, false));
    assert(F::pick(true, true));
    assert(!F::pick(false, true) && !F::pick(true, false));
    std::puts("PASS force clothing ownership and explicit picks");
}
