// ------------------------------------------------------------------------------------------------
// Modmee jiggle: the played character's breast and butt bones follow the body on a damped spring.
// Each time the game poses the skeleton (the pose hook), the bone's place given by the animation is
// the spring's target; the bone lags behind it and swings back. The offset is written on top of the
// game's own value, so animation, body sliders and looks keep working. 0 = the game's own motion.
// Only the character the player plays is touched (always an adult: see the checks in plugin.cpp).
// ------------------------------------------------------------------------------------------------
struct JgCtl {
    const char *key, *label;
    float lo, hi, def;
};
const JgCtl JG_CTLS[] = {
    {"breast", "Breast bounce", 0.f, 2.f, 0.f},
    {"butt", "Butt bounce", 0.f, 2.f, 0.f},
    {"soft", "Bounce softness", 0.f, 1.f, 0.5f},
    {"settle", "Bounce settling", 0.f, 1.f, 0.5f},
};
constexpr int JG_N = static_cast<int>(std::size(JG_CTLS));
float g_jg_v[JG_N] = {0.f, 0.f, 0.5f, 0.5f};
bool g_jg_dirty = true;
constexpr float JG_MAX_OFF = 0.05f;  // metres a bone may leave its place
std::string g_jg_bone[2][2] = {{"sec_l_full_breast", "sec_r_full_breast"}, {"bm_l_butt", "bm_r_butt"}};

