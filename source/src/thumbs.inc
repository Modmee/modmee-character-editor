// ui2 build B (12-11, owner: "Real pictures of every piece"): WHEN the card pictures and the portraits are taken.
// thumbcap.cpp takes them (one frame of the game's own window, cropped to a square round the copy, written as
// modmee_thumbs\<female|male|other|portraits>\<key>.png); the editor's painter (shopui.inc su_thumb) shows them.
// Nothing here runs on a timer and nothing is put on again by itself (modmee-intercept-rule): a picture is taken
//  1. when a piece is tried on (or put on) on a wardrobe page and its picture is missing: once the copy wears it and has
//     been ready TB_SETTLE s, if the camera is the piece's own view from the front (the one the bake would use);
//  2. in the bake: a wardrobe page whose pictures are missing runs it once a visit when opened and left alone, and
//     "panel pictures all" runs it over every kind. Each missing piece goes on the copy in turn behind a curtain, its
//     picture is taken, and at the end the exact list that was on goes back in one write (any key, click or Esc stops
//     it; the list goes back the same way);
//  3. portraits: a bake starts with the portrait of the one in the editor when it is missing, a saved character gets
//     its own when it is saved, and the face view (front, ready) takes a missing one.
// TUNING (tqb1): the framing numbers are TB_FRAME and tb_view_for, the readiness waits TB_SETTLE / TB_CAM_SETTLE /
// TB_PIECE_MAX (and tb_ready), all just below.
extern "C" uint32_t mm_tc_ask(HWND hwnd, float cx, float cy, float half, int out, const wchar_t* path);  // thumbcap.cpp
extern "C" int mm_tc_poll(uint32_t id, char* why, int n);
extern "C" void mm_tc_stop();
void tc_stop() { mm_tc_stop(); }

// ================= TUNING: framing and readiness =================
constexpr int TB_SIDE = 192;             // the PNG's side (px); the cards draw it scaled
constexpr double TB_SETTLE = 0.6;        // READINESS: s the copy must stay ready (tb_ready) before the grab - streaming textures
constexpr double TB_CAM_SETTLE = 1.0;    // READINESS: s after the bake moved the camera (it glides, g_ccam_settle)
constexpr double TB_PIECE_MAX = 10.0;    // READINESS: s a piece may take to be ready in the bake before it is skipped (logged)
constexpr double TB_PAGE_REST = 1.2;     // the auto bake: s a page must be open and the copy ready before it starts
constexpr unsigned TB_IDLE_MS = 800;     // the auto bake: ms with no key, click or mouse move before it starts
struct TbBone {
    const char* name;
    float lift;  // metres up from the bone (the face's middle sits above skel_head; the soles below the foot bones)
};
struct TbFrame {
    TbBone b[6];
    float pad;       // the bones' box on screen x pad = the square
    float min_half;  // half the square's side at least this much of the window's height
};
// FRAMING per camera view (cc_cam_view's ids): 0 face, 1 upper body, 2 whole body, 3 legs, 4 feet
const TbFrame TB_FRAME[5] = {
    {{{"skel_head", 0.13f}, {"skel_head", -0.05f}, {"skel_neck1", 0.f}}, 1.9f, 0.08f},
    {{{"skel_head", 0.14f}, {"skel_pelvis", -0.05f}, {"skel_l_upperarm", 0.f}, {"skel_r_upperarm", 0.f}}, 1.10f, 0.14f},
    {{{"skel_head", 0.20f}, {"skel_l_foot", -0.08f}, {"skel_r_foot", -0.08f}, {"skel_pelvis", 0.f}}, 1.06f, 0.22f},
    {{{"skel_pelvis", 0.15f}, {"skel_l_foot", -0.08f}, {"skel_r_foot", -0.08f}, {"skel_l_calf", 0.f}, {"skel_r_calf", 0.f}}, 1.10f, 0.16f},
    {{{"skel_l_calf", 0.f}, {"skel_r_calf", 0.f}, {"skel_l_foot", -0.08f}, {"skel_r_foot", -0.08f}, {"skel_l_toe0", 0.f}, {"skel_r_toe0", 0.f}}, 1.25f, 0.09f},
};
// FRAMING: the view (and side) a piece is taken in - its kind's own view (cc_kind_view), tattoos by their body area
int tb_view_for(int kind, int arg, bool& behind)
{
    behind = false;
    if (kind == 38 && arg >= 0 && arg < static_cast<int>(std::size(wd::PIECES))) {
        const char* a = su_tattoo_area(static_cast<uint16_t>(arg));
        if (a && !strcmp(a, "Face"))
            return 0;
        if (a && !strcmp(a, "Back"))
            return behind = true, 1;
        if (a && (!strcmp(a, "Chest") || !strcmp(a, "Stomach")))
            return 1;
        return 2;  // arms, legs, hands, feet: the whole body
    }
    return cc_kind_view(kind);
}
// READINESS: the copy stands there dressed in what is picked now and its look is through - the loading curtain's own
// signal (ui1.inc su_load_step: the put-on of the current gen done, no look machine at work)
bool tb_ready() { return g_cc.open && su_load_step() == 4 && cc_doll_ptr(); }
// READINESS (tqb1 12-11): the mod's own colour (Any colour, haircol.inc) paints every hairstyle and hair colour the copy
// wears (and beard, eyebrows, chest hair) - a picture then shows that colour, not the piece's (two red "Ash Blonde"
// pictures, 12-11). Those kinds are not taken while it is on; they stay missing and are taken once it is off.
bool tb_own_colour(int kind)
{
    switch (kind) {
    case 31: case 32:
        return g_cc_hair.t[0].on;  // hairstyle, hair colour
    case 33: case 34: case 35: case 41:
        return g_cc_hair.t[1].on;  // beard, beard colour, eyebrows, chest hair
    default:
        return false;
    }
}
// FRAMING (tqb1 12-11): the game's cash readout stays in the window's top right while the editor is open; it was in
// 6 of the first 26 pictures, each one whose square reached past 0.90 of the width and into the top 0.08 of the height.
// A square that reaches into that corner is moved out of it the shorter way: left, or down.
constexpr float TB_HUD_X = 0.89f, TB_HUD_Y = 0.085f;  // the corner's left edge (of the width) and bottom (of the height)
// =================================================================

