// ------------------------------------------------------------------------------------------------
// facemesh.inc - the protagonists' head meshes in the game's memory: found here, reshaped by the face sliders
// (sculpt.inc).
// The face skin is not on bones: the game moves it with its own blendshape network on top of the head mesh's
// positions. So a jaw or a nose can only be reshaped in the head mesh itself. Heads of the protagonists' kind
// are 64 KiB-aligned mesh blobs in the game's memory (u32 0x4042, stream table, base f32x3 at +0x60, step f32x3
// at +0x70, positions 8 bytes each from +0x80: x, y 24-bit, z 16-bit).
// ------------------------------------------------------------------------------------------------
constexpr uint64_t FM_SIG_L0 = 0x03d6c42600004042ull;  // stream table start of the protagonists' LOD0 heads
struct FmBlob {
    uintptr_t at = 0;
    uint32_t n = 0;  // vertices
    float base[3] = {}, step[3] = {};
    uint64_t nrm8 = 0;  // first 8 bytes of the normal stream (names the head)
};
struct FmPatch {
    uintptr_t at;
    std::vector<uint8_t> old;
};
struct FmFind {
    std::atomic<int> state{0};  // 0 idle, 1 running, 2 done
    HANDLE th = nullptr;
    std::vector<FmBlob> found;
    double gb = 0, secs = 0;
    bool say = false;  // asked by the command: list what was found
};
FmFind g_fmf;
std::vector<FmBlob> g_fm_blobs;
std::vector<FmPatch> g_fm_patches;

