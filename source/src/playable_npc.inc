// Script thread, inside the dress gate lock. This is the real player, never
// a CcDoll or a story subject. Neither PeSession nor the world registry is
// a destination for these edits. No private file is read on actor arrival.
namespace played_npc {
using Handle=vise::NativeHandle;
using Items=std::vector<Item>;
struct Identity {
    uintptr_t ptr=0, maker=0, pool=0, slot=0, storyPtr=0;
    uint32_t generation=0;
    Handle h{}, story{};
    uint64_t model=0;
    uint32_t load=0, thread=0, lead=0, character=0;
};
struct Look {
    std::map<uint32_t,float> body;
    float size=0;
    NpcEffects fx;
    std::map<int,uint32_t> clothes;
    bool operator==(const Look&) const = default;
};
struct Request {
    uint32_t collection=0xffffffff;
    StreamId stream{};
    PendingOutfit change;
    Look next;
    int action=0;
    uint64_t visit=0;
    bool sent=false;
};
struct Session {
    Identity id;
    double since=0, pressedUntil=0, lastOwner=0, nextFx=0, lastEdit=0;
    uint64_t visit=0;
    int page=0, selected=0, kind=-1, lane=-1, sex=0, lastControl=-1;
    bool captured=false;
    std::string name, note;
    Items original, worn;
    Item proof{};  // appearance-only head, never inserted into a collection
    float own=0;
    std::map<uint32_t,float> base;
    Look current, entry;
    std::vector<Look> history;
    Request pending;
    npc_motion::Rig rig;
    CcKey esc, up, down, left, right, enter, prior, next, del;
} s;
enum { Body, Motion, Clothes, Private, Pages };
enum { Control=2300, Size, Wet, Spring, Category, Wear, Original, SavePrivate, LoadPrivate,
       UndoPrivate, ResetPrivate, Cancel, Keep, Story };
bool visible() { return s.visit!=0; }
bool tracking() { return s.id.ptr!=0; }
bool pending() { return s.pending.visit!=0; }

bool pool_slot(Identity& a)
{
    RawPool raw{};
    if (!gt_ped_live(a.ptr) || !rd(g_base+RVA_PED_POOL,a.pool) || !rd(a.pool,raw) ||
        raw.stride<0x40 || raw.stride>0x4000 || a.ptr<raw.storage ||
        (a.ptr-raw.storage)%raw.stride || (a.ptr-raw.storage)/raw.stride>=raw.capacity) return false;
    a.slot=raw.slots+(a.ptr-raw.storage)/raw.stride*4;
    return rd(a.slot,a.generation) && raw.mask && (a.generation & raw.mask)==raw.mask;
}
bool same_player()
{
    const auto& a=s.id;
    Identity now; now.ptr=a.ptr;
    if (!g_spawn_ok || !a.ptr || a.load!=g_load_over_gen || a.ptr!=real_player_ptr() ||
        !pool_slot(now) || a.pool!=now.pool || a.slot!=now.slot || a.generation!=now.generation ||
        !bs_same(a.h,entity_guid(a.ptr)) ||
        sk_model_of(a.ptr)!=a.model || !bs_same(real_player_ped(),a.h) ||
        played_character()!=a.character) return false;
    if (!a.maker) return !g_bs_on && g_bs.st==BodySwap::Off && !bs_is_body(a.h);
    return g_bs_on && !importedBody && g_bs.st==BodySwap::On && g_bs.model==a.model &&
        bs_same(g_bs.body,a.h) && bs_same(g_bs.story,a.story) && !bs_same(a.story,a.h) &&
        a.lead==g_bs.who && g_bs.owner==a.maker && g_bs.owner_key==a.thread &&
        !g_bs_back_ask && !g_bs.reopen;
}
bool owner() { return !s.id.maker || bs_in_maker(s.id.maker,s.id.thread); }
bool free_roam()
{
    if (!g_pool_ok || !g_spawn_ok || !g_wear_ok || !g_shape_ok || in_load() ||
        g_cc.open || g_subj.on || g_pe.on || g_doll.st!=CcDoll::Off || g_doll.want ||
        g_ccwho.state==2 || cc_release_pending() || ch_hold() || importSwitch.busy() ||
        imported::visual::live() || (g_import_panel && !visible()) || g_bs_sv || g_bs_sq ||
        clock_still::mission()!=0) return false;
    // gt_tick isn't run while a trainer is in control. Its cached cutscene
    // and handoff flags cannot establish free roam here.
    uint8_t busy=1;
    for (auto q:{bsn::IS_CUTSCENE_PLAYING,bsn::CHARACTER_SWAP_ACTIVE,bsn::IS_PLAYER_SWITCH_IN_PROGRESS,
                 bsn::IS_SAVE_IN_PROGRESS,bsn::IS_AUTOSAVE_QUEUED,clock_still::LOADING_SCREEN,
                 clock_still::FADED_OUT,clock_still::FADING_OUT})
        if (clock_still::ask(q)!=0) return false;
    vise::NativeCall arrest{};
    arrest.push_i32(0); arrest.push_bool(true);
    return call(bsn::IS_PLAYER_BEING_ARRESTED,arrest) && !arrest.return_bool() &&
        safe_read(g_base+bsn::RVA_SWITCH_BUSY,&busy,1) && !busy;
}
bool current()
{
    const auto& a=s.id;
    if (!owner() || !same_player() || !free_roam() || !variants::allowed(a.model) ||
        model_child(a.model) || !exists(a.h) || is_human(a.h)!=1 ||
        a.model==0x89B0C5E1AC3B87C7ull || a.model==0x8E4888A9487A0089ull ||
        entity_model(a.h)!=a.model ||
        g_editor_peds.count(a.ptr) || a.ptr==g_tw_ptr || a.ptr==g_doll_leaving ||
        cc_doll_is(a.h) || wself_standin(a.ptr,a.h) ||
        bs_q(bsn::IS_PED_DEAD_OR_DYING,a.h,1)!=0 || bs_q(bsn::IS_ENTITY_DEAD,a.h)!=0 ||
        bs_q(bsn::IS_PED_RAGDOLL,a.h)!=0 || bs_q(bsn::IS_PED_ON_FOOT,a.h)!=1 ||
        bs_q(bsn::IS_PED_IN_ANY_VEHICLE,a.h)!=0 || bs_q(bsn::IS_ENTITY_VISIBLE,a.h)!=1)
        return false;
    if (!a.maker) return true;
    // Resolve the hidden story body once on its creator's turn. Every
    // subsequent check is constant-time, including both halves of its GUID.
    if (!s.id.storyPtr) s.id.storyPtr=ped_ptr_by_handle(a.story);
    return a.thread && exists(a.story) && gt_ped_live(a.storyPtr) &&
        bs_same(a.story,entity_guid(a.storyPtr)) && story_model(a.lead,a.storyPtr);
}
bool verified(Items& worn)
{
    std::string why;
    Item proof{};
    if (!current() || !checked_outfit(s.id.h,s.id.ptr,s.id.model,worn,why,&proof) || !same_player()) return false;
    // An adult head from an unrelated model cannot certify an unknown
    // player. Only the stock table can certify a specific model/head pair.
    auto stock=[](Item i) {
        return i.h && stock_heads::lookup(s.id.model,i.h,i.v)==stock_heads::Evidence::verified;
    };
    if (!model_adult(s.id.model) && !stock(proof) && !std::any_of(worn.begin(),worn.end(),stock)) return false;
    s.proof=proof;
    return true;
}
bool safe_outfit(Items items)
{
    std::string why;
    Items app;
    if (s.proof.h) app.push_back(s.proof);
    return person_capture::check(items,app,s.id.model,why) && src_adult(items,s.id.ptr,s.id.model,why);
}
void drop()
{
    auto& r=s.pending;
    if (pending() && !in_load() && r.change.load==g_load_over_gen && stream_current(r.collection,r.stream))
        coll_release(r.collection);
    r={};
}
void hide()
{
    if (!visible()) return;
    drop();
    cc_cam_close();
    g_import_panel=false;
    cc_menu_controls();
    std::scoped_lock lock(g_ccui.vx,g_ccui.mx);
    if (g_ccui.view.import_id==s.visit) {
        g_ccui.ev.clear();
        publish_panel(g_ccui.view,CcView{});
    }
    s.visit=0;
}
void leave()
{
    // No undo, clear-wetness or native outfit call on a departed actor.
    npc_motion::release(s.lane);
    hide();
    s=Session{};
}
bool known(uint32_t id)
{
    return id && !cc_never(id) && std::any_of(std::begin(CC_NAMES),std::end(CC_NAMES),
        [id](const auto& c){return c.id==id;});
}
bool available(int group)
{
    return group>=0 && group<JG_N && (s.rig.mask & (group==0?1:group==1 || group==JG_HEIGHT?2:3));
}
bool catalogue() { return g_req_ok && g_wd_slots_done && wd_kits_ready() && !g_wd_kind_slots.empty() && !g_wd_unavailable; }
bool category(int k)
{
    // Only individual clothing and accessories. Never a whole outfit,
    // identity, anatomy, arbitrary file item or a custom model.
    return k>=0 && k<=28 && k<WD_N;
}
bool offered(const wd::Piece& p)
{
    if (!catalogue() || !category(p.cat) || !p.h || in(zt::CHILD_ITEMS,p.h) ||
        (!s.sex && p.sex) || !wd_fits(p,s.sex) || !wd_usable(p)) return false;
    for (auto h:g_wd_kits[&p-wd::PIECES].items)
        if (!h || in(zt::CHILD_ITEMS,h) || story_body::model_slot(h)==story_body::head) return false;
    return true;
}
bool valid(const Look& x)
{
    if (!x.fx.valid() || !std::isfinite(x.size) || (x.size && (!s.own ||
        x.size<std::max(CC_MIN_SIZE,s.own) || x.size>CC_MAX_SIZE))) return false;
    for (const auto& [id,v]:x.body)
        if (!known(id) || !s.base.count(id) || !std::isfinite(v) || v<CC_MIN_CTL || v>CC_MAX_CTL) return false;
    for (auto [k,h]:x.clothes) {
        const auto* p=wd_find(h);
        if (!p || p->cat!=k || !offered(*p)) return false;
    }
    for (int i=0;i<JG_N;++i)
        if (x.fx.motion[i]!=JG_CTLS[i].def && !available(i)) return false;
    return true;
}
#include "playable_profile.inc"

bool open_visit(const Items& worn)
{
    static uint64_t serial=0;
    if (!s.captured) {
        s.original=s.worn=worn;
        const auto values=read_body(s.id.ptr);
        for (auto [id,v]:values)
            if (known(id) && std::isfinite(v) && v>=CC_MIN_CTL && v<=CC_MAX_CTL) s.base.emplace(id,v);
        float m[16];
        if (safe_read(s.id.ptr+0x40,m,sizeof m) && std::isfinite(m[7]) && std::fabs(m[7]-m[11])<1e-5f &&
            1.f+m[7]>=SRC_MIN_STATURE/1.435f && 1.f+m[7]<=CC_MAX_SIZE) s.own=1.f+m[7];
        s.sex=wd_sex_of_model(s.id.model);
        s.name="Current NPC";
        const auto& hashes=cc_people_hashes();
        for (size_t i=0;i<std::min(hashes.size(),g_people.size());++i)
            if (hashes[i]==s.id.model) { s.name=g_people[i].second; break; }
        s.captured=true;
    }
    if (worn!=s.worn || !current()) return false;
    s.rig=npc_motion::probe(s.id.ptr,s.id.model,true);
    cc_ui_start();
    if (!g_ccui.th || !same_player()) return false;
    s.visit=(1ull<<63) | ++serial;
    s.entry=s.current;
    s.history.clear();
    s.page=Body; s.kind=-1; s.selected=0; s.lastControl=-1;
    s.note="Live preview on this player only.";
    g_import_panel=true;
    g_panel_loading.store(false);
    cc_menu_controls();
    cc_cam_view(2);
    {
        std::lock_guard<std::mutex> lock(g_ccui.mx);
        g_ccui.ev.clear();
    }
    if (HWND wnd=g_cc_wnd.load()) PostMessageW(wnd,WM_NULL,0,0);
    logf("F5: private playable NPC %016llx, owned swap %d", (unsigned long long)s.id.model,int(s.id.maker!=0));
    return true;
}

// Only differences owned by this visit are written. In particular, opening,
// saving and closing never recapture a base into any of the story files.
bool body(const Look& x)
{
    const auto p=s.id.ptr;
    const auto store=store_of(p);
    if (!store && (!x.body.empty() || !s.current.body.empty())) return false;
    const auto live=read_body(p);
    std::vector<std::pair<uint32_t,float>> change;
    for (auto [id,base]:s.base) {
        if (!x.body.count(id) && !s.current.body.count(id)) continue;
        auto found=std::find_if(live.begin(),live.end(),[id](auto v){return v.first==id;});
        if (found==live.end() || !std::isfinite(found->second)) return false;
        float v=x.body.count(id)?x.body.at(id):base;
        if (std::fabs(found->second-v)>1e-4f) change.emplace_back(id,v);
    }
    if (!same_player() || store_of(p)!=store) return false;
    if (x.size!=s.current.size) {
        const float want=(x.size?x.size:s.own)-1.f;
        float m[16];
        if (!safe_read(p+0x40,m,sizeof m) || !std::isfinite(m[7]) ||
            (std::fabs(m[7]-want)>1e-5f && !frame_set(p,want))) return false;
    }
    for (auto [id,v]:change) {
        if (!same_player() || store_of(p)!=store) return false;
        set_param(store,id,v);
    }
    return true;
}
void effects(const Look& x,bool refresh)
{
    if ((x.fx.wet!=s.current.fx.wet || (refresh && x.fx.wet)) && same_player() &&
        !npc_fx::wetness(s.id.h,x.fx.wet)) s.note="Wet skin was refused.";
    if (x.fx.active(0) || x.fx.active(1) || s.lane>=0) {
        if (refresh) s.rig=npc_motion::probe(s.id.ptr,s.id.model,true);
        if (!same_player() || !s.rig.current()) npc_motion::release(s.lane);
        else npc_motion::bind(s.lane,true,s.rig,x.fx);
    }
    s.nextFx=g_now+.5;
}
void commit(const Look& x,int action)
{
    if (!valid(x) || !current() || !body(x)) { s.note="Could not verify this body."; return; }
    s.note="Preview on this player only.";
    effects(x,false);
    if (action==UndoPrivate) s.history.pop_back();
    else if (action!=Cancel && (s.lastControl!=action || action<3000 || g_now-s.lastEdit>.4)) {
        if (s.history.size()>=64) s.history.erase(s.history.begin());
        s.history.push_back(s.current);
    }
    s.current=x;
    s.lastControl=action; s.lastEdit=g_now;
    if (action==Cancel) hide();
}
bool request(const Look& x,int action,const Items& live)
{
    WearSet edits;
    for (auto [k,h]:x.clothes) edits.kinds[k]={wd_catalog_item(h)};
    const Items want=wd_merge(s.original,edits,false,false,false);
    if (want.empty() || want.size()>=255 || !safe_outfit(want)) return false;
    const auto c=coll_new();
    if (!coll_valid(c)) return false;
    int bad=0;
    std::string ref;
    std::vector<uint32_t> refused;
    insert_items(c,want,&bad,&ref,&refused);
    StreamId id{};
    if (bad || !same_player() || !stream_start(c,id)) { coll_release(c); return false; }
    auto& r=s.pending;
    r.visit=s.visit; r.collection=c; r.stream=id; r.next=x; r.action=action;
    r.change.begin(s.id.h,s.id.load,g_now,live,want);
    s.note="Waiting for clothes. Esc cancels.";
    return true;
}
void finish(const Items& live)
{
    auto& r=s.pending;
    if (!visible() || r.visit!=s.visit || !r.change.current(s.id.h,g_load_over_gen,g_now) ||
        !stream_current(r.collection,r.stream) || !current()) {
        drop(); s.note="Outfit request expired."; return;
    }
    if (!r.sent) {
        if (live!=r.change.before) { leave(); return; }
        if (!request_loaded(r.stream)) return;
        bool complete=false;
        auto built=coll_items(r.collection,&complete);
        Items check;
        if (!complete || !valid(r.next) || !safe_outfit(built) ||
            !verified(check) || check!=live ||
            !apply_outfit_change(r.change,s.id.h,r.collection,r.stream,[] {
                Items now;
                return verified(now) && now==s.pending.change.before;
            })) {
            drop(); s.note="Outfit refused. Nothing else applied."; return;
        }
        r.sent=true;
        s.note="Checking the new outfit.";
        return;
    }
    if (live==r.change.before && !wd_preview_complete(r.change.wanted,live)) return;
    if (!wd_preview_complete(r.change.wanted,live)) { leave(); return; }
    s.worn=live;
    auto next=r.next;
    int action=r.action;
    drop();
    s.rig=npc_motion::probe(s.id.ptr,s.id.model,true);
    commit(next,action);
}

CcView view()
{
    CcView v;
    v.open=v.model_edit=true;
    v.import_id=v.view_session=s.visit;
    v.who=3; v.npc=s.name; v.base=s.name;
    v.tabs={"Body","Motion","Clothes","Private"};
    v.tab_changed.resize(Pages);
    v.tab=s.page; v.note=s.note; v.cam=g_ccam.view;
    v.can_save=v.can_reset=!pending(); v.can_cmp=false;
    v.can_undo=!pending() && !s.history.empty();
    v.keys="PgUp/PgDn tabs   F5 keep on player   Esc cancel";
    auto slider=[&](const char* label,float val,float lo,float hi,float base,int action,int arg) {
        char b[32];
        snprintf(b,sizeof b,"%.3f",val);
        cc_row_slider(v,label,b,val,lo,hi,base,val!=base,action,arg);
    };
    auto& x=s.current;
    if (s.page==Body) {
        if (s.own && s.own<CC_MAX_SIZE)
            slider("Size",x.size?x.size:s.own,s.own,CC_MAX_SIZE,s.own,Size,0);
        if (s.base.empty()) cc_row(v,4,"No named body controls on this rig.");
        for (size_t i=0;i<std::size(CC_NAMES);++i) {
            const auto& c=CC_NAMES[i];
            if (!s.base.count(c.id)) continue;
            const float b=s.base.at(c.id);
            slider(c.label,x.body.count(c.id)?x.body.at(c.id):b,CC_MIN_CTL,CC_MAX_CTL,b,Control,int(i));
        }
    } else if (s.page==Motion) {
        slider("Wet skin",float(x.fx.wet),0,100,0,Wet,0);
        cc_row(v,2,"Motion (Jiggle)");
        if (!s.rig.mask) cc_row(v,4,"No supported motion bone pair available.");
        for (int i=0;i<JG_N;++i) if (available(i)) {
            const auto& c=JG_CTLS[i];
            slider(c.label,x.fx.motion[i],c.lo,c.hi,c.def,Spring,i);
        }
    } else if (s.page==Clothes) {
        if (!catalogue()) cc_row(v,4,(!g_req_ok || g_wd_unavailable)?"Wardrobe unavailable.":"Reading the wardrobe...");
        else if (s.kind<0) {
            for (int i=0;i<WD_N;++i) if (category(i))
                cc_row(v,0,wd::CATS[i].name,Category,i,x.clothes.count(i)?"Changed":"");
        } else {
            cc_row(v,0,"All categories",Category,-1);
            cc_row(v,0,"Restore original category",Original,s.kind);
            for (const auto& p:wd::PIECES) if (p.cat==s.kind && offered(p)) {
                const bool on=x.clothes.count(s.kind) && x.clothes.at(s.kind)==p.h;
                cc_row(v,0,wd_label(p),Wear,int(&p-wd::PIECES),on?"On":"",on);
            }
            if (v.rows.size()==2) cc_row(v,4,"No compatible pieces in this category.");
        }
    } else {
        cc_row(v,0,"Keep on this player and close",Keep);
        cc_row(v,0,"Cancel this visit",Cancel);
        cc_row(v,0,"Save private look",SavePrivate);
        cc_row(v,0,"Load private look",LoadPrivate);
        if (v.can_undo) cc_row(v,0,"Undo last change",UndoPrivate);
        cc_row(v,0,"Reset to original",ResetPrivate);
        cc_row(v,4,"Only this player changes. Loading a look is manual.");
        cc_row(v,4,"No story saves, face swaps, skin tone or world edits here.");
        if (s.id.maker) cc_row(v,0,"Return to story editor",Story);
    }
    for (auto& r:v.rows) r.transaction=s.visit;
    v.sel=std::clamp(s.selected,0,std::max(0,int(v.rows.size())-1));
    return v;
}
void select(int page,int kind=-1)
{
    if (page<0 || page>=Pages) return;
    s.page=page; s.kind=kind; s.selected=0; s.lastControl=-1;
}
void act(int action,int i=0,float frac=0,int step=0,bool reset=false)
{
    if (!visible() || !std::isfinite(frac)) return;
    if (pending()) {
        if (action!=Cancel || s.pending.sent) { s.note="Wait for the outfit check."; return; }
        drop();
    }
    Items live;
    if (!verified(live) || live!=s.worn) { leave(); return; }
    if (action==Keep) { hide(); return; }
    if (action==Story && s.id.maker) {
        leave();
        bs_editor_wait(); // explicit hand-back only
        return;
    }
    if (action==SavePrivate) {
        s.note=save()?"Private look saved.":"Could not save the private look.";
        return;
    }
    Look x=s.current;
    auto value=[&](float old,float lo,float hi,float unit,float base) {
        float v=step?old+step*unit:lo+std::clamp(frac,0.f,1.f)*(hi-lo);
        return reset?base:std::clamp(std::round(v*1000.f)/1000.f,lo,hi);
    };
    switch (action) {
    case Category: if (category(i) || i==-1) select(Clothes,i); return;
    case Control: {
        if (i<0 || i>=int(std::size(CC_NAMES))) return;
        auto id=CC_NAMES[i].id;
        if (!s.base.count(id)) return;
        const float base=s.base.at(id);
        if (reset) x.body.erase(id);
        else x.body[id]=value(x.body.count(id)?x.body.at(id):base,CC_MIN_CTL,CC_MAX_CTL,.05f,base);
        action=3000+i; break;
    }
    case Size:
        if (!s.own || s.own>=CC_MAX_SIZE) return;
        x.size=value(x.size?x.size:s.own,s.own,CC_MAX_SIZE,.005f,s.own);
        if (x.size<=s.own+.0015f) x.size=0;
        else x.size=std::max(x.size,CC_MIN_SIZE);
        action=4000; break;
    case Wet: x.fx.wet=int(std::round(value(float(x.fx.wet),0,100,5,0))); action=4001; break;
    case Spring: {
        if (!available(i) || !s.rig.current()) return;
        const auto& c=JG_CTLS[i];
        x.fx.motion[i]=value(x.fx.motion[i],c.lo,c.hi,i==JG_HEIGHT?1.f:.05f,c.def);
        action=4010+i; break;
    }
    case Wear: {
        if (i<0 || i>=int(std::size(wd::PIECES))) return;
        const auto& p=wd::PIECES[i];
        if (p.cat!=s.kind || !offered(p)) return;
        std::erase_if(x.clothes,[&](const auto& pair){
            return (wd_alternatives(p.cat)&wd_bit(pair.first)) || wd_share_place(wd_places(p.h),wd_places(pair.second));
        });
        x.clothes[s.kind]=p.h;
        break;
    }
    case Original: if (i!=s.kind) return; x.clothes.erase(i); break;
    case LoadPrivate:
        if (!read(profile(),x)) { s.note="Missing or incompatible private look. Check the wardrobe and rig."; return; }
        break;
    case ResetPrivate: x={}; break;
    case UndoPrivate: if (s.history.empty()) return; x=s.history.back(); break;
    case Cancel: x=s.entry; break;
    default: return;
    }
    if (x==s.current) {
        if (action==Cancel) hide();
        return;
    }
    if (!valid(x) || !same_player()) { s.note="This look does not fit the player."; return; }
    if (x.clothes!=s.current.clothes) {
        if (!request(x,action,live)) s.note="Cannot load these clothes.";
    } else commit(x,action);
}

void input(bool f5)
{
    auto pad=cc_pad_tick(true,true);
    if (f5 || pad.toggle) { act(Keep); return; }
    if (pad.b || cc_key(VK_ESCAPE,s.esc,false)) { act(Cancel); return; }
    std::vector<CcEv> events;
    {
        std::lock_guard<std::mutex> lock(g_ccui.mx);
        if (g_ccui.view.import_id==s.visit) events.swap(g_ccui.ev);
    }
    for (const auto& e:events) {
        if (!visible()) return;
        if (!e.stamped || e.view_session!=s.visit || e.page!=s.page || !std::isfinite(e.f)) continue;
        auto v=view();
        if (!e.matches_row(v)) continue;
        using namespace editor_input;
        if (e.type==Close) { act(Keep); return; }
        if (e.type==Tab) select(e.a);
        else if (e.type==Save && v.can_save) act(SavePrivate);
        else if (e.type==Undo && v.can_undo) act(UndoPrivate);
        else if (e.type==ResetAll && v.can_reset) act(ResetPrivate);
        else if (e.type==Camera && e.a>=0 && e.a<=4) cc_cam_view(e.a);
        else if (e.type==Rotate) cc_cam_turn(-180.f*e.f,0);
        else if (e.type==Tilt) cc_cam_turn(0,90.f*e.f);
        else if (e.type==Zoom) cc_cam_zoom(e.f);
        else if (row_event(e.type) && e.a>=0 && e.a<int(v.rows.size())) {
            const auto& r=v.rows[e.a]; s.selected=e.a;
            if (r.kind==1 && (e.type==Slider || e.type==Reset)) act(r.act,r.arg,e.f,0,e.type==Reset);
            if (r.kind==0 && e.type==Press) act(r.act,r.arg);
        }
    }
    if (!visible()) return;
    if (pad.lb || cc_key(VK_PRIOR,s.prior,false)) select((s.page+Pages-1)%Pages);
    if (pad.rb || cc_key(VK_NEXT,s.next,false)) select((s.page+1)%Pages);
    if (pad.turn) cc_cam_turn(-140.f*pad.turn,0);
    if (pad.zoom) cc_cam_zoom(5.f*pad.zoom);
    const auto v=view();
    const int n=int(v.rows.size());
    const int dir=(pad.dn||cc_key(VK_DOWN,s.down,true))-(pad.up||cc_key(VK_UP,s.up,true));
    if (dir && n) s.selected=(v.sel+n+dir)%n;
    if (s.selected<0 || s.selected>=n) return;
    auto& r=v.rows[s.selected];
    const int step=(pad.rt||cc_key(VK_RIGHT,s.right,true))-(pad.lf||cc_key(VK_LEFT,s.left,true));
    const bool reset=cc_key(VK_DELETE,s.del,false);
    const bool press=pad.a||cc_key(VK_RETURN,s.enter,false);
    if (r.kind==1 && (step||reset)) act(r.act,r.arg,0,step,reset);
    if (r.kind==0 && press) act(r.act,r.arg);
}
void tick()
{
    g_story_open.until=0;
    g_key_waits={};
    g_editor_key.taken();
    const bool front=cc_front();
    const bool edge=cc_key(g_cfg.editor_vk,g_story_key,false);
    bool f5=edge && front;
    if (tracking() && !same_player()) { leave(); return; }
    if (!tracking()) {
        auto& a=s.id;
        a.ptr=real_player_ptr(); a.h=real_player_ped(); a.load=g_load_over_gen;
        if (!pool_slot(a)) { leave(); return; }
        a.model=sk_model_of(a.ptr);
        a.character=played_character();
        if (g_bs.st==BodySwap::On) {
            a.maker=g_bs.owner; a.thread=g_bs.owner_key; a.lead=g_bs.who; a.story=g_bs.story;
        }
        s.since=s.lastOwner=g_now;
        // A previous story skeleton must not win the pose callback.
        if (g_jg_live.exchange(nullptr)) g_jg_dirty=true;
    }
    if (!same_player() || (!owner() && !free_roam())) {
        if (f5) offnote::say(L"F5 unavailable",L"Choose a verified adult in free roam after the game finishes loading or saving.");
        leave(); return;
    }
    if (!front) {
        s.pressedUntil=0;
        if (visible()) { hide(); return; } // no queued clicks survive focus loss
    }
    if (!owner()) {
        if (f5 && g_now-s.since>=.5) s.pressedUntil=g_now+.35;
        if (g_now-s.lastOwner>1.) leave();
        return;
    }
    f5=f5 || (front && s.pressedUntil>g_now);
    s.pressedUntil=0;
    s.lastOwner=g_now;
    if (!current()) {
        if (f5) offnote::say(L"F5 unavailable",L"Stand on foot as a verified adult in free roam after loading or saving.");
        leave(); return;
    }
    if (g_now-s.since<.5 || g_now<s.since) {
        if (f5) offnote::say(L"F5 has to wait",L"Wait for this character to settle, then press F5 again.");
        return;
    }
    if (!visible() && !f5 && (!s.captured || g_now<s.nextFx ||
        (!s.current.fx.any() && !s.current.size && s.lane<0))) return;
    Items live;
    if (!verified(live)) {
        if (f5) offnote::say(L"F5 unavailable",L"Could not verify an adult outfit, appearance and body.");
        leave(); return;
    }
    // Give a cancel already in the queue priority over a ready stream.
    const bool wasPending=pending();
    if (wasPending && front) input(f5);
    if (wasPending && !visible()) return;
    if (pending()) finish(live);
    else if (s.captured && live!=s.worn) { leave(); return; }
    if (!tracking() || (wasPending && !visible())) return;
    if (s.captured && !pending() && g_now>=s.nextFx) {
        effects(s.current,true);
        if (s.current.size && same_player()) frame_set(s.id.ptr,s.current.size-1.f);
    }
    if (!visible()) {
        if (!f5) return;
        if (!open_visit(live)) { leave(); return; }
    } else if (front && !wasPending) input(f5);
    if (!visible()) return;
    if (!same_player()) { leave(); return; }
    if (g_req_ok && !catalogue() && !g_wd_unavailable) {
        WdSlice slice{wd_ms,wd_ms()+1.5};
        wd_slots_tick(400,slice);
        if (g_wd_slots_done && !slice.expired()) wd_kits_tick(150,slice);
        if (!slice.expired()) wd_places_build(slice);
    }
    cc_cam_tick(s.id.ptr);
    auto v=view();
    std::scoped_lock lock(g_ccui.vx,g_ccui.mx);
    publish_panel(g_ccui.view,std::move(v));
}
} // namespace played_npc