constexpr uint32_t TB_PK_LUCIA = 0x7CA00001u, TB_PK_JASON = 0x7CA00002u;  // portraits' keys (people: their file key)
uint32_t tb_slot_key(bool jason, int n) { return 0x7CB00000u | (jason ? 0x100u : 0u) | static_cast<uint32_t>(n & 0xFF); }
uint32_t tb_who_key()
{
    if (g_pe.on)
        return g_pe.who;
    return g_cc_who == PERSCHAR_JASON ? TB_PK_JASON : TB_PK_LUCIA;
}
int tb_body() { const int s = wd_body_sex(); return s == 1 || s == 2 ? s : 0; }
std::wstring tb_path(int body, uint32_t key)
{
    wchar_t f[MAX_PATH];
    swprintf(f, MAX_PATH, L"%ls%ls\\%08x.png", g_su_thumb_dir.c_str(), su_tb_folder(body), key);
    return f;
}
// what is known of a picture: 1 on disk, 2 missing, 3 could not be taken this session (stand-in, logged by the painter)
std::unordered_map<uint64_t, int8_t> g_tb_have;
uint32_t g_tb_gen = 1;  // CcView::tgen: a new picture landed - the painter looks for the missing ones again
int tb_have(int body, uint32_t key)
{
    if (!key || g_su_thumb_dir.empty())
        return 1;  // nothing to take
    int8_t& h = g_tb_have[static_cast<uint64_t>(body) << 32 | key];
    if (!h)
        h = GetFileAttributesW(tb_path(body, key).c_str()) != INVALID_FILE_ATTRIBUTES ? 1 : 2;
    return h;
}
void tb_set_have(int body, uint32_t key, int8_t h) { g_tb_have[static_cast<uint64_t>(body) << 32 | key] = h; }

