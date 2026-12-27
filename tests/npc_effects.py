"""Offline NPC Body UI, target checks, wet calls and real pose solver on synthetic rigs."""
from pathlib import Path
import subprocess
import tempfile

src = Path(__file__).resolve().parents[1] / "source/src"
cc, jig, plugin, pose, sculpt = [(src / f).read_text() for f in
                                 ("creator.inc", "jiggle.inc", "plugin.cpp", "posehook.inc", "sculpt.inc")]


def part(s, a, b):
    start = s.index(a)
    return s[start:s.index(b, start)]


world = part(cc, "void npc_world_tick()", "// \"Person nearby\":")
assert world.index("if (sn.ok <= 0)") < world.index("if (!scene && e.effects.any()) npc_fx::observe(p,h,e);")
assert "npc_fx::tick();" in part(cc, "void cc_tick()", "void cc_shutdown()")
assert "npc_fx::pause();" in cc[cc.index("void cc_shutdown()"):]
assert "npc_fx::pause();" in plugin[plugin.index('tk_lap("ViceNet");'):plugin.index('tk_lap("body swap");')]
assert "npc_fx::rows(v);" in part(cc, "g_cc.page == P_BODY && g_pe.on)", "g_cc.page == P_BODY)")
assert "npc_fx::undo(r);" in part(cc, "case A_PE_FX_UNDO:", "case A_PE_LOOK:")
code = r'''
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include "core/view.hpp"
#include "core/menu.hpp"
#include "npc_effects.hpp"
namespace vise {
struct NativeHandle {uint64_t lo=0,hi=0; bool valid()const{return lo!=0;}};
struct NativeCall {
    NativeHandle h;
    float amount=-1;
    void push_handle(NativeHandle id){h=id;}
    void push_f32(float x){amount=x;}
};
}
using H=vise::NativeHandle;
struct Item {uint32_t h=0,v=0;bool operator==(const Item&)const=default;};
struct WearSet{};struct IdOut{};struct CtlFight{};struct PendingOutfit{};
''' + part(cc, "struct PeSession {", "extern bool g_npc_browse;") + part(
    cc, "struct CcNpc {", "// The pieces that make the body") + part(
    cc, "struct NpcEdit {", "uint32_t g_npc_gen") + part(
    cc, "enum CcAct {", "struct CcState {") + part(
    cc, "void cc_row_slider(", "// clothmesh.inc: no shape") + r'''
constexpr int P_BODY=-5, HL_N=4;
double g_now=2;
uint32_t g_load_over_gen=1;
bool g_pool_ok=true,g_spawn_ok=true,g_wear_ok=true,g_bs_on=false,g_game_cut=false,g_hl_transition=false;
bool load=false,saving=false,owner=true,hook=true,failWet=false,complete=true,appComplete=true;
bool in_load(){return load;}
bool story_saving(){return saving;}
bool in_owner_script(uintptr_t){return owner;}
struct {bool on=false;uintptr_t ptr=0;}g_subj;
struct {int page=P_BODY;bool open=true,cmp=false;}g_cc;
struct {uintptr_t ptr=0,owner=1;H h;uint64_t model=0;uint32_t who=0,want_who=0;bool want=true,mir=false;}g_doll;
std::string g_cc_note;
uintptr_t g_tw_ptr=0,g_doll_leaving=0;
std::map<uintptr_t,double> g_editor_peds;
bool bs_is_body(H){return false;}
bool wself_standin(uintptr_t,H){return false;}
bool cc_doll_unseen(){return false;}
uintptr_t cc_doll_ptr(){return g_doll.ptr;}
bool same_h(H a,H b){return a.valid() && a.lo==b.lo && a.hi==b.hi;}
bool cc_doll_is(H h){return same_h(g_doll.h,h);}
namespace sharing {bool guard(){return true;}}
namespace variants {bool allowed(uint64_t m){return m && m!=7 && m!=100;}}
namespace zt {constexpr unsigned HEADS[]={11,12}, CHILD_ITEMS[]={17};}
namespace story_body {constexpr int head=3;int model_slot(unsigned h){return h==15?head:0;}}
template<class T> bool in(const T& v,unsigned h){return std::binary_search(std::begin(v),std::end(v),h);}
bool model_child(uint64_t m){return m==7;}
bool model_adult(uint64_t m){return m==42;}
constexpr float SRC_MIN_STATURE=1.29f;
float stature=1.5f;
float src_stature(uintptr_t){return stature;}
#include "stock_heads.inc"
''' + part(plugin, "bool src_adult(const", "// A person as read once") + part(
    plugin, "struct RawPool {", "static_assert(sizeof(RawPool)") + part(
    pose, "struct StSkel {", "bool st_open(") + r'''
struct Ped {char pad[0x20];uintptr_t arch;char more[0x20];} peds[6]{};
struct Arch {char pad[0x60];uint64_t model=42;} arch[6]{};
uint32_t states[6]={3,3,3,3,3,3};
uint64_t high[6]={5,5,5,5,5,5};
RawPool pool{};
uintptr_t poolAddress=uintptr_t(&pool);
uintptr_t ptr(int i){return uintptr_t(&peds[i]);}
int indexOf(uintptr_t p){return int((p-ptr(0))/sizeof(Ped));}
H id(int i){return {unsigned(i+1),high[i]};}
int player=0;
uintptr_t real_player_ptr(){return ptr(player);}
H real_player_ped(){return id(player);}
H entity_guid(uintptr_t p){return id(indexOf(p));}
bool gt_ped_live(uintptr_t p){return p && (states[indexOf(p)] & 1);}
bool exists(H h){return h.valid() && same_h(id(h.lo-1),h) && gt_ped_live(ptr(h.lo-1));}
uint64_t entity_model(H h){return arch[h.lo-1].model;}
std::vector<Item> outfit={{1},{2},{3}},appearance;
bool swapDuringRead=false;
auto capture(H h,bool* done){
    *done=complete;
    if(swapDuringRead) ++high[h.lo-1];
    return outfit;
}
int collections=0;
uint32_t equipped_outfit(H){return 1;}
uint32_t coll_new(){return ++collections;}
bool coll_valid(uint32_t x){return x!=0;}
bool coll_capture_appearance(uint32_t,H){return true;}
auto coll_items(uint32_t,bool* done){*done=appComplete;return appearance;}
void coll_release(uint32_t){--collections;}
#include "people_capture.inc"
int writes[6]{},clears[6]{};
float wet[6]{};
bool call(uint64_t hash,vise::NativeCall& nc){
    const auto h=nc.h;
    assert(exists(h) && !same_h(h,real_player_ped()));
    const int i=h.lo-1;
    assert(owner || i!=1);
    if (failWet) return false;
    if (hash==0x8F175D3406300A44ULL) {
        assert(nc.amount>0 && nc.amount<=1); wet[i]=nc.amount; ++writes[i];
    } else {
        assert(hash==0x255BC181638DF889ULL && nc.amount==-1);
        wet[i]=0; ++clears[i];
    }
    return true;
}
struct Buf {float pose[11][12]{};int16_t map[5]={0,1,2,3,4};} buf[6];
struct Skel {
    uintptr_t data=0,matrix=0;
    char pad[0x1d4-16];
    int count=5,n=5;
} sk[6];
static_assert(offsetof(Skel,n)==0x1d8);
template<class T> bool rd(uintptr_t p,T& out){
    if (!p) return false;
    memcpy(&out,(void*)p,sizeof out);return true;
}
void update(uintptr_t){}
uintptr_t g_base=uintptr_t(update), RVA_PED_POOL=uintptr_t(&poolAddress)-g_base;
struct {uintptr_t rva=0;} S_SKEL_UPDATE;
struct LARGE_INTEGER{long long QuadPart;};
void QueryPerformanceCounter(LARGE_INTEGER* v){v->QuadPart=std::llround(g_now*60000);}
void QueryPerformanceFrequency(LARGE_INTEGER* v){v->QuadPart=60000;}
int absent=-1;
bool st_open(uintptr_t p,StSkel& s){
    const int i=indexOf(p);
    s.obj=uintptr_t(&sk[i]);s.emtx=sk[i].matrix;s.buf=sk[i].data;s.count=5;s.n=5;
    return i!=absent;
}
int fs_parent(const StSkel&,int){return 4;}
int S_BONE_ID_TO_IDX;
bool site_ok(int){return true;}
struct Hook {bool installed=false;} hookState,*g_hook=&hookState;
std::string st_hook_install(){hookState.installed=hook;return hook?"":"unsupported";}
void st_hook_attach(){}
enum {PP_BOUNCE};struct Stop {std::atomic<bool> off{false};} g_pose_stops[1];
''' + part(pose, "inline void st_qrot(", "constexpr uint64_t ST_HOOK_MAGIC") + part(
    sculpt, "bool pose_base(", "void fs_adjust(") + part(jig, "float g_jg_v[", "// Hip height.") + part(
    jig, "void jg_tune(", "// (Re)binds the springs") + r'''
int st_bone_id(const char* name){
    for (int i=0;i<4;++i) if (g_jg_bone[i/2][i%2]==name) return i;
    return -1;
}
int un_bone_idx(uintptr_t,int bone){return bone;}
#include "npc_motion.inc"
#include "npc_effects.inc"
''' + part(cc, "void pe_reset()", "// a slider of the person's") + r'''
void category(){
    auto& s=g_pe;
    int n=0;
''' + part(cc[cc.index("void cc_defaults(int arg)"):], '            for (const auto& [id, val] : s.over)', '        } else {') + r'''
    if (n) s.changed();
}
void slide(const CcRow& r,bool have_frac,float frac,int step,bool reset){
''' + part(cc, "    if (r.act==A_PE_WET || r.act==A_PE_JG)", "    if (r.act == A_PE_SIZE ||") + r'''
    assert(false && "Unexpected story path");
}
CcView view(){
    CcView v;v.npc_session=g_pe.session;v.tab=P_BODY;
    npc_fx::rows(v);return v;
}
int find(const CcView& v,int act,int arg=0){
    for(int i=0;i<int(v.rows.size());++i)if(v.rows[i].act==act && v.rows[i].arg==arg)return i;
    return -1;
}
CcRow row(int act,int arg=0){
    auto v=view();int i=find(v,act,arg);assert(i>=0);return v.rows[i];
}
void tick(double dt=.01){g_now+=dt;npc_fx::tick();}
void start(int session=1,uint64_t m=42){
    g_doll.model=g_npc.model=g_pe.model=arch[1].model=m;
    g_pe.session=session;g_pe.base_ok=g_pe.on=g_npc.checked=true;
    g_pe.who=g_npc.who=g_doll.who=g_doll.want_who=22;
    g_pe.fx_ptr=g_doll.ptr=ptr(1);g_doll.h=id(1);g_editor_peds[ptr(1)]=0;
    g_pe.fx_lo=g_doll.h.lo;g_pe.fx_hi=g_doll.h.hi;g_pe.fx_load=g_load_over_gen;
    tick();
}
void poseAt(int i){
    for(int k=0;k<4;++k)buf[i].pose[k][6]=0;
    jg_pose(uintptr_t(&sk[i]));
}
void still(int i){poseAt(i);for(int k=0;k<4;++k)assert(buf[i].pose[k][6]==0);}
void nominate(int i){npc_fx::observe(ptr(i),id(i),g_npc_edits[0]);}
int main(){
    pool.storage=ptr(0);pool.slots=uintptr_t(states);pool.stride=sizeof(Ped);pool.capacity=6;pool.mask=1;
    for (int i=0;i<6;++i){
        peds[i].arch=uintptr_t(&arch[i]);sk[i].data=uintptr_t(&buf[i]);sk[i].matrix=ptr(i);
        for(auto& x:buf[i].pose) x[3]=x[8]=x[9]=x[10]=1;
    }
    arch[0].model=100;
    g_jg_out[0][0]=30;g_jg_v[1]=.25f;g_jg_kick=1;
    start();
    auto v=view();auto w=row(A_PE_WET);
    assert(v.rows.size()==7 && w.text=="Wet skin" && w.frac==0);
    for(int i=0;i<JG_N;++i)assert(row(A_PE_JG,i).text==JG_CTLS[i].label);
    editor_input::Event ev{editor_input::Slider,find(v,A_PE_WET)};
    assert(ev.bind(v) && ev.matches_row(v));
    g_pe.apply_until=10;
    slide(w,true,NAN,0,false);assert(!g_pe.dirty);
    slide(w,true,.61f,0,false);slide(w,true,.72f,0,false);
    assert(g_pe.effects.wet==72 && g_pe.dirty && g_pe.apply_until<0 && g_pe.fx_undo.past.size()==1);
    failWet=true;tick();assert(!writes[1] && npc_fx::copy.failed);
    failWet=false;tick(.51);assert(wet[1]==.72f && writes[1]==1);
    tick(.25);assert(writes[1]==1);tick(.26);assert(writes[1]==2);
    slide(w,false,0,1,false);tick();assert(wet[1]==.77f);
    slide(w,false,0,0,true);tick();tick(.51);assert(!wet[1] && clears[1]==1);
    npc_fx::undo(row(A_PE_FX_UNDO,1));tick();assert(wet[1]==.77f);
    slide(row(A_PE_JG,0),true,2,0,false);
    slide(row(A_PE_JG,1),false,0,1,false);
    slide(row(A_PE_JG,2),true,.81f,0,false);
    slide(row(A_PE_JG,3),true,.2f,0,false);
    slide(row(A_PE_JG,4),true,.7f,0,false);
    tick();
    assert((g_pe.effects.motion==std::array<float,5>{2.f,.05f,.8f,.2f,10}));
    poseAt(1);
    assert(std::abs(buf[1].pose[2][6]-.01f)<.0001f && buf[1].pose[2][6]==buf[1].pose[3][6]);
    buf[1].pose[10][6]=.02f;g_now+=.016;poseAt(1);
    assert(buf[1].pose[0][6]<-.005f && buf[1].pose[0][6]==buf[1].pose[1][6]);
    still(0);still(2);
    assert(g_jg_out[0][0]==30 && g_jg_v[1]==.25f && g_jg_kick==1 && !g_jg_live && !g_jg_hits);
    auto before=g_pe.effects;
    category();tick();
    // A held local returns to the game's base, a fresh animation wins.
    buf[1].pose[2][6]=.037f;
    jg_pose(uintptr_t(&sk[1]));
    assert(buf[1].pose[2][6]==.037f && buf[1].pose[3][6]==0 && buf[1].pose[0][6]==0);
    still(1);assert(!g_pe.effects.any() && clears[1]==2);
    npc_fx::undo(row(A_PE_FX_UNDO,1));tick();assert(g_pe.effects==before);
    pe_reset();tick();still(1);assert(!g_pe.effects.any() && clears[1]==3);
    slide({.act=A_WET},true,.9f,0,false);slide({.act=A_JG},true,.9f,0,false);
    puts("PASS NPC UI, drag, step, reset, undo, retry, solver, no player or bystander writes");

    g_pe={};g_doll_leaving=ptr(1);start(2);assert(npc_fx::ready());g_doll_leaving=0;
    slide(w,true,1,0,false);assert(!ev.matches_row(view()) && !g_pe.dirty);
    g_pe.effects=before;tick();
    ++high[1];tick();still(1);assert(!npc_fx::ready());
    g_doll.h=id(1);tick();assert(!npc_fx::ready());
    start(3);g_npc.checked=false;tick();still(1);assert(!npc_fx::ready());
    g_npc.checked=true;owner=false;tick(.6);assert(!npc_fx::ready());
    owner=true;tick();assert(npc_fx::ready());
    for(bool* x:{&load,&g_bs_on,&npc_fx::swapping,&saving,&g_game_cut,&g_hl_transition,&g_subj.on,&g_doll.mir}){
        *x=true;tick();still(1);assert(!npc_fx::ready());
        *x=false;tick();assert(npc_fx::ready());
    }
    g_pe.leave();tick();still(1);assert(!npc_fx::ready());
    start(4);++g_load_over_gen;tick();still(1);assert(!npc_fx::ready());
    start(5);g_pe.look_apply=1;tick();still(1);g_pe.look_apply=0;tick();
    const int n=writes[1];
    complete=false;tick(.51);still(1);assert(!npc_fx::ready() && writes[1]==n);complete=true;
    outfit.push_back({17});tick(.51);assert(!npc_fx::ready());outfit.pop_back();
    stature=.8f;tick(.51);assert(!npc_fx::ready());stature=1.5f;
    start(6,7);assert(!npc_fx::ready());
    start(7,99);assert(!npc_fx::ready());
    appearance={{11}};tick(.51);
    assert(npc_fx::ready() && !collections && outfit.size()==3);
    appComplete=false;tick(.51);assert(!npc_fx::ready() && !collections);appComplete=true;
    appearance={{11},{17}};tick(.51);assert(!npc_fx::ready() && !collections);
    puts("PASS appearance-only adult head with shared gate, incomplete and child evidence refused");
    appearance.clear();outfit.push_back({11});tick(.51);assert(npc_fx::ready());
    swapDuringRead=true;tick(.51);still(1);assert(!npc_fx::ready());swapDuringRead=false;
    puts("PASS session, owner, pointer, load, transition and live adult gates");

    // Taxi variant 0f964cbb. The evidence belongs to the live appearance.
    constexpr uint64_t taxi=0xf8f1e574579fd5c0ULL;
    const Item known{0xdd2c4a8d,0x44e21c90};
    outfit={{1},{2},{3}};appearance={known};g_pe={};start(71,taxi);
    assert(npc_fx::ready() && !collections);
    slide(row(A_PE_WET),true,.36f,0,false);
    slide(row(A_PE_JG,4),true,.7f,0,false);
    tick();poseAt(1);
    assert(wet[1]==.36f && buf[1].pose[2][6]>0);
    const int applied=writes[1];
    for (auto bad:std::vector<std::vector<Item>>{{},{known,{17}},{known,{11}},{{known.h,0}}}){
        appearance=bad;tick(.51);still(1);
        assert(!npc_fx::ready() && writes[1]==applied && !collections);
    }
    appearance={known};start(72,99);still(1);assert(!npc_fx::ready() && writes[1]==applied);
    appearance.clear();outfit.push_back({11});g_pe={};
    puts("PASS taxi head enables both controls, missing/child/conflicting/wrong state and wrong model blocked");

    start(8);absent=1;tick(.51);assert(find(view(),A_PE_WET)>=0 && find(view(),A_PE_JG)<0);absent=-1;
    buf[1].map[1]=-1;tick(.51);assert(find(view(),A_PE_JG)<0 && find(view(),A_PE_JG,1)>=0);
    buf[1].map[1]=1;buf[1].map[2]=3;tick(.51);assert(find(view(),A_PE_JG,1)<0 && find(view(),A_PE_JG)>=0);
    buf[1].map[2]=2;hookState.installed=hook=false;tick(.51);assert(find(view(),A_PE_JG)<0);
    hook=true;tick(.51);assert(find(view(),A_PE_JG)>=0);
    sk[1].matrix=0;still(1);sk[1].matrix=ptr(1);tick(.51);
    states[1]+=2;still(1);tick(.51);
    buf[1].map[3]=-1;still(1);buf[1].map[3]=3;tick(.51);
    player=1;still(1);tick();assert(!npc_fx::ready());player=0;
    puts("PASS missing/aliased pairs, unavailable hook, changed matrix, slot reuse, remap and player handoff");

    g_pe={};start(9);
    g_pe.effects.wet=23;g_pe.effects.motion[4]=-5;
    auto& e=g_npc_edits.emplace_back();e.model=42;e.gen=2;e.effects.wet=84;e.effects.motion[4]=15;
    arch[4].model=99;
    nominate(0);nominate(1);nominate(2);nominate(3);nominate(4);
    tick();assert(!writes[0] && wet[1]==.23f && wet[2]==.84f && wet[3]==.84f && !writes[4]);
    poseAt(1);poseAt(2);poseAt(3);still(4);
    assert(buf[1].pose[2][6]<0 && buf[2].pose[2][6]>0 && buf[3].pose[2][6]>0);
    states[3]=0;tick();still(3);
    ++high[2];tick();still(2);
    assert(!clears[3] && !clears[2]);
    nominate(2);tick();poseAt(2);assert(buf[2].pose[2][6]>0);
    g_npc_edits.clear();tick();jg_pose(uintptr_t(&sk[2]));assert(buf[2].pose[2][6]==0);tick();still(2);assert(clears[2]==1 && wet[1]==.23f);
    jg_fault();still(1);npc_fx::pause();assert(npc_fx::world.empty() && !npc_motion::live);
    puts("PASS overlapping private copy and two world actors, stale handles, stream-out, world removal and shutdown");
}
'''
with tempfile.TemporaryDirectory() as td:
    exe = Path(td) / "npc_effects"
    subprocess.run(["clang++", "-std=c++20", "-O1", "-fsanitize=address,undefined",
                    "-fno-sanitize-recover=all", "-I", src, "-x", "c++", "-", "-o", exe],
                   input=code, text=True, check=True)
    subprocess.run([exe], cwd=td, check=True)
