#include "core/bone_cache.hpp"
#include <cassert>
#include <cstdio>

int main() {
    modmee::BoneCache cache;
    modmee::BoneFrame frame{1, 2, 3, 4, 120, 121, 1, 2};
    int calls = 0;
    auto lookup = [&](uint32_t id) { ++calls; return id == 99 ? -1 : int(id + calls); };
    const int first = cache.get(frame, 10, 5.0, lookup);
    assert(cache.get(frame, 10, 5.1, lookup) == first && calls == 1);
    assert(cache.get(frame, 11, 5.2, lookup) != first && calls == 2);
    assert(cache.get(frame, 99, 5.3, lookup) == -1);
    assert(cache.get(frame, 99, 5.4, lookup) == -1 && calls == 4); // retry missing bones
    auto changed = frame;
    ++changed.buffer;
    cache.get(changed, 10, 5.5, lookup);
    assert(calls == 5);
    ++changed.load;
    cache.get(changed, 10, 5.6, lookup);
    assert(calls == 6);
    cache.get(changed, 10, 6.7, lookup); // periodic refresh, even if a pointer was reused
    assert(calls == 7);
    cache.get(changed, 10, 2.0, lookup); // clock reset
    assert(calls == 8);
    cache.invalidate(10); // a failed pose read must retry the index immediately
    cache.get(changed, 10, 2.1, lookup);
    assert(calls == 9);
    std::puts("PASS camera bone lookup reuse, identity changes, misses and refresh");
}
