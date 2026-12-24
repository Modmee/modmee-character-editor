#pragma once
#include <cstdint>

namespace modmee {
// The gate may override clothing only for the intended, matching body.
struct ForceClothing {
    static bool owner(bool enabled, bool gate, uint32_t target, uint32_t played,
                      uint32_t editor, uint32_t native, bool story, bool safe) {
        return enabled && gate && target && target == played && target == editor &&
               target == native && story && safe;
    }
    static bool pick(bool garment, bool selected) { return garment && selected; }
};
}
