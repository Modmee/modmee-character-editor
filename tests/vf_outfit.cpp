// SPDX-License-Identifier: GPL-3.0-or-later
// Compile the actual editor client against a synthetic VISE host. Optionally
// use an external checkout for the registration lookup and layer planner.
#include "vf_outfit.hpp"
#include <bit>
#include <cassert>
#include <cstring>
#include <cwchar>
#include <filesystem>
#include <iostream>
#include <map>
#ifdef MMVF_PIN
#include "layer_registry.hpp"
extern "C" uint32_t vf_layer_plan_v1(const vf_wardrobe_request_v1*,vf_wardrobe_plan_v1*) noexcept;
extern "C" uint32_t vf_layer_lookup_v1(uint32_t,vf_layer_profile_v1*) noexcept;
static_assert(sizeof(mmvf::Request)==sizeof(vf_wardrobe_request_v1));
static_assert(sizeof(mmvf::Profile)==sizeof(vf_layer_profile_v1));
static_assert(sizeof(mmvf::Plan)==sizeof(vf_wardrobe_plan_v1));
#endif
using U=uint32_t;
constexpr U top=0x56d431cb, product=0xf0bbeace, slot=0x96b79275, WD_BASE=0x44e21c90;
static U mode=0;
static bool registered=true, bought=true, present=true, partial=false, hot=false, broken=false, incomplete=false;
U status(){return mode;}
U lookup(U id,mmvf::Profile* p){
    if(!registered || id!=product) return 0;
#ifdef MMVF_PIN
    vf_layer_profile_v1 got{};
    auto rc=vf_layer_lookup_v1(id,&got);
    *p=std::bit_cast<mmvf::Profile>(got);
    return rc;
#else
    *p={1,1,id,top,top,slot,2,0};
    return 1;
#endif
}
U planner(const mmvf::Request* q,mmvf::Plan* p){
    if(broken){p->abi=1;p->count=8;return 2;}
#ifdef MMVF_PIN
    auto in=std::bit_cast<vf_wardrobe_request_v1>(*q);
    vf_wardrobe_plan_v1 out{};
    auto rc=vf_layer_plan_v1(&in,&out);
    *p=std::bit_cast<mmvf::Plan>(out);
    return rc;
#else
    p->abi=1;
    if(!q->action) return 1;
    for(U i=0;i<q->prior;++i) if(q->before[i].item==q->selected){
        p->count=1;p->edits[0]={1,q->before[i].slot,q->selected,q->before[i].fit,0,0};return 2;
    }
    return 0;
#endif
}
using DWORD=U;
using HMODULE=void*;
int module;
HMODULE GetModuleHandleW(const wchar_t*){return nullptr;}
int GetCurrentProcess(){return 1;}
int GetCurrentProcessId(){return 42;}
bool EnumProcessModules(int,HMODULE* out,size_t,DWORD* size){
    out[0]=&module;*size=present?sizeof(HMODULE):0;return true;
}
DWORD GetModuleFileNameW(HMODULE,wchar_t* out,int){
    wcscpy(out,hot?L"C:\\plugins\\.vise-hot\\ViceFramework.9.42.asi":L"C:\\plugins\\ViceFramework.asi");
    return DWORD(wcslen(out));
}
bool GetModuleHandleExW(int,const wchar_t*,HMODULE* ref){*ref=&module;return true;}
int refs=0;
void FreeLibrary(HMODULE){++refs;}
using Proc=void(*)();
Proc GetProcAddress(HMODULE,const char* name){
    if(!strcmp(name,"vf_layer_plan_v1")) return std::bit_cast<Proc>(&planner);
    if(!strcmp(name,"vf_layer_lookup_v1")) return std::bit_cast<Proc>(&lookup);
    return partial?nullptr:std::bit_cast<Proc>(&status);
}
#define _wcsicmp wcscasecmp
#define _wcsnicmp wcsncasecmp
constexpr U FILE_ATTRIBUTE_NORMAL=0,FILE_FLAG_OPEN_REPARSE_POINT=1,FILE_ATTRIBUTE_REPARSE_POINT=2,
 FILE_ATTRIBUTE_DIRECTORY=4,INVALID_FILE_ATTRIBUTES=~0u,GENERIC_WRITE=1,GENERIC_READ=0,
 CREATE_NEW=1,OPEN_EXISTING=0,ERROR_ALREADY_EXISTS=1;
