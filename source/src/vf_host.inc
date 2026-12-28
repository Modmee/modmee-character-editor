// SPDX-License-Identifier: GPL-3.0-or-later
// Optional VISE adapter, script thread only. No disk-based DLL loading,
// pack parsing, registration, grants, game save edits or menu hooks.
namespace vfhost {
using namespace mmvf;
using Items=std::vector<Item>;
struct Adapter {
    HMODULE handle{};
    Api api{};
    Adapter(const Adapter&)=delete;
    Adapter& operator=(const Adapter&)=delete;
    Adapter(){
        // Standard installation or VISE's process-specific shadow copy.
        // Reject ambiguity, including the standalone adapter.
        if(GetModuleHandleW(L"ViceFramework.dll")) return;
        HMODULE all[1024]{};
        DWORD bytes=0;
        if(!EnumProcessModules(GetCurrentProcess(),all,sizeof all,&bytes) || bytes>sizeof all) return;
        const auto suffix=L"."+std::to_wstring(GetCurrentProcessId())+L".asi";
        for(size_t i=0;i<bytes/sizeof(HMODULE);++i){
            wchar_t file[512]{};
            const DWORD n=GetModuleFileNameW(all[i],file,512);
            if(!n || n>=512) continue;
            const auto* leaf=wcsrchr(file,L'\\');
            if(!leaf || _wcsnicmp(++leaf,L"ViceFramework.",14)) continue;
            const auto* p=leaf+14;
            if(_wcsicmp(p,L"asi")){
                const auto* first=p;
                while(*p>=L'0' && *p<=L'9') ++p;
                if(p==first || _wcsicmp(p,suffix.c_str())) continue;
            }
            if(handle){FreeLibrary(handle);handle=nullptr;return;}
            HMODULE ref{};
            if(!GetModuleHandleExW(0,file,&ref)) return;
            if(ref!=all[i]){FreeLibrary(ref);return;}
            handle=ref;
        }
        if(!handle) return;
        api.status=std::bit_cast<decltype(api.status)>(GetProcAddress(handle,"vf_wardrobe_status_v1"));
        api.lookup=std::bit_cast<decltype(api.lookup)>(GetProcAddress(handle,"vf_layer_lookup_v1"));
        api.plan=std::bit_cast<decltype(api.plan)>(GetProcAddress(handle,"vf_layer_plan_v1"));
    }
    ~Adapter(){if(handle) FreeLibrary(handle);}
    Mode mode() const {
        if(!handle)return Mode::Unavailable;
        const auto folder=g_dir/L"ViceFramework";
        const auto dir=GetFileAttributesW(folder.c_str());
        const auto attr=GetFileAttributesW((folder/L"disable-wardrobe.txt").c_str());
        const bool ordinary=dir!=INVALID_FILE_ATTRIBUTES && (dir&FILE_ATTRIBUTE_DIRECTORY) &&
                            !(dir&FILE_ATTRIBUTE_REPARSE_POINT);
        return api.mode(ordinary && attr!=INVALID_FILE_ATTRIBUTES &&
                        !(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)));
    }
    bool write() const {return mode()==Mode::Planner;}
};
// Native wardrobe management and an outstanding Studio Wear/Take off
// both have priority over a second, whole-outfit submission.
bool other_writer(){return vw_on() || !gstudio::g_pending.empty();}
const char* feedback(Mode mode){
    switch(mode){
    case Mode::Planner: return other_writer() ? "Game wardrobe or Studio change pending. VF writes locked." :
        "Modmee plans outfits. VF live wardrobe and fitting are off.";
    case Mode::Active: return "VF live wardrobe. Dress at home or the trunk. F5 VF list only.";
    case Mode::Delegated: return "Another wardrobe host has control. F5 VF list only.";
    case Mode::Idle: return "VF idle without a verified opt-out. F5 VF list only.";
    case Mode::Paused: return "VF paused. Check vise.log before trying again.";
    default: return "VF unavailable. Check for one compatible VISE adapter.";
    }
}
Id native(uint64_t fn,std::initializer_list<Id> args){
    vise::NativeCall nc{};
    for(auto id:args) nc.push_u32(id);
    if(g_host.invoke_native(fn,nc)!=VISE_OK || !nc.ctx.return_count) return 0;
    return Id(nc.return_u64());
}
bool copy_busy(){
#ifdef MODMEE_LOCAL_GARMENTS
    vise::NativeCall saving{},queued{};
    return !call(bsn::IS_SAVE_IN_PROGRESS,saving) || saving.return_bool() ||
           !call(bsn::IS_AUTOSAVE_QUEUED,queued) || queued.return_bool() ||
           layer_compare::state.active() || g_wd_outer.count || garment_visual::active() || g_solo_preview ||
           g_ui3_try.n || su_tryon_on() || g_wd_bake_saved ||
           g_wd_fitting.current() || wd_copy_asking() || wd_awaiting_read() || g_wd_copy_gen!=g_wd_gen ||
           !wd_played_copy(g_doll) || g_doll.st!=CcDoll::On || !g_doll.want || g_doll.want_who!=g_cc_who ||
           g_subj.who!=g_cc_who || !g_doll.h.valid() || ped_ptr_by_handle(g_doll.h)!=g_doll.ptr ||
           !real_player_ptr() || g_doll.ptr==real_player_ptr() || ped_ptr_by_handle(real_player_ped())!=real_player_ptr();
#else
    return false;
#endif
}
bool can_stage(){
    if(!g_cc.open||g_pe.on||g_cc.cmp||g_subj.cross||g_wear_cross||g_npc_browse||
       g_who_played!=g_cc_who||importedBody||importSwitch.busy()||g_load_now||g_load_screen||
       g_game_cut||g_hl_transition||bs_game_switching()||other_writer()||copy_busy()||!subj_body_ready()||
       g_doll.mir||g_doll.veiled||g_bs_on||g_story_manual||ol_busy()||full_pending(g_cc_who)||orig_due_for(g_cc_who)||
       shower_active(g_cc_who)||story_saving())return false;
    Adapter adapter;
    return adapter.api.available()&&adapter.write();
}
bool owned(Id id){return native(vw::WARDROBE_HAS_ITEM,{0,id})==1;}
Id actor(){return g_cc_who==PERSCHAR_LUCIA?1u:g_cc_who==PERSCHAR_JASON?2u:0u;}
Stamp stamp(const Adapter& a){
    return {real_player_ptr(),g_doll.ptr,reinterpret_cast<uintptr_t>(a.handle),actor(),g_load_over_gen,g_wd_gen};
}
Id role(int k){
    if(k<0 || k>30) return 0;
    if(k<4 || k==5) return 2;
    if(k==4) return 3;
    if(k==6) return 1;
    if(k<=9 || k==29) return 6;
    if(k==13) return 4;
    return k<=14?5u:7u;
}
bool safeId(Id id){
    return id && id!=UINT32_MAX && !in(zt::CHILD_ITEMS,id) && !story_body::essential(story_body::place(id));
}
bool resolve(const Api& api,Id id,Id fit,Piece& out){
    if(!fit || !safeId(id)) return false;
    Profile p{};
    if(api.get(id,actor(),p)){
        const auto* base=wd_find(p.base);
        if(!base || !safeId(p.base) || !safeId(p.anchor) || (p.cut && !safeId(p.cut)) ||
           !wd_fits_sex(base->sex,int(actor())) || !role(base->cat) || !owned(id) ||
           (wd_find(p.anchor) && !wd_fits_sex(wd_find(p.anchor)->sex,int(actor()))) ||
           native(0x56495345534b4954ull,{id})!=1 || native(0xdd880d8f2b9452e2ull,{id})!=p.slot ||
           native(0xdd880d8f2b9452e2ull,{p.base})!=p.slot) return false;
        const Id family=base->cat==15 || base->cat==16 ? Id(base->cat) : p.slot;
        out={{id,fit,p.slot,family,p.layer,0,0,1},p};
        return true;
    }
    // Only stock catalogue identities, never an arbitrary hash from disk.
    const auto* stock=wd_piece_of_item(id);
    const Id slot=wd_slot(id);
    if(!stock || !slot || !role(stock->cat) || !safeId(stock->h) ||
       !wd_fits_sex(stock->sex,int(actor())) || !wd_usable(*stock)) return false;
    const Id family=stock->cat==15 || stock->cat==16 ? Id(stock->cat) : slot;
    out={{id,fit,slot,family,role(stock->cat),0,0,1},{}};
    return true;
}
struct Visit {
    Stamp owner{};
    Id count=0, at=0;
    int page=0, slot=1;
    Id focus=0;
    struct Listing { Profile profile; bool bought; };
    std::vector<Listing> list;
    Items live;
    Set initial, draft;
    bool ready=false, armed=false;
    Mode mode=Mode::Unavailable;
    double closing=0;
} visit;
WdPut transfer;
bool comparison_busy(){return other_writer() || visit.armed || transfer.st;}
std::string receipt;
void reset(){
    if(transfer.st) transfer.drop();
    visit={};
}
bool readPlayer(Items& items){
    const auto me=real_player_ped();
    bool complete=false;
    if(!me.valid() || !exists(me) || played_character()!=g_cc_who || g_cc_who!=g_who_played ||
       !story_model(g_cc_who,real_player_ptr())) return false;
    items=capture(me,&complete);
    if(!complete || items.size()<8 || items.size()>=255 || !story_ok(g_cc_who,items))return false;
    // A pending edit on the stand-in is not the source of a VF plan. Never
    // replace it with a plan derived from the player hidden behind it.
    if(!g_cc.open)return true;
    if(!g_doll.ptr || g_doll.mir || g_doll.veiled || !exists(g_doll.h))return false;
    bool shown=false;
    const auto copy=capture(g_doll.h,&shown);
    return shown && wd_exact_same(copy,items);
}
Set worn_products(){
    Set products;
    // The worn picker runs on Clothes, before the switch to Outfits.
    // This enumeration is read-only. All edits still require editorOwner().
    if((g_cc.page!=P_WD-3 && !gtaward::editorOwner()) || !can_stage() || g_wd_changed_in_subj)return products;
    Adapter a;
    Items live;
    if(!a.write()||!readPlayer(live))return products;
    for(auto i:live){
        // Count all occurrences before filtering. Even an unresolved
        // second copy (e.g. a missing fit) makes this identity ambiguous.
        if(!i.v || std::count_if(live.begin(),live.end(),[&](Item j){return j.h==i.h;})!=1)continue;
        Profile profile{};Piece item;
        if(a.api.get(i.h,actor(),profile)&&resolve(a.api,i.h,i.v,item)&&item.product==profile)
            products.push_back(item);
    }
    return products;
}
bool collect(const Api& api, const Items& live,Set& rows){
    for(auto x:live){
        Profile p{};
        if(!api.get(x.h,actor(),p) && !gt_preview_piece(x)) continue;
        Piece item;
        if(!resolve(api,x.h,x.v,item)) return false;
        rows.push_back(item);
    }
    return !rows.empty() && valid(rows,actor());
}
bool verify(const Api& api,const Set& draft,Items& target){
    Items now;
    Set current;
    if(!readPlayer(now) || !wd_exact_same(now,visit.live) || !collect(api,visit.live,current) ||
       encode(actor(),current)!=encode(actor(),visit.initial) || !valid(draft,actor())) return false;
    // No actor or body data from a file. Keep every non-clothing row.
    target=now;
    std::erase_if(target,[&](Item i){return mmvf::find(current,i.h)!=nullptr;});
    for(const auto& x:draft){
        const auto& r=x.row;
        Piece fresh;
        if(!resolve(api,r.item,r.fit,fresh) || fresh!=x) return false;
        const auto* worn=mmvf::find(current,r.item);
        if(!x.product.item && (!worn || worn->row.fit!=r.fit)){
            const auto* stock=wd_piece_of_item(r.item);
            if(!stock || (!owned(r.item) && !owned(stock->h))) return false;
        }
        target.push_back({r.item,r.fit});
    }
    if(target.size()<8 || target.size()>=255 || !story_ok(g_cc_who,target)) return false;
    // A product ID/fit must survive a full scratch collection round trip.
    OrigCollection scratch;
    return scratch.build(target);
}
bool file(bool save,std::string& bytes){
    const auto dir=g_dir/L"modmee_saved";
    if(save && !CreateDirectoryW(dir.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS) return false;
    const auto a=GetFileAttributesW(dir.c_str());
    if(a==INVALID_FILE_ATTRIBUTES || !(a&FILE_ATTRIBUTE_DIRECTORY) || (a&FILE_ATTRIBUTE_REPARSE_POINT)) return false;
    const auto path=dir/((actor()==1?L"vf_lucia_":L"vf_jason_")+std::to_wstring(visit.slot)+L".txt");
    HANDLE f=CreateFileW(path.c_str(),save?GENERIC_WRITE:GENERIC_READ,0,nullptr,save?CREATE_NEW:OPEN_EXISTING,
                         FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(f==INVALID_HANDLE_VALUE) return false;
    BY_HANDLE_FILE_INFORMATION info{};
    DWORD n=0;
    bool ok=GetFileInformationByHandle(f,&info) && !(info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT) &&
            !info.nFileSizeHigh && info.nFileSizeLow<=2200;
    if(ok && save) ok=!bytes.empty() && WriteFile(f,bytes.data(),DWORD(bytes.size()),&n,nullptr) &&
                       n==bytes.size() && FlushFileBuffers(f);
    if(ok && !save){
        char buf[2200]{};
        ok=ReadFile(f,buf,sizeof buf,&n,nullptr) && n && n==info.nFileSizeLow;
        CloseHandle(f);
        if(ok) bytes.assign(buf,n);
        return ok;
    }
    return CloseHandle(f) && ok;
}
std::string code(Id id){char b[12]{};std::snprintf(b,sizeof b,"%08X",id);return b;}
void render(CcView& v,Mode observed=Mode::Unavailable);
void rows(CcView& v){
    if(!gtaward::editorOwner()) return;
    // Avoid repeated loader walks while F5 rebuilds rows.
    static double check=-10;
    static bool detected=false;
    static Mode observed=Mode::Unavailable;
    if(g_now<check || g_now-check>=1){
        check=g_now;
        Adapter a;
        detected=a.handle!=nullptr;
        observed=a.mode();
        if(!detected || (visit.count && (stamp(a)!=visit.owner || observed!=visit.mode))) reset();
    }
    if(detected) render(v,visit.count?visit.mode:observed);
}
#ifdef MODMEE_LOCAL_GARMENTS
constexpr const char* entry_warning="Entry outfit changed during streaming. Reopen F5.";
#endif
void render(CcView& v,Mode observed){
    cc_row(v,2,"VICEFRAMEWORK");
    cc_row(v,0,visit.count?"Refresh VF garments":"Browse VF garments",Browse,0,receipt);
    cc_row(v,4,feedback(observed));
#ifdef MODMEE_LOCAL_GARMENTS
    // Entry feedback belongs to this copy. Keep the last delivery receipt separate.
    if(g_doll.entry.incomplete)cc_row(v,4,entry_warning);
    if(observed==Mode::Active)
        cc_row(v,4,!g_cfg.dress_gate?"Body preset gate off in settings.":
             g_gt_on?"Body preset gate active.":"Body preset gate requested but inactive.");
#endif
    if(!visit.count) return;
    cc_row(v,0,"Leave VF and discard plan",Cancel);
    if(visit.at<visit.count){
        cc_row(v,4,"Checking registered products "+std::to_string(visit.at)+" / "+std::to_string(visit.count));
        return;
    }
    if(!visit.ready && visit.mode==Mode::Planner && !other_writer())
        cc_row(v,4,"Finish stock edits, close F5 and reopen on the settled player.");
    if(visit.ready){
        for(const auto& x:visit.initial)if(x.product.item){
            const auto id=x.product.item;
            cc_row(v,0,mmvf::find(visit.draft,id)?"Remove worn VF layer":"Restore VF layer",Pick,int(id),
                std::string(layer(x.product.layer))+" / "+code(id));
        }
        cc_row(v,4,"Start with clothes on the player. Select a product to add or remove it.");
        cc_row(v,0,visit.armed?"Cancel pending change":"Wear plan on F5 close",Apply,0,std::to_string(visit.draft.size())+" pieces");
        cc_row(v,0,"Mixed outfit slot",Slot,0,std::to_string(visit.slot)+" / 8");
        cc_row(v,0,"Save plan in empty slot",Save);
        cc_row(v,0,"Load mixed outfit into plan",Load);
    }
    if(visit.ready){
        for(const auto& old:visit.initial)
            if(!mmvf::find(visit.draft,old.row.item))
                cc_row(v,4,std::string("Removed from plan: ")+layer(old.row.layer)+" "+code(old.row.item));
    }
    if(visit.list.empty()) cc_row(v,4,"No registered VF products for this character.");
    if(visit.page>0) cc_row(v,0,"Previous products",Page,-1);
    const int end=std::min(int(visit.list.size()),visit.page+6);
    for(int i=visit.page;i<end;++i){
        const auto& x=visit.list[i];
        const auto& p=x.profile;
        const auto* base=wd_find(p.base);
        const auto text=std::string(layer(p.layer))+" "+code(p.item);
        const bool picked=mmvf::find(visit.draft,p.item)!=nullptr;
        cc_row(v,0,text,Pick,static_cast<int>(p.item),
               std::string(!x.bought?"Shop only":picked?"In plan":"Owned")+" / base "+(base?wd_label(*base):code(p.base)),picked);
    }
    if(end<int(visit.list.size())) cc_row(v,0,"Next products",Page,1);
}
void press(int action,int arg){
    if(!gtaward::editorOwner()) return;
    if(action==Cancel){reset();g_cc_note="VF plan discarded.";return;}
    Adapter a;
    const auto mode=a.mode();
    if(mode==Mode::Unavailable || mode==Mode::Unknown || mode==Mode::Paused){
        reset();g_cc_note=feedback(mode);return;
    }
    if(action==Browse){
        reset();
        const Id n=native(0x5649534549544354ull,{});
        if(!n || n>200000){g_cc_note="VISE item catalogue not ready.";return;}
        visit.owner=stamp(a);
        visit.count=n;
        visit.mode=mode;
        visit.ready=mode==Mode::Planner && !other_writer() && !g_wd_changed_in_subj && !copy_busy() && gtaward::safeContext() &&
                    readPlayer(visit.live) && collect(a.api,visit.live,visit.initial);
        if(visit.ready) visit.draft=visit.initial;
        g_cc_note=visit.ready?"Planning from the played character. Apply explicitly, then close F5.":
            mode==Mode::Planner && !other_writer()?"Registration list only.":feedback(mode);
        return;
    }
    if(visit.count && visit.at!=visit.count) return;
    if(!visit.count || visit.owner!=stamp(a) || mode!=visit.mode){reset();g_cc_note="Character or wardrobe changed. Browse again.";return;}
    if(action==Page){
        if((arg==1 || arg==-1) && visit.page+6*arg>=0 && visit.page+6*arg<int(visit.list.size())) visit.page+=6*arg;
        return;
    }
    if(action==Slot){visit.slot=visit.slot%8+1;return;}
    if(!visit.ready || !a.write() || other_writer() || g_wd_changed_in_subj || copy_busy() || !gtaward::safeContext()){
        visit.armed=false;
        g_cc_note="Browse only. Check VF mode and the played character.";
        return;
    }
    if(action==Apply && visit.armed){visit.armed=false;g_cc_note="Wear cancelled.";return;}
    Items target;
    if(!verify(a.api,visit.draft,target)){reset();g_cc_note="Outfit, products or ownership changed. Browse again.";return;}
    if(action==Save){
        auto bytes=encode(actor(),visit.draft);
        if(bytes.empty()){g_cc_note="Keep clothing in the outfit.";return;}
        g_cc_note=file(true,bytes)?"Mixed outfit saved.":"Choose an empty, writable VF slot.";
        return;
    }
    if(action==Apply){
        if(visit.draft.empty()){g_cc_note="Keep clothing in the outfit.";return;}
        visit.armed=!wd_exact_same(target,visit.live);
        g_cc_note=visit.armed?"Close F5 now to wear this plan. Further edits cancel it.":"Already worn.";
        return;
    }
    visit.armed=false;
    Set next;
    if(action==Load){
        std::string data;
        Set saved;
        if(!file(false,data) || !restore(data,actor(),[&](Id id,Id fit,Piece& x){return resolve(a.api,id,fit,x);},saved) ||
           !arrange(a.api,actor(),visit.draft,saved,0,next,true)){
            g_cc_note="Empty, damaged or unavailable mixed outfit. Kept the plan.";return;
        }
    } else if(action==Pick){
        Piece x;
        const auto it=std::find_if(visit.list.begin(),visit.list.end(),[&](const auto& r){return r.profile.item==Id(arg);});
        // Removing and restoring an equipped product must retain its precise fit.
        const auto* original=mmvf::find(visit.initial,Id(arg));
        const Id fit=original ? original->row.fit : WD_BASE;
        if(it==visit.list.end() || !resolve(a.api,Id(arg),fit,x) || x.product!=it->profile ||
           !toggle(a.api,actor(),visit.draft,x,next)){
            g_cc_note="Check purchase, actor, stock template and layer conflicts.";return;
        }
    } else return;
    if(!verify(a.api,next,target) || stamp(a)!=visit.owner){g_cc_note="Could not verify the complete outfit. Kept the plan.";return;}
    visit.draft=std::move(next);
    g_cc_note="Plan updated. Choose Wear plan, then close F5.";
}
bool focus_worn(Id id,Id fit,Id base,Id anchor,Id layerId){
    // Never discard an existing plan on the way into this view.
    if(!fit||!base||!anchor||!layerId||!gtaward::editorOwner()||other_writer()||copy_busy()||g_wd_changed_in_subj)return false;
    const bool started=!visit.count;
    if(started)press(Browse,0);
    auto failed=[&](){if(started)reset();return false;};
    Adapter a;Items checked;
    if(!visit.ready||visit.armed||stamp(a)!=visit.owner||!a.write()||!gtaward::safeContext()||
       !verify(a.api,visit.draft,checked))return failed();
    auto* x=mmvf::find(visit.initial,id);
    if(!x||!x->product.item || x->row.fit!=fit || x->product.base!=base ||
       x->product.anchor!=anchor || x->product.layer!=layerId)return failed();
    visit.focus=id;
    for(size_t i=0;i<visit.list.size();++i)if(visit.list[i].profile.item==id)visit.page=int(i/6)*6;
    return true;
}
void finish(const char* message){
    receipt=message;
    logf("VF: %s",message);
    reset();
}
void tick(bool body_visit=false){
    if(!visit.count) return;
    if(g_cc.open){
        // The worn picker is a round trip from Outfits. Park only the
        // in-memory draft on Clothes. Never carry a wear request off-page.
        const bool picker=(g_cc.page==P_WD-3 || body_visit) && visit.ready && !g_pe.on && !g_cc.cmp &&
                          !g_wear_cross && !g_subj.cross && g_cc_who==g_who_played &&
                          !g_npc_browse && !importedBody && !importSwitch.busy();
        if(visit.closing || (!picker && !gtaward::editorOwner()) || visit.owner.actor!=actor() ||
           visit.owner.player!=real_player_ptr() || visit.owner.copy!=g_doll.ptr ||
           visit.owner.load!=g_load_over_gen || visit.owner.generation!=g_wd_gen){reset();return;}
        if(visit.ready && ((!picker && other_writer()) || g_wd_changed_in_subj || g_load_now || g_load_screen ||
            g_game_cut || g_hl_transition || bs_game_switching())){finish("Wardrobe busy. Browse again.");return;}
        if(picker || (visit.armed && copy_busy())){
            if(visit.armed){
                visit.armed=false;
                g_cc_note="Wear cancelled.";
            }
            return;
        }
        if(visit.at==visit.count && !visit.armed) return;
        Adapter a;
        if(visit.mode!=a.mode()){finish("VF mode changed. Browse again.");return;}
        if(visit.at==visit.count){
            if(stamp(a)!=visit.owner)finish("VF changed. Browse again.");
            return;
        }
        if(stamp(a)!=visit.owner || !a.api.available() || native(0x5649534549544354ull,{})!=visit.count){
            finish("Catalogue changed. Refresh.");return;
        }
        for(int budget=64;budget && visit.at<visit.count;--budget){
            const Id id=native(0x5649534549544841ull,{visit.at++});
            Profile p{};
            if(!a.api.get(id,actor(),p) || !safeId(id) || !safeId(p.base) || !safeId(p.anchor) ||
               (p.cut && !safeId(p.cut))) continue;
            if(visit.list.size()>=1024){finish("Too many VF products.");return;}
            if(visit.focus==id)visit.page=int(visit.list.size()/6)*6;
            visit.list.push_back({p,owned(id)});
        }
        return;
    }
    if(!visit.armed){reset();return;}
    if(!visit.closing) visit.closing=g_now;
    // The editor copy is gone. Consume this one request on the real actor
    // only if all the values read before and after closing still agree.
    const auto& o=visit.owner;
    if(g_now<visit.closing || g_now-visit.closing>15 || o.actor!=actor() || o.player!=real_player_ptr() ||
       o.generation!=g_wd_gen || o.load!=g_load_over_gen || g_cc_who!=g_who_played ||
       other_writer() || g_wd_changed_in_subj || g_pe.on || g_bs_on || g_game_cut || g_load_screen || g_load_now || g_wear_cross ||
       g_hl_transition || g_story_manual || importedBody || importSwitch.busy() || g_npc_browse ||
       full_pending(g_cc_who) || orig_due_for(g_cc_who) || shower_active(g_cc_who) || bs_game_switching()){
        finish("Change cancelled.");return;
    }
    if(g_subj.on || g_wd_keep.st==1 || ol_busy() || g_now-visit.closing<0.5 ||
       (g_wd_exact.current(g_cc_who) && (!g_wd_exact.puts || g_wd_exact.again || g_wd_exact.verify_at))) return;
    Adapter a;
    Items target;
    vise::NativeCall saving{},queued{};
    if(o.module!=reinterpret_cast<uintptr_t>(a.handle) || !a.write() || wd_body_sex()!=int(actor()) ||
       wd_clothing_body()!=int(actor()) || !call(bsn::IS_SAVE_IN_PROGRESS,saving) || saving.return_bool() ||
       !call(bsn::IS_AUTOSAVE_QUEUED,queued) || queued.return_bool() || story_saving() ||
       !verify(a.api,visit.draft,target)){
        finish("Outfit or VF changed. Cancelled.");return;
    }
    if(!a.write() || other_writer() || o.generation!=g_wd_gen || o.load!=g_load_over_gen ||
       o.actor!=actor() || o.player!=real_player_ptr()){
        finish("Wardrobe changed. Cancelled.");return;
    }
    if(!transfer.st){
        std::string why;
        if(!transfer.ask(target,&why)) finish("Game refused the outfit.");
        return;
    }
    if(!wd_exact_same(target,transfer.expected)){finish("Outfit changed.");return;}
    if(transfer.expired() || !stream_current(transfer.coll,transfer.req)){finish("Request expired.");return;}
    if(request_loaded(transfer.req)){
        bool complete=false;
        const auto built=coll_items(transfer.coll,&complete);
        if(!complete || !wd_exact_same(target,built)){finish("Incomplete fit. Cancelled.");return;}
    } else return;
    const int result=transfer.poll(real_player_ped(),&target);
    if(result>0){
        // Retire the previous settled close only after the new request won.
        g_wd_exact={};
        finish("Outfit submitted.");
    } else if(result<0) finish("Game declined the outfit.");
}
#ifdef MODMEE_LOCAL_GARMENTS
// Only a readback of the played lead can seed a wardrobe mirror. No VF
// request, foreign permit, new player write or inferred layer is made here.
void capture_entry(CcDoll& d,uintptr_t player){
    Adapter a;
    d.entry={player,reinterpret_cast<uintptr_t>(a.handle),g_load_over_gen,g_wd_gen,a.mode()};
    bool complete=false;
    d.mirror=capture(real_player_ped(),&complete);
    if(!complete || player!=real_player_ptr())d.mirror.clear();
}
bool entry_current(CcDoll& d,const Items* built){
    const auto& e=d.entry;
    if(!e.player)return true; // NPCs use the existing checked record path.
    if(!g_cc.open || !d.want || d.want_who!=d.who || d.who!=g_cc_who || d.who!=g_who_played ||
       !g_subj.on || g_subj.who!=d.who || g_subj.real_who!=d.who || g_subj.cross || g_pe.on ||
       !d.ptr || d.ptr!=g_subj.ptr || d.ptr!=ped_ptr_by_handle(d.h) || e.player==d.ptr ||
       e.player!=real_player_ptr() || e.load!=g_load_over_gen || e.generation!=g_wd_gen ||
       g_load_now || g_load_screen || g_game_cut || g_hl_transition || bs_game_switching())return false;
    Adapter a;
    if(e.module!=reinterpret_cast<uintptr_t>(a.handle) || e.mode!=a.mode())return false;
    // A reconstructed whole look can legitimately differ from live readback.
    // Direct copies in either VF mode must keep even unclassified rows.
    // A partial collection cannot represent the player's layered selection.
    if(built && d.worn.empty() && (e.mode==Mode::Active || e.mode==Mode::Planner) &&
       !wd_exact_same(*built,d.mirror)){
        d.entry.incomplete=true;
        logf("VF: %s",entry_warning);
        return false;
    }
    const auto me=real_player_ped();
    if(!me.valid() || !exists(me) || played_character()!=d.who)return false;
    bool complete=false;
    const auto live=capture(me,&complete);
    return complete && e.player==real_player_ptr() && wd_exact_same(live,d.worn.empty()?d.mirror:d.worn);
}
#endif
} // namespace vfhost
