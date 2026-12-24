#pragma once
#include <cstdint>

namespace modmee {
// A readback belongs to one character, body, look and editor revision.
struct CloseOwner {
    uintptr_t actor = 0;
    uint32_t who = 0, load = 0, revision = 0, epoch = 0;
    uint64_t look = 0;
    double kick = 0;
    bool operator==(const CloseOwner&) const = default;
};
struct CloseReceipt {
    CloseOwner owner{};
    double at = 0;
    enum Action { Cancel, Wait, Inspect, Expired };
    Action step(const CloseOwner& current, bool allowed, double now) const {
        if (!allowed || !owner.actor || !(owner == current) || now < at) return Cancel;
        if (now - at > 3.5) return Expired;
        if (now - at < 0.45) return Wait;
        return Inspect;
    }
};

// A native request can be accepted before the outfit has finished streaming.
// Require two complete matching reads separated in time.
struct StableReadback {
    double first = -1;
    bool observe(bool equal, double now) {
        if (!equal) { first = -1; return false; }
        if (first < 0 || now < first) { first = now; return false; }
        return now - first >= 0.35;
    }
};
}