std::filesystem::path g_dir=".";
std::map<std::string,std::string> disk;
using HANDLE=std::string*;
constexpr HANDLE INVALID_HANDLE_VALUE=nullptr;
struct BY_HANDLE_FILE_INFORMATION{U dwFileAttributes,nFileSizeHigh,nFileSizeLow;};
bool marker=true,linkDir=false;
U GetFileAttributesW(const char* path){return strstr(path,"disable-wardrobe")?(marker?0:INVALID_FILE_ATTRIBUTES):(FILE_ATTRIBUTE_DIRECTORY|(linkDir?FILE_ATTRIBUTE_REPARSE_POINT:0));}
bool CreateDirectoryW(const char*,void*){return true;}
U GetLastError(){return 0;}
HANDLE CreateFileW(const char* path,U,int,void*,U create,U,void*){
    if(bool(create)==disk.contains(path))return nullptr;
    return &disk[path];
}
bool GetFileInformationByHandle(HANDLE h,BY_HANDLE_FILE_INFORMATION* p){p->nFileSizeLow=U(h->size());return true;}
bool WriteFile(HANDLE h,char* b,U size,U* n,void*){h->assign(b,size);*n=size;return true;}
bool ReadFile(HANDLE h,char* b,U size,U* n,void*){assert(h->size()<=size);*n=U(h->size());memcpy(b,h->data(),*n);return true;}
bool FlushFileBuffers(HANDLE){return true;}
bool CloseHandle(HANDLE){return true;}
constexpr U PERSCHAR_LUCIA=10,PERSCHAR_JASON=11;
U g_cc_who=10,g_who_played=10,g_load_over_gen=0,g_wd_gen=1;
uintptr_t ptr=1;
uintptr_t real_player_ptr(){return ptr;}
struct Ped{bool valid() const{return true;}};
struct {uintptr_t ptr=2;Ped h{};int mir=0;bool veiled=false;} g_doll;
namespace vise {
struct NativeCall{
    struct {U return_count=1;}ctx;
    U args[2]{},n=0,value=0;
    void push_u32(U id){args[n++]=id;}
    U return_u64(){return value;}
    bool return_bool(){return value!=0;}
};
}
constexpr int VISE_OK=0;
namespace vw { constexpr uint64_t WARDROBE_HAS_ITEM=0x5649534557524448ull; }
struct Host{
    int invoke_native(uint64_t hash,vise::NativeCall& c){
        switch(hash){
        case vw::WARDROBE_HAS_ITEM:c.value=bought || c.args[1]!=product;break;
        case 0x5649534549544354ull:c.value=2;break;
        case 0x5649534549544841ull:c.value=c.args[0]?product:top;break;
        case 0x56495345534b4954ull:c.value=1;break;
        case 0xdd880d8f2b9452e2ull:c.value=slot;break;
        default:assert(false);
        }
        return 0;
    }
} g_host;
namespace zt { constexpr U CHILD_ITEMS=77; }
bool in(U a,U b){return a==b;}
namespace story_body {U place(U id){return id;}bool essential(U id){return id==88;}}
struct Stock{U h;int cat;int sex;};
Stock stock[]={{top,0,2},{99,10,2}};
Stock* wd_find(U id){for(auto& s:stock)if(s.h==id)return &s;return nullptr;}
Stock* wd_piece_of_item(U id){return wd_find(id);}
bool wd_fits_sex(int sex,int actor){return sex==3-actor;}
bool wd_usable(Stock){return true;}
U wd_slot(U id){return id==top?slot:100;}
std::string wd_label(Stock){return "Stock";}
struct Item{U h,v;bool operator==(const Item&)const=default;};
using Outfit=std::vector<Item>;
Outfit live{{1,1},{2,1},{3,1},{4,1},{5,1},{6,1},{7,1},{top,WD_BASE},{99,WD_BASE}},asked;
Ped real_player_ped(){return {};}
bool exists(Ped){return true;}
U played_character(){return g_who_played;}
bool story_model(U,uintptr_t){return true;}
bool story_ok(U,const Outfit&){return true;}
Outfit capture(Ped,bool* ok){*ok=true;return live;}
bool gt_preview_piece(Item i){return i.h>=77;}
bool wd_exact_same(const Outfit& a,const Outfit& b){return std::is_permutation(a.begin(),a.end(),b.begin(),b.end());}
struct OrigCollection{bool build(const Outfit&){return true;}};
int applied=0;
struct WdPut{
    int st=0,req=0,coll=0;
    Outfit expected;
    void drop(){st=0;}
    bool expired(){return false;}
    bool ask(const Outfit& v,std::string*){asked=expected=v;st=1;return true;}
    int poll(Ped,const Outfit*){++applied;live=asked;st=0;return 1;}
}g_wd_keep;
bool stream_current(int,int){return true;}
bool request_loaded(int){return true;}
Outfit coll_items(int,bool* ok){*ok=!incomplete;return asked;}
constexpr int P_OUTFITS=42,P_WD=50;
bool g_wd_changed_in_subj=false;
struct {bool open=true,cmp=false;int page=P_OUTFITS;}g_cc;
struct {bool on=false,cross=false;}g_subj,g_pe;
bool wardrobeBusy=false,bodyReady=true;
bool vw_on(){return wardrobeBusy;}
bool subj_body_ready(){return bodyReady;}
struct {bool busy(){return false;}}importSwitch;
struct {bool current(U){return false;}int puts,again,verify_at;}g_wd_exact{};
bool g_game_cut=false,g_bs_on=false,g_load_screen=false,g_load_now=false,g_wear_cross=false,
 g_hl_transition=false,g_story_manual=false,importedBody=false,g_npc_browse=false;
