// Game thread resolves names and actors. The pose callback takes no locks
// that can wait, calls no natives and only touches the current pose buffer.
namespace npc_motion {
struct Joint {
    int bone=-1, parent=-1, slot=-1, pslot=-1;
    bool operator==(const Joint&) const = default;
};
struct Rig {
    bool controlled=false;  // private playable lane only, never world / copy
    uintptr_t actor=0, pool=0, stateAt=0, arch=0;
    uint32_t state=0;
    uint64_t model=0;
    uintptr_t skel=0, buf=0, matrix=0;
    int slots=0, count=0, mask=0;
    Joint joints[4];
    bool operator==(const Rig&) const = default;
    bool current() const {
        uintptr_t pp=0, a=0, b=0, m=0;
        RawPool raw{};
        uint32_t st=0;
        uint64_t hash=0;
        int n=0, bones=0;
        const auto player=real_player_ptr();
        if (!player || (player==actor)!=controlled || !rd(g_base+RVA_PED_POOL,pp) || pp!=pool ||
            !rd(pp,raw) || raw.stride<0x40 || raw.stride>0x4000 || actor<raw.storage ||
            (actor-raw.storage)%raw.stride || (actor-raw.storage)/raw.stride>=raw.capacity ||
            raw.slots+(actor-raw.storage)/raw.stride*4!=stateAt ||
            !rd(stateAt,st) || st!=state || !rd(actor+0x20,a) || a!=arch ||
            !rd(a+0x60,hash) || hash!=model || !rd(skel,b) || b!=buf ||
            !rd(skel+8,m) || m!=matrix || !rd(skel+0x1D8,n) || n!=slots ||
            !rd(skel+0x1D4,bones) || bones!=count) return false;
        const auto table=buf+size_t(2*slots+1)*48;
        for (int i=0;i<4;++i) if (mask & (1<<(i/2))) {
            const auto& j=joints[i];
            int16_t sl=-1, ps=-1;
            if (!rd(table+size_t(j.bone)*2,sl) || sl!=j.slot ||
                !rd(table+size_t(j.parent)*2,ps) || ps!=j.pslot) return false;
        }
        return true;
    }
};

Rig probe(uintptr_t p, uint64_t model, bool controlled=false)
{
    Rig r;
    r.controlled=controlled;
    RawPool raw{};
    StSkel s;
    if (!p || !model || g_pose_stops[PP_BOUNCE].off.load() || !site_ok(S_BONE_ID_TO_IDX) ||
        !rd(g_base+RVA_PED_POOL,r.pool) || !rd(r.pool,raw) || !raw.mask || raw.slots<0x10000 ||
        !raw.capacity || raw.capacity>16384 || raw.stride<0x40 || raw.stride>0x4000 ||
        p<raw.storage || (p-raw.storage)%raw.stride || (p-raw.storage)/raw.stride>=raw.capacity) return {};
    r.stateAt=raw.slots+(p-raw.storage)/raw.stride*4;
    if (!rd(r.stateAt,r.state) || (r.state & raw.mask)!=raw.mask || !rd(p+0x20,r.arch) ||
        !st_open(p,s) || !s.emtx) return {};
    r.actor=p; r.model=model; r.skel=s.obj; r.buf=s.buf; r.matrix=s.emtx; r.slots=s.n; r.count=int(s.count);
    auto slot=[&](int b) {
        int16_t sl=-1;
        return b>=0 && b<r.count && rd(s.slot_tab()+size_t(b)*2,sl) && sl>=0 && sl<s.n ? int(sl) : -1;
    };
    for (int g=0;g<2;++g) {
        for (int k=0;k<2;++k) {
            auto& j=r.joints[2*g+k];
            j.bone=un_bone_idx(s.obj,st_bone_id(g_jg_bone[g][k].c_str()));
            j.slot=slot(j.bone);
            if (j.slot<0) continue;
            j.parent=fs_parent(s,j.bone);
            j.pslot=slot(j.parent);
        }
        const auto& l=r.joints[2*g];
        const auto& right=r.joints[2*g+1];
        if (l.pslot>=0 && right.pslot>=0 && l.slot!=right.slot) r.mask|=1<<g;
    }
    for (int i=0;i<4;++i) if (r.mask & (1<<(i/2)))
        for (int j=0;j<4;++j) if (r.mask & (1<<(j/2)))
            if ((i!=j && r.joints[i].slot==r.joints[j].slot) || r.joints[i].slot==r.joints[j].pslot) return {};
    StSkel player;
    if (!r.mask || !r.current() || (!controlled && (!st_open(real_player_ptr(),player) ||
        player.obj==s.obj || player.buf==s.buf))) return {};
    if (!g_hook || !g_hook->installed) {
        if (!st_hook_install().empty()) return {};
    }
    st_hook_attach();
    return r;
}

// Reserve one slot for the editor. World slots follow the existing height
// budget. Unpublish first, even when a pose is still using its private data.
struct Lane {
    std::atomic<uintptr_t> route{0};
    std::atomic_flag busy=ATOMIC_FLAG_INIT;
    Rig rig;
    JgSet springs;
    int active=0;
    bool owned=false;  // game thread
};
Lane lanes[HL_N];
std::atomic<bool> live{false};
void stop()
{
    live.store(false);
    for (auto& l:lanes) l.route.store(0);
}
void release(int& slot)
{
    if (slot<0) return;
    lanes[slot].route.store(0);
    lanes[slot].owned=false;
    slot=-1;
    for (const auto& l:lanes) if (l.owned) return;
    live.store(false);
}
bool bind(int& slot, bool preview, const Rig& rig, const NpcEffects& fx)
{
    const int use=rig.mask & ((fx.active(0)?1:0) | (fx.active(1)?2:0));
    if ((!use && slot<0) || !rig.mask || !fx.valid() || !rig.current()) {
        release(slot);
        return false;
    }
    if (slot<0) {
        for (int i=preview?0:1;i<(preview?1:HL_N);++i)
            if (!lanes[i].owned) { slot=i; lanes[i].owned=true; break; }
    }
    if (slot<0) return false;
    auto& l=lanes[slot];
    if (l.busy.test_and_set(std::memory_order_acquire)) {
        l.route.store(0);
        return false;
    }
    JgSet next{};
    next.skel=rig.skel; next.slots=rig.slots;
    float hz,zeta;
    jg_tune(&next,fx.motion.data(),hz,zeta);
    const bool keep=l.route.load()==rig.skel && l.rig==rig;
    for (int i=0;i<4;++i) if (use & (1<<(i/2))) {
        auto& e=next.e[next.n++];
        const auto& j=rig.joints[i];
        e.slot=j.slot; e.pslot=j.pslot; e.grp=i/2; e.side=i%2;
        if (keep) for (int k=0;k<l.springs.n;++k)
            if (l.springs.e[k].slot==e.slot) e=l.springs.e[k];
    }
    l.active=next.n;
    if (keep) {
        next.last=l.springs.last;
        // An idle preview can keep the last local transforms. On the next
        // matching pose restore just our own outputs for disabled groups.
        for (int k=0;k<l.springs.n;++k) {
            const auto& e=l.springs.e[k];
            if (e.seen && !(use & (1<<e.grp))) next.e[next.n++]=e;
        }
    }
    if (!next.n) {
        l.busy.clear(std::memory_order_release);
        release(slot);
        return false;
    }
    l.rig=rig;
    l.springs=next;
    l.route.store(rig.skel);
    live.store(true);
    l.busy.clear(std::memory_order_release);
    return true;
}
void apply(Lane& l, uintptr_t skel)
{
    if (l.route.load()!=skel) return;
    if (!l.rig.current()) { l.route.store(0); return; }
    bool restored=false;
    for (int i=l.active;i<l.springs.n;++i) {
        const auto& e=l.springs.e[i];
        auto* local=reinterpret_cast<float*>(l.rig.buf+size_t(e.slot)*48)+4;
        if (!memcmp(local,e.lt,sizeof e.lt)) {
            memcpy(local,e.bt,sizeof e.bt);
            restored=true;
        }
    }
    l.springs.n=l.active;
    if (l.active) jg_solve(&l.springs,skel,nullptr,l.rig.buf);
    else {
        if (restored) reinterpret_cast<void (*)(uintptr_t)>(g_base+S_SKEL_UPDATE.rva)(skel);
        l.route.store(0);
    }
}
void pose(uintptr_t skel)
{
    if (!skel || !live.load(std::memory_order_relaxed)) return;
    for (auto& l:lanes) {
        if (l.route.load(std::memory_order_relaxed)!=skel) continue;
        if (l.busy.test_and_set(std::memory_order_acquire)) return;
#ifdef _MSC_VER
        __try { apply(l,skel); }
        __finally { l.busy.clear(std::memory_order_release); }
#else
        apply(l,skel);
        l.busy.clear(std::memory_order_release);
#endif
        return;
    }
}
} // namespace npc_motion
