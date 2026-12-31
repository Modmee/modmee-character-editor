// The renderer is a second copy of the positions. A CPU-only edit must fail.
// Only local C++ test doubles run. The layout data is never executable.
#include <algorithm>
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <vector>
#include "appearance_session.hpp"

using Words=std::vector<uint64_t>;
using Bytes=std::vector<uint8_t>;
using DWORD=uint32_t;
using SIZE_T=size_t;
constexpr int MAX_PATH=260, VISE_LOG_INFO=1;
constexpr DWORD MEM_COMMIT=1,MEM_IMAGE=2,PAGE_NOACCESS=1,PAGE_GUARD=256,PAGE_EXECUTE_READ=32,
    PAGE_EXECUTE=16,PAGE_EXECUTE_WRITECOPY=128,PAGE_EXECUTE_READWRITE=64;
#define __try try
#define __except(x) catch(...)
#define __fastcall
#define __stdcall
struct MEMORY_BASIC_INFORMATION {void *BaseAddress,*AllocationBase; size_t RegionSize; DWORD State,Type,Protect;};
void anchor(){}
const uintptr_t host=uintptr_t(anchor)+0x20000000, g_base=host+0x10000000, vertex=host+0x20000, globals=host+0x50000;
constexpr uintptr_t stream=0x700000;
uintptr_t filled=0, note=0, foreign=0;
std::map<uintptr_t,Bytes> memory;
std::map<std::string,std::string> layouts;
double g_now=1;
int apiMode=0, sent=0, writes=0, notes=0;
bool ready=true, badCall=false;
Words cpu,display;
bool safe_read(uintptr_t p,void* out,size_t n) {
    auto it=memory.find(p);
    if(it==memory.end() || it->second.size()<n) return false;
    memcpy(out,it->second.data(),n);return true;
}
void* GetModuleHandleW(void*){return (void*)host;}
DWORD GetModuleFileNameA(void*,char* buf,int n){return snprintf(buf,n,"folder\\sample.exe");}
bool VirtualQuery(void* a,MEMORY_BASIC_INFORMATION* m,size_t){
    auto p=uintptr_t(a);
    if(!p || (p!=note&&p!=vertex&&p!=filled&&p!=globals))return false;
    *m={a,(void*)(p==foreign?host+1:host),4096,MEM_COMMIT,MEM_IMAGE,p==globals?4u:32u};
    return true;
}
void logf(const char*,...){}
struct Host { void log(int,std::string){} } g_host;
bool fm_read(uintptr_t at,void* out,size_t n) {
    if(at==stream && n==128)return true;
    if(at!=stream+128 || n!=cpu.size()*8)return false;
    memcpy(out,cpu.data(),n);return true;
}
bool fm_write(uintptr_t at,const uint8_t* in,size_t n) {
    assert(at==stream+128 && n==cpu.size()*8);
    ++writes;memcpy(cpu.data(),in,n);return true;
}
#include "mesh.inc"
bool fm_head_there(const FmHead& h){return ready && h.at==stream && h.n==cpu.size();}
void submit(uintptr_t at,size_t n){
    assert(at==stream && n==128+cpu.size()*8);
    if(badCall)throw 1;
    ++sent;display=cpu;
}
uint32_t version(){return apiMode==3?2:1;}
uint32_t refreshAPI(size_t at,size_t n){if(apiMode==2)return 0;submit(at,n);return 1;}
void* GetProcAddress(void*,const char* name){
    if(!apiMode)return nullptr;
    return !strcmp(name,"larp_refresh")?(void*)refreshAPI:(void*)version;
}
struct {bool custom_looks=true;bool f5_face_hold=true;int f5_slider_ms=0;bool face_any_runner=false;}g_cfg;  // false: only the builds known byte for byte; the others: renderer_call
#include "face_display.inc"
void recordNote(const MlWindows* w){assert(w->cpu==1 && w->size==2 && w->gpu==3);++notes;}
void combined(const void* w,uint64_t at,uint64_t n){recordNote((const MlWindows*)w);submit(at,n);}
void split(uintptr_t at,size_t n){assert(notes==sent+1);submit(at,n);}
struct {bool on=true,cross=false;uintptr_t ptr=99;uint32_t who=0xd058819f,real_who=who;double since=1;}g_subj;
uint32_t g_who_played=g_subj.who,g_load_over_gen=1;
bool g_load_now=false;
struct {std::atomic<int> state{0};}g_fmf;
struct FmBlob{uintptr_t at;uint64_t nrm8;};
std::vector<FmBlob> g_fm_blobs{{stream}};
struct FmRange{uintptr_t lo,hi;};
std::vector<FmRange> g_fm_ranges{{stream&~uintptr_t(0xffff),stream+0x10000}};
std::map<uintptr_t,int> g_fm_roots;
bool fm_relist(){return false;}  // tests/face_cost.py runs the real search, body walk and routing
int fs_mesh_who(){return g_who_played==0xd058819f?0:1;}
bool bs_game_switching(){return false;}
bool mf_editor_open(){return g_subj.on;}
uintptr_t player_ptr(){return g_subj.ptr;}
bool shares=false;
uintptr_t fm_ped_head(uintptr_t ped,uintptr_t* model=nullptr){
    if(ped==81 && !shares)return 0;
    if(model)*model=ready?123:0;
    return ready?stream:0;
}
uint64_t fm_ped_unknown(uintptr_t){return 0;}  // tests/face_cost.py runs the real one
void fm_tick(){} void fm_find_start(bool){}
FmHead fixture;
void fm_head_route(int w,uintptr_t at){if(w==0&&at==stream&&!g_fmh[0].at)g_fmh[0]=fixture;}
#include "face_backend_1021.inc"
#include "slider.inc"

