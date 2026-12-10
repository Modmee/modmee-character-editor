// ------------------------------------------------------------------------------------------------
// Modmee face shape. The face skin is not on bones: the game shapes it on the graphics card from the head mesh's own
// positions. So the jaw, chin, cheek, nose and lip sliders reshape the head mesh itself in the game's memory
// (facemesh.inc finds it; Lucia's and Jason's heads), and the game's face animation keeps working on top. The head
// size, eye, ear, teeth and neck sliders move and scale the character's OWN head bones, written on top of the game's
// pose each time the game poses the skeleton (the pose hook). Nobody's look is copied.
//
// ADULTS ONLY, fixed in code: the ranges are small and the head and the eyes can only grow a little
// (FS_HEAD_MAX, FS_EYE_MAX); the mesh sliders move the skin a few millimetres at most; with the size floor of the
// creator (CC_MIN_SIZE) no child-like proportions can be made. Do not widen these or add a switch.
// ------------------------------------------------------------------------------------------------
enum { FS_SW, FS_SU, FS_SF, FS_SA, FS_MS, FS_MU, FS_MF, FS_MB };  // scale side/up/forward/all, move side (mirrored)/up/forward/back
constexpr float FS_HEAD_MAX = 0.10f, FS_EYE_MAX = 0.12f;
// the face skin's shapes (the head mesh): see fs_field
enum { FM_JAW_S, FM_JAW_W, FM_JAW_F, FM_JAW_U, FM_CHIN_S, FM_CHIN_W, FM_CHIN_F, FM_CHIN_U, FM_CHEEK_S, FM_CHEEK_O, FM_CHEEK_U,
       FM_NOSE_W, FM_NOSE_L, FM_NOSE_U, FM_NOSE_B, FM_LIP_F, FM_MOUTH_W };
