// Script thread resolves the two real actors. The pose callback only checks
// the published pool identity and slot map. It never calls a game native.
bool cf_current(const CfIdentity& k)
{
    uintptr_t pool=0;
    RawPool raw{};
    uint32_t state=0;
    return LeadScan::readPool(pool,raw) && pool==k.pool && raw.storage==k.storage &&
        raw.slots==k.slots && raw.stride==k.stride && k.index<raw.capacity &&
        rd(raw.slots+sizeof(state)*k.index,state) && state==k.state &&
        (state & raw.mask)==raw.mask && LeadScan::modelAt(k.actor)==k.model;
}
CfIdentity cf_key(uintptr_t p,vise::NativeHandle h,uint32_t who)
{
    CfIdentity k;
    RawPool raw{};
    if(!p || !h.valid() || !LeadScan::readPool(k.pool,raw) || p<raw.storage ||
        (p-raw.storage)%raw.stride || (p-raw.storage)/raw.stride>=raw.capacity) return {};
    k.actor=p;
    k.owner=who==PERSCHAR_JASON;
    k.load=g_load_over_gen;
    k.lo=h.lo;
    k.hi=h.hi;
    k.index=uint32_t((p-raw.storage)/raw.stride);
    k.storage=raw.storage;
    k.slots=raw.slots;
    k.stride=raw.stride;
    k.model=LeadScan::modelAt(p);
    k.current=cf_current;
    if(!rd(k.slots+sizeof(k.state)*k.index,k.state) || !cf_current(k) ||
       !story_model(who,p) || !bs_same(entity_guid(p),h) || !exists(h)) return {};
    return k;
}
CfIdentity cf_companion(uint32_t who,uintptr_t mine,vise::NativeHandle me)
{
    if(!g_lead_scan.ready || !g_cfg.shape || !g_gt_on || g_gt_test || g_gt_pend>=0 ||
       g_story_manual || g_story_editor_hide || shower_active(who) || wd_at_work()) return {};
    auto model=who==PERSCHAR_JASON ? CC_DOLL_JASON : LeadScan::lucia;
    auto actors=g_lead_scan.find(model,me);
    // The scan, story_model and the duplicate check already recognise both
    // Lucia models. Try her alternate only when no stock candidate exists.
    if(actors.empty() && who==PERSCHAR_LUCIA && g_lucia_model && g_lucia_model!=model){
        model=g_lucia_model;
        actors=g_lead_scan.find(model,me);
    }
    if(actors.size()!=1) return {};
    const auto [p,h]=actors.front();
    if(!p || p==mine || bs_same(me,h) || p==cc_doll_ptr() || p==g_doll_leaving ||
       p==g_tw_ptr || g_editor_peds.count(p) || wself_standin(p,h) || pg_listed(p) ||
       bs_is_body(h) || gt_who_of(p)!=who || !gt_ped_live(p)) return {};
    // A newly spawned duplicate may not yet be in the completed lead scan.
    // Count stock and alternate models together. Never guess between them.
    unsigned matches=0;
    bool found=false;
    visit_ped_pool([&](const RawPool&,size_t,uint32_t,uintptr_t actor,uint64_t m){
        if(m==model || (who==PERSCHAR_LUCIA && (m==LeadScan::lucia || (g_lucia_model && m==g_lucia_model)))) {
            ++matches;
            if(actor==p && m==model) found=true;
        }
    });
    if(matches!=1 || !found) return {};
    return cf_key(p,h,who);
}
// Script thread only. Read the same fit rows as creator.inc, once per
// mirror revision. Never replace the current player's g_cf_v.
CfClothes cf_clothes(uint32_t who,const ProfileMirror& mirror)
{
    struct Cache { uint64_t serial=0; CfClothes clothes; };
    static Cache cache[2];
    auto& c=cache[who==PERSCHAR_JASON];
    if(mirror.retry || !mirror.validFinish) return {};
    if(c.serial!=mirror.serial){
        c={};
        c.serial=mirror.serial;
        unsigned seen=0;
        bool validMotion=true;
        for(const auto& row:mirror.document.lines){
            if(who==PERSCHAR_LUCIA && row.starts_with("jiggle ")) {
                if(!c.clothes.motion.read(row,seen))validMotion=false;
                continue;
            }
            char key[40];
            float v=0;
            if(sscanf(row.c_str(),"fit %39s %f",key,&v)!=2 || !std::isfinite(v)) continue;
            for(int i=0;i<CF_AXIAL;++i)
                if(!strcmp(key,CF_CTLS[i].key)) c.clothes.cm[i]=std::clamp(v,CF_CTLS[i].lo,FIT_HI);
        }
        if(!validMotion)c.clothes.motion={};
    }
    return c.clothes;
}
void cf_world_tick()
{
    if(g_bs_on || g_load_now || g_load_screen || g_hl_transition || g_game_cut ||
       g_pe.on || g_subj.cross || g_wear_cross || story_saving() || bs_game_switching()) {
        cf_pause();
        g_finish_allowed=false;
        g_cf_dirty=true;
        return;
    }
    if(g_subj.on || g_cc.open) {
        g_cf_tracks[1].enabled.store(false);
        g_cf_tracks[2].enabled.store(false);
        if(!g_subj.on || !g_subj.tick || !g_cc.open || !g_subj.ptr || g_subj.ptr!=cc_doll_ptr() ||
           g_subj.ptr==real_player_ptr()) {cf_pause();return;}
        if(!cf_need() && !g_cf_live.load())return;
        if(g_subj.who!=g_who_played || (g_who_played!=PERSCHAR_LUCIA && g_who_played!=PERSCHAR_JASON)){
            cf_pause();return;
        }
        // The editor can recycle a copy at the same address. Pin the same
        // pool generation and verified story model as in gameplay.
        const auto key=cf_key(g_subj.ptr,g_subj.h,g_subj.who);
        if(!key.actor){cf_pause();return;}
        if(!g_cf_tracks[0].enabled.load())g_cf_dirty=true;
        cf_tick(key);
        return;
    }
    if(!g_finish_allowed || !who_fresh() || player_ptr()!=real_player_ptr()) {
        cf_pause();g_finish_allowed=false;return;
    }
    const auto who=g_who_played==PERSCHAR_JASON ? PERSCHAR_LUCIA : PERSCHAR_JASON;
    const auto& mirror=cc_mirror(who);
    auto clothes=cf_clothes(who,mirror);
    if(g_pose_stops[PP_BOUNCE].off.load()) clothes.motion={};
    const bool needOther=clothes.active() || mirror.proportions.scaled() || g_cf_tracks[1+(who==PERSCHAR_JASON)].live.load();
    if(!needOther && !cf_need() && !g_cf_tracks[1+(g_who_played==PERSCHAR_JASON)].live.load()) {
        cf_pause();
        return;
    }
    const auto me=real_player_ped();
    const auto mine=real_player_ptr();
    const auto player=cf_key(mine,me,g_who_played);
    if(!player.actor) { cf_pause();return; }
    CfIdentity other{};
    if(needOther && !mirror.retry && mirror.validFinish) {
        // Avoid walking the entire population every frame for a saved spring.
        // Recheck generation, model and both skeletons on every use.
        static double due=0;
        static CfIdentity cached{};
        const bool motionOnly=(clothes.motion.active(0) || clothes.motion.active(1)) &&
            !mirror.proportions.scaled() && std::all_of(std::begin(clothes.cm),std::end(clothes.cm),[](float v){return v==0;});
        if(!motionOnly) other=cf_companion(who,mine,me);
        else if(g_lead_scan.ready && g_cfg.shape && g_gt_on && !g_gt_test && g_gt_pend<0 &&
                !g_story_manual && !g_story_editor_hide && !shower_active(who) && !wd_at_work()) {
            if(g_now>=due || g_now<due-.4 || cached.load!=g_load_over_gen) {
                cached=cf_companion(who,mine,me);
                cached.load=g_load_over_gen;
                due=g_now+.4;
            }
            if(cached.actor && cf_current(cached) && cached.actor!=mine && gt_who_of(cached.actor)==who &&
               !pg_listed(cached.actor) && !g_editor_peds.count(cached.actor)) other=cached;
        } else { cached={}; due=0; }
    }
    cf_frame(player,other,mirror.proportions,story_saving() || mine!=real_player_ptr() || !who_fresh(),clothes);
}
