// Private drafts never enter the world registry. Only npc_world_tick can
// nominate a world actor, after its usual matching-model and adult checks.
namespace npc_fx {
using Handle=vise::NativeHandle;
struct Actor {
    uintptr_t p=0;
    Handle h{};
    uint64_t model=0;
    uint32_t load=0, generation=0;
    int session=0, slot=-1, wet=0;
    double seen=0, check=0, refresh=0;
    bool verified=false, failed=false;
    NpcEffects bound;
    npc_motion::Rig rig;

    void reset() {
        npc_motion::release(slot);
        *this={};
    }
    bool same(uintptr_t ptr,Handle id,uint64_t m,int visit) const {
        return p && p==ptr && same_h(h,id) && model==m && session==visit && load==g_load_over_gen;
    }
    void select(uintptr_t ptr,Handle id,uint64_t m,int visit) {
        if (!same(ptr,id,m,visit)) {
            reset();
            p=ptr; h=id; model=m; session=visit; load=g_load_over_gen;
        }
        seen=g_now;
    }
};
Actor copy;
bool swapping=false;
std::map<uintptr_t,Actor> world;

void pause()
{
    if (!copy.p && world.empty()) return;
    npc_motion::stop();
    copy.reset();
    for (auto& [_,a]:world) a.reset();
    world.clear();
}
bool blocked()
{
    return !g_pool_ok || !g_spawn_ok || !g_wear_ok || swapping || g_bs_on || g_hl_transition ||
           g_game_cut || in_load() || story_saving();
}
bool target()
{
    return g_cc.open && !g_cc.cmp && !g_subj.on && g_pe.on && g_pe.base_ok &&
           g_pe.fx_ptr==g_doll.ptr && g_pe.fx_lo==g_doll.h.lo && g_pe.fx_hi==g_doll.h.hi &&
           g_pe.fx_load==g_load_over_gen && g_pe.session>0 && !g_pe.look_apply && g_npc.checked && g_pe.model &&
           g_pe.model==g_npc.model && g_pe.model==g_doll.model && g_pe.who==g_npc.who &&
           g_pe.who==g_doll.who && g_doll.who==g_doll.want_who && g_doll.want &&
           !g_doll.mir && !cc_doll_unseen() && cc_doll_ptr() && g_editor_peds.count(g_doll.ptr);
}
bool current(const Actor& a)
{
    const auto me=real_player_ptr();
    const auto player=real_player_ped();
    if (!me || !player.valid() || a.p==me || same_h(player,a.h) || a.load!=g_load_over_gen ||
        !a.h.valid() || !variants::allowed(a.model) || !gt_ped_live(a.p) || !same_h(entity_guid(a.p),a.h) ||
        !exists(a.h) || entity_model(a.h)!=a.model || bs_is_body(a.h) || a.p==g_tw_ptr ||
        (!a.session && a.p==g_doll_leaving) || (g_subj.on && a.p==g_subj.ptr)) return false;
    if (a.session) return target() && a.same(g_doll.ptr,g_doll.h,g_pe.model,g_pe.session);
    const auto it=g_editor_peds.find(a.p);
    return (it==g_editor_peds.end() || (it->second>0 && it->second<=g_now)) &&
           !cc_doll_is(a.h) && a.p!=cc_doll_ptr() && !wself_standin(a.p,a.h);
}
bool adult(const Actor& a)
{
    std::string why;
    // The appearance-only head must never become an equipped item.
    std::vector<Item> worn;
    return checked_outfit(a.h,a.p,a.model,worn,why) && current(a);
}
bool ready()
{
    if (!copy.verified || g_now>=copy.check || blocked() || !target() ||
        !copy.same(g_doll.ptr,g_doll.h,g_pe.model,g_pe.session)) return false;
    // A row event can arrive on another script. Queue only the draft
    // value there. run() rechecks the live actor on its owner's turn.
    return in_owner_script(g_doll.owner) ? current(copy) :
           copy.p!=real_player_ptr() && gt_ped_live(copy.p) && same_h(entity_guid(copy.p),copy.h);
}
void observe(uintptr_t p,Handle h,const NpcEdit& e)
{
    auto& a=world[p];
    a.select(p,h,e.model,0);
    if (a.generation!=e.gen) a.check=0;
    a.generation=e.gen;
}
bool wetness(Handle h,int wet)
{
    vise::NativeCall nc{};
    nc.push_handle(h);
    if (!wet) return call(0x255BC181638DF889ULL,nc); // CLEAR_PED_WETNESS
    nc.push_f32(float(wet)/100.f);
    return call(0x8F175D3406300A44ULL,nc); // _SET_PED_WETNESS_AMOUNT
}
void run(Actor& a,const NpcEffects& fx)
{
    // Never touch a private ped from a different script. Expire its
    // binding if that script stops running.
    if (a.session && !in_owner_script(g_doll.owner)) {
        if (g_now>=a.check) a.verified=false, npc_motion::release(a.slot);
        return;
    }
    const bool changed=fx!=a.bound;
    const bool verify=g_now>=a.check || changed;
    if (!current(a) || !fx.valid()) { a.reset(); return; }
    if (verify) {
        a.check=g_now+.5;
        a.bound=fx;
        a.verified=adult(a);
        if (!a.verified) {
            npc_motion::release(a.slot);
            a.rig={};
            return;
        }
        if (a.session || a.slot>=0 || fx.active(0) || fx.active(1)) a.rig=npc_motion::probe(a.p,a.model);
        else a.rig={};
        if (!current(a)) { a.reset(); return; }
        npc_motion::bind(a.slot,a.session!=0,a.rig,fx);
    }
    if (!a.verified) return;
    // Only clear a wet override that succeeded on this exact actor.
    if ((a.wet!=fx.wet && (!a.failed || changed)) || (g_now>=a.refresh && (a.wet || fx.wet))) {
        a.refresh=g_now+.5;
        a.failed=!wetness(a.h,fx.wet);
        if (!a.failed) a.wet=fx.wet;
    }
}
void tick()
{
    if (!copy.p && world.empty() && !g_pe.on) return;
    if (blocked()) { pause(); return; }
    if (target()) {
        copy.select(g_doll.ptr,g_doll.h,g_pe.model,g_pe.session);
        run(copy,g_pe.effects);
    } else if (copy.p) copy.reset();
    for (auto it=world.begin();it!=world.end();) {
        auto& a=it->second;
        const auto saved=std::find_if(g_npc_edits.begin(),g_npc_edits.end(),[&](const NpcEdit& e){return e.model==a.model;});
        if (g_now-a.seen>.75 || !gt_ped_live(a.p) || !same_h(entity_guid(a.p),a.h)) {
            a.reset();
        } else if (saved==g_npc_edits.end() || !saved->effects.any()) {
            // Confirmed removal. Give a matching pose one chance to drop
            // held offsets. Never clear wetness on a recycled handle.
            run(a,{});
            if (!a.verified || (!a.wet && (a.slot<0 || !npc_motion::lanes[a.slot].route.load()))) a.reset();
        } else if (saved->gen!=a.generation) {
            // Wait for npc_world_tick to nominate it for the newer edit.
            npc_motion::release(a.slot);
        } else if (g_now>=a.check) run(a,saved->effects);
        if (!a.p) it=world.erase(it);
        else ++it;
    }
}

bool offered(int i)
{
    const int mask=copy.rig.mask;
    return i>=0 && i<JG_N && (mask & (i==0 ? 1 : i==1 || i==JG_HEIGHT ? 2 : 3));
}
void rows(CcView& v)
{
    if (!ready()) {
        cc_row(v,4,"Wet skin and Motion need a verified adult preview.");
        return;
    }
    const auto& fx=g_pe.effects;
    char b[48];
    snprintf(b,sizeof b,"%d %%",fx.wet);
    cc_row_slider(v,"Wet skin",fx.wet?b:"as the game has it",float(fx.wet),0,100,0,fx.wet!=0,A_PE_WET,0);
    v.rows.back().transaction=g_pe.session;
    if (copy.failed) cc_row(v,4,"The game did not accept wet skin. Retrying.");
    cc_row(v,2,"Motion (Jiggle)");
    if (!copy.rig.mask) cc_row(v,4,"No supported motion bone pair available.");
    for (int i=0;i<JG_N;++i) if (offered(i)) {
        const auto& k=JG_CTLS[i];
        const float x=fx.motion[i];
        if (i==JG_HEIGHT) snprintf(b,sizeof b,"%+.0f mm",x);
        else snprintf(b,sizeof b,"%.0f %%",x*100.f);
        cc_row_slider(v,k.label,i<2 && !x?"off":b,x,k.lo,k.hi,k.def,x!=k.def,A_PE_JG,i);
        v.rows.back().transaction=g_pe.session;
    }
    if (!g_pe.fx_undo.past.empty()) {
        cc_row(v,0,"Undo Wet skin or Motion",A_PE_FX_UNDO,g_pe.session);
        v.rows.back().transaction=g_pe.session;
    }
}
void set(const CcRow& r,bool drag,float frac,int step,bool reset)
{
    if (g_cc.page!=P_BODY || !ready() || r.transaction!=uint64_t(g_pe.session) ||
        (drag && !std::isfinite(frac))) return;
    if (drag) frac=std::clamp(frac,0.f,1.f);
    auto next=g_pe.effects;
    int key=JG_N;
    if (r.act==A_PE_WET && !r.arg) {
        const float x=reset ? 0 : drag ? frac*100.f : next.wet+step*5.f;
        next.wet=int(std::round(std::clamp(x,0.f,100.f)));
    } else if (r.act==A_PE_JG && offered(r.arg) && copy.rig.current()) {
        key=r.arg;
        const auto& k=JG_CTLS[key];
        const float scale=key==JG_HEIGHT?1.f:20.f;
        const float x=reset ? k.def : drag ? k.lo+frac*(k.hi-k.lo) : next.motion[key]+step/scale;
        next.motion[key]=std::round(std::clamp(x,k.lo,k.hi)*scale)/scale;
    } else return;
    if (g_pe.fx_undo.change(g_pe.effects,next,g_now,reset?-1:key)) g_pe.changed();
}
void undo(const CcRow& r)
{
    if (g_cc.page==P_BODY && ready() && r.arg==g_pe.session && r.transaction==uint64_t(g_pe.session) &&
        g_pe.fx_undo.undo(g_pe.effects)) g_pe.changed();
}
} // namespace npc_fx