struct JgEnt {
    int slot = -1, pslot = -1, grp = 0, side = 0;
    float bt[3] = {}, lt[3] = {}, x[3] = {}, v[3] = {};
    bool seen = false, init = false;
};
struct JgSet {
    uintptr_t skel = 0;
    int n = 0, slots = 0;
    float amt[2] = {}, k = 0, c = 0;
    int64_t last = 0;
    JgEnt e[4];
};
JgSet g_jg_sets[2];
std::atomic<JgSet*> g_jg_live{nullptr};
std::atomic<uint32_t> g_jg_hits{0}, g_jg_faults{0};
// The swing of this pose pass in object space, per spring (left breast, right breast, left butt, right butt): the
// clothes over them get the same push (fit.inc). Written and read on the posing thread, one pass after the other.
float g_jg_out[4][3] = {};
std::atomic<int> g_jg_peak{0}, g_jg_kick{0};  // peak: largest offset written, in 1/100 mm
void jg_fault()
{
    g_jg_live.store(nullptr, std::memory_order_release);
    g_jg_faults.fetch_add(1, std::memory_order_relaxed);
}
// Called by the pose hook on whatever thread posed this skeleton.
void jg_pose(uintptr_t skel)
{
    JgSet* S = g_jg_live.load(std::memory_order_acquire);
    if (!S || S->skel != skel)
        return;
    const uintptr_t buf = *reinterpret_cast<uintptr_t*>(skel);
    const int n = *reinterpret_cast<int32_t*>(skel + 0x1D8);
    if (!buf || n != S->slots)
        return;
    static double qpf = 0;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (qpf == 0) {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        qpf = static_cast<double>(f.QuadPart);
    }
    double dt = S->last ? static_cast<double>(now.QuadPart - S->last) / qpf : 0;
    const bool fresh = dt <= 0 || dt > 0.25;  // first pass, or the game stood still (pause, loading): start from rest
    const bool again = !fresh && dt < 0.002;  // a second pass in the same frame: the same offset goes on again, no time passes
    if (!again)
        S->last = now.QuadPart;
    dt = again ? 0 : std::min(dt, 1.0 / 30);
    const auto upd = reinterpret_cast<void (*)(uintptr_t)>(g_base + S_SKEL_UPDATE.rva);
    upd(skel);  // the object-space transforms of this pose (the parents' places are read from them)
    const int kick = g_jg_kick.exchange(0);
    bool wrote = false;
    memset(g_jg_out, 0, sizeof g_jg_out);
    for (int i = 0; i < S->n; ++i) {
        JgEnt& e = S->e[i];
        if (e.slot < 0 || e.slot >= n || e.pslot < 0 || e.pslot >= n)
            continue;
        float* d = reinterpret_cast<float*>(buf + static_cast<size_t>(e.slot) * 48);
        const float* P = reinterpret_cast<const float*>(buf + static_cast<size_t>(n + 1 + e.pslot) * 48);
        if (!e.seen || d[4] != e.lt[0] || d[5] != e.lt[1] || d[6] != e.lt[2])  // the game wrote its own again: that is the base
            e.bt[0] = d[4], e.bt[1] = d[5], e.bt[2] = d[6];
        const float sv[3] = {e.bt[0] * P[8], e.bt[1] * P[9], e.bt[2] * P[10]};
        float r[3];
        st_qrot(P, sv, r);
        const float pt[3] = {P[4] + r[0], P[5] + r[1], P[6] + r[2]};
        if (!std::isfinite(pt[0] + pt[1] + pt[2]))
            continue;
        const float dx = e.x[0] - pt[0], dy = e.x[1] - pt[1], dz = e.x[2] - pt[2];
        if (fresh || !e.init || dx * dx + dy * dy + dz * dz > 0.3f * 0.3f) {
            memcpy(e.x, pt, 12);
            e.v[0] = e.v[1] = e.v[2] = 0;
            e.init = true;
        }
        if (kick)
            e.v[2] += 1.2f;  // "jiggle kick": a push upwards, to see the spring work
        const int steps = again ? 0 : std::max(1, static_cast<int>(std::ceil(dt * 240.0)));
        const float h = steps ? static_cast<float>(dt / steps) : 0.f;
        for (int s = 0; s < steps; ++s)
            for (int a = 0; a < 3; ++a) {
                e.v[a] += (-S->k * (e.x[a] - pt[a]) - S->c * e.v[a]) * h;
                e.x[a] += e.v[a] * h;
            }
        float off[3] = {(e.x[0] - pt[0]) * S->amt[e.grp], (e.x[1] - pt[1]) * S->amt[e.grp], (e.x[2] - pt[2]) * S->amt[e.grp]};
        float len = std::sqrt(off[0] * off[0] + off[1] * off[1] + off[2] * off[2]);
        if (!std::isfinite(len)) {
            e.init = false;
            continue;
        }
        if (len > JG_MAX_OFF) {
            for (float& o : off)
                o *= JG_MAX_OFF / len;
            len = JG_MAX_OFF;
        }
        memcpy(g_jg_out[(e.grp * 2 + e.side) & 3], off, 12);
        const float qc[4] = {-P[0], -P[1], -P[2], P[3]};
        float lo[3];
        st_qrot(qc, off, lo);
        for (int a = 0; a < 3; ++a)
            lo[a] = std::fabs(P[8 + a]) > 1e-3f ? lo[a] / P[8 + a] : 0.f;
        const float nt[3] = {e.bt[0] + lo[0], e.bt[1] + lo[1], e.bt[2] + lo[2]};
        if (!std::isfinite(nt[0] + nt[1] + nt[2]))
            continue;
        d[4] = nt[0], d[5] = nt[1], d[6] = nt[2];
        memcpy(e.lt, nt, 12);
        e.seen = true;
        wrote = true;
        const int um = static_cast<int>(len * 100000.f);
        if (um > g_jg_peak.load(std::memory_order_relaxed))
            g_jg_peak.store(um, std::memory_order_relaxed);
    }
    if (wrote)
        upd(skel);
    g_jg_hits.fetch_add(1, std::memory_order_relaxed);
}
// Hip height. The game holds her hips at her own height whatever size the body has (measured 12-08: hips 1.05 m
// at sizes 0.942, 1.000 and 1.110, feet planted), so a bigger body stands and walks on bent knees. The root bone
// is lifted by what the longer legs need. Written after the game's own pose, like the springs above.
std::atomic<uintptr_t> g_hl_skel{0};
std::atomic<int> g_hl_slot{-1};
std::atomic<float> g_hl_off{0};  // share of the hip-to-foot height the hips are raised by
std::atomic<uint32_t> g_hl_hits{0};
int g_hl_leg[2][3] = {{-1, -1, -1}, {-1, -1, -1}};  // thigh, calf, foot slots; written before g_hl_skel
float g_hl_base[3] = {}, g_hl_last[3] = {};
bool g_hl_seen = false;
std::atomic<int> g_hl_up{-1};  // thousandths: how much "standing" the last pass saw (0 seated, 1000 standing)
std::atomic<int> g_hl_dbg[4] = {};  // millimetres: lift asked, lift got, foot error left, foot error right
inline float hl_len(const float* v) { return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
inline void hl_qmul(const float* a, const float* b, float* o)
{
    const float x = a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1];
    const float y = a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0];
    const float z = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3];
    const float w = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
    o[0] = x, o[1] = y, o[2] = z, o[3] = w;
}
inline void hl_arc(const float* a, const float* b, float* q)  // shortest turn taking direction a to direction b
{
    const float la = hl_len(a), lb = hl_len(b);
    q[0] = q[1] = q[2] = 0, q[3] = 1;
    if (la < 1e-5f || lb < 1e-5f)
        return;
    const float ua[3] = {a[0] / la, a[1] / la, a[2] / la}, ub[3] = {b[0] / lb, b[1] / lb, b[2] / lb};
    const float d = ua[0] * ub[0] + ua[1] * ub[1] + ua[2] * ub[2];
    if (d < -0.999f)
        return;
    float c[4] = {ua[1] * ub[2] - ua[2] * ub[1], ua[2] * ub[0] - ua[0] * ub[2], ua[0] * ub[1] - ua[1] * ub[0], 1 + d};
    const float n = std::sqrt(c[0] * c[0] + c[1] * c[1] + c[2] * c[2] + c[3] * c[3]);
    if (n < 1e-6f)
        return;
    for (int i = 0; i < 4; ++i)
        q[i] = c[i] / n;
}
void hl_pose(uintptr_t skel)
{
    const float off = g_hl_off.load(std::memory_order_relaxed);
    const int slot = g_hl_slot.load(std::memory_order_relaxed);
    if (off == 0 || slot < 0 || skel != g_hl_skel.load(std::memory_order_acquire))
        return;
    const uintptr_t buf = *reinterpret_cast<uintptr_t*>(skel);
    const int n = *reinterpret_cast<int32_t*>(skel + 0x1D8);
    if (!buf || slot >= n)
        return;
    for (auto& lg : g_hl_leg)
        for (int sl : lg)
            if (sl < 0 || sl >= n)
                return;
    const auto L = [&](int sl) { return reinterpret_cast<float*>(buf + static_cast<size_t>(sl) * 48); };
    const auto G = [&](int sl) { return reinterpret_cast<float*>(buf + static_cast<size_t>(n + 1 + sl) * 48); };
    const auto upd = reinterpret_cast<void (*)(uintptr_t)>(g_base + S_SKEL_UPDATE.rva);
    float* d = L(slot);
    if (g_hl_seen && d[4] == g_hl_last[0] && d[5] == g_hl_last[1] && d[6] == g_hl_last[2])
        return;  // still our own pose: the game has not written a new one
    g_hl_base[0] = d[4], g_hl_base[1] = d[5], g_hl_base[2] = d[6];
    // before: where the feet are (they stay there) and how high the hips stand over the lower foot
    float F[2][3], Qf[2][4], T0[2][3];
    for (int k = 0; k < 2; ++k) {
        memcpy(F[k], G(g_hl_leg[k][2]) + 4, 12);
        memcpy(Qf[k], G(g_hl_leg[k][2]), 16);
        memcpy(T0[k], G(g_hl_leg[k][0]) + 4, 12);
    }
    const float hip = std::min(T0[0][2], T0[1][2]) - std::min(F[0][2], F[1][2]);
    // only a body that stands on its legs is raised: seated, in a car, lying or swimming the hips are where they belong.
    // And never further than both legs reach, so no foot leaves the ground.
    float cap = 1e9f, legs = 0;
    for (int k = 0; k < 2; ++k) {
        const float* K = G(g_hl_leg[k][1]) + 4;
        const float a[3] = {K[0] - T0[k][0], K[1] - T0[k][1], K[2] - T0[k][2]}, b[3] = {F[k][0] - K[0], F[k][1] - K[1], F[k][2] - K[2]};
        const float reach = (hl_len(a) + hl_len(b)) * 0.995f;
        const float dx = F[k][0] - T0[k][0], dy = F[k][1] - T0[k][1], dz = T0[k][2] - F[k][2];
        const float room = reach * reach - dx * dx - dy * dy;
        cap = std::min(cap, room > 0 ? std::sqrt(room) - dz : 0.f);
        legs = std::max(legs, reach);
    }
    if (!(legs > 0.05f))
        return;
    // 0 seated ... 1 standing. Judged on the hips where the lift would put them: the game holds the hips at the rig's own
    // height, so a larger body squats by exactly its size share and the plain ratio would call every tall body "seated".
    const float up = std::clamp((hip * (1.f + off) / legs - 0.62f) / 0.14f, 0.f, 1.f);
    const float lift = std::min(off * hip * up * up * (3 - 2 * up), cap);
    g_hl_up.store(static_cast<int>(up * 1000), std::memory_order_relaxed);
    g_hl_dbg[0].store(static_cast<int>(lift * 1000), std::memory_order_relaxed);
    if (!std::isfinite(lift) || lift < 0.002f || lift > 0.5f) {
        g_hl_seen = false;
        return;
    }
    d[6] = g_hl_base[2] + lift;
    g_hl_last[0] = d[4], g_hl_last[1] = d[5], g_hl_last[2] = d[6];
    g_hl_seen = true;
    upd(skel);
    int err[2] = {};
    for (int k = 0; k < 2; ++k) {
        const int st = g_hl_leg[k][0], sc = g_hl_leg[k][1], sf = g_hl_leg[k][2];
        float T[3], K[3], E[3], Qt[4], Qc[4];
        memcpy(T, G(st) + 4, 12), memcpy(K, G(sc) + 4, 12), memcpy(E, G(sf) + 4, 12);
        memcpy(Qt, G(st), 16), memcpy(Qc, G(sc), 16);
        const float a[3] = {K[0] - T[0], K[1] - T[1], K[2] - T[2]}, b[3] = {E[0] - K[0], E[1] - K[1], E[2] - K[2]};
        float tf[3] = {F[k][0] - T[0], F[k][1] - T[1], F[k][2] - T[2]};
        const float l1 = hl_len(a), l2 = hl_len(b);
        float dist = hl_len(tf);
        if (l1 < 1e-3f || l2 < 1e-3f || dist < 1e-3f)
            continue;
        const float reach = (l1 + l2) * 0.998f;
        const float dir[3] = {tf[0] / dist, tf[1] / dist, tf[2] / dist};
        if (dist > reach)
            dist = reach;
        // the knee stays on the side it is on now
        const float ad = a[0] * dir[0] + a[1] * dir[1] + a[2] * dir[2];
        float pole[3] = {a[0] - dir[0] * ad, a[1] - dir[1] * ad, a[2] - dir[2] * ad};
        float pl = hl_len(pole);
        if (pl < 1e-4f) {  // leg dead straight: bend forwards (the thigh bone's own forward is not known; use the foot's old offset)
            pole[0] = b[0] - dir[0] * (b[0] * dir[0] + b[1] * dir[1] + b[2] * dir[2]);
            pole[1] = b[1] - dir[1] * (b[0] * dir[0] + b[1] * dir[1] + b[2] * dir[2]);
            pole[2] = b[2] - dir[2] * (b[0] * dir[0] + b[1] * dir[1] + b[2] * dir[2]);
            pl = hl_len(pole);
            if (pl < 1e-5f)
                continue;
            pole[0] = -pole[0], pole[1] = -pole[1], pole[2] = -pole[2];
        }
        const float x = (l1 * l1 - l2 * l2 + dist * dist) / (2 * dist);
        const float y = std::sqrt(std::max(0.f, l1 * l1 - x * x));
        const float nk[3] = {dir[0] * x + pole[0] / pl * y, dir[1] * x + pole[1] / pl * y, dir[2] * x + pole[2] / pl * y};  // new knee, from the hip
        const float nf[3] = {dir[0] * dist - nk[0], dir[1] * dist - nk[1], dir[2] * dist - nk[2]};                          // new shin
        float r1[4], r2[4], b1[3], nQt[4], nQc[4], t[4];
        hl_arc(a, nk, r1);
        st_qrot(r1, b, b1);
        hl_arc(b1, nf, r2);
        hl_qmul(r1, Qt, nQt);
        hl_qmul(r1, Qc, t);
        hl_qmul(r2, t, nQc);
        // locals: local = inverse(parent's global) * global
        float* lt = L(st);
        float* lc = L(sc);
        float* lf = L(sf);
        float qp[4], inv[4], o[4];
        const float ltc[4] = {-lt[0], -lt[1], -lt[2], lt[3]};
        hl_qmul(Qt, ltc, qp);  // the thigh's parent, global
        inv[0] = -qp[0], inv[1] = -qp[1], inv[2] = -qp[2], inv[3] = qp[3];
        hl_qmul(inv, nQt, o);
        if (!std::isfinite(o[0] + o[1] + o[2] + o[3]))
            continue;
        float oc[4], of[4];
        inv[0] = -nQt[0], inv[1] = -nQt[1], inv[2] = -nQt[2], inv[3] = nQt[3];
        hl_qmul(inv, nQc, oc);
        inv[0] = -nQc[0], inv[1] = -nQc[1], inv[2] = -nQc[2], inv[3] = nQc[3];
        hl_qmul(inv, Qf[k], of);
        if (!std::isfinite(oc[0] + oc[1] + oc[2] + oc[3] + of[0] + of[1] + of[2] + of[3]))
            continue;
        memcpy(lt, o, 16), memcpy(lc, oc, 16), memcpy(lf, of, 16);
        err[k] = 1;
    }
    upd(skel);
    for (int k = 0; k < 2; ++k) {
        const float* e = G(g_hl_leg[k][2]) + 4;
        const float dv[3] = {e[0] - F[k][0], e[1] - F[k][1], e[2] - F[k][2]};
        g_hl_dbg[2 + k].store(err[k] ? static_cast<int>(hl_len(dv) * 1000) : -1, std::memory_order_relaxed);
    }
    g_hl_dbg[1].store(static_cast<int>((G(g_hl_leg[0][0])[6] - T0[0][2]) * 1000), std::memory_order_relaxed);
    g_hl_hits.fetch_add(1, std::memory_order_relaxed);
}
void hl_fault()
{
    g_hl_off.store(0);
    g_hl_skel.store(0);
}
// off: share of the hip height (0.15 = hips 15 % higher, legs straightened to keep the feet where they are); 0 = off
constexpr float HL_MAX = 0.45f;  // above the largest size the sliders give over the smallest own size (1.25 / 0.942)
std::string g_hl_bone = "skel_root";
std::string hl_set(float off)
{
    if (off == 0) {
        g_hl_off.store(0);
        return "hip lift off";
    }
    StSkel s;
    const uintptr_t pp = player_ptr();
    if (!pp || !site_ok(S_BONE_ID_TO_IDX) || !st_open(pp, s))
        return "no player skeleton";
    const auto slot_of = [&](const char* nm) -> int {
        const int b = un_bone_idx(s.obj, st_bone_id(nm));
        int16_t sl = -1;
        if (b < 0 || b >= static_cast<int>(s.count) || !rd(s.slot_tab() + size_t(b) * 2, sl) || sl < 0 || sl >= s.n)
            return -1;
        return sl;
    };
    const int slot = slot_of(g_hl_bone.c_str());
    const char* names[2][3] = {{"skel_l_thigh", "skel_l_calf", "skel_l_foot"}, {"skel_r_thigh", "skel_r_calf", "skel_r_foot"}};
    int leg[2][3];
    for (int k = 0; k < 2; ++k)
        for (int j = 0; j < 3; ++j)
            if ((leg[k][j] = slot_of(names[k][j])) < 0)
                return std::string("no bone ") + names[k][j];
    if (slot < 0)
        return "no root bone on this body";
    if (g_hl_skel.load() != s.obj || g_hl_slot.load() != slot) {
        g_hl_off.store(0);
        g_hl_skel.store(0);
        g_hl_seen = false;
        memcpy(g_hl_leg, leg, sizeof leg);
        g_hl_slot.store(slot);
        g_hl_skel.store(s.obj, std::memory_order_release);
    }
    g_hl_off.store(std::clamp(off, 0.f, HL_MAX));
    if (const std::string why = st_hook_install(); !why.empty())
        return "cannot be applied - " + why;
    st_hook_attach();
    char t[200];
    snprintf(t, sizeof t, "hip lift %.3f, root slot %d, legs %d %d %d / %d %d %d; last pass: lift asked %d mm, got %d mm, feet off by %d / %d mm", off, slot,
             leg[0][0], leg[0][1], leg[0][2], leg[1][0], leg[1][1], leg[1][2], g_hl_dbg[0].load(), g_hl_dbg[1].load(), g_hl_dbg[2].load(), g_hl_dbg[3].load());
    return t;
}
// Automatic: a body larger than the one the animations were made for (Lucia's own, or the played man's own) gets the
// share its legs are longer by. Game thread, about once a second.
bool cc_other();
extern float g_other_size;
float g_hl_manual = -1;  // test command: a fixed share; -1 = automatic
bool g_hl_said = false;
void hl_tick()
{
    static double next = 0;
    if (g_now < next)
        return;
    next = g_now + 1.0;
    float want = 0;
    float m[16];
    const uintptr_t pp = player_ptr();
    if (g_hl_manual >= 0)
        want = g_hl_manual;
    else if (g_cfg.stand && pp && safe_read(pp + 0x40, m, sizeof m) && std::isfinite(m[7]) && std::fabs(m[7]) < 0.3f) {
        const float own = cc_other() ? (g_other_size > 0 ? g_other_size : 1.f) : 0.942f;
        want = (1.f + m[7]) / own - 1.f;
        if (want < 0.01f)
            want = 0;
    }
    want = std::clamp(want, 0.f, HL_MAX);
    StSkel s;
    if (want == g_hl_off.load() && (want == 0 || (st_open(pp, s) && s.obj == g_hl_skel.load())))
        return;
    const std::string r = hl_set(want);
    if (want > 0 || g_hl_said)
        logf("standing height: %s", r.c_str());
    g_hl_said = want > 0;
}
bool jg_any() { return g_jg_v[0] > 0 || g_jg_v[1] > 0; }
double g_jg_proof_at = 0;
uint32_t g_jg_proof_hits = 0;
// (Re)binds the springs to the played character's skeleton. Game thread.
void jg_bind(bool say)
{
    JgSet* live = g_jg_live.load();
    if (!jg_any()) {
        if (live) {
            g_jg_live.store(nullptr, std::memory_order_release);  // the game writes its own values again on the next pose
            if (say)
                logf("jiggle: off - the game's own motion");
        }
        return;
    }
    StSkel s;
    const uintptr_t pp = player_ptr();
    if (!pp || !site_ok(S_BONE_ID_TO_IDX) || !st_open(pp, s))
        return;
    JgSet* S = live == &g_jg_sets[0] ? &g_jg_sets[1] : &g_jg_sets[0];
    *S = {};
    S->skel = s.obj, S->slots = s.n;
    S->amt[0] = std::clamp(g_jg_v[0], 0.f, 2.f), S->amt[1] = std::clamp(g_jg_v[1], 0.f, 2.f);
    const float hz = 6.0f - 3.5f * std::clamp(g_jg_v[2], 0.f, 1.f);       // soft: slower swing
    const float zeta = 0.45f - 0.37f * std::clamp(g_jg_v[3], 0.f, 1.f);  // settling 0: stops at once, 1: swings on
    const float w = 6.2831853f * hz;
    S->k = w * w, S->c = 2.f * zeta * w;
    int missing = 0;
    auto slot_of = [&](int b) {
        int16_t slot = -1;
        if (b < 0 || b >= static_cast<int>(s.count) || !rd(s.slot_tab() + size_t(b) * 2, slot) || slot < 0 || slot >= s.n)
            return -1;
        return static_cast<int>(slot);
    };
    for (int g = 0; g < 2; ++g)
        for (int k = 0; k < 2; ++k) {
            if (S->amt[g] <= 0)
                continue;
            const int b = un_bone_idx(s.obj, st_bone_id(g_jg_bone[g][k].c_str()));
            const int sl = slot_of(b), ps = b >= 0 ? slot_of(fs_parent(s, b)) : -1;
            if (sl < 0 || ps < 0) {
                ++missing;
                continue;
            }
            JgEnt& e = S->e[S->n++];
            e.slot = sl, e.pslot = ps, e.grp = g, e.side = k;
            if (live && live->skel == S->skel)  // keep what is known about the game's own values, and the swing
                for (int i = 0; i < live->n; ++i)
                    if (live->e[i].slot == sl)
                        e = live->e[i], e.grp = g, e.side = k;
        }
    S->last = 0;
    g_jg_live.store(S, std::memory_order_release);
    if (const std::string why = st_hook_install(); !why.empty()) {
        if (say)
            logf("jiggle: cannot be applied - %s", why.c_str());
        return;
    }
    st_hook_attach();
    if (say) {
        logf("jiggle: bound to skeleton %p - %d bones on springs (%d not on this body), breast %.2f butt %.2f, %.1f swings a second, damping %.2f",
             reinterpret_cast<void*>(s.obj), S->n, missing, S->amt[0], S->amt[1], hz, zeta);
        g_jg_proof_at = g_now + 3.0;
        g_jg_proof_hits = g_jg_hits.load();
        g_jg_peak.store(0);
    }
}
void jg_tick()
{
    hl_tick();
    static uintptr_t last_skel = 0;
    static double next_look = 0;
    JgSet* live = g_jg_live.load();
    if (!jg_any() && !live && !g_jg_dirty)
        return;
    bool again = g_jg_dirty;
    if (g_now >= next_look) {  // another body (a look change, a load): bind again
        next_look = g_now + 1.0;
        StSkel s;
        if (jg_any() && st_open(player_ptr(), s) && (s.obj != last_skel || (live && live->slots != s.n) || !live)) {
            last_skel = s.obj;
            again = true;
        }
    }
    if (again) {
        const bool say = g_jg_dirty;
        g_jg_dirty = false;
        jg_bind(say);
    }
    if (g_jg_proof_at > 0 && g_now >= g_jg_proof_at) {
        g_jg_proof_at = 0;
        logf("jiggle: %u pose passes in the last 3 seconds, largest swing written %.1f mm%s", g_jg_hits.load() - g_jg_proof_hits, g_jg_peak.load() / 100.f,
             g_jg_faults.load() ? " - a fault stopped it" : "");
    }
}
// Before this DLL is swapped: the springs stop; the game writes its own values on its next pose.
void jg_shutdown()
{
    g_hl_off.store(0);
    g_hl_skel.store(0);
    if (g_jg_live.load()) {
        g_jg_live.store(nullptr, std::memory_order_release);
        Sleep(40);
    }
    st_hook_detach();
}
int jg_find(const std::string& key)
{
    for (int c = 0; c < JG_N; ++c)
        if (key == JG_CTLS[c].key)
            return c;
    return -1;
}
// "jiggle <key> <value>", "jiggle kick", "jiggle bones <breast|butt> <left bone> <right bone>", "jiggle off"
bool jg_cmd(const std::string& op)
{
    if (op.rfind("hip ", 0) == 0) {  // test: hip <share of the hip height, 0..0.3> | hip auto | hip show
        const std::string v = op.substr(4);
        if (v == "auto")
            g_hl_manual = -1;
        else if (v != "show")
            g_hl_manual = std::clamp(static_cast<float>(atof(v.c_str())), 0.f, HL_MAX);
        logf("hip: %s, share now %.3f; last pass: lift %d mm, hips rose %d mm, feet off by %d / %d mm, standing %d/1000 (%u pose passes)", g_hl_manual < 0 ? "automatic" : "by hand",
             g_hl_off.load(), g_hl_dbg[0].load(), g_hl_dbg[1].load(), g_hl_dbg[2].load(), g_hl_dbg[3].load(), g_hl_up.load(), g_hl_hits.load());
        return true;
    }
    std::vector<std::string> w;
    for (size_t i = 0; i < op.size();) {
        const size_t j = op.find(' ', i);
        if (j != i)
            w.push_back(op.substr(i, j == std::string::npos ? j : j - i));
        if (j == std::string::npos)
            break;
        i = j + 1;
    }
    if (w.empty() || w[0] != "jiggle")
        return false;
    if (w.size() >= 2 && w[1] == "kick") {
        g_jg_kick.store(1);
        g_jg_peak.store(0);
        g_jg_proof_at = g_now + 3.0;
        g_jg_proof_hits = g_jg_hits.load();
        logf("jiggle: a push upwards on every spring");
        return true;
    }
    if (w.size() >= 5 && w[1] == "bones") {
        const int g = w[2] == "butt" ? 1 : 0;
        g_jg_bone[g][0] = w[3], g_jg_bone[g][1] = w[4];
        logf("jiggle: %s bones are now '%s' and '%s'", g ? "butt" : "breast", w[3].c_str(), w[4].c_str());
    } else if (w.size() >= 2 && w[1] == "off") {
        g_jg_v[0] = g_jg_v[1] = 0;
    } else if (w.size() >= 3) {
        const int c = jg_find(w[1]);
        if (c < 0) {
            logf("jiggle: no setting '%s'", w[1].c_str());
            return true;
        }
        g_jg_v[c] = std::clamp(static_cast<float>(atof(w[2].c_str())), JG_CTLS[c].lo, JG_CTLS[c].hi);
        logf("jiggle: %s = %.2f", JG_CTLS[c].label, g_jg_v[c]);
    }
    g_jg_dirty = true;
    return true;
}