// ---- the copy's bones on the screen: the square to crop (x, y: 0..1 of the window's client area; half: of its height)
bool tb_frame(int view, float& cx, float& cy, float& half, std::string& why)
{
    const TbFrame& F = TB_FRAME[std::clamp(view, 0, 4)];
    const uintptr_t pp = cc_doll_ptr();
    StSkel s;
    if (!pp || !site_ok(S_BONE_ID_TO_IDX) || !site_ok(S_SKEL_WORLD_POS) || !st_open(pp, s))
        return why = "the copy's skeleton could not be read", false;
    vise::NativeCall c1{}, c2{}, c3{};
    c2.push_i32(2);
    if (!call(0x13D4BE90ACAD1FDAULL, c1) || !call(0x7A22D9359FD97A42ULL, c2) || !call(0xE1AF7095FB508868ULL, c3))  // the rendered camera: coord, rot, fov
        return why = "the camera could not be read", false;
    // the same projection as the dots (cg_tick)
    const vise::Vec3 cam = c1.return_vec3(), rot = c2.return_vec3();
    const float fov = c3.return_f32(), aspect = g_ccui.aspect.load();
    const float rk = g_cg_rad ? 1.f : 0.0174532925f, rx = rot.x * rk, rz = rot.z * rk;
    const float f[3] = {-std::sin(rz) * std::cos(rx), std::cos(rz) * std::cos(rx), std::sin(rx)};
    const float r[3] = {std::cos(rz), std::sin(rz), 0.f};
    const float u[3] = {r[1] * f[2] - r[2] * f[1], r[2] * f[0] - r[0] * f[2], r[0] * f[1] - r[1] * f[0]};
    float th = std::tan(std::clamp(fov * g_cg_fovk, 5.f, 150.f) * 0.5f * 0.0174532925f), tw = th * aspect;
    if (g_cg_hfov)
        tw = th, th = tw / aspect;
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    int n = 0;
    for (const TbBone& b : F.b) {
        if (!b.name)
            continue;
        const int bi = un_bone_idx(s.obj, st_bone_id(b.name));
        StV4 w;
        if (bi < 0 || !st_world_pos(s.obj, bi, w) || !std::isfinite(w.x + w.y + w.z))
            continue;
        const float d[3] = {w.x - cam.x, w.y - cam.y, w.z + b.lift - cam.z};
        const float z = d[0] * f[0] + d[1] * f[1] + d[2] * f[2];
        if (!(z > 0.05f))
            continue;
        const float sx = 0.5f + 0.5f * (d[0] * r[0] + d[1] * r[1] + d[2] * r[2]) / (z * tw);
        const float sy = 0.5f - 0.5f * (d[0] * u[0] + d[1] * u[1] + d[2] * u[2]) / (z * th);
        if (!std::isfinite(sx + sy))
            continue;
        x0 = std::min(x0, sx), x1 = std::max(x1, sx), y0 = std::min(y0, sy), y1 = std::max(y1, sy);
        ++n;
    }
    if (n < 2)
        return why = "fewer than 2 of the view's bones are on the screen", false;
    cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f;
    half = std::clamp(std::max((x1 - x0) * aspect, y1 - y0) * 0.5f * F.pad, F.min_half, 0.5f);
    if (aspect > 0.1f && cx + half / aspect > TB_HUD_X && cy - half < TB_HUD_Y) {  // out of the cash readout's corner
        const float left = (cx + half / aspect - TB_HUD_X) * aspect, down = TB_HUD_Y - (cy - half);  // both in heights
        if (left <= down)
            cx = TB_HUD_X - half / aspect;
        else
            cy = TB_HUD_Y + half;
    }
    if (cx < 0.f || cx > 1.f || cy < 0.f || cy > 1.f)
        return why = "the copy is off the screen", false;
    return true;
}
HWND tb_game_wnd()
{
    std::pair<HWND, long> best{nullptr, 0};
    EnumWindows(&cc_enum, reinterpret_cast<LPARAM>(&best));
    return best.first;
}

// ---- one picture at a time
struct TbShot {
    uint32_t ticket = 0, key = 0;
    int body = 0;
    double t = 0;
    std::string what;
} g_tb_shot;
bool tb_shoot(int body, uint32_t key, int view, const std::string& what)
{
    float cx = 0, cy = 0, half = 0;
    std::string why;
    HWND game = nullptr;
    if (!tb_frame(view, cx, cy, half, why) || !(game = tb_game_wnd())) {
        logf("ui2: picture of %s (%08x) not taken - %s", what.c_str(), key, game || !why.empty() ? why.c_str() : "no game window");
        tb_set_have(body, key, 3);
        return false;
    }
    const uint32_t t = mm_tc_ask(game, cx, cy, half, TB_SIDE, tb_path(body, key).c_str());
    if (!t) {
        logf("ui2: picture of %s (%08x) not asked - the taker is busy or stopping", what.c_str(), key);
        return false;
    }
    g_tb_shot = TbShot{t, key, body, g_now, what};
    logf("ui2: taking the picture of %s (%08x, %ls, view %d) - square at %.3f %.3f, half %.3f of the height", what.c_str(), key, su_tb_folder(body), view, cx, cy, half);
    return true;
}
// 0 nothing asked or still on its way, 1 landed, -1 not
int tb_shot_poll()
{
    if (!g_tb_shot.ticket)
        return 0;
    char wb[256] = {};
    const int st = mm_tc_poll(g_tb_shot.ticket, wb, sizeof wb);
    std::string why = wb;
    if (!st) {
        if (g_now - g_tb_shot.t < 6.0)
            return 0;
        why = "no answer in 6 s";
    }
    if (st == 1) {
        tb_set_have(g_tb_shot.body, g_tb_shot.key, 1);
        ++g_tb_gen;
        logf("ui2: picture of %s (%08x) taken in %.2f s (%s)", g_tb_shot.what.c_str(), g_tb_shot.key, g_now - g_tb_shot.t, why.c_str());
    } else {
        tb_set_have(g_tb_shot.body, g_tb_shot.key, 3);
        logf("ui2: picture of %s (%08x) not taken - %s", g_tb_shot.what.c_str(), g_tb_shot.key, why.c_str());
    }
    g_tb_shot = TbShot{};
    return st == 1 ? 1 : -1;
}
bool tb_cam_front(bool behind)
{
    const float d = std::fabs(std::remainder(g_ccam.head - (behind ? 0.f : 180.f), 360.f));
    return d < 25.f;
}