const char* fm_name(uint64_t nrm8)
{
    switch (nrm8) {
    case 0x818109dcbfe01a02ull: return "Jason (player_story000_01_head)";
    case 0x801281ed23f92389ull:
    case 0x801281edbef24a2bull: return "Lucia (player_story000_00_head)";
    default: return "?";
    }
}
bool fm_parse(uintptr_t at, const uint8_t* b, FmBlob& o)
{
    uint32_t w0;
    memcpy(&w0, b, 4);
    if (w0 != 0x4042)
        return false;
    o.at = at;
    memcpy(o.base, b + 0x60, 12);
    memcpy(o.step, b + 0x70, 12);
    uint32_t mn = 0xFFFFFFFF;  // vertex count: positions run from 0x80 to the next stream
    for (int s = 1; s < 23; ++s) {
        uint32_t v;
        memcpy(&v, b + s * 4, 4);
        const uint32_t off = (v >> 8) * 2;
        if (v && s * 4 < 0x5c && off > 0x80 && off < mn)
            mn = off;
    }
    if (mn == 0xFFFFFFFF)
        return false;
    o.n = (mn - 0x80) / 8;
    uint32_t v2;
    memcpy(&v2, b + 2 * 4, 4);  // slot 2 = normals
    const uint32_t noff = (v2 >> 8) * 2;
    o.nrm8 = 0;
    SIZE_T got = 0;
    ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(at + noff), &o.nrm8, 8, &got);
    return o.n > 0 && o.n < 200000;
}
DWORD WINAPI fm_find_thread(void*)
{
    FmFind& J = g_fmf;
    LARGE_INTEGER t0, t1, qf;
    QueryPerformanceFrequency(&qf);
    QueryPerformanceCounter(&t0);
    const HANDLE me = GetCurrentProcess();
    uintptr_t a = 0x10000;
    MEMORY_BASIC_INFORMATION mbi{};
    uint64_t total = 0;
    while (VirtualQuery(reinterpret_cast<const void*>(a), &mbi, sizeof mbi) == sizeof mbi && J.found.size() < 64) {
        const uintptr_t base = reinterpret_cast<uintptr_t>(mbi.BaseAddress), end = base + mbi.RegionSize;
        const bool ok = mbi.State == MEM_COMMIT && !(mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) && (mbi.Protect & 0xFF) != 0;
        if (ok)
            for (uintptr_t p = (base + 0xFFFF) & ~uintptr_t(0xFFFF); p + 0x80 <= end; p += 0x10000) {
                uint64_t v = 0;
                SIZE_T got = 0;
                if (!ReadProcessMemory(me, reinterpret_cast<const void*>(p), &v, 8, &got) || got != 8)
                    continue;
                total += 8;
                if (v != FM_SIG_L0)
                    continue;
                uint8_t hdr[0x80];
                if (!ReadProcessMemory(me, reinterpret_cast<const void*>(p), hdr, sizeof hdr, &got) || got != sizeof hdr)
                    continue;
                FmBlob b;
                if (fm_parse(p, hdr, b))
                    J.found.push_back(b);
            }
        if (end <= a)
            break;
        a = end;
    }
    QueryPerformanceCounter(&t1);
    J.gb = total / 1073741824.0;
    J.secs = double(t1.QuadPart - t0.QuadPart) / double(qf.QuadPart);
    J.state.store(2);
    return 0;
}
// The face sliders' heads: 0 Lucia, 1 Jason. orig = the game's own position words, cur = ours while they are in.
struct FmHead {
    uintptr_t at = 0;
    uint32_t n = 0;
    float base[3] = {}, step[3] = {};
    std::vector<uint64_t> orig, cur;
    std::vector<double> P;      // orig decoded: model X, Y, Z per vertex
    std::vector<float> applied; // the slider values cur was made from
    bool mine = false;          // cur is in the game's memory
};
FmHead g_fmh[2];
const char* FM_WHO[2] = {"Lucia", "Jason"};
bool fm_read(uintptr_t a, void* dst, size_t n)
{
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(a), dst, n, &got) && got == n;
}
void fm_dec(uint64_t q, uint32_t& a, uint32_t& b, uint32_t& c)
{
    a = static_cast<uint32_t>((((q >> 16) & 0xffff) << 8) | (q & 0xff));
    b = static_cast<uint32_t>((((q >> 32) & 0xffff) << 8) | ((q >> 8) & 0xff));
    c = static_cast<uint32_t>(q >> 48);
}
uint64_t fm_enc(uint32_t a, uint32_t b, uint32_t c)
{
    return (uint64_t(a >> 8) << 16) | uint64_t(a & 0xff) | (uint64_t((b >> 8) & 0xffff) << 32) | (uint64_t(b & 0xff) << 8) | (uint64_t(c & 0xffff) << 48);
}
// slot order in the words: slot 0 = model Z (up), slot 1 = Y (the face looks to -Y), slot 2 = X (side)
void fm_decode_all(FmHead& h)
{
    h.P.resize(size_t(h.n) * 3);
    for (uint32_t i = 0; i < h.n; ++i) {
        uint32_t a, b, c;
        fm_dec(h.orig[i], a, b, c);
        h.P[3 * i + 0] = double(h.base[2]) + double(h.step[2]) * c;
        h.P[3 * i + 1] = double(h.base[1]) + double(h.step[1]) * b;
        h.P[3 * i + 2] = double(h.base[0]) + double(h.step[0]) * a;
    }
}
uint64_t fm_encode(const FmHead& h, double x, double y, double z)
{
    auto q = [](double v, double base, double step, double hi) {
        const double t = std::round((v - base) / step);
        return static_cast<uint32_t>(t < 0 ? 0 : t > hi ? hi : t);
    };
    return fm_enc(q(z, h.base[0], h.step[0], 16777215.0), q(y, h.base[1], h.step[1], 16777215.0), q(x, h.base[2], h.step[2], 65535.0));
}
// the blob still holds the same head (stream table, size and box)
bool fm_head_there(const FmHead& h)
{
    uint8_t hdr[0x80];
    if (!h.at || !fm_read(h.at, hdr, sizeof hdr))
        return false;
    FmBlob b;
    uint64_t sig;
    memcpy(&sig, hdr, 8);
    return sig == FM_SIG_L0 && fm_parse(h.at, hdr, b) && b.n == h.n && !memcmp(b.base, h.base, 12) && !memcmp(b.step, h.step, 12);
}
bool fm_take(FmHead& h, const FmBlob& b)
{
    FmHead t;
    t.at = b.at, t.n = b.n;
    memcpy(t.base, b.base, 12), memcpy(t.step, b.step, 12);
    t.orig.resize(b.n);
    if (!fm_read(b.at + 0x80, t.orig.data(), size_t(b.n) * 8))
        return false;
    fm_decode_all(t);
    h = std::move(t);
    return true;
}
// Which found head is whose: by the first normals (this game's heads), else the wider head is Jason's.
void fm_assign_heads()
{
    int who_of[64];
    const size_t nb = std::min<size_t>(g_fm_blobs.size(), 64);
    for (size_t i = 0; i < nb; ++i) {
        const uint64_t k = g_fm_blobs[i].nrm8;
        who_of[i] = k == 0x818109dcbfe01a02ull ? 1 : (k == 0x801281ed23f92389ull || k == 0x801281edbef24a2bull) ? 0 : -1;
    }
    if (nb == 2 && who_of[0] < 0 && who_of[1] < 0) {
        const bool first_wider = -g_fm_blobs[0].base[2] > -g_fm_blobs[1].base[2];
        who_of[0] = first_wider ? 1 : 0, who_of[1] = first_wider ? 0 : 1;
    } else if (nb == 2 && (who_of[0] < 0) != (who_of[1] < 0)) {
        (who_of[0] < 0 ? who_of[0] : who_of[1]) = 1 - (who_of[0] < 0 ? who_of[1] : who_of[0]);
    }
    for (int w = 0; w < 2; ++w) {
        const FmBlob* b = nullptr;
        for (size_t i = 0; i < nb; ++i)
            if (who_of[i] == w)
                b = &g_fm_blobs[i];
        FmHead& h = g_fmh[w];
        if (!b) {
            if (h.at)
                logf("face mesh: %s's head is no longer where it was (%p) - left alone", FM_WHO[w], reinterpret_cast<void*>(h.at));
            h = FmHead{};
            continue;
        }
        if (h.at == b->at && fm_head_there(h))
            continue;  // the same head: what is there may be ours, keep the game's own words we have
        if (fm_take(h, *b))
            logf("face mesh: %s's head at %p, %u vertices", FM_WHO[w], reinterpret_cast<void*>(h.at), h.n);
        else
            h = FmHead{};
    }
}
void fm_find_start(bool say)
{
    if (g_fmf.state.load() != 0)
        return;
    g_fmf.found.clear();
    g_fmf.say = say;
    g_fmf.state.store(1);
    if (g_fmf.th)
        CloseHandle(g_fmf.th);
    g_fmf.th = CreateThread(nullptr, 0, fm_find_thread, nullptr, 0, nullptr);
    if (g_fmf.th)
        SetThreadPriority(g_fmf.th, THREAD_PRIORITY_BELOW_NORMAL);
    else
        g_fmf.state.store(0);
}
void fm_tick()
{
    if (g_fmf.state.load() != 2)
        return;
    g_fmf.state.store(0);
    bool changed = g_fmf.found.size() != g_fm_blobs.size();
    for (size_t i = 0; !changed && i < g_fm_blobs.size(); ++i)
        changed = g_fm_blobs[i].at != g_fmf.found[i].at;
    g_fm_blobs = g_fmf.found;
    if (g_fmf.say || changed) {
        logf("fm find: %zu heads of the protagonists' kind in %.1f s", g_fm_blobs.size(), g_fmf.secs);
        for (size_t i = 0; i < g_fm_blobs.size(); ++i) {
            const FmBlob& b = g_fm_blobs[i];
            logf("fm %zu: %p  %u vertices  base %.5f %.5f %.5f  step %.4g %.4g %.4g  normals %016llx = %s", i, reinterpret_cast<void*>(b.at), b.n,
                 b.base[0], b.base[1], b.base[2], b.step[0], b.step[1], b.step[2], static_cast<unsigned long long>(b.nrm8), fm_name(b.nrm8));
        }
    }
    fm_assign_heads();
}
bool fm_write(uintptr_t at, const uint8_t* src, size_t n)
{
    __try {
        memcpy(reinterpret_cast<void*>(at), src, n);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
void fm_shutdown()
{
    if (g_fmf.th) {
        WaitForSingleObject(g_fmf.th, 60000);
        CloseHandle(g_fmf.th);
        g_fmf.th = nullptr;
    }
    // A reload keeps the game running: the shapes written stay until the game reloads the head. Undo first.
    while (!g_fm_patches.empty()) {
        const FmPatch& p = g_fm_patches.back();
        fm_write(p.at, p.old.data(), p.old.size());
        g_fm_patches.pop_back();
    }
    for (FmHead& h : g_fmh) {  // the face sliders' shapes: the game's own words back (the next copy puts them on again)
        if (h.mine && fm_head_there(h))
            fm_write(h.at + 0x80, reinterpret_cast<const uint8_t*>(h.orig.data()), size_t(h.n) * 8);
        h = FmHead{};
    }
}
