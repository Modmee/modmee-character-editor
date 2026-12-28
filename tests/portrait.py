"""F5 portrait replay. Real camera tick (up to logging), callback, input and row
bindings. Only the game, window metrics and the skeleton are simulated."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
src = root / "source/src"
editor = (src / "creator.inc").read_text()
shop = (src / "shopui.inc").read_text()


def part(start, stop, source=editor, include=False):
    i = source.index(start)
    j = source.index(stop, i)
    return source[i:j + (len(stop) if include else 0)] + "\n"


def block(start, end="\n}", source=editor):
    return part(start, end, source, True)


for entry in ("void cc_toggle()\n", "void cc_shutdown()\n", "void cc_force_close(const char* why)\n{"):
    assert "cc_cam_close();" in block(entry)
tick = block("void cc_tick()\n")
assert tick.index("cc_toggle();") < tick.index("portrait::input(") < tick.index("cc_rows_rest(")
assert tick.index("if (!e.matches_row(now))") < tick.index("portrait::start(now.rows[e.a])")
assert "en = en || ph.a" in tick and "portrait::start(now.rows[g_cc.sel])" in tick
assert "portrait::rows(v);" in part("} else if (g_cc.page == P_FACE) {", "case A_STUDIO:")
assert "portrait::active() || portrait::drain" in block("void cc_auto_frame()")
for locale in ["ko-KR", "zh-CN"]:
    lines = (root / f"plugins/modmee_language.{locale}.tsv").read_text().splitlines()
    # The panel capitalizes section headings before looking up the translation.
    for text in ["CLEAN VIEW", "Preview studio", "Portraits and poses", "Clean view", "Headshot", "Half body",
                 "Full body", "Keep this framing", "Esc / B",
                 "Choose a shot to hide the editor. Arrows or right stick to orbit and zoom. Esc or B to return."]:
        assert sum(line.startswith(text+"\t") and bool(line.split("\t")[1]) for line in lines) == 1, text

harness = r'''
#include <cassert>
#include <atomic>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <array>
#include <set>
#include "core/view.hpp"
#include "core/ease.hpp"
#include "core/panel.hpp"
using ULONGLONG=uint64_t;
double g_now=10;
uint64_t GetTickCount64(){return uint64_t(g_now*1000);}
double cv_since_last(){return .016;}
void logf(const char*,...) {}
struct {bool smooth_motion=true;}g_cfg;
struct {std::atomic<float> panel_ratio{.34f},aspect{1.78f};std::atomic<bool> portrait{false};}g_ccui;
uint32_t g_load_over_gen=2;
std::set<uintptr_t> g_editor_peds{20};
bool g_game_cut=false,g_load_now=false,g_load_screen=false,g_npc_browse=false,g_studio=true;
constexpr uint32_t PERSCHAR_LUCIA=1,PERSCHAR_JASON=2;
uint32_t g_cc_who=1,g_who_played=1;
namespace vise { struct NativeHandle{uint64_t lo=0,hi=0;bool valid()const{return lo||hi;}}; }
using Handle=vise::NativeHandle;
constexpr int P_FACE=-3,A_NONE=0;
struct {bool open=true,cmp=false;int page=P_FACE,sel=0;}g_cc;
struct {bool on=false;int session=0;uint64_t model=0;uint32_t who=0;}g_pe;
struct {int st=0;}g_ccm;
struct CcDoll {
    enum {Off,On} st=On;
    uintptr_t ptr=20,owner=3;
    Handle h{8,9};
    uint32_t who=1,want_who=1;
    int mir=0;
    bool want=true,veiled=false;
    double at=4;
    uint64_t model=0,look=0;
}g_doll;
struct {bool on=true,tick=true,cross=false;uintptr_t ptr=20,owner=3;Handle h{8,9};uint32_t who=1;double since=5,seen=10;}g_subj;
namespace group_pick {
struct {struct {uintptr_t ptr=0,owner=3;Handle h{};}shown;Handle of{8,9};uint32_t load=2,who_on=1;}g;
bool usable(){return true;}
}
uintptr_t real=10;
Handle actual{8,9};
bool live=true,cover=false,busy=false,hook=true,matrix=true,opens=true;
int visits=0,reads=0,racks=0,angles=0;
uintptr_t real_player_ptr(){return real;}
Handle real_player_ped(){return {1,2};}
uintptr_t player_ptr(){return g_subj.on?g_subj.ptr:real;}
uintptr_t cc_show_ptr(){return 33;}
bool gt_ped_live(uintptr_t p){return p==real || live;}
Handle entity_guid(uintptr_t p){assert(gt_ped_live(p));return p==real?real_player_ped():actual;}
bool vc_held(){return cover;}
bool tb_busy(){return busy;}
void cc_any_input(){}
void tb_cam_over(){++racks;}
void cc_view_touched(){++angles;}
std::string g_cc_note;
int g_model_angle=0,g_view_angle=0;
enum {VK_ESCAPE=27,VK_LEFT=37,VK_UP,VK_RIGHT,VK_DOWN};
namespace step_asks { int held=0;int key(int k){return k==held?0x8000:0;} }
struct StSkel {uintptr_t obj,emtx;};
struct StV4 {float x,y,z;};
uintptr_t sk=100;
float face=0,x=4,z=2,span=.64f;
unsigned missing=0;
bool st_open(uintptr_t p,StSkel& s){++visits;s={sk,p};return p&&opens;}
std::string cv_hooks_install(){return hook?"":"unavailable";}
bool safe_read(uintptr_t,float* m,size_t){++reads;m[0]=std::cos(face);m[1]=std::sin(face);return matrix;}
bool site_ok(int){return true;}
int S_BONE_ID_TO_IDX=0,S_SKEL_WORLD_POS=1;
int st_bone_id(const char* n){
    return !strcmp(n,"skel_pelvis")?0:!strcmp(n,"skel_head")?1:!strcmp(n,"skel_l_foot")?2:3;
}
int un_bone_idx(uintptr_t,int i){return i;}
bool st_world_pos(uintptr_t s,int i,StV4& w){
    assert(s==sk);
    w={x,5,z+(i==0?0:i==1?span:i==2?-1.35f*span:-1.45f*span)};
    return !(missing&(1u<<i));
}
uintptr_t g_base=0;
struct {uintptr_t rva=0;}S_LOCK_ENTER,S_LOCK_LEAVE;
bool cvl_game_thread(){return true;}bool cvl_draw(...){return true;}
void pc_frame(uintptr_t){}
struct CvWhy {int skel=0,pelvis=0;}g_cvw;
struct CvTicks {}g_cvt; struct CvFrames {}g_cvf;
''' + part("struct CcKey {","// During an unresolved story switch") + block("struct CcPadHit {","\n};") + \
    block("struct CvShared {","} g_cv;") + block("struct CvLamps {","} g_cvl;") + block("struct CvRack {","} g_cvr;") + \
    block("void cv_frame_cb(uintptr_t F)\n") + part('#include "core/body_camera.hpp"',"uintptr_t cc_show_ptr()") + \
    block("bool same_h(vise::NativeHandle a, vise::NativeHandle b) {","; }") + block("uintptr_t cc_doll_ptr()\n{") + \
    block("bool cc_doll_unseen()\n{") + block("uintptr_t cc_pose_target()\n") + block("const char* cc_cam_whom(")

camera = '#include "portrait.inc"\n' + part("void cc_cam_lamp()\n{","    if (g_cc_quiet)") + '''
    g_cvl.key=1;
}
''' + part("void cc_cam_tick(uintptr_t custom=0)", "    static double check_at = 0;") + "}\n" + block("void cc_cam_close()\n")
ui = block("void cc_row(CcView& v, int kind") + block("namespace portrait {\nvoid rows", "}  // namespace portrait") + r'''
float scale=1;
int cc_px(float a){return int(std::lround(a*scale));}
int su_card_line_h(){return 200;}
int su_help_h(const std::string& s){return cc_px(24*std::ceil(float(s.size())/36));}
''' + part("inline bool su_is_tile(", "// Panel thread only.", shop) + r'''
CcView rows(){CcView v;v.open=true;portrait::rows(v);return v;}
void move(CcView& now,bool dn){
    bool up=!dn;int moved=-1,n=int(now.rows.size());
''' + block("        auto words = [&](int i) { return now.rows[i].kind", "; };") + \
    part("        if(moved>=0)g_cc.sel=moved;", "        if ((ph.lb || ph.rb)") + r'''
}
CcKey kesc,kl,kr,kup,kdn,kent,kdel,kpu,kpd,khome,ktab;
struct {uint32_t was=0,mute=0;int a_at=9,slider_reset=1;}g_cpad;
struct {bool held=false;void forget(){}}g_rows;
namespace keys_kept {int calls=0;void handoff(){++calls;}}
namespace look_mix {bool drain=false;}
bool g_su_autoframe=true;
int cc_page_view(int){return 0;}
bool cc_page_back(int){return false;}
''' + block("void cc_auto_frame()\n") + r'''
int published=0;
void cc_publish(){++published;cc_auto_frame();}
void controls(CcPadHit ph={},bool front=true){
''' + part("    auto releaseInputs = [&]", "    if (g_cc.open) {  // rel31:") + r'''
}
void click(CcView& now,editor_input::Event e,bool front=true){
    auto row_ok=[&](int i){return i>=0&&i<int(now.rows.size());};
    if (!e.matches_row(now))return;
''' + part("        if (e.type == editor_input::Press && row_ok(e.a) && now.rows[e.a].act == portrait::action)", "        if (g_slot_edit.n)") + r'''
}
'''

ui += r'''
void accept(CcView& now, bool en, CcPadHit ph){
    auto row_ok=[&](int i){return i>=0&&i<int(now.rows.size());};
    bool bk=false,evBack=false;
''' + part("en = en || ph.a,",", pu = pu || ph.lb") + ";\n" + part("if (en && !bk && row_ok(g_cc.sel) && now.rows[g_cc.sel].act == portrait::action)", " else if (g_cc.sel < n && en)") + "}\n"

scenario = r'''
using namespace portrait;
std::array<float,44> picture(){
    std::array<float,44> f{};
    cv_frame_cb(uintptr_t(f.data()));
    return f;
}
void tick(){g_now+=.016;cc_cam_tick();}
void startShot(int i){
    auto v=rows();
    editor_input::Event press{editor_input::Press,2+i};
    assert(press.bind(v));
    if (i==Full || i==Half) {
        g_cc.sel=2+i;
        CcPadHit pad;pad.a=i==Full;accept(v,i==Half,pad);
    } else click(v,press);
    assert(active());tick();
    assert(active() && g_ccui.portrait && g_cv.on && !g_cv.side);
}
void lostShot(){
    assert(!active() && !g_ccui.portrait && !g_cv.on && !g_cvl.key && !g_ccam.held);
    assert(picture()==(std::array<float,44>{}));
    controls();assert(!drain);
}
void setup(unsigned who,bool copied){
    cc_cam_close();
    g_doll=CcDoll{};g_subj={};g_pe={};group_pick::g={};g_cc={};
    g_who_played=g_cc_who=g_subj.who=g_doll.who=g_doll.want_who=who;
    g_subj.cross=copied;g_doll.look=copied?0x4444:0;
    x=4;face=.3f;actual=g_doll.h;missing=0;live=opens=hook=matrix=true;
    tick();assert(g_cv.on && focus.lead && focus.actor==20);
}
void layout(){
    auto v=rows();
    assert(v.rows.size()==6 && v.rows[0].kind==2 && v.rows[1].kind==4);
    for(int height:{540,720,1080,2160}){
        scale=modmee::panel::size(modmee::panel::window_size(height),height*16/9,height,1);
        modmee::panel::Layout l;
        l.build(6,[&](int k){return cc_row_h(v.rows[k]);});
        g_cc.sel=5;
        for(int i=2;i<6;++i){
            move(v,true);
            assert(g_cc.sel==i && v.rows[i].arg==i-2 && v.rows[i].act==action && v.rows[i].value=="Esc / B");
            assert(l.extent(i)==cc_px(52) && l.hit(l.top(i))==i && l.hit(l.top(i+1)-1)==i);
        }
        move(v,true);assert(g_cc.sel==2);move(v,false);assert(g_cc.sel==5);
    }
}
int main(){
    layout();
    g_cc.open=true;look_mix::drain=true;g_cpad.was=23;
    controls();
    assert(!look_mix::drain && g_cpad.mute==23 && g_cpad.a_at==-1 && keys_kept::calls==1);
    g_cpad.was=g_cpad.mute=0;
    int cases=0;
    for(unsigned who:{1u,2u})for(bool copied:{false,true})for(float h:{.35f,.64f,1.07f})
    for(float aspect:{.75f,1.78f,2.4f})for(int i=0;i<4;++i){
        span=h;g_ccui.aspect=aspect;
        setup(who,copied);
        g_cc.open=false;cc_auto_frame();g_cc.open=true;cc_auto_frame();
        cc_cam_zoom(1);g_ccam.head=236;g_ccam.dist=2.42f;g_ccam.pitch=9;g_ccam.lift=.07f;
        g_model_angle=3;g_view_angle=2;tick();
        const Frame orig=read();assert(orig.side<0);
        const int oldRacks=racks;
        auto old=rows();
        editor_input::Event queued{editor_input::Press,2};assert(queued.bind(old));
        startShot(i);
        assert(racks==oldRacks && g_ccam.view==-1 && g_ccam.head==236);
        Frame f=read();
        assert(f.head==orig.head && f.nearClip>0 && f.farClip>f.distance);
        auto m=picture();
        assert(std::abs(m[29]-f.distance)<.0001f);
        if(i==Current)assert(orig.distance==f.distance && f.pitch==orig.pitch && f.z==orig.z);
        else{
            float half=f.distance*std::tan(m[20]*.008726646f);
            float crown=z+1.3f*h,low=z+(i==Head?.45f:i==Half?-.12f:-1.65f)*h;
            assert(crown<m[14]+half && low>m[14]-half);
            assert(std::abs(m[14]-(crown+low)*.5f)<.0001f);
            assert((crown-low)/(2*half)>.57f);
            assert(half*aspect>=(i==Head?.38f:.62f)*h);
        }
        CcPadHit pad;pad.turn=.08f;pad.zoom=.08f;
        controls(pad);tick();assert(read().head!=f.head && read().distance<f.distance);
        for(int k=0;k<100;++k)controls(pad);
        assert(shot.zoom==.65f);
        pad.zoom=-.08f;for(int k=0;k<100;++k)controls(pad);
        assert(shot.zoom==1.75f);
        pad={};pad.b=copied;g_cpad.was=17;g_cpad.mute=0;
        step_asks::held=copied?0:VK_ESCAPE;kesc.was=false;
        g_now+=1.0; // delayed automatic page framing must not override the user's zoom
        controls(pad);
        assert(!active() && !g_ccui.portrait && !drain && g_cv.on && g_ccam.held);
        assert(g_cpad.mute==17 && g_cpad.a_at==-1 && !g_cpad.slider_reset);
        assert(g_ccam.view==-1 && g_ccam.lift==.07f && g_model_angle==3 && g_view_angle==2);
        assert(!queued.matches_row(rows()));
        Frame back=read();assert(!memcmp(&orig,&back,sizeof back));
        assert(std::abs(picture()[29]-orig.distance)<.0001f);
        assert(!cc_key(VK_ESCAPE,kesc,false));step_asks::held=0;cc_key(VK_ESCAPE,kesc,false);
        ++cases;
    }
    printf("PASS %d framing, orbit, zoom, exact restoration and input replays across both leads and copied bodies\n",cases);
    span=.64f;
    for(unsigned who:{1u,2u}){
        setup(who,true);
        for(int fail=0;fail<7;++fail){
            auto r=rows().rows[2];
            switch(fail){
            case 0:cover=true;break;
            case 1:busy=true;break;
            case 2:g_cc.cmp=true;break;
            case 3:g_editor_peds.clear();break;
            case 4:g_doll.mir=1;break;
            case 5:r.arg=4;break;
            case 6:g_cc.page=0;break;
            }
            start(r);assert(!active() && !g_ccui.portrait);
            cover=busy=g_cc.cmp=false;g_editor_peds.insert(20);g_doll.mir=0;g_cc.page=P_FACE;
        }
        auto v=rows();editor_input::Event e{editor_input::Press,2};assert(e.bind(v));
        cc_cam_zoom(2);tick();const float zoomed=g_ccam.dist;
        startShot(Head);
        const int seen=visits;
        ++actual.hi;x+=.1f;tick();
        assert(visits==seen);lostShot(); // same address and low word, different person
        actual=g_doll.h;tick();assert(g_ccam.view==-1 && g_ccam.dist==zoomed);
        auto next=rows();assert(!e.matches_row(next));start(v.rows[2]);assert(!active());
        startShot(Full);g_doll.want_who=3-who;tick();lostShot();
        setup(who,false);startShot(Half);++g_load_over_gen;tick();assert(!active()&&!g_ccui.portrait);controls();
        startShot(Current);++g_subj.since;x+=.03f;face+=.2f;tick();
        assert(!active() && !g_ccui.portrait && std::abs(read().x-x)<.00001f);
        assert(std::abs(read().head-(face+1.5707963f))<.00001f);controls();
        startShot(Full);++sk;tick();assert(!active());controls();
        startShot(Head);g_load_screen=true;tick();lostShot();g_load_screen=false;
        for(int fault=0;fault<12;fault++){
            setup(who,true);startShot(Half);
            switch(fault){
            case 0:g_subj.ptr++;break;
            case 1:g_subj.h.lo++;break;
            case 2:g_subj.owner++;break;
            case 3:g_cc_who=3-who;break;
            case 4:g_doll.veiled=true;break;
            case 5:g_doll.want=false;break;
            case 6:live=false;break;
            case 7:opens=false;break;
            case 8:missing=1;break;
            case 9:real=g_doll.ptr;break;
            case 10:g_subj.tick=false;g_subj.seen=g_now-1;cc_cam_lamp();lostShot();continue;
            case 11:g_doll.ptr=0;break;
            }
            tick();lostShot();real=10;
        }
        setup(who,true);startShot(Full);g_game_cut=true;tick();lostShot();g_game_cut=false;
        setup(who,true);startShot(Full);++g_doll.look;tick();assert(!active());controls();
        setup(who,false);startShot(Head);step_asks::held=VK_RIGHT;kr.was=false;controls();
        assert(shot.turn<0);step_asks::held=VK_UP;kup.was=false;controls();assert(shot.zoom<1);
        step_asks::held=0;controls({},false);
        setup(who,true);missing=12;startShot(Full);assert(read().z<z);controls({},false);assert(!active());
        startShot(Head);missing=2;tick();controls();assert(!active() && !g_ccui.portrait);
        setup(who,false);startShot(Full);span=2.5f;tick();controls();assert(!active());span=.64f;
        setup(who,false);startShot(Half);cc_cam_close();lostShot();assert(!g_doll.want);
        setup(who,true);g_subj.on=false;g_doll.st=CcDoll::Off;g_doll.want=false;tick();
        assert(focus.actor==real && !focus.lead);start(rows().rows[2]);assert(!active());
        setup(who,true);auto& g=group_pick::g;g.shown.ptr=88;g.shown.h={77,88};g.load=g_load_over_gen;g.who_on=who;
        cc_cam_tick(88);assert(!g_cv.on);actual=g.shown.h;cc_cam_tick(88);assert(g_cv.on && !focus.lead);
        tick();assert(!g_cv.on);
    }
    puts("PASS stale actors, switch and load generations, selection, invalid bones, loss of focus, script sleep and close");
}
'''
with tempfile.TemporaryDirectory() as td:
    exe = Path(td)/"portrait"
    subprocess.run(["clang++", "-std=c++20", "-O1", "-fsanitize=address,undefined",
                    "-fno-sanitize-recover=all", f"-I{src}", "-x", "c++", "-", "-o", exe],
                   input=harness+camera+ui+scenario, text=True, check=True)
    subprocess.run([exe], cwd=td, check=True)