bool full_pending(U){return false;}
bool orig_due_for(U){return false;}
bool shower_active(U){return false;}
bool bs_game_switching(){return false;}
bool ol_busy(){return false;}
int wd_body_sex(){return 1;}
int wd_clothing_body(){return 1;}
bool story_saving(){return false;}
namespace bsn{constexpr int IS_SAVE_IN_PROGRESS=1,IS_AUTOSAVE_QUEUED=2;}
bool call(int,vise::NativeCall&){return true;}
double g_now=1;
std::string g_cc_note;
void logf(const char*,const char*){}
struct CcView {int count=0;};
void cc_row(CcView& v,int,std::string,int=0,int=0,std::string={},bool=false){++v.count;}
namespace gtaward {bool editorOwner(){return g_cc.open && g_cc.page==P_OUTFITS && !g_pe.on;}bool safeContext(){return editorOwner();}}
namespace gstudio {std::vector<int> g_pending;}
namespace vfhost {enum:int {Browse=18810,Cancel,Pick,Page,Apply,Slot,Save,Load};}
#include "vf_host.inc"
int main(){
#ifdef MMVF_PIN
    vf::Item x;
    x.sku=vf::identity("atelier.tidal","wrap");x.base=x.sale.anchor=top;
    x.actor=vf::Actor::lucia;x.layer=vf::Layer::top;
    assert(x.sku==product && vf::win::layers.put(&x,x,slot));
#endif
    using namespace vfhost;
    auto start=[](){g_cc.open=true;press(Browse,0);tick();};
    auto pick=[](){press(Pick,int(product));};
    auto close=[](){press(Apply,0);assert(visit.armed);g_cc.open=false;tick();g_now+=1;tick();};
    const auto original=live;
    present=false;assert(!can_stage());CcView v;rows(v);assert(!v.count);start();assert(!visit.count);
    present=true;partial=true;start();assert(!visit.count);partial=false;
    for(auto m:{3u,4u}){mode=m;start();assert(!visit.count);}
    for(auto m:{1u,2u}){mode=m;start();assert(!visit.ready && visit.list.size()==1);}
    mode=0;marker=false;assert(!can_stage());start();assert(!visit.ready);marker=true;
    hot=true;start();assert(visit.ready && visit.list.size()==1 && visit.initial.size()==2);
    assert(can_stage());
    linkDir=true;assert(!can_stage());linkDir=false;
    for(auto* guard:{&g_cc.cmp,&g_subj.cross,&g_load_now,&g_game_cut,&g_wear_cross,&wardrobeBusy,&importedBody}){
        *guard=true;assert(!can_stage());*guard=false;
    }
    bodyReady=false;assert(!can_stage());bodyReady=true;
    assert(can_stage());
    g_now+=2;rows(v);assert(v.count>=8);
    assert(!safeId(77)&&!safeId(88));
    bought=false;pick();assert(visit.draft==visit.initial);bought=true;
    broken=true;pick();assert(visit.draft==visit.initial);broken=false;
    pick();assert(find(visit.draft,product)&&!find(visit.draft,top)&&find(visit.draft,99));
    auto mixed=visit.draft;
    auto duplicate=mixed;duplicate.push_back(mixed.front());assert(!valid(duplicate,1));
    auto group=mixed;group[0].row.group=group[1].row.group=7;assert(!valid(group,1));
    auto full=Set(33);assert(!valid(full,1));
    assert(!valid(mixed,2));
    press(Save,0);assert(disk.size()==1);
    auto bytes=disk.begin()->second;
    pick();assert(!find(visit.draft,product)&&find(visit.draft,99));
    press(Save,0);assert(disk.begin()->second==bytes);
    auto hold=visit.draft;
    for(auto bad:{bytes+"x",bytes.substr(0,bytes.size()-1),std::string("Modmee VF 1 2")+bytes.substr(13)}){
        disk.begin()->second=bad;press(Load,0);assert(visit.draft==hold);
    }
    disk.begin()->second=bytes;registered=false;press(Load,0);assert(visit.draft==hold);
    registered=true;press(Load,0);assert(visit.draft==mixed);
    ++g_load_over_gen;tick();assert(!visit.count);
    gstudio::g_pending.push_back(1);
    start();assert(!visit.ready&&!can_stage());gstudio::g_pending.clear();
    for(int i=0;i<14;++i){
        start();pick();close();assert(transfer.st==1);
        if(i==0) ++ptr;
        if(i==1) bought=false;
        if(i==2) present=false;
        if(i==3) ++g_wd_gen;
        if(i==4) incomplete=true;
        if(i==5) mode=1;
        if(i==6) live[0].v=7;
        if(i==7) g_who_played=g_cc_who=PERSCHAR_JASON;
        if(i==8) wardrobeBusy=true;
        if(i==9) marker=false;
        if(i==10) mode=2;
        if(i==11) mode=3;
        if(i==12) g_wd_changed_in_subj=true;
        if(i==13) gstudio::g_pending.push_back(1);
        tick();assert(!transfer.st && !applied);
        gstudio::g_pending.clear();wardrobeBusy=g_wd_changed_in_subj=false;marker=true;
        bought=present=true;mode=0;incomplete=false;live=original;g_cc_who=g_who_played=10;
    }
    start();press(Load,0);close();tick();assert(applied==1 && live.back().h==product && live.size()==9);
    g_cc.open=true;
    live.back().v=0x10010;
    g_cc.page=P_WD-3;
    auto worn=worn_products();assert(worn.size()==1&&worn[0].product.item==product);
    bought=false;assert(worn_products().empty());bought=true;
    live.push_back({product,0});assert(worn_products().empty());live.pop_back();
    assert(!focus_worn(product,0x10010,top,top,2));g_cc.page=P_OUTFITS;
    assert(!focus_worn(product,0,top,top,2)&&!visit.count);
    assert(!focus_worn(product,111,top,top,2)&&!visit.count);
    assert(focus_worn(product,0x10010,top,top,2));tick();assert(visit.ready&&visit.focus==product);
    CcView equipped;render(equipped);assert(equipped.count>=10);
    bought=false;assert(!focus_worn(product,0x10010,top,top,2));bought=true;
    assert(focus_worn(product,0x10010,top,top,2));pick();
    auto parked=visit.draft;g_cc.page=P_WD-3;tick();assert(visit.ready && visit.draft==parked);
    wardrobeBusy=true;tick();assert(visit.ready && visit.draft==parked && worn_products().empty());
    wardrobeBusy=false;
    g_cc.page=P_OUTFITS;
    assert(!focus_worn(product,0x10010,top,top,3)&&visit.draft==parked);
    assert(focus_worn(product,0x10010,top,top,2)&&visit.draft==parked);pick();
    assert(find(visit.draft,product)->row.fit==0x10010);
    pick();close();tick();assert(applied==2 && live.size()==8 && live.back().h==99);
    // Removing the only garment leaves eight non-clothing rows. A refused save must leave the slot free.
    live.back()={8,1};live.push_back({product,WD_BASE});
    start();press(Slot,0);pick();assert(visit.ready && visit.draft.empty());
    press(Save,0);assert(disk.size()==1 && g_cc_note=="Keep clothing in the outfit.");
    pick();press(Save,0);assert(disk.size()==2 && g_cc_note=="Mixed outfit saved.");
    pick();assert(visit.draft.empty());
    press(Load,0);assert(visit.draft==visit.initial && find(visit.draft,product));
    assert(refs>0);
    std::cout<<"PASS VF registration, ownership, modes, layer plan, private round trip and guarded delivery\n";
}
