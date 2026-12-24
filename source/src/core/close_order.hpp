#pragma once
#include <cstdint>

namespace modmee {
// A close gesture can arrive in the same tick as a panel selection. Drain
// that selection while the editor still owns it, then close on the next tick.
struct CloseOrder {
    bool deferred = false;
    bool take(bool requested, bool open, bool pending) {
        if (deferred) {
            deferred = false;
            if (open) return true;
        }
        if (!requested) return false;
        if (open && pending) {
            deferred = true;
            return false;
        }
        return true;
    }
};

// The editor may retain a snapshot of the played character while its copy
// is on screen. Check the native identity again before committing to it.
struct CloseVisit {
    uintptr_t actor = 0;
    uint32_t who = 0, load = 0;
    void begin(uint32_t editor, uint32_t played, uintptr_t p, uint32_t gen) {
        *this = editor && editor == played && p ? CloseVisit{p, editor, gen} : CloseVisit{};
    }
    bool matches(uint32_t real, uint32_t subject, uint32_t editor, uint32_t native,
                 uintptr_t p, uint32_t gen, bool model) const {
        return actor && who && actor == p && load == gen && model &&
               who == real && who == subject && who == editor && who == native;
    }
    static bool commit(bool changed, bool confirmed_pick, bool different) {
        return different && (changed || confirmed_pick);
    }
};
}
