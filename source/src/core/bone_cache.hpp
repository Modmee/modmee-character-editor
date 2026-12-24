#pragma once
#include <array>
#include <cstdint>

namespace modmee {
// Bone indices belong to a particular skeleton and its current pose buffer.
// The short refresh also handles a skeleton address being reused in place.
struct BoneFrame {
    uintptr_t owner, skeleton, buffer;
    uint32_t load;
    int slots;
    uint32_t count, base, parts;
    bool operator==(const BoneFrame&) const = default;
};

struct BoneCache {
    struct Entry { uint32_t id = 0; int index = -1; };
    BoneFrame frame{};
    std::array<Entry,4> entries{};
    double since = 0;
    unsigned next = 0;
    bool valid = false;

    void invalidate(uint32_t id) {
        for (auto& entry : entries)
            if (entry.id == id) entry = {};
    }

    template<class Lookup>
    int get(const BoneFrame& f, uint32_t id, double now, Lookup lookup) {
        if (!valid || !(frame == f) || !(now >= since && now - since < 1.0)) {
            frame = f;
            entries = {};
            since = now;
            next = 0;
            valid = true;
        }
        for (const auto& e : entries)
            if (e.index >= 0 && e.id == id) return e.index;
        const int index = lookup(id);
        // A bone may arrive after the skeleton. Do not cache failed reads.
        if (index >= 0) {
            entries[next] = {id,index};
            next = (next + 1) % entries.size();
        }
        return index;
    }
};
}