struct FsCtl {
    const char *key, *label, *sect, *bone[2];
    int kind;  // the bones' move, and for the mesh sliders how the value reads: FS_SW..FS_SA percent, else millimetres
    float lo, hi;
    bool rnd;       // "Surprise me" moves it
    int mesh = -1;  // >= 0: a shape of the face skin (FM_*), no bones
};
const FsCtl FS_CTLS[] = {
    {"head_w", "Head width", "Head", {"bm_head", nullptr}, FS_SW, -0.15f, FS_HEAD_MAX, true},
    {"head_h", "Head height", "Head", {"bm_head", nullptr}, FS_SU, -0.15f, FS_HEAD_MAX, true},
    {"head_d", "Head depth", "Head", {"bm_head", nullptr}, FS_SF, -0.15f, FS_HEAD_MAX, true},
    {"jaw_s", "Jaw size", "Jaw and chin", {nullptr, nullptr}, FS_SA, -0.12f, 0.12f, true, FM_JAW_S},
    {"jaw_wm", "Jaw width", "Jaw and chin", {nullptr, nullptr}, FS_MS, -0.010f, 0.012f, true, FM_JAW_W},  // not "jaw_w": that was a bone scale
    {"jaw_f", "Jaw forward", "Jaw and chin", {nullptr, nullptr}, FS_MF, -0.008f, 0.008f, true, FM_JAW_F},
    {"jaw_u", "Jaw length", "Jaw and chin", {nullptr, nullptr}, FS_MU, -0.008f, 0.008f, true, FM_JAW_U},
    {"chin_s", "Chin size", "Jaw and chin", {nullptr, nullptr}, FS_SA, -0.30f, 0.30f, true, FM_CHIN_S},
    {"chin_w", "Chin width", "Jaw and chin", {nullptr, nullptr}, FS_SW, -0.30f, 0.30f, true, FM_CHIN_W},
    {"chin_f", "Chin forward", "Jaw and chin", {nullptr, nullptr}, FS_MF, -0.010f, 0.010f, true, FM_CHIN_F},
    {"chin_u", "Chin height", "Jaw and chin", {nullptr, nullptr}, FS_MU, -0.008f, 0.008f, true, FM_CHIN_U},
    {"cheek_s", "Cheek fullness", "Cheeks", {nullptr, nullptr}, FS_SA, -0.30f, 0.30f, true, FM_CHEEK_S},
    {"cheek_o", "Cheekbones out", "Cheeks", {nullptr, nullptr}, FS_MS, -0.008f, 0.010f, true, FM_CHEEK_O},
    {"cheek_u", "Cheekbone height", "Cheeks", {nullptr, nullptr}, FS_MU, -0.006f, 0.006f, true, FM_CHEEK_U},
    {"nose_w", "Nose width", "Nose", {nullptr, nullptr}, FS_SW, -0.30f, 0.30f, true, FM_NOSE_W},
    {"nose_l", "Nose length (shorter)", "Nose", {nullptr, nullptr}, FS_MF, -0.006f, 0.f, true, FM_NOSE_L},
    {"nose_u", "Nose tip height", "Nose", {nullptr, nullptr}, FS_MU, -0.005f, 0.005f, true, FM_NOSE_U},
    {"nose_b", "Nose bridge", "Nose", {nullptr, nullptr}, FS_MF, -0.005f, 0.005f, true, FM_NOSE_B},
    {"lip_f", "Lip fullness", "Lips", {nullptr, nullptr}, FS_SA, -0.30f, 0.30f, true, FM_LIP_F},
    {"mouth_w", "Mouth width", "Lips", {nullptr, nullptr}, FS_SW, -0.25f, 0.25f, true, FM_MOUTH_W},
    {"eye_s", "Eye size", "Eyes", {"fb_l_eyeball", "fb_r_eyeball"}, FS_SA, -0.12f, FS_EYE_MAX, true},
    {"eye_o", "Eyes apart", "Eyes", {"fb_l_eyeball", "fb_r_eyeball"}, FS_MS, -0.004f, 0.004f, true},
    {"eye_u", "Eye height", "Eyes", {"fb_l_eyeball", "fb_r_eyeball"}, FS_MU, -0.004f, 0.004f, true},
    {"eye_f", "Eye depth", "Eyes", {"fb_l_eyeball", "fb_r_eyeball"}, FS_MF, -0.004f, 0.004f, true},
    {"iris_s", "Iris size", "Eyes", {"fb_l_iris", "fb_r_iris"}, FS_SA, -0.25f, 0.25f, false},
    {"pupil_s", "Pupil size", "Eyes", {"fb_l_pupil", "fb_r_pupil"}, FS_SA, -0.50f, 0.80f, false},
    {"ear_s", "Ear size", "Ears", {"earrig_l_canal", "earrig_r_canal"}, FS_SA, -0.25f, 0.30f, true},
    {"ear_o", "Ears out", "Ears", {"earrig_l_canal", "earrig_r_canal"}, FS_MS, -0.008f, 0.008f, true},
    {"ear_u", "Ear height", "Ears", {"earrig_l_canal", "earrig_r_canal"}, FS_MU, -0.008f, 0.008f, true},
    {"ear_lobe", "Earlobe size", "Ears", {"earrig_l_lobe", "earrig_r_lobe"}, FS_SA, -0.40f, 0.60f, true},
    {"ear_top_u", "Ear tips: height", "Ears", {"earrig_l_top", "earrig_r_top"}, FS_MU, -0.006f, 0.008f, true},
    {"ear_top_o", "Ear tips: out", "Ears", {"earrig_l_top", "earrig_r_top"}, FS_MS, -0.006f, 0.008f, true},
    {"teeth_s", "Teeth size", "Teeth", {"fb_teeth_root_top", "fb_teeth_root_bot"}, FS_SA, -0.12f, 0.15f, false},
    {"occ", "Back of the head", "Head and neck", {"bm_occipitalis", nullptr}, FS_MB, -0.010f, 0.012f, true},
    {"throat", "Throat (Adam's apple)", "Head and neck", {"bm_throat2", nullptr}, FS_MF, -0.008f, 0.010f, true},
    {"neck_w", "Neck sides", "Head and neck", {"bm_l_mastoid2", "bm_r_mastoid2"}, FS_MS, -0.008f, 0.010f, true},
};
constexpr int FS_N = static_cast<int>(std::size(FS_CTLS));
float g_fs_v[FS_N] = {};
bool g_fs_dirty = true;

struct FsEnt {
    int slot = -1, bone = -1;
    float t[3] = {0, 0, 0}, s[3] = {1, 1, 1};
    float lt[3] = {}, bt[3] = {}, ls[3] = {}, bs[3] = {1, 1, 1};
    bool seen = false;
};
constexpr int FS_MAX_ENT = 40;
struct FsSet {
    uintptr_t skel = 0;
    int n = 0, slots = 0;
    FsEnt e[FS_MAX_ENT];
};
FsSet g_fs_sets[2];
std::atomic<FsSet*> g_fs_live{nullptr};
std::atomic<uint32_t> g_fs_hits{0};
// raw test entry ("sculpt raw <bone> <kind 0..6> <value>"): one more bone by name
std::string g_fs_raw_bone;
int g_fs_raw_kind = 0;
float g_fs_raw_v = 0;

