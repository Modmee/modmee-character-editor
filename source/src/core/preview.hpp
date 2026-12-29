#pragma once
#include <cstdint>
#include <vector>
namespace modmee {

// A session owns one frozen outfit. The editor's current WearSet is its
// working draft. A native request has a separate lifetime (wardrobe_delivery).
template<class WearSet, class Item>
struct Preview {
    enum class Phase { Idle, Dwelling, Preview };
    enum class Command { Focus, Press, Cancel };
    enum class Effect { None, Begin, Replace, Keep, Restore, Abandon };
    struct Owner {
        uint32_t who;
        bool npc, cross;
    };
    struct Input {
        Command command;
        Owner target;
        int page = 0, arg = -1, row = -1;
        double now = 0;
        bool eligible = false, paused = false, worn = false, direct = false;
    };

    Phase phase = Phase::Idle;
    bool pe = false;
    uint32_t owner = 0;
    bool cross = false;
    WearSet saved;
    // An unrelated revision can advance while our own try-on is still
    // live. Only a replacement of the draft itself can abandon the backup.
    uint32_t draft_revision = 0;
    WearSet draft_set;
    bool replaced(uint32_t revision, const WearSet& live) const {
        return superseded(revision) && (live.kinds != draft_set.kinds || live.was != draft_set.was ||
               live.base != draft_set.base || live.tattoo_off != draft_set.tattoo_off || live.face != draft_set.face);
    }
    bool superseded(uint32_t revision) const {
        return active() && draft_revision && draft_revision != revision;
    }
    std::vector<Item> cover_base, watch_base;
    uint32_t originalHair = 0, originalHat = 0;
    int piece = -1;
    int removed = -1, removedPage = -1;
    Owner removedOwner{};
    void tookOff(Owner who,int where,int which){
        removedOwner=who;removedPage=where;removed=which;
        clear_focus();
    }
    int sel = -1, page = 0, arg = -1;
    double rest = 0;
    std::vector<int> uncovered;
    uint64_t cover_worn = 0;
    bool pe_dirty = false, subj_changed = false;

    bool active() const { return phase == Phase::Preview; }
    bool owns(Owner target) const {
        return pe == target.npc && owner == target.who && (pe || cross == target.cross);
    }
    const WearSet* committed(Owner target) const {
        return active() && owns(target) ? &saved : nullptr;
    }
    void clear_focus() {
        sel = -1;
        if (!active()) phase = Phase::Idle;
    }
    // A new row may be dwelling while the previous draft remains visible.
    // Returning an effect keeps all game calls outside the state transition.
    Effect transition(const Input& in) {
        if (in.command == Command::Cancel) {
            removed=-1;
            if (!active()) { clear_focus(); return Effect::None; }
            const bool restore = owns(in.target);
            finish();
            return restore ? Effect::Restore : Effect::Abandon;
        }
        if (in.command == Command::Press) {
            if (!active()) return Effect::None;
            if (owns(in.target) && in.page == page && in.eligible && in.arg == piece)
                return Effect::Keep;
            return owns(in.target) ? Effect::Restore : Effect::Abandon;
        }
        if (active() && (!owns(in.target) || page != in.page || !in.eligible))
            return owns(in.target) ? Effect::Restore : Effect::Abandon;
        // Taking off an item leaves its card focused. Do not try it on
        // again until a new click or a genuine change of selection.
        if(removed>=0){
            if(!in.direct && !active() && removed==in.arg && removedPage==in.page &&
               removedOwner.who==in.target.who && removedOwner.npc==in.target.npc &&
               removedOwner.cross==in.target.cross)return Effect::None;
            removed=-1;
        }
        if (!in.eligible || in.paused) { clear_focus(); return Effect::None; }
        if (sel != in.row || page != in.page || arg != in.arg || !owns(in.target)) {
            sel = in.row;
            page = in.page;
            arg = in.arg;
            pe = in.target.npc;
            owner = in.target.who;
            cross = in.target.cross;
            rest = in.now;
            if (!active()) phase = Phase::Dwelling;
            if (!in.direct) return Effect::None;
        }
        if ((!in.direct && in.now - rest < 0.3) || piece == arg || (!active() && in.worn))
            return Effect::None;
        return active() ? Effect::Replace : Effect::Begin;
    }
    void preview(WearSet& draft, const std::vector<Item>& seen, bool dirty, bool changed) {
        // Replacement starts from saved. Its own wd_press can advance the
        // revision before cover restoration asks for the committed view.
        draft_revision = 0;
        draft_set = {};
        if (!active()) {
            saved = draft;
            cover_base = seen;
            pe_dirty = dirty;
            subj_changed = changed;
            cover_worn = 0;
        } else {
            draft = saved;
        }
        phase = Phase::Preview;
        piece = arg;
        uncovered.clear();
    }
    void finish() {
        draft_revision = 0;
        draft_set = {};
        phase = Phase::Idle;
        piece = -1;
        sel = -1;
        uncovered.clear();
    }
};
}
