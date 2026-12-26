// F5's camera only. A portrait borrows the output, leaving CcCam, the page
// framing and the normal camera's settling state alone. Game thread only.
namespace portrait {
constexpr int action = 14008;
enum Crop { Head, Half, Full, Current };

struct Focus {
    uintptr_t actor = 0, skeleton = 0, owner = 0;
    uint64_t lo = 0, hi = 0, look = 0;
    uint32_t who = 0, load = 0;
    double since = 0;
    bool lead = false;
    bool operator==(const Focus&) const = default;
} focus;
uint64_t generation = 0;

// A pool address can already belong to somebody else between pointer refreshes.
// Even for a custom group view, require the handle of the explicitly shown copy.
bool identify(uintptr_t p, bool custom, Focus& id)
{
    if (!p) return false;
    id.actor = p;
    id.load = g_load_over_gen;
    if (!g_cc.open) return custom;  // import and model editors verify their own owner
    if (g_load_screen || g_load_now || g_game_cut) return false;
    const auto& d = g_doll;
    const auto& group = group_pick::g;
    vise::NativeHandle expected{};
    if (custom) {
        if (p != group.shown.ptr || group.load != id.load || group.who_on != g_cc_who ||
            !same_h(group.of,d.h) || !group_pick::usable() || p == real_player_ptr()) return false;
        expected = group.shown.h;
        id.owner = group.shown.owner;
        id.who = group.who_on;
    } else if (group.shown.h.valid() || g_ccam_show) {
        return false;
    } else if (p == cc_doll_ptr()) {
        const auto real = real_player_ptr();
        if (!d.want || d.who != d.want_who || d.veiled || !d.owner || !real || p == real) return false;
        id.owner = d.owner;
        id.who = d.who;
        id.look = d.look;
        id.since = d.at;
        if (g_pe.on) {
            if (g_pe.session <= 0 || !d.model || d.model != g_pe.model || d.who != g_pe.who) return false;
        } else {
            if (!g_subj.on || !g_subj.tick || g_subj.owner != d.owner || g_subj.ptr != p ||
                !same_h(g_subj.h,d.h) || g_subj.who != d.who || d.who != g_cc_who || d.model) return false;
            id.since = g_subj.since;
            id.lead = d.who == PERSCHAR_LUCIA || d.who == PERSCHAR_JASON;
        }
        expected = d.h;
    } else {
        // Direct editing, or waiting for a copy of the played lead. Never
        // substitute the player for a different selection or a missing copy.
        if (g_pe.on || g_subj.on || p != real_player_ptr() || !g_cc_who || g_cc_who != g_who_played ||
            (d.want && (d.model || d.want_who != g_cc_who))) return false;
        expected = real_player_ped();
        id.who = g_cc_who;
    }
    if (!expected.valid() || !gt_ped_live(p) || !same_h(entity_guid(p),expected)) return false;
    id.lo = expected.lo;
    id.hi = expected.hi;
    return true;
}

struct Frame {
    float x, y, z, head, pitch, distance, fov, side, nearClip, farClip;
    void show() const {
        g_cv.tx = x; g_cv.ty = y; g_cv.tz = z;
        g_cv.head = head; g_cv.pitch = pitch; g_cv.dist = distance;
        g_cv.fov = fov; g_cv.side = side; g_cv.nearc = nearClip; g_cv.farc = farClip;
    }
};
Frame read()
{
    return {g_cv.tx,g_cv.ty,g_cv.tz,g_cv.head,g_cv.pitch,g_cv.dist,g_cv.fov,g_cv.side,g_cv.nearc,g_cv.farc};
}
struct Shot {
    int crop = -1;
    Frame before{};
    float turn = 0, zoom = 1;
} shot;
bool active() { return shot.crop >= 0; }
bool drain = false;

void leave(bool restore)
{
    if (!active()) return;
    if (restore) {
        shot.before.show();
        ++g_cv.cut;
    }
    shot = {};
    ++generation;  // a queued shot from before Esc cannot reopen the view
    drain = true;
    g_ccui.portrait.store(false);
}
void lost()
{
    g_cv.on = 0;
    g_cvl.key = 0;
    g_ccam.held = false;
    leave(false);
    focus = {};
}

// Level lens. Measure the span on this skeleton, including the lower foot.
// Allow room above the skull, below the shoes and for perspective at the edges.
template<class Bone>
bool compose(Frame& out, const float* pel, const float* hd, Bone bone)
{
    out = shot.before;
    out.side = 0;
    out.head += shot.turn;
    if (shot.crop != Current) {
        const float span = hd[2] - pel[2];
        if (!(span >= .25f && span <= 1.6f) ||
            std::hypot(hd[0]-pel[0],hd[1]-pel[1]) > span) return false;
        const float crown = hd[2] + .30f * span;
        float bottom = shot.crop == Head ? hd[2] - .55f*span : pel[2] - .12f*span;
        if (shot.crop == Full) {
            float foot[3];
            bool found = false;
            for (const char* name : {"skel_l_foot","skel_r_foot"}) {
                if (!bone(name,foot)) continue;
                const float leg = pel[2] - foot[2];
                if (!(leg > .25f*span && leg < 2.6f*span) ||
                    std::hypot(foot[0]-pel[0],foot[1]-pel[1]) > 2.f*span) return false;
                bottom = std::min(bottom,foot[2] - .20f*span);
                found = true;
            }
            if (!found) bottom = pel[2] - 1.72f*span;
        }
        const float mix = shot.crop == Head ? 0.f : shot.crop == Half ? .45f : .75f;
        out.x = hd[0] + (pel[0]-hd[0])*mix;
        out.y = hd[1] + (pel[1]-hd[1])*mix;
        out.z = (crown+bottom)*.5f;
        out.pitch = 0;
        out.fov = 32.f;
        const float halfHeight = (crown-bottom)*.5f;
        const float halfWidth = (shot.crop == Head ? .38f : .62f)*span;
        const float aspect = std::clamp(g_ccui.aspect.load(),.5f,4.f);
        const float radius = std::max(halfHeight,halfWidth/aspect);
        out.distance = radius / std::tan(out.fov*.008726646f) + .38f*span;
    }
    out.distance = std::clamp(out.distance*shot.zoom,.3f,12.f);
    out.nearClip = .05f;
    out.farClip = out.distance + 3.f;
    return std::isfinite(out.x+out.y+out.z+out.head+out.pitch+out.distance+out.fov);
}

bool ready()
{
    return g_studio && g_cc.page == P_FACE && !g_cc.cmp && !g_ccm.st && !g_npc_browse &&
           g_cv.on && g_ccam.held && focus.lead && !tb_busy() && !vc_held() &&
           !g_doll.mir && g_editor_peds.count(focus.actor);
}

void start(const CcRow& row)
{
    Focus live;
    StSkel s;
    if (active() || row.act != action || row.arg < Head || row.arg > Current || row.transaction != generation ||
        !ready() || !identify(cc_pose_target(),false,live) || same_h(g_doll.h,real_player_ped()) ||
        !st_open(live.actor,s)) {
        g_cc_note = "Wait for the preview.";
        return;
    }
    live.skeleton = s.obj;
    if (live != focus) {
        g_cc_note = "Wait for the preview.";
        return;
    }
    cc_view_touched();
    shot = {row.arg, read()};
}

// Consume only camera controls. The editor keeps its normal input claim so
// neither a screenshot nor returning from it can operate the underlying menu.
void input(const CcPadHit& pad, bool front, CcKey& esc, CcKey& left, CcKey& right, CcKey& up, CcKey& down)
{
    if (!front || cc_key(VK_ESCAPE,esc,false) || pad.b) {
        leave(true);
        return;
    }
    const int horizontal = int(cc_key(VK_RIGHT,right,true) || pad.rt) - int(cc_key(VK_LEFT,left,true) || pad.lf);
    const int vertical = int(cc_key(VK_UP,up,true) || pad.up) - int(cc_key(VK_DOWN,down,true) || pad.dn);
    shot.turn = std::remainder(shot.turn - .08726646f*horizontal - 2.443461f*pad.turn,6.2831853f);
    shot.zoom = std::clamp(shot.zoom*std::pow(.94f,vertical+10.f*pad.zoom),.65f,1.75f);
}
}  // namespace portrait