// Called by the pose hook on whatever thread posed this skeleton.
void fs_pose(uintptr_t skel)
{
    FsSet* S = g_fs_live.load(std::memory_order_acquire);
    if (!S || S->skel != skel)
        return;
    const uintptr_t buf = *reinterpret_cast<uintptr_t*>(skel);
    const int n = *reinterpret_cast<int32_t*>(skel + 0x1D8);
    if (!buf || n != S->slots)
        return;
    for (int i = 0; i < S->n; ++i) {
        FsEnt& e = S->e[i];
        if (e.slot < 0 || e.slot >= n)
            continue;
        float* d = reinterpret_cast<float*>(buf + static_cast<size_t>(e.slot) * 48);
        if (!e.seen || d[4] != e.lt[0] || d[5] != e.lt[1] || d[6] != e.lt[2])  // the game wrote its own again: that is the base
            e.bt[0] = d[4], e.bt[1] = d[5], e.bt[2] = d[6];
        if (!e.seen || d[8] != e.ls[0] || d[9] != e.ls[1] || d[10] != e.ls[2])
            e.bs[0] = d[8], e.bs[1] = d[9], e.bs[2] = d[10];
        const float nt[3] = {e.bt[0] + e.t[0], e.bt[1] + e.t[1], e.bt[2] + e.t[2]};
        const float ns[3] = {e.bs[0] * e.s[0], e.bs[1] * e.s[1], e.bs[2] * e.s[2]};
        if (!std::isfinite(nt[0] + nt[1] + nt[2] + ns[0] + ns[1] + ns[2]))
            continue;
        d[4] = nt[0], d[5] = nt[1], d[6] = nt[2];
        d[8] = ns[0], d[9] = ns[1], d[10] = ns[2];
        memcpy(e.lt, nt, 12), memcpy(e.ls, ns, 12);
        e.seen = true;
    }
    reinterpret_cast<void (*)(uintptr_t)>(g_base + S_SKEL_UPDATE.rva)(skel);
    g_fs_hits.fetch_add(1, std::memory_order_relaxed);
}