// ---- the bake
struct TbItem {
    int arg = -1;  // the piece's row arg (wd_arg_*); -1: the portrait
    uint32_t key = 0;
    int kind = -1;
    std::string name;
};
struct TbBake {
    bool on = false, all = false;
    std::string kind_name;
    int body = 0, page = 0, kind = -1;
    uint32_t owner = 0;
    bool cross = false, pe = false;
    WearSet saved;           // the exact list before the bake: back in one write at the end
    bool changed = false;    // the list was touched by the bake
    bool pe_dirty = false, subj_changed = false;
    std::string note;
    CcCam cam;               // the camera before the bake
    bool behind = false, cam_moved = false;
    std::vector<TbItem> todo;
    size_t i = 0;
    int phase = 0;           // 0 put the next one on, 1 wait until ready, 2 the picture on its way; 10 take-all: the next kind
    double t = 0, ready_since = -1, cam_at = 0;
    int ok = 0, bad = 0;
    // take-all: every kind of every wardrobe page
    std::vector<std::pair<int, int>> kinds;  // (wardrobe page index, kind)
    size_t ki = 0;
    int page0 = 0, sel0 = 0, top0 = 0;
    std::vector<int> wdsel0;
    std::string search0;
    uint8_t down0[256] = {};  // keys down when it began: they do not stop it until let go
} g_tb;
std::unordered_set<std::string> g_tb_visited;  // pages (page, kind, body, owner) whose bake ran this visit
bool tb_busy() { return g_tb.on; }
// the story character's file gets the list from before the bake (creator.inc su_wear_for_file), never a piece only baked
const WearSet* tb_file_set()
{
    return g_tb.on && g_tb.changed && !g_tb.pe && !g_pe.on && g_tb.owner == g_cc_who && g_tb.cross == g_wear_cross ? &g_tb.saved : nullptr;
}
std::string tb_page_id()
{
    const int k = cc_is_wd(g_cc.page) ? g_wd_sel[cc_wd_index(g_cc.page)] : -1;
    return std::to_string(g_cc.page) + "/" + std::to_string(k) + "/" + std::to_string(tb_body()) + "/" + std::to_string(su_set_owner()) + (g_wear_cross ? "x" : "");
}
// the missing pictures of the page shown (its rows as built for the panel)
std::vector<TbItem> tb_missing(const CcView& v, int body)
{
    std::vector<TbItem> out;
    std::unordered_set<uint32_t> seen;
    int own = 0;
    for (const CcRow& r : v.rows)
        if (r.act == A_WD_PIECE && r.key && wd_arg_ok(r.arg) && tb_have(body, r.key) == 2 && seen.insert(r.key).second) {
            if (tb_own_colour(wd_arg_kind(r.arg))) {
                ++own;
                continue;
            }
            out.push_back({r.arg, r.key, wd_arg_kind(r.arg), r.text + (r.var.empty() ? "" : " " + r.var)});
        }
    if (own)
        logf("ui2: pictures - %d missing ones wait: the mod's own hair colour is on (Any colour), it would show instead of theirs", own);
    return out;
}
void tb_keys_now(uint8_t* d)
{
    for (int k = 1; k < 255; ++k)
        d[k] = (GetAsyncKeyState(k) & 0x8000) ? 1 : 0;
}
// a key or click that was not down when the bake began (those count once they are let go)
bool tb_input()
{
    for (int k = 1; k < 255; ++k) {
        const bool dn = (GetAsyncKeyState(k) & 0x8000) != 0;
        if (g_tb.down0[k]) {
            if (!dn)
                g_tb.down0[k] = 0;
            continue;
        }
        if (dn)
            return true;
    }
    return false;
}
bool tb_same_owner() { return g_tb.pe == g_pe.on && g_tb.owner == su_set_owner() && (g_pe.on || g_tb.cross == g_wear_cross); }
// the end of a bake: the exact list back in one write, the camera and the page as they were
void tb_stop(const char* why)
{
    if (!g_tb.on)
        return;
    g_tb.on = false;
    g_wd_bake_saved = nullptr;  // rv7e (wear_ui.inc): the set from before the bake is the set again (just below)
    g_tb_shot = TbShot{};  // a picture still on its way lands on disk all the same (the next look finds it)
    const bool same = tb_same_owner();
    if (g_tb.changed && same) {
        wd_cur() = g_tb.saved;
        ++g_wd_gen;
        cc_touch();
        if (!g_pe.on)
            g_wd_changed_in_subj = g_tb.subj_changed;  // looked at, given back: no change of the visit
        else
            g_pe.dirty = g_tb.pe_dirty;
    }
    g_cc_note = g_tb.note;
    if (g_tb.cam_moved) {
        g_ccam = g_tb.cam;
        g_ccam_behind = g_tb.behind;
    }
    if (g_tb.all) {
        g_cc.page = g_tb.page0, g_cc.sel = g_tb.sel0, g_cc.top = g_tb.top0;
        for (size_t i = 0; i < g_tb.wdsel0.size() && i < static_cast<size_t>(WD_NPAGES); ++i)
            g_wd_sel[i] = g_tb.wdsel0[i];
        g_cc.search = g_tb.search0;
    }
    ++g_tb_gen;
    logf("ui2: pictures - %s ended (%s): %d taken, %d not, %zu of %zu done%s", g_tb.all ? "take all" : "the page's bake", why, g_tb.ok, g_tb.bad,
         std::min(g_tb.i, g_tb.todo.size()), g_tb.todo.size(), g_tb.changed ? (same ? "; the list that was on is back" : "; another character now - nothing given back") : "");
    g_tb.todo.clear();
    g_tb.kinds.clear();
}
bool tb_begin(bool all, std::vector<TbItem> todo)
{
    if (g_tb.on || !g_cc.open || g_cc.cmp)
        return false;
    su_prev_back("taking pictures");  // a try-on ends first (its list back): the bake starts from what is really on
    TbBake b;
    b.on = true, b.all = all;
    b.body = tb_body(), b.page = g_cc.page, b.kind = cc_is_wd(g_cc.page) ? g_wd_sel[cc_wd_index(g_cc.page)] : -1;
    b.owner = su_set_owner(), b.cross = g_wear_cross, b.pe = g_pe.on;
    b.saved = wd_cur();
    b.pe_dirty = g_pe.dirty, b.subj_changed = g_wd_changed_in_subj;
    b.note = g_cc_note;
    b.cam = g_ccam, b.behind = g_ccam_behind;
    b.page0 = g_cc.page, b.sel0 = g_cc.sel, b.top0 = g_cc.top, b.search0 = g_cc.search;
    for (int i = 0; i < WD_NPAGES; ++i)
        b.wdsel0.push_back(g_wd_sel[i]);
    const uint32_t pk = tb_who_key();
    if (pk && all)
        tb_set_have(SU_TB_PORTRAIT, pk, 2);  // take all: the portrait again (the face may have changed since)
    if (pk && tb_have(SU_TB_PORTRAIT, pk) == 2)  // the portrait first
        b.todo.push_back({-1, pk, -1, "the portrait"});
    for (auto& t : todo)
        b.todo.push_back(std::move(t));
    if (all) {
        for (int i = 0; i < WD_NPAGES; ++i)
            for (int k : wd_page_kinds(i, wd_ui_sex()))
                b.kinds.push_back({i, k});
        b.phase = b.todo.empty() ? 10 : 0;
    }
    tb_keys_now(b.down0);
    b.kind_name = all ? "every kind" : b.kind >= 0 && b.kind < WD_N ? WD_SHORT[b.kind] : "this page";
    g_tb = std::move(b);
    logf("ui2: pictures - %s begins for %s (%ls): %zu to take%s", all ? "take all" : "the page's bake", wd_who().c_str(), su_tb_folder(g_tb.body), g_tb.todo.size(),
         all ? (", then " + std::to_string(g_tb.kinds.size()) + " kinds").c_str() : "");
    return true;
}
// the camera to the view a picture is taken in (the bake only; the end puts the player's view back)
void tb_cam(int view, bool behind)
{
    if (g_ccam.view == view && tb_cam_front(behind) && std::fabs(g_ccam.lift) < 0.01f)
        return;
    cc_cam_view(view);
    if (behind)
        g_ccam.head = 0.f;
    g_tb.cam_moved = true;
    g_tb.cam_at = g_now;
}
void tb_bake_step(const CcView& v)
{
    TbBake& b = g_tb;
    // stop: the editor closed, another character or body, another page (the page's bake), compare, a key or click
    const char* why = !g_cc.open ? "the editor closed" : !tb_same_owner() ? "another character" : tb_body() != b.body ? "another body"
                      : g_cc.cmp                                         ? "compare is on"
                      : !b.all && (g_cc.page != b.page || (cc_is_wd(g_cc.page) && g_wd_sel[cc_wd_index(g_cc.page)] != b.kind)) ? "another page"
                      : tb_input()                                       ? "a key or click"
                                                                         : nullptr;
    if (why) {
        tb_stop(why);
        return;
    }
    if (b.phase == 10) {  // take-all: the next kind on its page (the page is built for it by the next tick)
        if (b.ki >= b.kinds.size()) {
            tb_stop("every kind done");
            return;
        }
        const auto [pi, k] = b.kinds[b.ki++];
        g_cc.page = P_WD - pi;
        g_wd_sel[pi] = k;
        g_cc.sel = 0, g_cc.top = 0;
        g_cc.search.clear();
        b.kind = k;
        b.kind_name = k >= 0 && k < WD_N ? WD_SHORT[k] : "?";
        b.phase = 11, b.t = g_now;
        return;
    }
    if (b.phase == 11) {  // its rows are there: the missing ones
        if (g_now - b.t < 0.3)
            return;
        b.todo = tb_missing(v, b.body);
        b.i = 0;
        b.phase = b.todo.empty() ? 10 : 0;
        if (!b.todo.empty())
            logf("ui2: pictures - take all: %s, %zu to take", b.kind_name.c_str(), b.todo.size());
        return;
    }
    if (b.i >= b.todo.size()) {
        if (b.all) {
            b.phase = 10;
            return;
        }
        tb_stop("all taken");
        return;
    }
    const TbItem& it = b.todo[b.i];
    const bool portrait = it.arg < 0;
    const int body = portrait ? SU_TB_PORTRAIT : b.body;
    bool behind = false;
    const int view = portrait ? 0 : tb_view_for(it.kind, it.arg, behind);
    if (b.phase == 0) {  // on with it: the list from before plus this piece, what is worn over it off
        if (!portrait) {
            WearSet& w = wd_cur();
            if (b.changed)
                w = b.saved;
            const int k = it.kind;
            const bool on_already = (w.has(k) && wd_item_in(w.kinds.at(k), it.key)) || (!w.has(k) && wd_item_in(wd_worn_in(g_wd_seen, k), it.key));
            for (int c : su_covers(k)) {
                const bool worn = w.has(c) ? !w.kinds.at(c).empty() : !wd_worn_in(g_wd_seen, c).empty();
                if (worn && wd_can_none(c))
                    w.kinds[c].clear();
            }
            if (!on_already)
                wd_press(A_WD_PIECE, it.arg, -1);
            ++g_wd_gen;  // (also when only the covers came off, or the list from before went back)
            b.changed = true;
            g_wd_bake_saved = &b.saved;  // rv7e: the close list (wear_ui.inc) takes the list from before the bake meanwhile
        }
        tb_cam(view, behind);
        b.phase = 1, b.t = g_now, b.ready_since = -1;
        return;
    }
    if (b.phase == 1) {
        const bool ready = tb_ready();
        if (!ready)
            b.ready_since = -1;
        else if (b.ready_since < 0)
            b.ready_since = g_now;
        if (ready && !portrait && g_wd_copy_skip.has(it.key)) {
            logf("ui2: picture of %s (%08x) not taken - the copy does not show it", it.name.c_str(), it.key);
            tb_set_have(body, it.key, 3);
            ++b.bad, ++b.i, b.phase = 0;
            return;
        }
        if (g_now - b.t > TB_PIECE_MAX) {
            logf("ui2: picture of %s (%08x) not taken - not ready after %.0f s (step %d)", it.name.c_str(), it.key, TB_PIECE_MAX, su_load_step());
            tb_set_have(body, it.key, 3);
            ++b.bad, ++b.i, b.phase = 0;
            return;
        }
        if (!ready || g_now - b.ready_since < TB_SETTLE || g_now - b.cam_at < TB_CAM_SETTLE)
            return;
        if (tb_shoot(body, it.key, view, portrait ? wd_who() + "'s portrait" : it.name))
            b.phase = 2;
        else
            ++b.bad, ++b.i, b.phase = 0;
        return;
    }
    if (b.phase == 2) {
        const int st = tb_shot_poll();
        if (!st)
            return;
        (st > 0 ? b.ok : b.bad)++;
        ++b.i, b.phase = 0;
    }
}

