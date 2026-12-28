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
    bool write() const {
        const auto path=g_dir/L"ViceFramework"/L"disable-wardrobe.txt";
        const auto attr=GetFileAttributesW(path.c_str());
        return api.writer(attr!=INVALID_FILE_ATTRIBUTES && !(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)));
    }
};
Id native(uint64_t fn,std::initializer_list<Id> args){
    vise::NativeCall nc{};
    for(auto id:args) nc.push_u32(id);
    if(g_host.invoke_native(fn,nc)!=VISE_OK || !nc.ctx.return_count) return 0;
    return Id(nc.return_u64());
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
    struct Listing { Profile profile; bool bought; };
    std::vector<Listing> list;
    Items live;
    Set initial, draft;
    bool ready=false, armed=false;
    double closing=0;
} visit;
WdPut transfer;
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
    return complete && items.size()>=8 && items.size()<255 && story_ok(g_cc_who,items);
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
void render(CcView& v);
void rows(CcView& v){
    if(!gtaward::editorOwner()) return;
    // Avoid repeated loader walks while F5 rebuilds rows.
    static double check=-10;
    static bool detected=false;
    if(g_now<check || g_now-check>=1){
        check=g_now;
        Adapter a;
        detected=a.handle!=nullptr;
        if(!detected || (visit.count && stamp(a)!=visit.owner)) reset();
    }
    if(detected) render(v);
}
void render(CcView& v){
    cc_row(v,2,"VICEFRAMEWORK");
    cc_row(v,0,visit.count?"Refresh VF garments":"Browse VF garments",Browse,0,receipt);
    if(!visit.count) return;
    cc_row(v,0,"Leave VF and discard plan",Cancel);
    if(visit.at<visit.count){
        cc_row(v,4,"Checking registered products "+std::to_string(visit.at)+" / "+std::to_string(visit.count));
        return;
    }
    if(!visit.ready) cc_row(v,4,"Browse only. Use a supported stock outfit and disable VF live wardrobe before launch.");
    else {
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
    if(!a.api.available()){reset();g_cc_note="Use one compatible VF VISE adapter with wardrobe v1 status, lookup and plan.";return;}
    if(action==Browse){
        reset();
        const Id n=native(0x5649534549544354ull,{});
        if(!n || n>200000){g_cc_note="VISE item catalogue not ready.";return;}
        visit.owner=stamp(a);
        visit.count=n;
        visit.ready=a.write() && gtaward::safeContext() && readPlayer(visit.live) && collect(a.api,visit.live,visit.initial);
        if(visit.ready) visit.draft=visit.initial;
        g_cc_note=visit.ready?"Planning from the played character. Apply explicitly, then close F5.":"Registration list only.";
        return;
    }
    if(visit.count && visit.at!=visit.count) return;
    if(!visit.count || visit.owner!=stamp(a)){reset();g_cc_note="Character or wardrobe changed. Browse again.";return;}
    if(action==Page){
        if((arg==1 || arg==-1) && visit.page+6*arg>=0 && visit.page+6*arg<int(visit.list.size())) visit.page+=6*arg;
        return;
    }
    if(action==Slot){visit.slot=visit.slot%8+1;return;}
    if(!visit.ready || !a.write() || !gtaward::safeContext()){visit.armed=false;g_cc_note="Browse only. Check VF mode and the played character.";return;}
    if(action==Apply && visit.armed){visit.armed=false;g_cc_note="Wear cancelled.";return;}
    Items target;
    if(!verify(a.api,visit.draft,target)){reset();g_cc_note="Outfit, products or ownership changed. Browse again.";return;}
    if(action==Save){
        auto bytes=encode(actor(),visit.draft);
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
        if(it==visit.list.end() || !resolve(a.api,Id(arg),WD_BASE,x) || x.product!=it->profile ||
           !toggle(a.api,actor(),visit.draft,x,next)){
            g_cc_note="Check purchase, actor, stock template and layer conflicts.";return;
        }
    } else return;
    if(!verify(a.api,next,target) || stamp(a)!=visit.owner){g_cc_note="Could not verify the complete outfit. Kept the plan.";return;}
    visit.draft=std::move(next);
    g_cc_note="Plan updated. Choose Wear plan, then close F5.";
}
void finish(const char* message){
    receipt=message;
    logf("VF: %s",message);
    reset();
}
void tick(){
    if(!visit.count) return;
    if(g_cc.open){
        if(visit.closing || !gtaward::editorOwner() || visit.owner.actor!=actor() ||
           visit.owner.player!=real_player_ptr() || visit.owner.copy!=g_doll.ptr ||
           visit.owner.load!=g_load_over_gen || visit.owner.generation!=g_wd_gen){reset();return;}
        if(visit.at==visit.count) return;
        Adapter a;
        if(stamp(a)!=visit.owner || !a.api.available() || native(0x5649534549544354ull,{})!=visit.count){
            finish("Catalogue changed. Refresh.");return;
        }
        for(int budget=64;budget && visit.at<visit.count;--budget){
            const Id id=native(0x5649534549544841ull,{visit.at++});
            Profile p{};
            if(!a.api.get(id,actor(),p) || !safeId(id) || !safeId(p.base) || !safeId(p.anchor) ||
               (p.cut && !safeId(p.cut))) continue;
            if(visit.list.size()>=1024){finish("Too many VF products.");return;}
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
       g_pe.on || g_bs_on || g_game_cut || g_load_screen || g_load_now || g_wear_cross ||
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
} // namespace vfhost