// ---- the face skin: the head mesh (facemesh.inc) ----
float fs_ss(float e0, float e1, float x)  // smoothstep; e0 > e1 runs the other way
{
    float t = (x - e0) / (e1 - e0);
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    return t * t * (3 - 2 * t);
}
struct FsLm {
    float tipY = 0, tipZ = 0, mZ = 0, mouthZ = 0, pogZ = 0, subZ = 0;
};
// Landmarks from the head's own shape: the nose tip is the most forward point, the chin's lowest front point on the
// middle line below it (menton); mouth, chin point and the base of the nose lie at fixed parts of that height.
bool fs_landmarks(const FmHead& h, FsLm& m)
{
    if (h.n < 1000 || h.P.size() != size_t(h.n) * 3)
        return false;
    uint32_t t = 0;
    for (uint32_t i = 1; i < h.n; ++i)
        if (h.P[3 * i + 1] < h.P[3 * t + 1])
            t = i;
    m.tipY = static_cast<float>(h.P[3 * t + 1]), m.tipZ = static_cast<float>(h.P[3 * t + 2]);
    float mZ = 1e9f;
    for (uint32_t i = 0; i < h.n; ++i) {
        const float x = static_cast<float>(h.P[3 * i]), y = static_cast<float>(h.P[3 * i + 1]), z = static_cast<float>(h.P[3 * i + 2]);
        if (std::fabs(x) < 0.006f && y < m.tipY + 0.035f && z < m.tipZ && z < mZ)
            mZ = z;
    }
    const float L = m.tipZ - mZ;
    if (!(L > 0.05f && L < 0.13f))
        return false;
    m.mZ = mZ, m.mouthZ = m.tipZ - 0.43f * L, m.pogZ = m.tipZ - 0.80f * L, m.subZ = m.tipZ - 0.21f * L;
    return true;
}
// How far one vertex (model X, Y, Z; the face looks to -Y) moves for one shape at value v. Kept the same as
// facemesh/tools/fields.py, where the shapes were checked on both heads.
void fs_field(int f, float v, const float* p, const FsLm& m, float* d)
{
    const float X = p[0], Y = p[1], Z = p[2];
    const float ax = std::fabs(X), sx = X < 0 ? -1.f : X > 0 ? 1.f : 0.f, ry = Y - m.tipY;
    const float jy = 1 - fs_ss(0.104f, 0.144f, ry);
    auto jz = [&] { return fs_ss(m.mZ - 0.03f, m.mZ, Z) * (1 - fs_ss(m.mouthZ - 0.005f, m.mouthZ + 0.03f, Z)); };
    auto chin = [&] {
        return fs_ss(m.mZ - 0.03f, m.mZ - 0.005f, Z) * (1 - fs_ss(m.pogZ + 0.004f, m.mouthZ - 0.007f, Z)) * (1 - fs_ss(0.022f, 0.04f, ax)) * (1 - fs_ss(0.06f, 0.09f, ry));
    };
    auto zyg = [&] {
        return fs_ss(m.tipZ - 0.015f, m.tipZ, Z) * (1 - fs_ss(m.tipZ + 0.012f, m.tipZ + 0.024f, Z)) * fs_ss(0.035f, 0.055f, ax) * (1 - fs_ss(0.09f, 0.12f, ry));
    };
    auto tip = [&] {
        const float r = std::sqrt(X * X + (Z - m.tipZ) * (Z - m.tipZ));
        return (1 - fs_ss(0.006f, 0.026f, r)) * (1 - fs_ss(0.012f, 0.03f, ry));
    };
    switch (f) {
    case FM_JAW_W:
        d[0] += sx * v * jz() * jy * fs_ss(0.015f, 0.05f, ax);
        break;
    case FM_JAW_F:
        d[1] += -v * fs_ss(m.mZ - 0.03f, m.mZ, Z) * (1 - fs_ss(m.subZ - 0.008f, m.subZ + 0.012f, Z)) * jy;
        break;
    case FM_JAW_U:
        d[2] += -v * (1 - fs_ss(m.mZ + 0.005f, m.mouthZ - 0.004f, Z)) * fs_ss(m.mZ - 0.035f, m.mZ - 0.005f, Z) * jy;
        break;
    case FM_JAW_S: {
        const float w = v * jz() * jy;
        d[0] += w * X, d[1] += w * (Y - (m.tipY + 0.06f)), d[2] += w * (Z - m.mouthZ);
        break;
    }
    case FM_CHIN_S: {
        const float w = v * chin();
        d[0] += w * X, d[1] += w * (Y - (m.tipY + 0.035f)), d[2] += w * (Z - m.pogZ);
        break;
    }
    case FM_CHIN_W:
        d[0] += X * v * chin();
        break;
    case FM_CHIN_F:
        d[1] += -v * chin();
        break;
    case FM_CHIN_U:
        d[2] += v * chin();
        break;
    case FM_CHEEK_S: {
        const float w = fs_ss(m.mouthZ - 0.02f, m.mouthZ, Z) * (1 - fs_ss(m.tipZ + 0.005f, m.tipZ + 0.02f, Z)) * fs_ss(0.024f, 0.04f, ax) *
                        (1 - fs_ss(0.066f, 0.08f, ax)) * (1 - fs_ss(0.08f, 0.11f, ry));
        d[0] += sx * 0.75f * 0.02f * v * w, d[1] += -0.66f * 0.02f * v * w;
        break;
    }
    case FM_CHEEK_O:
        d[0] += sx * v * zyg();
        break;
    case FM_CHEEK_U:
        d[2] += v * zyg();
        break;
    case FM_NOSE_W:
        d[0] += X * v * fs_ss(m.subZ - 0.006f, m.subZ, Z) * (1 - fs_ss(m.tipZ + 0.004f, m.tipZ + 0.016f, Z)) * (1 - fs_ss(0.018f, 0.03f, ax)) *
                (1 - fs_ss(0.025f, 0.045f, ry));
        break;
    case FM_NOSE_L:
        d[1] += -v * tip();
        break;
    case FM_NOSE_U:
        d[2] += v * tip();
        break;
    case FM_NOSE_B:
        d[1] += -v * fs_ss(m.tipZ + 0.006f, m.tipZ + 0.014f, Z) * (1 - fs_ss(m.tipZ + 0.026f, m.tipZ + 0.034f, Z)) * (1 - fs_ss(0.006f, 0.012f, ax)) *
                (1 - fs_ss(0.025f, 0.035f, ry));
        break;
    case FM_LIP_F: {
        const float w = fs_ss(m.mouthZ - 0.018f, m.mouthZ - 0.010f, Z) * (1 - fs_ss(m.mouthZ + 0.008f, m.mouthZ + 0.016f, Z)) * (1 - fs_ss(0.018f, 0.028f, ax)) *
                        (1 - fs_ss(0.015f, 0.03f, ry));
        const float dz = Z - m.mouthZ;
        d[1] += -v * 0.012f * w;
        d[2] += (dz < 0 ? -1.f : dz > 0 ? 1.f : 0.f) * v * 0.008f * w * fs_ss(0.002f, 0.006f, std::fabs(dz));  // the lips' line stays shut
        break;
    }
    case FM_MOUTH_W:
        d[0] += X * v * fs_ss(m.mouthZ - 0.02f, m.mouthZ - 0.01f, Z) * (1 - fs_ss(m.mouthZ + 0.01f, m.mouthZ + 0.02f, Z)) * (1 - fs_ss(0.032f, 0.045f, ax)) *
                (1 - fs_ss(0.03f, 0.05f, ry));
        break;
    }
}
bool fs_mesh_any()
{
    for (int c = 0; c < FS_N; ++c)
        if (FS_CTLS[c].mesh >= 0 && g_fs_v[c] != 0)
            return true;
    return false;
}
// The head of whose choices are loaded (creator.inc): 0 Lucia, 1 Jason, -1 nobody with such a head.
int fs_mesh_who();
bool bs_game_switching();  // bodyswap.inc
// Puts the mesh sliders' shape into that head; checks every second that it is still in (the game may load the head again).
void fs_mesh_tick()
{
    static double next_check = 0, next_find = 0, next_say = 0;
    static int puts_back = 0;
    fm_tick();  // a finished search: which head is whose
    // 12-10: the game crashed twice as it switched Lucia -> Jason. A switch (and a load) unloads and moves the
    // protagonists' heads, and the new character's shape was written at once into the head found before the switch -
    // memory the game was already using for something else. So: nothing is written while a switch or a load runs, nor
    // for 8 s after the played character changed or the mod's ticks stopped (a load, the pause menu); then the heads
    // are searched again, and only after that search is a head written to. Each write also checks the head first.
    {
        static uint32_t who_seen = 0;
        static double last_tick = 0, quiet_until = 0;
        static int refind = 0;  // 1: a search has to start, 2: that search runs
        const bool gap = last_tick > 0 && g_now - last_tick > 1.0;
        last_tick = g_now;
        const bool switching = g_load_now || bs_game_switching();
        if (switching || gap || g_who_played != who_seen) {
            if (g_now >= quiet_until && (g_fmh[0].at || g_fmh[1].at))
                logf("face mesh: %s - the heads are left alone until 8 s after it, then looked for again",
                     switching ? "the game switches the played character or loads" : gap ? "the mod's ticks stopped (a load or a pause)"
                                                                                  : "the played character changed");
            who_seen = g_who_played;
            quiet_until = g_now + 8.0;
            refind = 1;
        }
        if (g_now < quiet_until)
            return;
        if (refind == 1) {
            if (g_fmf.state.load() == 0) {  // an older search ends first (fm_tick takes it)
                fm_find_start(false);
                refind = 2;
            }
            return;
        }
        if (refind == 2) {
            if (g_fmf.state.load() != 0)
                return;  // ours runs, or fm_tick takes it at the next tick
            refind = 0;
        }
    }
    const int w = fs_mesh_who();
    std::vector<float> want;
    for (int c = 0; c < FS_N; ++c)
        if (FS_CTLS[c].mesh >= 0)
            want.push_back(std::clamp(g_fs_v[c], FS_CTLS[c].lo, FS_CTLS[c].hi));
    const bool any = fs_mesh_any();
    if (w < 0)
        return;
    const bool check = g_now >= next_check;
    if (check)
        next_check = g_now + 1.0;
    if (check && !g_fm_blobs.empty()) {
        // whose head: the one the body in the editor (or the played body) wears, found from that body
        const uintptr_t at = fm_ped_head(player_ptr());
        static uintptr_t said_none = 1;
        if (!at && any && said_none != player_ptr()) {
            said_none = player_ptr();
            logf("face mesh: the body %s shows wears no head of the kind the jaw, chin, cheek, nose and lip sliders can shape (%zu such heads in memory) - those sliders rest", FM_WHO[w],
                 g_fm_blobs.size());
        }
        fm_head_route(w, at);
    }
    FmHead& h = g_fmh[w];
    if (!h.at) {
        if (any && g_now >= next_find) {  // not found yet (or the game loaded it somewhere else): look again, at most every 10 s
            next_find = g_now + 10.0;
            fm_find_start(false);
        }
        return;
    }
    if (check && !fm_head_there(h)) {
        logf("face mesh: %s's head is gone from %p (the game unloaded it) - looking for it again", FM_WHO[w], reinterpret_cast<void*>(h.at));
        h = FmHead{};
        next_find = 0;
        return;
    }
    const size_t bytes = size_t(h.n) * 8;
    if (check && (h.mine || !h.applied.empty())) {  // still what we left there?
        std::vector<uint64_t> now(h.n);
        if (fm_read(h.at + 0x80, now.data(), bytes)) {
            const std::vector<uint64_t>& expect = h.mine ? h.cur : h.orig;
            if (memcmp(now.data(), expect.data(), bytes) != 0) {
                if (h.mine && !memcmp(now.data(), h.orig.data(), bytes))
                    ++puts_back;  // the game put its own back: ours goes in again below
                else {           // other words: the game loaded the head again, maybe changed. That is its own now.
                    h.orig = now;
                    fm_decode_all(h);
                    logf("face mesh: %s's head has new words from the game - taken as its own", FM_WHO[w]);
                }
                h.mine = false;
                h.applied.clear();
            }
        }
    }
    if (puts_back && g_now >= next_say) {
        next_say = g_now + 30.0;
        logf("face mesh: the game put %s's own head back %d times (put on again each time)", FM_WHO[w], puts_back);
        puts_back = 0;
    }
    if (want == h.applied)
        return;
    if (!fm_head_there(h)) {  // right before a write: still the same head there
        logf("face mesh: %s's head is gone from %p (the game unloaded it) - nothing written, looking for it again", FM_WHO[w], reinterpret_cast<void*>(h.at));
        h = FmHead{};
        next_find = 0;
        return;
    }
    if (fm_ped_head(player_ptr()) != h.at)
        return;  // the body does not wear this head at this moment (a look just changed): the next look at it sorts it out
    if (!fm_holds(h, h.mine ? h.cur : h.orig)) {  // not exactly what was left there: never written over (looked at again)
        logf("face mesh: the head %s shows (%p) does not hold what was left in it - nothing written, taken anew", FM_WHO[w], reinterpret_cast<void*>(h.at));
        g_fm_ours.erase(h.at);
        h = FmHead{};
        return;
    }
    if (!any) {  // all at the start: the game's own words, exactly
        if (h.mine && fm_write(h.at + 0x80, reinterpret_cast<const uint8_t*>(h.orig.data()), bytes))
            logf("face mesh: %s's face is back as the game made it", FM_WHO[w]);
        g_fm_ours.erase(h.at);
        h.mine = false;
        h.cur.clear();
        h.applied = want;
        return;
    }
    FsLm m;
    if (!fs_landmarks(h, m)) {
        if (h.applied.empty() || h.applied.size() != want.size())
            logf("face mesh: %s's head does not have the expected face shape - nothing changed", FM_WHO[w]);
        h.applied = want;
        return;
    }
    std::vector<uint64_t> out(h.orig);
    uint32_t moved = 0;
    float most = 0;
    for (uint32_t i = 0; i < h.n; ++i) {
        const float p[3] = {static_cast<float>(h.P[3 * i]), static_cast<float>(h.P[3 * i + 1]), static_cast<float>(h.P[3 * i + 2])};
        float d[3] = {0, 0, 0};
        size_t k = 0;
        for (int c = 0; c < FS_N; ++c)
            if (FS_CTLS[c].mesh >= 0) {
                if (want[k] != 0)
                    fs_field(FS_CTLS[c].mesh, want[k], p, m, d);
                ++k;
            }
        const float len = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        if (!(len > 1e-6f) || !std::isfinite(len))
            continue;  // untouched: the game's own word
        out[i] = fm_encode(h, h.P[3 * i] + d[0], h.P[3 * i + 1] + d[1], h.P[3 * i + 2] + d[2]);
        ++moved;
        most = std::max(most, len);
    }
    if (!fm_write(h.at + 0x80, reinterpret_cast<const uint8_t*>(out.data()), bytes)) {
        logf("face mesh: writing %s's head faulted - left alone", FM_WHO[w]);
        h = FmHead{};
        return;
    }
    h.cur = std::move(out);
    h.mine = true;
    h.applied = want;
    g_fm_ours[h.at] = FmOurs{h.orig, h.cur};
    static double next_log = 0;
    if (g_now >= next_log) {
        next_log = g_now + 2.0;
        logf("face mesh: %s's face reshaped - %u of %u vertices moved, at most %.1f mm", FM_WHO[w], moved, h.n, most * 1000.f);
    }
}
bool fs_any()  // a bone slider is off its start
{
    for (int c = 0; c < FS_N; ++c)
        if (FS_CTLS[c].mesh < 0 && g_fs_v[c] != 0)
            return true;
    return !g_fs_raw_bone.empty() && g_fs_raw_v != 0;
}
int fs_parent(const StSkel& s, int i)
{
    int16_t parent = -1;
    if (i < static_cast<int>(s.n0)) {
        uintptr_t sd = 0, par0 = 0;
        if (rd(s.obj + 0x18, sd) && sd > 0x10000 && rd(sd + 0x40, par0) && par0 > 0x10000)
            rd(par0 + size_t(i) * 2, parent);
    } else {
        uintptr_t par1 = 0;
        if (rd(s.obj + 0x198, par1) && par1 > 0x10000)
            rd(par1 + size_t(i - s.n0) * 2, parent);
    }
    return parent;
}
double g_fs_proof_at = 0;
uint32_t g_fs_proof_hits = 0;
// (Re)binds the offsets to the played character's skeleton. Game thread.
void fs_bind(bool say)
{
    StSkel s;
    const uintptr_t pp = player_ptr();
    if (!pp || !site_ok(S_BONE_ID_TO_IDX) || !site_ok(S_SKEL_WORLD_POS) || !site_ok(S_SKEL_WORLD_ROT) || !st_open(pp, s))
        return;
    auto idx = [&](const char* n) { return un_bone_idx(s.obj, st_bone_id(n)); };
    auto pos = [&](int b, float* o) {
        StV4 p;
        if (b < 0 || !st_world_pos(s.obj, b, p) || !std::isfinite(p.x + p.y + p.z))
            return false;
        o[0] = p.x, o[1] = p.y, o[2] = p.z;
        return true;
    };
    auto rot = [&](int b, float* q) {
        StV4 p;
        if (b < 0 || !st_world_rot(s.obj, b, p) || !std::isfinite(p.x + p.y + p.z + p.w))
            return false;
        q[0] = p.x, q[1] = p.y, q[2] = p.z, q[3] = p.w;
        return true;
    };
    // the head's own directions in the world right now: side (to her left), up, forward
    float el[3], er[3], hd[3], nk[3];
    if (!pos(idx("fb_l_eyeball"), el) || !pos(idx("fb_r_eyeball"), er) || !pos(idx("skel_head"), hd) || !pos(idx("skel_neck1"), nk)) {
        if (say)
            logf("face shape: this body has no eye, head or neck bones to steer by - nothing applied");
        return;
    }
    auto norm = [](float* v) {
        const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        if (!(l > 1e-6f))
            return false;
        v[0] /= l, v[1] /= l, v[2] /= l;
        return true;
    };
    float side[3] = {el[0] - er[0], el[1] - er[1], el[2] - er[2]}, up[3] = {hd[0] - nk[0], hd[1] - nk[1], hd[2] - nk[2]};
    if (!norm(side))
        return;
    const float du = up[0] * side[0] + up[1] * side[1] + up[2] * side[2];
    for (int i = 0; i < 3; ++i)
        up[i] -= side[i] * du;
    if (!norm(up))
        return;
    float fwd[3] = {side[1] * up[2] - side[2] * up[1], side[2] * up[0] - side[0] * up[2], side[0] * up[1] - side[1] * up[0]};
    const float em[3] = {(el[0] + er[0]) / 2 - hd[0], (el[1] + er[1]) / 2 - hd[1], (el[2] + er[2]) / 2 - hd[2]};
    if (fwd[0] * em[0] + fwd[1] * em[1] + fwd[2] * em[2] < 0)
        fwd[0] = -fwd[0], fwd[1] = -fwd[1], fwd[2] = -fwd[2];
    const float* DIR[3] = {side, up, fwd};

    FsSet* live = g_fs_live.load();
    FsSet* S = live == &g_fs_sets[0] ? &g_fs_sets[1] : &g_fs_sets[0];
    *S = {};
    S->skel = s.obj, S->slots = s.n;
    int missing = 0;
    auto entry = [&](const char* bone) -> FsEnt* {
        const int b = idx(bone);
        int16_t slot = -1;
        if (b < 0 || b >= static_cast<int>(s.count) || !rd(s.slot_tab() + size_t(b) * 2, slot) || slot < 0 || slot >= s.n)
            return nullptr;
        for (int i = 0; i < S->n; ++i)
            if (S->e[i].slot == slot)
                return &S->e[i];
        if (S->n >= FS_MAX_ENT)
            return nullptr;
        FsEnt& e = S->e[S->n++];
        e.slot = slot, e.bone = b;
        if (live && live->skel == S->skel)  // keep what is known about the game's own values
            for (int i = 0; i < live->n; ++i)
                if (live->e[i].slot == slot && live->e[i].seen) {
                    memcpy(e.lt, live->e[i].lt, 12), memcpy(e.bt, live->e[i].bt, 12);
                    memcpy(e.ls, live->e[i].ls, 12), memcpy(e.bs, live->e[i].bs, 12);
                    e.seen = true;
                }
        return &e;
    };
    auto add = [&](const char* bone, int kind, float v, bool right) {
        FsEnt* e = entry(bone);
        if (!e) {
            ++missing;
            return;
        }
        if (v == 0)
            return;
        if (kind == FS_SA) {
            for (int i = 0; i < 3; ++i)
                e->s[i] *= 1.f + v;
        } else if (kind <= FS_SF) {
            float q[4];
            if (!rot(e->bone, q))
                return;
            const float* want = DIR[kind];
            int best = 0;
            float bd = -1;
            for (int a = 0; a < 3; ++a) {
                const float ax[3] = {a == 0 ? 1.f : 0.f, a == 1 ? 1.f : 0.f, a == 2 ? 1.f : 0.f};
                float w[3];
                st_qrot(q, ax, w);
                const float d = std::fabs(w[0] * want[0] + w[1] * want[1] + w[2] * want[2]);
                if (d > bd)
                    bd = d, best = a;
            }
            e->s[best] *= 1.f + v;
        } else {
            const int pa = fs_parent(s, e->bone);
            float q[4];
            if (!rot(pa, q))
                return;
            const float* want = DIR[kind == FS_MB ? 2 : kind - FS_MS];
            const float sg = (kind == FS_MS && right) || kind == FS_MB ? -1.f : 1.f;
            const float wv[3] = {want[0] * v * sg, want[1] * v * sg, want[2] * v * sg};
            const float qc[4] = {-q[0], -q[1], -q[2], q[3]};
            float lv[3];
            st_qrot(qc, wv, lv);
            if (!std::isfinite(lv[0] + lv[1] + lv[2]))
                return;
            for (int i = 0; i < 3; ++i)
                e->t[i] += lv[i];
        }
    };
    for (int c = 0; c < FS_N; ++c)
        for (int k = 0; k < 2; ++k)
            if (FS_CTLS[c].bone[k])
                add(FS_CTLS[c].bone[k], FS_CTLS[c].kind, std::clamp(g_fs_v[c], FS_CTLS[c].lo, FS_CTLS[c].hi), k == 1);
    if (!g_fs_raw_bone.empty())
        add(g_fs_raw_bone.c_str(), std::clamp(g_fs_raw_kind, 0, 7), std::clamp(g_fs_raw_v, -0.5f, 0.5f), false);
    g_fs_live.store(S, std::memory_order_release);
    if (const std::string why = st_hook_install(); !why.empty()) {
        if (say)
            logf("face shape: cannot be applied - %s", why.c_str());
        return;
    }
    st_hook_attach();
    if (say) {
        logf("face shape: bound to skeleton %p - %d head bones steered, %d of the list not on this body", reinterpret_cast<void*>(s.obj), S->n, missing);
        g_fs_proof_at = g_now + 1.0;
        g_fs_proof_hits = g_fs_hits.load();
    }
}
void fs_tick()
{
    if (g_bs_on)
        return;  // bodyswap.inc: the played one is on another body
    if (g_subj.on && g_subj.cross) {  // the editor's stand-in is the body of the look's own person: her face is not his to shape
        if (g_fs_live.load()) {
            g_fs_live.store(nullptr, std::memory_order_release);  // the game writes its own values again on the next pose
            g_fs_dirty = true;                                    // bound again once his own body is the one worked on
        }
        return;
    }
    fs_mesh_tick();
    static uintptr_t last_skel = 0;
    static double next_look = 0;
    FsSet* live = g_fs_live.load();
    if (!fs_any() && !live)
        return;
    bool again = g_fs_dirty;
    if (g_now >= next_look) {  // another body (a look change, a load): bind again
        next_look = g_now + 1.0;
        StSkel s;
        if (st_open(player_ptr(), s) && (s.obj != last_skel || (live && live->slots != s.n))) {
            last_skel = s.obj;
            again = true;
        }
    }
    if (again) {
        const bool say = g_fs_dirty;
        g_fs_dirty = false;
        fs_bind(say);
    }
    if (g_fs_proof_at > 0 && g_now >= g_fs_proof_at) {
        g_fs_proof_at = 0;
        live = g_fs_live.load();
        std::string t;
        if (live)
            for (int i = 0; i < live->n; ++i) {
                const FsEnt& e = live->e[i];
                if (e.t[0] == 0 && e.t[1] == 0 && e.t[2] == 0 && e.s[0] == 1 && e.s[1] == 1 && e.s[2] == 1)
                    continue;
                float now[12] = {};
                uintptr_t buf = 0;
                if (rd(live->skel, buf) && buf)
                    safe_read(buf + size_t(e.slot) * 48, now, 48);
                char b[220];
                snprintf(b, sizeof b, " [bone %d: game's place %.4f %.4f %.4f size %.3f %.3f %.3f -> in the skeleton now %.4f %.4f %.4f size %.3f %.3f %.3f]", e.bone, e.bt[0], e.bt[1],
                         e.bt[2], e.bs[0], e.bs[1], e.bs[2], now[4], now[5], now[6], now[8], now[9], now[10]);
                t += b;
            }
        logf("face shape: %u pose passes in the last second;%s", g_fs_hits.load() - g_fs_proof_hits, t.empty() ? " nothing off the game's own values" : t.c_str());
    }
}
// Before this DLL is swapped: the game's own values go back in (a bone the game does not write each frame would keep ours).
void fs_shutdown()
{
    FsSet* live = g_fs_live.load();
    if (!live)
        return;
    for (int i = 0; i < live->n; ++i)
        for (int k = 0; k < 3; ++k)
            live->e[i].t[k] = 0, live->e[i].s[k] = 1;
    Sleep(80);
    g_fs_live.store(nullptr, std::memory_order_release);
    Sleep(20);
}
int fs_find(const std::string& key)
{
    for (int c = 0; c < FS_N; ++c)
        if (key == FS_CTLS[c].key)
            return c;
    return -1;
}
void fs_fault() { g_fs_live.store(nullptr, std::memory_order_release); }  // an offset went wrong inside the game's pose: all of them off
