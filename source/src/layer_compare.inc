// An explicit A/B inspection on the editor copy only. Do not turn the
// omission into a WearSet edit, a skipped garment, or an Undo step.
// All native calls run in wd_copy_tick, including collection release.
#ifdef MODMEE_LOCAL_GARMENTS
namespace vfhost {bool comparison_busy();}
#endif
namespace layer_compare {
using Items = std::vector<Item>;
enum class Phase { Off, Read, Choose, Hide, Check, Hidden, Restore, Verify, Retry };
struct Comparison {
    Phase phase = Phase::Off;
    wardrobe::Target target{};
    uint32_t revision = 0;
    int page = 0, ticket = 0;
    double birth = 0, due = 0, limit = 0;
    Items full, reduced;
    Item piece{};
    bool applied = false, leaving = false;
    bool subset(const Items& live) const {
        return std::all_of(live.begin(),live.end(),[&](Item x){
            return std::count(live.begin(),live.end(),x) <= std::count(full.begin(),full.end(),x);
        });
    }
    bool active() const { return phase != Phase::Off; }
    bool matches(const CcDoll& d) const {
        return active() && target == wd_target(d) && revision == g_wd_gen && birth == d.at;
    }
    void back() {
        if (phase == Phase::Choose || phase == Phase::Read) leaving = true;
        else if (phase != Phase::Restore && phase != Phase::Verify) {
            phase = Phase::Restore;
            due = 0;
        }
    }
} state;

bool usable(const CcDoll& d)
{
    return wd_played_copy(d) && g_cc_who == g_who_played && !d.crossed && !d.veiled &&
           !g_wear_cross && !su_tryon_on() && !g_wd_outer.count && !g_wd_fitting.current() &&
           !g_load_now && !g_load_screen && !g_hl_transition && !g_bs_on && !g_game_cut &&
           !full_pending(d.who) && !ol_busy() && !wd_wrist_pending(d) && !wd_cap_pending(d) &&
           !wd_shirt_pending(d) && !g_wd_covers.current(d) && !g_wd_accessory_history.current(d) &&
           !g_wd_pending_preview.read_until && g_wd_copy_gen == g_wd_gen && !wd_awaiting_read() &&
           !(g_wd_cancel_gen && g_wd_cancel_gen == g_wd_gen);
}
// These rows describe recorded garments, including people's extras. The
// physical slot may no longer be resident when the list is repainted.
int recorded_kind(uint32_t h)
{
    if (const auto* p = wd_find(h)) return p->cat;
    if (const auto* e = wd_extra(h)) return e->kind;
    return -1;
}
bool eligible(const Items& items, Item x)
{
    if (!x.h || !wd_recorded_clothing(x.h)) return false;
    const int k = recorded_kind(x.h);
    return ((modmee::wardrobe::tops & wd_bit(k)) || k == 26) &&
           std::count_if(items.begin(),items.end(),[&](Item y){return y.h == x.h;}) == 1;
}
bool cancel_for_edit()
{
    if (!state.active()) return false;
    state.leaving = true;
    state.back();
    g_cc_note = "Return from Compare layers before editing.";
    return true;
}
void end(const char* note)
{
    wd_drop_copy_request();
    state = {};
    g_wd_copy_next = 0;
    if (note && g_cc.open) g_cc_note = note;
}
// Protect an immediate F5 close even between application and readback.
// Never hand off a comparison from a different copy or wardrobe revision.
const Items* closing(const CcDoll& d, const Items& live)
{
    if (!state.matches(d) || !state.applied) return nullptr;
    // A foreign replacement must not be overwritten with a stale outfit.
    // An empty list declines the exact copy-to-player handoff.
    static const Items none;
    return state.subset(live) ? &state.full : &none;
}
bool tick(CcDoll& d)
{
    auto& c = state;
    if (!c.active()) return false;
    if (!c.matches(d)) {
        end(nullptr);
        return false;
    }
    if (!g_cc.open || !usable(d)) {
        // An outgoing copy must never receive another write. Keep the
        // close protection until reset. A transient hold cancels the test.
        if (wd_copy_asking()) wd_drop_copy_request();
        if (!c.applied) end(nullptr);
        else { c.phase = Phase::Restore; c.leaving = true; c.due = 0; }
        return true;
    }
#ifdef MODMEE_LOCAL_GARMENTS
    // A competing request may have started since Open or Hide. Suppress
    // the omission, but keep the existing exact restoration path available.
    if (!c.leaving && vfhost::comparison_busy()) {
        c.leaving = true;
        g_cc_note = "Finish or cancel pending wardrobe changes before comparing.";
    }
#endif
    if (c.page != g_cc.page) c.leaving = true;
    if (c.leaving && !c.applied) { end(nullptr); return true; }
    if (c.leaving && c.phase != Phase::Retry) c.back();
    if (g_now < c.due) return true;
    bool complete = false;
    const auto live = capture(d.h,&complete);
    const bool valid = complete && live.size() >= 8 && live.size() < 255;
    const bool full = valid && wd_exact_same(live,c.full);
    const bool reduced = valid && wd_exact_same(live,c.reduced);
    const auto failed = [&] {
        wd_drop_copy_request();
        if (!c.applied) { end("Layer comparison unavailable. Check the outfit and try again."); return; }
        c.phase = Phase::Retry;
        g_cc_note = "Restore not confirmed. Retry or close F5 to leave the preview.";
    };
    if (c.phase == Phase::Read || c.phase == Phase::Choose) {
        if (!full) { end("Outfit changed. Reopen Compare layers."); return true; }
        c.phase = Phase::Choose;
        c.due = g_now + .25;
        return true;
    }
    if (c.phase == Phase::Check || c.phase == Phase::Hidden) {
        if (reduced) {
            c.phase = Phase::Hidden;
            c.due = g_now + .25;
        } else if (c.phase == Phase::Hidden || g_now >= c.limit) {
            c.back();
            g_cc_note = "Comparison changed another layer or did not settle. Restoring.";
        } else c.due = g_now + .05;
        return true;
    }
    if (c.phase == Phase::Verify || c.phase == Phase::Retry) {
        if (full) {
            if (c.leaving) end(nullptr);
            else {
                c.applied = false;
                c.phase = Phase::Choose;
                c.due = g_now + .25;
                g_cc_note = "All preview layers confirmed.";
            }
        } else if (c.phase == Phase::Verify && g_now >= c.limit) failed();
        else c.due = g_now + .15;
        return true;
    }
    const bool hide = c.phase == Phase::Hide;
    const auto& want = hide ? c.reduced : c.full;
    // A quick Back can supersede an unpolled removal. Never poll a
    // collection which belongs to the other half of the comparison.
    if (wd_copy_asking() && g_wd_copy.expected != want) wd_drop_copy_request();
    if (!hide && !c.applied) { c.phase = Phase::Choose; return true; }
    // On return tolerate missing pieces, never additions or substitutions.
    if (!valid || (hide ? !full || !eligible(c.full,c.piece) : !c.subset(live))) {
        failed();
        return true;
    }
    if (!wd_copy_asking()) {
        if (wd_hold_set(g_wear) != 2 || !g_wd_copy.ask(want,nullptr,true)) failed();
        return true;
    }
    int done = g_wd_copy.poll(d.h,&want,true);
    if (done < 0) failed();
    if (done > 0) {
        c.applied = true;
        c.phase = hide ? Phase::Check : Phase::Verify;
        c.due = g_now + .60;
        c.limit = g_now + 2.;
    }
    return true;
}
} // namespace layer_compare
