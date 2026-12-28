"""Script dispatch, actual playable editor, file verification, live age evidence
and NPC pose solver. Only OS, game natives, pools and catalogue are synthetic."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
src = root / 'source/src'
base = root / 'tests/npc_effects.py'
harness = base.read_text().split('with tempfile.TemporaryDirectory() as td:')[0]
fixture = {'__file__': str(base), '__name__': 'fixture'}
exec(compile(harness, str(base), 'exec'), fixture)
cc, plugin, part = [fixture[k] for k in ('cc', 'plugin', 'part')]
code = fixture['code'].split('int main(){')[0]
init = part(fixture['code'], '    pool.storage=', '    arch[0].model=100;')
bs = (src / 'bodyswap.inc').read_text()


def swap(a,b):
    global code
    assert code.count(a)==1, a
    code = code.replace(a,b)


swap('struct WearSet{};', 'struct WearSet{std::map<int,std::vector<Item>> kinds;};')
swap('struct PendingOutfit{};', '#PLACEHOLDER')
swap('#PLACEHOLDER', '\n#include "core/stream.hpp"\nusing PendingOutfit=modmee::OutfitChange<std::vector<Item>>;')
swap('float amount=-1;', '''float amount=-1;
    bool return_bool()const{return false;}
    void push_i32(int){} void push_bool(bool){}''')
swap('assert(exists(h) && !same_h(h,real_player_ped()));','''if (!h.valid()) return true;
    assert(exists(h) && same_h(h,real_player_ped()));''')
swap('assert(owner || i!=1);','assert(owner);')
swap('bool model_child(uint64_t m){return m==7;}\nbool model_adult(uint64_t m){return m==42;}',
     '#include "people_adult.inc"\n'+part(plugin,'bool model_adult(uint64_t m) {','#include "stock_heads.inc"'))
swap('namespace variants {bool allowed(uint64_t m){return m && m!=7 && m!=100;}}',
     '''constexpr uint64_t CC_DOLL_JASON=0xFBF1DAE41545B75Dull, g_lucia_model=0x6B13B6B43F959856ull;
std::vector<uint64_t> g_copy_models{g_lucia_model};
bool not_offered(uint64_t){return false;}
bool model_child(uint64_t);
namespace variants {
'''+part((src / 'npc_variants.inc').read_text(),'bool allowed(uint64_t m)','// A head can belong')+'}\n')
swap('struct {bool on=false;uintptr_t ptr=0;}g_subj;', 'struct {bool on=false;uintptr_t ptr=0;unsigned real_who=0;}g_subj;')
swap('struct {uintptr_t ptr=0,owner=1;H h;', 'struct CcDoll {enum {Off,On}st=Off;uintptr_t ptr=0,owner=1;H h;')
swap('bool bs_is_body(H){return false;}','bool bs_is_body(H);')
swap('bool coll_valid(uint32_t x){return x!=0;}', 'bool coll_valid(uint32_t x){return x!=0 && x!=~0u;}')
swap('auto coll_items(uint32_t,bool* done){*done=appComplete;return appearance;}', '''
std::vector<Item> built;
auto coll_items(uint32_t c,bool* done){*done=appComplete;return c==1 && !built.empty()?built:appearance;}''')
swap('void coll_release(uint32_t){--collections;}', 'void coll_release(uint32_t c){if(c==1)built.clear();--collections;}')
swap('auto capture(H h,bool* done){\n    *done=complete;', 'auto capture(H h,bool* done=nullptr){\n    if(done)*done=complete;')
code += r'''
#include <filesystem>
#include <fstream>
#include <sstream>
#include <mutex>
#include "core/snapshot.hpp"
const std::filesystem::path g_dir=".";
FILE* _wfopen(const char* p,const wchar_t* mode){return fopen(p,*mode=='r'?"rb":"wb");}
constexpr int MOVEFILE_WRITE_THROUGH=1,MOVEFILE_REPLACE_EXISTING=2;
bool deny=false;
bool MoveFileExW(const char* a,const char* b,int){return !deny && !rename(a,b);}
void DeleteFileW(const char* p){std::remove(p);}
#include "snapshot_files.inc"
constexpr uint32_t PERSCHAR_JASON=12,PERSCHAR_LUCIA=13;
constexpr uint64_t royce=0x0067870D24445E05ull;
uint32_t identity=PERSCHAR_LUCIA;
uint32_t played_character(){return identity;}
uintptr_t ped_ptr_by_handle(H h){return exists(h)?ptr(h.lo-1):0;}
uint64_t sk_model_of(uintptr_t p){return p?arch[indexOf(p)].model:0;}
''' + part((src/'story_repair.inc').read_text(),'bool story_model(uint32_t who, uintptr_t p)\n{','std::vector<Item> story_restore') + part(
    bs,'namespace bsn {','struct BodySwap {') + r'''
struct BodySwap {enum {Off,On,Back} st=Off;uint64_t model=0;H body,story;uintptr_t owner=0;
    unsigned owner_key=0,who=0;bool reopen=false;}g_bs;
bool importedBody=false,g_bs_back_ask=false;
int g_bs_sv=0,g_bs_sq=0,human=1;
bool bs_same(H a,H b){return same_h(a,b);}
bool bs_is_body(H h){return same_h(h,g_bs.body);}
bool bs_in_maker(uintptr_t o,unsigned k){return owner && o==90 && k==91;}
int handbacks=0;
bool bs_editor_wait(){++handbacks;return true;}
int is_human(H){return human;}
bool dead=false;
int bs_q(uint64_t q,H,int=-1){return q==bsn::IS_PED_ON_FOOT || q==bsn::IS_ENTITY_VISIBLE || (dead && q==bsn::IS_ENTITY_DEAD);}
namespace clock_still {
constexpr uint64_t LOADING_SCREEN=1,FADED_OUT=2,FADING_OUT=3;
int missionFlag=0;int mission(){return missionFlag;}
uint64_t block=0;
int ask(uint64_t q){return q==block;}
}
struct {int state=0;}g_ccwho;
bool cc_release_pending(){return false;}
bool ch_hold(){return false;}
struct {bool busy(){return false;}}importSwitch;
namespace imported::visual{bool live(){return false;}}
bool g_import_panel=false,g_shape_ok=true,g_req_ok=true;
float sizes[6]={1,1,1,1,1,1};
bool safe_read(uintptr_t a,void* data,size_t n){
    memset(data,0,n);
    if(n==64) ((float*)data)[7]=((float*)data)[11]=sizes[indexOf(a-0x40)]-1;
    return true;
}
bool frame_set(uintptr_t p,float v){assert(p==real_player_ptr() && owner);sizes[indexOf(p)]=1+v;return true;}
''' + part(cc,'constexpr uint32_t CC_HEAD_SCALE[2]', 'bool g_cc_more_all =') + part(cc,'struct CcName {','std::string cc_slider_name(') + r'''
constexpr float CC_MIN_SIZE=.942f,CC_MAX_SIZE=1.25f,CC_MIN_CTL=-.5f,CC_MAX_CTL=1.5f;
float ctl[6]{};
uintptr_t store_of(uintptr_t p){return p;}
auto read_body(uintptr_t p){
    return std::vector<std::pair<uint32_t,float>>{{CC_NAMES[0].id,ctl[indexOf(p)]},{CC_HEAD_SIZE_2,1},{0x976BDCABu,1}};
}
int edits=0;
void set_param(uintptr_t p,uint32_t h,float v){
    assert(p==real_player_ptr() && h==CC_NAMES[0].id && owner && player>0 && player<4);
    ++edits;ctl[indexOf(p)]=v;
}
int wd_sex_of_model(uint64_t){return 2;}
auto cc_people_hashes(){return std::vector<uint64_t>{royce};}
std::vector<std::pair<std::string,std::string>> g_people={{"cs_royce","Royce"}};
constexpr int WD_N=2;
namespace wd {
struct Piece{unsigned h,cat,sex;};
constexpr Piece PIECES[]={{201,0,1},{202,0,1},{17,1,1}};
struct Cat{const char* name;};
constexpr Cat CATS[]={{"Shirts"},{"Hats"}};
}
struct Kit{std::vector<unsigned> items;};
Kit g_wd_kits[]={{{201}},{{202}},{{17}}};
std::vector<int> g_wd_kind_slots{1};
bool g_wd_slots_done=true,g_wd_unavailable=false;
bool wd_kits_ready(){return true;}
struct WdSlice{double(*now)();double deadline;bool expired(){return false;}};
double wd_ms(){return 0;}
void wd_slots_tick(int,WdSlice){}void wd_kits_tick(int,WdSlice){}void wd_places_build(WdSlice){}
auto wd_places(unsigned h){return h;}
bool wd_share_place(unsigned,unsigned){return false;}
int wd_alternatives(int){return 0;}int wd_bit(int i){return 1<<i;}
bool wd_fits(const wd::Piece&,int){return true;}bool wd_usable(const wd::Piece&){return true;}
const wd::Piece* wd_find(unsigned h){for(auto& p:wd::PIECES)if(p.h==h)return &p;return nullptr;}
std::string wd_label(const wd::Piece& p){return std::to_string(p.h);}
Item wd_catalog_item(uint32_t h){return Item{h,22};}
auto wd_merge(std::vector<Item> v,const WearSet& w,bool,bool,bool){
    for(auto& [k,list]:w.kinds)v.push_back(list.front());
    return v;
}
void insert_items(unsigned,const std::vector<Item>& v,int*,std::string*,std::vector<unsigned>*){built=v;}
bool loaded=false;
int dressed[6]{};
std::pair<uint64_t,uint64_t> stream{4,5};
auto coll_request_id(unsigned){return stream;}
bool internal_request(unsigned){return true;}
bool request_loaded(auto){return loaded;}
bool wd_preview_complete(const std::vector<Item>& want,const std::vector<Item>& got){return want==got;}
bool apply_request(H h,auto){
    assert(owner && same_h(h,real_player_ped()) && player>0 && player<4);
    outfit=built;++dressed[player];return true;
}
#include "stream_backend_1021.inc"
''' + part(plugin,'bool apply_outfit_change(const','struct CopyState {') + r'''
struct {std::mutex mx,vx;CcView view;std::vector<CcEv> ev;bool th=false;}g_ccui;
std::atomic<bool> g_panel_loading{false};
struct {bool held=false;int view=2;}g_ccam;
int controls=0,camera=-1;
void cc_cam_view(int v){g_ccam.view=v;}
void cc_cam_tick(uintptr_t p){assert(p==real_player_ptr());camera=indexOf(p);g_ccam.held=true;}
void cc_cam_close(){camera=-1;g_ccam.held=false;}
void cc_cam_turn(float,float){} void cc_cam_zoom(float){}
void cc_menu_controls(){controls=g_import_panel;}
void cc_ui_start(){g_ccui.th=true;}
using HWND=int;std::atomic<int> g_cc_wnd{0};int WM_NULL=0;
void PostMessageW(int,int,int,int){}
void logf(const char*,...){}
namespace offnote{void say(const wchar_t*,const wchar_t*){}}
bool front=true;
bool cc_front(){return front;}
struct Pad {bool toggle=false,b=false,a=false,lb=false,rb=false,dn=false,up=false,rt=false,lf=false;float turn=0,zoom=0;};
Pad cc_pad_tick(bool,bool){return {};}
enum {VK_ESCAPE=27,VK_PRIOR,VK_NEXT,VK_DOWN,VK_UP,VK_RIGHT,VK_LEFT,VK_DELETE,VK_RETURN};
bool keys[256]{};
struct{int editor_vk=116;}g_cfg;
namespace step_asks {int key(int k){return keys[k]?0x8000:0;}}
''' + part(cc,'struct CcKey {','// During an unresolved story switch') + r'''
CcKey g_story_key;
struct{double until=0;void wait(uint32_t){until=g_now+2;}}g_story_open;
struct Wait{}g_key_waits;
struct {void taken(){}}g_editor_key;
#include "playable_npc.inc"
bool g_load_had_screen=false;
uintptr_t g_shape_hold=0,g_frame_ped=0,g_other_frame_ped=0;
enum class Cap{None}g_cap;
std::vector<Item> g_cap_saved,g_pending_reset;
struct{struct{void reset(){}}delivery;}g_look_backend;
struct Shown{}g_played_look,g_preview_look;
unsigned g_pending=~0u;int g_gt_pend=-1,g_gt_cur=-1;
struct{void drop(){}}g_wd_keep;
struct WdExact{}g_wd_exact;
double g_next=0;
uint32_t g_cc_who=13,g_who_played=13;
int syncs=0;
void cc_who_sync(){g_cc_who=g_who_played;++syncs;}
namespace surface{void pause(){}}
namespace rig{void stop(){}}
void hs_clear(){}void hh_clear_targets(){}
''' + part(plugin,'bool sync_story_actor()\n{','#ifndef MODMEE_CHARACTER') + r'''
enum class Stage{Ready,Broken}g_stage=Stage::Ready;
int storyTicks=0;
void frame(double dt=.03){
    g_now+=dt;
    bool bs_hold=g_bs.st!=BodySwap::Off;
''' + part(plugin,'    if (played_npc::tracking() && (in_load()', '    // Retire NPC springs') + part(
    plugin,'    if (played_npc::tracking() && !played_npc::same_player()', '    tk_lap("body swap");') + r'''
    if(in_load())return;
''' + part(plugin,'    if (!bs_hold && !g_bs_on && !g_subj.on && !sync_story_actor()) {','    STEADY("shower"') + r'''
    ++storyTicks;
}
''' + (root/'tests/playable_npc.cpp').read_text().replace('// INIT RIG',init)
with tempfile.TemporaryDirectory() as folder:
    exe=Path(folder)/'playable'
    subprocess.run(['clang++','-std=c++20','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all',
                    '-I',src,'-x','c++','-','-o',exe],input=code,text=True,check=True)
    scratch=Path(folder)/"profile"
    scratch.mkdir()
    subprocess.run([exe],cwd=scratch,check=True)
