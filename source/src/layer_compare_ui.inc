// The Outfits page supplies the selection. The copy script checks the
// actual inventory again before both requesting and applying the change.
namespace layer_compare {
enum { Open = 20741, Hide, Back };
uint64_t identity(Item x) { return (uint64_t(x.h) << 32) | x.v; }
std::string name(Item x)
{
    const auto* p = wd_find(x.h);
    const auto* e = wd_extra(x.h);
    const int kind = recorded_kind(x.h);
    if (kind < 0 || kind > 29) return {};
    return std::string(WD_SHORT[kind]) + " / " + (p ? wd_label(*p) : e ? e->label : "");
}
std::string ids(Item x)
{
    char text[24];
    snprintf(text,sizeof text,"%08x:%08x",x.h,x.v);
    return text;
}
void rows(CcView& v)
{
    const auto& c = state;
    cc_row(v,2,"Compare layers");
    v.keys = "Enter / A compare   Esc / B restore or return   F5 close";
    if (c.phase == Phase::Choose) {
        cc_row(v,0,"Back to outfits",Back);
        cc_row(v,4,"Hide one upper layer or pair of gloves on the preview copy. Your selections stay unchanged.");
        const size_t first = v.rows.size();
        for (auto x : c.full) if (eligible(c.full,x)) {
            cc_row(v,6,name(x),Hide,c.ticket,ids(x));
            v.rows.back().transaction = identity(x);
        }
        if (first == v.rows.size()) cc_row(v,4,"No identified upper layers or gloves on this preview.");
    } else {
        if (c.piece.h) cc_row(v,4,name(c.piece) + "  " + ids(c.piece));
        cc_row(v,4,c.phase == Phase::Hidden ? "Hidden on preview. All other items and variants match." :
                   c.phase == Phase::Retry ? "Restore unconfirmed. Your saved selections are unchanged." :
                   "Checking the preview. Wait for confirmation.");
        cc_row(v,0,c.phase == Phase::Read ? "Back to outfits" : "Restore all layers",Back);
    }
}
bool press(const CcRow& r)
{
    if (r.act < Open || r.act > Back) return cancel_for_edit();
    auto& c = state;
    if (r.act == Back) { if (c.active()) c.back(); return true; }
#ifdef MODMEE_LOCAL_GARMENTS
    if (vfhost::comparison_busy()) {
        g_cc_note = "Finish or cancel pending wardrobe changes before comparing.";
        return true;
    }
#endif
    auto& d = g_doll;
    const auto& s = g_wd_copy_settled;
    if (!su_pp_ready() || g_ui3_try.n || d.st != CcDoll::On || d.mir || !usable(d) ||
        wd_copy_asking() || s.who != d.who || !wd_set_same(s.set,g_wear) ||
        s.items.size() < 9 || s.items.size() >= 255) {
        g_cc_note = "Keep the outfit and wait for the preview to settle first.";
        return true;
    }
    if (r.act == Open && !c.active()) {
        c = {};
        static int serial = 0;
        if (serial == 0x7fffffff) serial = 0;
        c.ticket = ++serial;
        c.target = wd_target(d);
        c.revision = g_wd_gen;
        c.birth = d.at;
        c.page = g_cc.page;
        c.full = s.items;
        c.phase = Phase::Read;
    } else if (r.act == Hide && c.matches(d) && c.phase == Phase::Choose && !c.leaving) {
        for (auto x : c.full) if (identity(x) == r.transaction && c.ticket == r.arg && eligible(c.full,x)) {
            c.piece = x;
            c.reduced = c.full;
            std::erase(c.reduced,x);
            c.phase = Phase::Hide;
            c.due = 0;
            break;
        }
    }
    return true;
}
} // namespace layer_compare