// ---- outside the bake: a tried-on piece, the face view, and the page's auto bake
struct TbWatch {
    uint32_t key = 0;
    double ready_since = -1;
    int view = -1;
    float head = 0;
} g_tb_w;
std::string g_tb_auto_page;
double g_tb_auto_since = 0;
void tb_watch(const CcView& v)
{
    if (g_tb_shot.ticket) {
        tb_shot_poll();
        return;
    }
    if (!g_cc.open || g_cc.cmp || g_su_thumb_dir.empty()) {
        g_tb_w = TbWatch{};
        return;
    }
    // what to take: the piece tried on or the chosen piece that is on; else, in the face view, the portrait
    int arg = -1;
    if (g_sup.on && g_sup.piece >= 0)
        arg = g_sup.piece;
    else if (v.sel >= 0 && v.sel < static_cast<int>(v.rows.size()) && v.rows[v.sel].act == A_WD_PIECE && v.rows[v.sel].on)
        arg = v.rows[v.sel].arg;
    uint32_t key = 0;
    int body = 0, view = -1;
    bool behind = false;
    std::string what;
    if (arg >= 0 && wd_arg_ok(arg)) {
        const int k = wd_arg_kind(arg);
        const uint32_t h = wd_arg_item(arg).h;
        const WearSet& w = wd_cur();
        if (tb_have(tb_body(), h) == 2 && ((w.has(k) && wd_item_in(w.kinds.at(k), h)) || (!w.has(k) && wd_item_in(wd_worn_in(g_wd_seen, k), h))) && !g_wd_copy_skip.has(h) &&
            !tb_own_colour(k)) {
            key = h, body = tb_body();
            view = tb_view_for(k, arg, behind);
            what = wd_arg_label(arg);
        }
    }
    if (!key && g_ccam.view == 0 && tb_who_key() && tb_have(SU_TB_PORTRAIT, tb_who_key()) == 2)
        key = tb_who_key(), body = SU_TB_PORTRAIT, view = 0, what = wd_who() + "'s portrait";
    // only in the view the bake would use, from the front (or the back for a back tattoo), not zoomed or raised
    if (!key || g_ccam.view != view || !tb_cam_front(behind) || std::fabs(g_ccam.lift) > 0.01f || !tb_ready()) {
        g_tb_w = TbWatch{};
        return;
    }
    if (g_tb_w.key != key || g_tb_w.view != g_ccam.view || std::fabs(g_tb_w.head - g_ccam.head) > 0.5f)  // (a new view: the camera glides there first)
        g_tb_w = TbWatch{key, g_now, g_ccam.view, g_ccam.head};
    if (g_now - g_tb_w.ready_since < TB_SETTLE + 0.3)  // (the camera follows a new view for a moment too)
        return;
    tb_shoot(body, key, view, what);
    g_tb_w = TbWatch{};
}
void tb_auto(const CcView& v)
{
    if (!g_cc.open || !cc_is_wd(g_cc.page) || g_cc.cmp || g_sup.on || g_su_thumb_dir.empty() || g_tb_shot.ticket) {
        g_tb_auto_page.clear();
        return;
    }
    const std::string id = tb_page_id();
    if (g_tb_visited.count(id))
        return;
    if (id != g_tb_auto_page || !tb_ready()) {
        g_tb_auto_page = tb_ready() ? id : std::string();
        g_tb_auto_since = g_now;
        return;
    }
    LASTINPUTINFO li{sizeof li};
    if (g_now - g_tb_auto_since < TB_PAGE_REST || !GetLastInputInfo(&li) || GetTickCount() - li.dwTime < TB_IDLE_MS)
        return;
    g_tb_visited.insert(id);
    auto todo = tb_missing(v, tb_body());
    if (todo.empty())
        return;
    tb_begin(false, std::move(todo));
}

