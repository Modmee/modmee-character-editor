// F5 > Character or Saved. A draft is only a list of references to this lead's slots.
// Read and fit the whole combination before touching the editor. Preview borrows Compare's
// rollback path (including close, save and character switch), never the undo stack.
namespace look_mix {
using namespace modmee::editor;
constexpr int sections[] = {Face, Clothes, Hair, Accessories, Cosmetics};
enum Action { Open = 100, Try, Keep, Edit, Reset, Cancel, Source = 200 };
struct Pick {
    int n = 0;
    size_t content = 0;
    std::string title;
};
struct Draft {
    uint32_t who = 0, load = 0;
    uintptr_t player = 0, copy = 0;
    vise::NativeHandle lead{}, standin{};
    double since = 0;
    int home = 0, row = 0, choosing = 0;
    Pick from[Count];
} draft;
uint64_t revision = 0;
bool focus_save = false, drain = false;
bool active() { return draft.who != 0; }

void entry(CcView& v)
{
    if (g_cc_slots.empty()) return;
    cc_row(v, 0, "Mix saved looks", A_LOOK_MIX, Open, "Keep this body");
    v.rows.back().transaction = g_cc_who;
}
bool regular()
{
    return g_cc.open && !g_pe.on && !g_npc_browse && !g_game_cut && !g_load_screen && !g_load_now &&
           !g_bs_on && !g_wear_cross && !g_subj.cross && !cc_file_blocked && !tb_busy() && !su_tryon_on() &&
           g_cc_who == g_who_played && (g_cc_who == PERSCHAR_LUCIA || g_cc_who == PERSCHAR_JASON) &&
           g_doll.st == CcDoll::On && g_doll.want && !g_doll.model && !g_doll.veiled &&
           g_subj.on && g_subj.ptr && g_doll.ptr == g_subj.ptr && g_subj.real_who == g_cc_who &&
           g_doll.who == g_cc_who && g_subj.who == g_cc_who && !g_wd_bake_saved && !su_look_busy(false);
}
void focus(int index)
{
    ++revision;
    ++g_cc.top;
    g_cc.sel = index;
    g_cc_note.clear();
}
int section_row(int part)
{
    return 1 + int(std::find(std::begin(sections), std::end(sections), part) - std::begin(sections));
}
std::string title(const CcSlot& slot)
{
    return slot.custom.empty() ? su_look_title({}, slot.n) : std::to_string(slot.n) + "  " + slot.custom;
}
void open(const CcRow& r)
{
    if (active() || r.arg != Open || r.transaction != g_cc_who || g_slot_edit.n ||
        (g_cc.page != P_SAVED && g_cc.page != P_WHO)) return;
    if (!regular() || !wd_played_copy(g_doll) || !cc_pose_target() || !real_player_ped().valid()) {
        g_cc_note = "Mix looks on Lucia or Jason once their regular body is ready.";
        return;
    }
    const int home = g_cc.page;
    g_cc.page = P_SAVED;
    if (!cc_saved_ready()) { g_cc.page = home; return; }
    draft.home = home;
    draft.row = g_cc.sel;
    draft.who = g_cc_who;
    draft.load = g_load_over_gen;
    draft.player = real_player_ptr();
    draft.copy = g_subj.ptr;
    draft.lead = real_player_ped();
    draft.standin = g_doll.h;
    draft.since = g_subj.since;
    g_ui3_more = false;
    g_ui3_slot_more = g_focus_slot = 0;
    g_cc.search.clear();
    focus(1);
}
// cc_cmp(false) has just put the native and alternate wardrobes back. A prior
// reselected outfit must still count at close despite the two wardrobe revisions.
void restored()
{
    preview = false;
    if (draft.who == g_cc_who && draft.load == g_load_over_gen)
        picks_again(g_cc_cmp_keep.picks);
    ++revision;
}
void leave(bool home)
{
    if (preview) cc_cmp(false);
    if (home) {
        g_cc.page = draft.home;
        focus(draft.row);
    }
    draft = {};
    drain = true;
}
void sync()
{
    if (active() && (g_cc.page != P_SAVED || draft.who != g_cc_who || draft.load != g_load_over_gen ||
                     !regular() || draft.copy != g_subj.ptr || draft.since != g_subj.since ||
                     !same_h(draft.standin, g_doll.h) || draft.player != real_player_ptr() ||
                     !same_h(draft.lead, real_player_ped()) || draft.copy != cc_pose_target()))
        leave(false);
}

struct Plan {
    modmee::Document docs[Count];
    WearSet picks;
    facecopy::Face copied;
};
bool read(const Pick& source, modmee::Document& doc)
{
    if (slotsave::wait_for(source.n)) return false;
    std::ifstream file(cc_slot_file(source.n), std::ios::binary | std::ios::ate);
    const std::streamoff bytes = file.tellg();
    if (bytes > 0 && bytes <= std::streamoff(modmee::Document::max_bytes)) {
        std::string text(static_cast<size_t>(bytes), '\0');
        if (file.seekg(0).read(text.data(), bytes) && file.peek() == EOF &&
            std::hash<std::string>{}(text) == source.content && doc.parse(text, WD_N)) return true;
    }
    g_cc_slots_at = -1e9;
    g_cc_note = "This look changed or could not be read. Choose it again.";
    return false;
}
bool prepare(Plan& plan, int part, const Pick& source)
{
    auto& doc = plan.docs[part];
    if (!read(source, doc)) return false;
    if (part == Face) {
        bool shape = false, copy = false;
        for (const auto& line : doc.lines) {
            if (line.starts_with("face ")) {
                char key[40]{}, extra;
                float x = 0;
                if (sscanf(line.c_str(), "face %39s %f %c", key, &x, &extra) != 2 || fs_find(key) < 0 || !std::isfinite(x)) {
                    g_cc_note = "This face has an unsupported slider.";
                    return false;
                }
                shape = true;
            }
            if (line.starts_with("copyface ")) copy = true;
            facecopy::read_line(line.c_str(), plan.copied);
        }
        if (copy) {
            const auto why = fc_why_not_here();
            if (!why.empty()) { g_cc_note = why; return false; }
            if (!fc_checked(plan.copied)) {
                g_cc_note = "This copied face could not be verified for this body.";
                return false;
            }
        }
        if (shape || copy) return true;
        g_cc_note = "No face sliders or copied face here. A base look needs All.";
        return false;
    }
    const auto before = plan.picks.kinds.size();
    if (!cc_prepare_items(doc, part, plan.picks)) {
        g_cc_note = "These pieces conflict or do not fit this body.";
        return false;
    }
    if (plan.picks.kinds.size() == before) {
        g_cc_note = "No saved pieces in this section. Choose another look.";
        return false;
    }
    // Selective load can carry native pieces it hasn't seen. In a mix don't
    // replace an entire section with a pick we cannot verify on this machine.
    for (const auto& [k, items] : plan.picks.kinds) if (kindPart(k) == part) {
        for (const auto& item : items) {
            const auto* p = wd_find(item.h);
            const auto* extra = p ? nullptr : wd_extra(item.h);
            if (p ? !wd_usable(*p) : !extra || extra->kind != k || !wd_extra_usable(item.h)) {
                g_cc_note = "These pieces conflict or do not fit this body.";
                return false;
            }
        }
    }
    return true;
}
void apply(Plan& plan, bool keep)
{
    std::string ignored;
    for (int part : sections) {
        if (!draft.from[part].n) continue;
        cc_apply_profile(plan.docs[part], &ignored, part);
        if (part == Face) {
            if (plan.copied.on()) g_wear.face = std::move(plan.copied);  // also its name and Restore sliders
            continue;
        }
        for (int k = 0; k < WD_N; ++k) if (kindPart(k) == part) {
            if (!plan.picks.has(k)) { g_wear.forget(k); continue; }
            if (keep) {
                wd_note_was(g_wear, k);
                gt_note_pick(g_wear, k, g_cc_who);
            }
            g_wear.kinds[k] = std::move(plan.picks.kinds.at(k));
        }
        if (part == Cosmetics) g_wear.tattoo_off = std::move(plan.picks.tattoo_off);
    }
}
void show(bool keep)
{
    if (preview) cc_cmp(false);  // back up and mark the ORIGINAL, even on a failed Keep
    if (!regular() || !cc_saved_ready()) return;
    Plan plan;
    bool any = false;
    for (int part : sections) if (draft.from[part].n) {
        if (!prepare(plan, part, draft.from[part])) {
            g_cc.sel = section_row(part);
            return;
        }
        any = true;
    }
    if (!any) { g_cc_note = "Choose a saved section first."; return; }
    if (!keep) {
        g_cc_cmp_keep = cc_snap_take();
        full_snapshot(g_cc_cmp_keep);
        g_cc_cmp_keep.look_ok = false;  // the base person never changes
        g_cc.cmp = preview = true;
        apply(plan, false);
        ++g_wd_gen;
        focus(1);
        return;
    }
    if (!sharing::beforeLoad()) return;
    cc_start_step("Mixed look");
    apply(plan, true);
    wd_changed("Mix kept. Use Undo to go back or Save current character to make a new copy.");
    if (!plan.picks.kinds.empty()) {
        // su_mark_outfit replaces both masks. Carry forward earlier choices in
        // untouched sections so an outfit mix cannot lose a reselected haircut.
        const uint64_t prior = (pick_stays(g_outfit_pick) ? g_outfit_pick.kinds : 0) |
                               (pick_stays(g_style_pick) ? g_style_pick.kinds : 0);
        for (int k = 0; k < WD_N && k < 64; ++k)
            if ((prior & (1ull << k)) && !draft.from[kindPart(k)].n) plan.picks.kinds.try_emplace(k);
        su_mark_outfit(plan.picks);
    }
    draft = {};
    g_ui3_try = {};
    drain = true;
    focus_save = true;
    g_cc.sel = 0;
    ++g_cc.top;
}

std::string label(int part) { return part == Cosmetics ? "Makeup and tattoos" : labels[part]; }
// Choosing the same saved part can be useful (the game may have dressed the
// character again). Mark only the sections whose editor values actually differ.
bool changed(int p)
{
    const auto& before = g_cc_cmp_keep;
    if (p == Face)
        return before.fc != g_wear.face || !std::equal(before.fs.begin(), before.fs.end(), g_fs_v);
    if (p == Clothes && (before.cm != g_cm_v || !std::equal(before.cf.begin(), before.cf.end(), g_cf_v))) return true;
    if (p == Hair && before.hair != g_cc_hair) return true;
    if (p == Cosmetics && before.tattoo_off != g_wear.tattoo_off) return true;
    for (int k = 0; k < WD_N; ++k) if (kindPart(k) == p) {
        if (before.wkinds.count(k) != g_wear.kinds.count(k) ||
            (g_wear.has(k) && before.wkinds.at(k) != g_wear.kinds.at(k))) return true;
    }
    return false;
}
void rows(CcView& v)
{
    auto button = [&](const std::string& text, int arg, const std::string& value = {}, bool on = false) {
        cc_row(v, 0, text, A_LOOK_MIX, arg, value, on);
        v.rows.back().transaction = revision;
    };
    if (const int p = draft.choosing) {
        cc_slots_page();
        cc_row(v, 2, label(p));
        button("Keep current", Source, {}, !draft.from[p].n);
        for (const auto& s : g_cc_slots) {
            button(title(s), Source + s.n, slotsave::busy(s.n) ? "Saving..." : s.label, draft.from[p].n == s.n);
            v.rows.back().transaction ^= s.content;
        }
        button("Back", Edit);
        return;
    }
    cc_row(v, 2, preview ? "Mix preview" : "Mix saved looks");
    if (preview) {
        button("Edit mix", Edit);
        button("Keep mix", Keep, "One undo step");
        button("Cancel mix", Cancel);
    }
    for (int p : sections) {
        const auto& pick = draft.from[p];
        if (!preview || pick.n) button(label(p), p, pick.n ? pick.title : "Keep current", preview ? changed(p) : pick.n != 0);
    }
    if (!preview) {
        button("Preview mix", Try);
        button("Clear choices", Reset);
        button("Cancel mix", Cancel);
    }
    cc_row(v, 4, preview ? "A diamond marks each changed section. Select a section to change its source." :
                          "Chosen sections replace your edits there. Your body, base look and saved files stay as they are.");
}
void back()
{
    if (draft.choosing) {
        const int part = draft.choosing;
        draft.choosing = 0;
        focus(section_row(part));
    } else leave(true);
}
void press(const CcRow& r)
{
    sync();
    if (!active() || r.act != A_LOOK_MIX) return;
    if (draft.choosing && r.arg >= Source && r.arg <= Source + 40) {
        Pick picked;
        if (int n = r.arg - Source) {
            const auto slot = std::find_if(g_cc_slots.begin(), g_cc_slots.end(), [n](const CcSlot& s){ return s.n == n; });
            if (slot == g_cc_slots.end() || r.transaction != (revision ^ slot->content)) return;
            picked = {n, slot->content, title(*slot)};
            Plan check;
            if (!prepare(check, draft.choosing, picked)) return;
        } else if (r.transaction != revision) return;
        draft.from[draft.choosing] = std::move(picked);
        back();
        return;
    }
    if (r.transaction != revision) return;
    if (r.arg == Cancel) leave(true);
    else if (!draft.choosing && std::find(std::begin(sections), std::end(sections), r.arg) != std::end(sections)) {
        if (preview) cc_cmp(false);
        draft.choosing = r.arg;
        focus(1);
    } else if (preview) {
        if (r.arg == Keep) show(true);
        else if (r.arg == Edit) { cc_cmp(false); focus(1 + int(std::size(sections))); }
    } else if (draft.choosing) back();
    else if (r.arg == Try) show(false);
    else if (r.arg == Reset) {
        for (auto& pick : draft.from) pick = {};
        focus(1);
    }
}

// While previewing, even global shortcuts such as Save, Reset and Paste must not
// operate on the temporary state. Consume at most one action per published view.
bool input(const CcView& v, const std::vector<CcEv>& events, bool front, const CcPadHit& pad,
           bool up, bool down, bool enter, bool escape)
{
    for (const auto& e : events)
        if (e.type == editor_input::Close) return true;
    if (!front) return false;
    if (escape || pad.b) { back(); return false; }
    if (pad.turn) cc_cam_turn(-pad.turn * 140.f, 0);
    if (pad.zoom) cc_cam_zoom(pad.zoom * 5.f);
    for (const auto& e : events) {
        if (!e.matches_row(v)) continue;
        switch (e.type) {
        case editor_input::Back: back(); return false;
        case editor_input::Tab:
            leave(false);
            g_cc.page = cc_page_of(e.a);
            focus(0);
            return false;
        case editor_input::Press: press(v.rows[e.a]); return false;
        case editor_input::Select: g_cc.sel = e.a; break;
        case editor_input::Camera: cc_view_touched(); cc_cam_view(e.a); break;
        case editor_input::Rotate: cc_cam_turn(-e.f * 180.f, 0); break;
        case editor_input::Tilt: cc_cam_turn(0, e.f * 90.f); break;
        case editor_input::Zoom: cc_cam_zoom(e.f); break;
        }
    }
    const int n = static_cast<int>(v.rows.size());
    if (up || pad.up || down || pad.dn) {
        const int delta = up || pad.up ? -1 : 1;
        for (int i = 0; i < n; ++i) {
            g_cc.sel = (g_cc.sel + n + delta) % n;
            if (v.rows[g_cc.sel].act == A_LOOK_MIX) break;
        }
    } else if ((enter || pad.a) && g_cc.sel >= 0 && g_cc.sel < n) press(v.rows[g_cc.sel]);
    return false;
}
}  // namespace look_mix