template<class T>void put(uintptr_t p,const T& t){
    auto& b=memory[p];b.resize(sizeof t);memcpy(b.data(),&t,sizeof t);
}
void linkAt(uintptr_t at,size_t off,uintptr_t dst){
    auto& b=memory.at(at);
    int64_t delta=int64_t(dst)-int64_t(at+off+4);
    assert(delta==int32_t(delta)&&off+4<=b.size());
    int32_t d=int32_t(delta);memcpy(b.data()+off,&d,4);
}
void load(uintptr_t at,const std::string& id){
    const auto& s=layouts.at(id);
    auto& data=memory[at];data.clear();
    for(size_t i=0;i<s.size();i+=2)
        data.push_back(s[i]=='.'?0:uint8_t(std::stoul(s.substr(i,2),nullptr,16)));
}
void clear(){
    face_display::api=nullptr;face_display::fault=face_display::checked=false;
    g_ml_direct_again=0;g_ml_direct_fn=g_ml_note_fn=0;g_ml_direct=0;
    g_ml_direct_why.clear();sent=writes=notes=apiMode=0;foreign=0;badCall=false;
}
const auto entry=g_base+ML_RVA_FILL0;
void setup(std::string name,bool relay){
    clear();memory.clear();
    bool two=name=="updatePieces", legacy115=name=="updateContinued115";
    // Synthetic images use arbitrary bases close to the local doubles.
    filled=two?uintptr_t(split):uintptr_t(combined);
    note=two?uintptr_t(recordNote):0;
    memory[entry]={0xe9,0,0,0,0};linkAt(entry,1,relay?entry+256:vertex);
    if(relay){auto& r=memory[entry+256];r={0xff,0x25};r.resize(14);memcpy(r.data()+6,&vertex,8);}
    load(vertex,legacy115?"vertexContinued115":two?"splitCopy":"vertexCopy");
    load(filled,name);
    if(two)load(note,"noteWindows");
    uint64_t win[]={g_base+ML_RVA_WIN_A,g_base+ML_RVA_WIN_SIZE,g_base+ML_RVA_WIN_B};
    put(globals,win);
    for(int i=0;i<3;++i){
        linkAt(vertex,(two?84:86)+i*10,globals+i*8);put(win[i],uint64_t(i+1));
    }
    if(two)linkAt(vertex,138,note);
    linkAt(vertex,legacy115?129:two?150:130,filled);
}
void tick(int n=1){for(int i=0;i<n;++i){g_now+=0.2;fs_mesh_tick();}}
void head(){
    auto& h=g_fmh[fs_mesh_who()];h={};h.at=stream;
    for(int i=0;i<3;++i){h.base[i]=-.20f;h.step[i]=.00001f;}
    // Synthetic surface with a unique nose tip and a front chin landmark.
    h.orig.push_back(fm_encode(h,0,-.001,0));
    for(int z=-80;z<=40;z+=2)
        for(int x=-70;x<=70;x+=2)
            h.orig.push_back(fm_encode(h,x*.001,.00001*(x*x+z*z*.2),z*.001));
    h.n=uint32_t(h.orig.size());fm_decode_all(h);
    cpu=display=h.orig;
    tick(50);
}
void sliders(){
    auto& h=g_fmh[fs_mesh_who()];
    int count=0;
    for(int i=0;i<FS_N;++i){
        const auto& ctl=FS_CTLS[i];if(ctl.mesh<0)continue;
        ++count;
        for(float amount:{ctl.lo,ctl.hi}){
            if(!amount)continue;
            const int last=sent;
            g_fs_v[i]=amount;tick(3);
            if(!(display==cpu && cpu!=h.orig && sent==last+1 && !h.display.pending)){
                fprintf(stderr,"FAILED slider %s at %.4f, CPU changed %d, delivered %d, %s\n",
                        ctl.key,amount,int(cpu!=h.orig),sent-last,g_ml_direct_why.c_str());abort();
            }
            g_fs_v[i]=0;tick(3);
            assert(display==h.orig && cpu==display && sent==last+2);
        }
    }
    assert(count==17);
}
constexpr uint32_t PERSCHAR_LUCIA=0xd058819fu,PERSCHAR_JASON=0x072b3ff4u;
uint32_t g_cc_who=PERSCHAR_JASON;
uintptr_t g_doll_leaving=0,g_tw_ptr=0;
uint64_t g_lucia_model=0;
bool g_load_screen=false,g_bs_on=false,g_hl_transition=false,g_story_editor_hide=false,g_gt_test=false;
bool live=true,validHead=true,nearby=false;
struct {bool open=false;}g_cc;
struct {bool on=false;}g_pe;
std::map<uintptr_t,double> g_editor_peds;
struct Handle{int id;bool valid()const{return true;}};
struct LeadScan{
    bool ready=true;
    static constexpr uint64_t lucia=11;
    std::vector<std::pair<uintptr_t,Handle>> find(uint64_t,Handle)const{
        if(nearby)return {{82,Handle{2}}};
        return {};
    }
}g_lead_scan;
struct CfIdentity{
    uintptr_t actor=0;uint32_t load=0;uint64_t model=0;
    bool operator==(const CfIdentity&)const=default;
};
CfIdentity cf_key(uintptr_t p,Handle,uint32_t){return {p,g_load_over_gen,11};}
bool cf_current(const CfIdentity&){return live;}
bool who_fresh(){return true;}
bool story_model(uint32_t who,uintptr_t p){return p==81&&who==PERSCHAR_JASON;}
uintptr_t cc_doll_ptr(){return 0;}
uintptr_t real_player_ptr(){return player_ptr();}
Handle real_player_ped(){return {1};}
bool bs_same(Handle a,Handle b){return a.id==b.id;}
bool wself_standin(uintptr_t,Handle){return false;}
bool pg_listed(uintptr_t){return false;}
bool bs_is_body(Handle){return false;}
bool gt_ped_live(uintptr_t p){return p==82;}
bool fm_parse(uintptr_t,uint8_t*,FmBlob& b){
    b.nrm8=validHead?0x801281edbef24a2bull:0x818109dcbfe01a02ull;
    return true;
}
float saved[FS_N]={};
const float* fs_vals_of(uint32_t who){assert(who==PERSCHAR_LUCIA);return saved;}
#include "companion_face.inc"
void companionTest(){
    setup("updateContinued115",false);
    g_fmh[0]={};g_fmh[1]={};g_fm_ours.clear();
    g_subj.on=false;g_subj.ptr=81;g_who_played=g_cc_who=PERSCHAR_JASON;
    std::fill_n(g_fs_v,FS_N,0.f);
    head();fixture=g_fmh[1];fixture.applied.clear();g_fmh[1]={};
    const auto original=cpu;
    // Mesh-only synthetic profile. No bone controls are needed to discover Lucia.
    for(int i=0;i<FS_N;++i)if(FS_CTLS[i].mesh>=0)saved[i]=FS_CTLS[i].hi*.25f;
    auto step=[](int n=1){for(int i=0;i<n;++i){tick(4);fs_companion_tick();}};
    nearby=false;step();
    nearby=true;g_cc.open=true;step();g_cc.open=false;
    live=false;step();live=true;
    validHead=false;step();validHead=true;
    shares=true;step();shares=false;
    g_load_now=true;step();g_load_now=false;++g_load_over_gen;step(8);
    assert(cpu==original && sent==0 && writes==0);
    setup("updateContinued115",false);apiMode=2;
    step(5);
    assert(cpu!=original && writes==1 && sent==0);
    assert(g_fmh[0].display.pending);apiMode=1;
    step(10);
    assert(display==cpu && sent==1 && writes==1);
    const auto shaped=cpu;
    ++g_load_over_gen;display=original;step(2);
    assert(cpu==shaped && display==cpu && sent==2 && writes==1);
    cpu[1]^=1;step(2);assert(cpu!=shaped && writes==1);
    cpu=original;step(3);
    assert(cpu==shaped && display==cpu && writes==2 && sent==3);
    assert(std::all_of(g_fs_v,g_fs_v+FS_N,[](float f){return !f;}));
    g_subj.ptr=82;g_who_played=g_cc_who=PERSCHAR_LUCIA;
    std::copy_n(saved,FS_N,g_fs_v);step(15);
    assert(cpu==shaped && writes==2 && display==cpu && sent==4);
    g_subj.ptr=81;g_who_played=g_cc_who=PERSCHAR_JASON;
    std::fill_n(g_fs_v,FS_N,0.f);step(15);
    assert(cpu==shaped && writes==2 && sent==5);
    std::fill_n(saved,FS_N,0.f);step(3);
    assert(cpu==original && display==cpu && writes==3 && sent==6);
    puts("PASS companion Legacy, delayed appearance, retry, load, handoff and reset");
}
int main(int argc,char** argv){
    assert(argc==2);
    std::ifstream file(argv[1]);
    for(std::string k,s;file>>k>>s;)layouts[k]=s;
    for(auto name:{"updateContinued115","updateContinued111","update081","update077","updateWithR15","updateWithRbx","update","updatePieces"}){
        for(bool relay:{false,true}){
            setup(name,relay);
            for(uint32_t who:{0xd058819fu,0x072b3ff4u}){
                g_subj.who=g_subj.real_who=g_who_played=who;head();sliders();
            }
            assert(notes==sent);
            for(auto addr:{vertex,filled,note}){
                if(!addr)continue;
                auto original=memory[addr];
                clear();foreign=addr;assert(!ml_direct_ok());
                for(size_t k=0;k<original.size();++k){
                    clear();memory[addr].resize(k);assert(!ml_direct_ok());memory[addr]=original;
                    if((addr==filled && layouts.at(name)[k*2]!='.') ||
                       (addr==vertex && std::string(name)=="updateContinued115" && layouts.at("vertexContinued115")[k*2]!='.')){
                        clear();memory[addr][k]^=1;assert(!ml_direct_ok());memory[addr]=original;
                    }
                }
            }
            clear();memory[globals][0]^=1;assert(!ml_direct_ok()&&g_ml_direct==0);
            memory[globals][0]^=1;assert(!ml_direct_ok());g_now+=2;assert(ml_direct_ok());
        }
    }
    setup("updateContinued115",false);
    load(filled,"updateContinued111");assert(!ml_direct_ok());
    setup("updateContinued115",true);
    linkAt(vertex,96,globals+16);assert(!ml_direct_ok());
    setup("update077",false);
    head(); // finish the load guard after the two-second retry test
    clear();
    auto& h=g_fmh[fs_mesh_who()];
    auto jaw=std::find_if(std::begin(FS_CTLS),std::end(FS_CTLS),[](auto& c){return !strcmp(c.key,"jaw_wm");});
    assert(jaw!=std::end(FS_CTLS) && jaw->mesh==FM_JAW_W);
    float& value=g_fs_v[jaw-FS_CTLS];
    // Reproduce the report: a moved CPU mesh with a disabled upload must
    // not become a successful presentation even after a later check.
    memory[filled][35]^=1;value=.005f;tick(10);
    assert(cpu!=display && !sent && g_ml_direct<0 && h.display.pending);
    setup("update077",false);apiMode=2;tick(8);assert(h.display.pending && !sent);
    apiMode=1;tick(8);assert(!h.display.pending && sent==1 && !writes && display==cpu);
    ++g_subj.since;display=h.orig;tick(8);assert(sent==2 && !writes && display==cpu);
    ++g_load_over_gen;display=h.orig;tick(8);assert(sent==3 && !writes && display==cpu);
    value=0;tick(3);assert(cpu==h.orig && display==cpu && writes==1);
    ready=false;assert(!fm_present(h,cpu));ready=true;
    auto stale=cpu;stale[2]^=1;assert(!fm_present(h,stale));
    assert(sent==4);
    setup("update077",true);badCall=true;assert(!fm_present(h,cpu));
    badCall=false;assert(!fm_present(h,cpu) && !sent && face_display::fault);
    companionTest();
    puts("PASS all 17 mesh sliders, both leads, reset and separate render copy on eight layouts, direct and relay");
    puts("PASS unknown layout, short reads, foreign module, fault latch, declined API, retry, stale head, visit and load");
}