// ---- cc_publish: before su_prev_tick (which does not run while the bake does) and after the rows are built
void tb_init()  // cc_ui_start, before the panel's thread: where the pictures are and the log
{
    if (g_su_thumb_dir.empty())
        g_su_thumb_dir = (g_dir / L"modmee_thumbs").wstring() + L"\\";
    g_su_log = [](const char* s) { logf("%s", s); };
}
void tb_tick(const CcView& v)
{
    if (!g_cc.open)
        g_tb_visited.clear();  // a new visit bakes the pages again (a cancelled one too)
    if (g_tb.on)
        tb_bake_step(v);
    else {
        tb_watch(v);
        tb_auto(v);
    }
}
// the view's picture fields: keys of the Character page's cards, the portraits, each card's state, the curtain
void tb_fill(CcView& v)
{
    const int body = tb_body();
    v.tbody = body;
    v.tgen = g_tb_gen;
    v.who_key = tb_who_key();
    v.load_key = g_sul.on ? (g_sul.slot == 2 ? TB_PK_JASON : g_sul.slot == 1 ? TB_PK_LUCIA : g_pe.who) : 0;
    const bool jason = g_cc_who == PERSCHAR_JASON;
    const bool pending = !g_tb.on && cc_is_wd(g_cc.page) && !g_tb_visited.count(tb_page_id()) && !g_su_thumb_dir.empty() && su_load_step() != 0;  // its bake is coming
    std::unordered_set<uint32_t> todo;
    if (g_tb.on)
        for (size_t i = g_tb.i; i < g_tb.todo.size(); ++i)
            todo.insert(g_tb.todo[i].key);
    for (CcRow& r : v.rows) {
        if (r.kind == 8) {  // the Character page
            if (r.act == A_WHO_CARD)
                r.key = r.arg == 1 ? TB_PK_LUCIA : r.arg == 2 ? TB_PK_JASON : r.arg == 3 && r.on && g_pe.on ? g_pe.who : 0;
            else if (r.act == A_SLOT)
                r.key = tb_slot_key(jason, r.arg);
            continue;
        }
        if (r.act != A_WD_PIECE || !r.key)
            continue;
        const int h = tb_have(body, r.key);
        r.ps = h == 1 ? 0 : h == 3 ? 2 : (todo.count(r.key) || pending || (g_tb_shot.ticket && g_tb_shot.key == r.key)) ? 1 : 2;
    }
    if (g_tb.on) {
        v.bake_n = static_cast<int>(g_tb.todo.size());
        v.bake_i = static_cast<int>(std::min(g_tb.i + 1, g_tb.todo.size()));
        v.bake_kind = g_tb.kind_name;
        v.bake_what = g_tb.i < g_tb.todo.size() ? g_tb.todo[g_tb.i].name : std::string();
        if (g_tb.all && g_tb.todo.empty())
            v.bake_n = 1, v.bake_i = 0, v.bake_what = "looking for missing pictures";
    }
}
std::string tb_sig(const CcView& v)
{
    std::string s = "T" + std::to_string(v.tgen) + "/" + std::to_string(v.tbody) + "/" + std::to_string(v.who_key) + "/" + std::to_string(v.load_key) + "/" +
                    std::to_string(v.bake_i) + "/" + std::to_string(v.bake_n) + v.bake_kind + "|" + v.bake_what + "|";
    for (const CcRow& r : v.rows)
        if (r.ps || r.kind == 8)
            s += std::to_string(r.ps) + ":" + std::to_string(r.key) + ",";
    return s;
}
// a saved character: its portrait (the face view for a moment, behind the curtain - the bake's portrait step)
void tb_after_slot_save(int n)
{
    const uint32_t k = tb_slot_key(g_cc_who == PERSCHAR_JASON, n);
    tb_set_have(SU_TB_PORTRAIT, k, 2);  // (a place used again: the old face goes)
    if (g_tb.on || g_su_thumb_dir.empty() || !tb_ready())
        return;
    if (tb_begin(false, {})) {
        g_tb.todo.insert(g_tb.todo.begin(), TbItem{-1, k, -1, "the saved character's portrait"});
        g_tb.kind_name = "portrait";
        g_tb.page = g_cc.page;
    }
}
