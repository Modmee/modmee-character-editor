"""Production rows, events, shape writer, camera and profile lines with simulated stores."""
from pathlib import Path
import re
import subprocess, tempfile
from slider_yield import world
root=Path(__file__).resolve().parents[1]
src=root/'source/src'
editor=(src/'creator.inc').read_text()
def part(a,b):
    i=editor.index(a)
    return editor[i:editor.index(b,i)]
from _body_clothes import wardrobe
wardrobe_head,wardrobe_code=wardrobe(src,part)
faces=(src/'sculpt.inc').read_text().split('const FsCtl FS_CTLS[] = {')[1].split('};')[0]
keys=re.findall(r'^    \{"([^"]+)"',faces,re.M)
assert len(keys)>=39 and keys[0]=='head_w'
fixture=world.replace("RETURNS","true").replace("struct NativeHandle {};",
    "struct NativeHandle {int id=1;bool valid()const{return id!=0;}};").replace(
    "bool f5_session_yield=true","bool lucia_apart=true,shape=true,f5_session_yield=true")
fixture=fixture.replace("struct {bool on=false;} g_pe;", "struct {bool on=false,dirty=false;unsigned who=0;}g_pe;")
code=r'''
#include "core/body_starters.hpp"
#include "core/model_motion.hpp"
#include "core/view.hpp"
#include "core/menu.hpp"
#include "core/regional.hpp"
#include <fstream>
#include <filesystem>
#include <chrono>
#include <cstring>
#include <sstream>
''' + fixture + r'''
using CcEv=editor_input::Event;
namespace finish=modmee::finish;
finish::Settings g_finish;
regional::State g_regions;
std::filesystem::path g_dir;
std::string g_cc_note;
struct {int page=-1,sel=0,top=0;bool open=true,cmp=false,loaded=true;std::string search;}g_cc;
enum {P_BODY=-1,P_FACE=-3,P_EXTRA=-4,P_WD=-7};
enum {A_NONE,A_SHAPES_REFRESH,A_SHAPES_APPLY,A_SHAPES_BLEND,A_SHAPES_HIDE,A_HC,A_FS,A_FINISH,A_CF,A_CTL,A_PAIR,A_FAT,A_MUSCLE};
bool g_wear_cross=false,g_load_screen=false,g_load_now=false,g_npc_browse=false,g_game_cut=false,g_cf_dirty=false;
struct {bool on=false;}g_su_surp;
struct {int st=0;}g_ccm;
struct {bool current(){return false;}} g_wd_fitting;
int g_wd_sel[5]={0,0,0,13};
struct CcDoll{
    enum {On} st=On; uintptr_t ptr=2;
    bool want=true,model=false,veiled=false,mir=false;
    uint32_t who=1,want_who=0; vise::NativeHandle h{};
}g_doll;
bool same_h(vise::NativeHandle a,vise::NativeHandle b){return a.id==b.id;}
vise::NativeHandle real_player_ped(){return {7};}
bool su_look_busy(bool){return false;}
bool fc_pending(){return false;}
bool lc_unconfirmed(){return false;}
bool asking=false,delayed=false;
bool wd_copy_asking(){return asking;}
bool wd_awaiting_read(){return delayed;}
''' + wardrobe_head + r'''
uintptr_t cc_pose_target(){return g_doll.ptr;}
int cc_page_of(int t){return t;}
constexpr float CC_MIN_CTL=-.5f,CC_MAX_CTL=1.5f;
#include <map>
#include <set>
#include "builtin_lists.inc"
FILE* _wfopen(const char* p,const wchar_t*){return fopen(p,"rb");}
std::string trim(std::string s){
    const auto a=s.find_first_not_of(" \t\r\n"),b=s.find_last_not_of(" \t\r\n");
    return a==s.npos?"":s.substr(a,b-a+1);
}
struct FaceKey {const char* key;};
FaceKey FS_CTLS[]={FACE_KEYS};
constexpr int FS_N=int(std::size(FS_CTLS));
bool g_cc_dirty=false;
double g_cc_save_at=0;
namespace body_preset{float control(uint32_t,uint32_t,float x){return x;}}
''' + part("struct CcCtl {","bool g_cc_dirty") + r'''
''' + part('bool cc_other() {','// the size the slider starts from') + \
    part('std::string cc_lower(std::string s)\n','// ---- the panel: an own window on its own thread.') + r'''
''' + part('float cc_base_of(uint32_t id)\n{','// ---- undo, redo') + r'''
struct CcSnap { Map over;finish::Settings skin;std::string what; };
CcSnap cc_snap_take(){return {g_cc_over,g_finish,{}};}
''' + part('std::vector<CcSnap> g_cc_undo','void su_surprise_cancel();') + \
    part('void cc_row_slider(', '// the skin tone slider') + part('void cc_row(CcView& v, int kind','// clothmesh.inc: no shape') + \
    part('std::string cc_flags(int n, int on)\n{','#include "wardrobe_favorites.inc"') + \
    part('struct CcPadHit {','// "RB+RIGHT"') + r'''
void cc_view_touched(){}
namespace portrait{bool busy=false,drain=false;bool active(){return busy;}}
bool rack=false,g_su_autoframe=true;
bool tb_busy(){return rack;}
bool cc_is_wd(int pg){return pg<=P_WD && pg>P_WD-5;}
int cc_wd_index(int pg){return P_WD-pg;}
''' + part('#include "core/body_camera.hpp"','int g_ccam_show') + r'''
#include "shape_library.inc"
int savedLooks=0;
void cc_slot_new(){assert(g_cc_dirty && g_cc_undo.size()==1 && !g_body_display.values);++savedLooks;}
#include "body_lab.inc"
''' + part('int cc_kind_view(int k)','std::vector<int> su_covers(int k);') + r'''
namespace lab=body_lab;
namespace shape_library {
''' + part('// The ordinary body rows','void cc_set_row(') + r'''
void direct(const CcRow& r,bool have_frac,float frac,int step,bool reset){
''' + part('    if(r.rest || (have_frac && !std::isfinite(frac)))return;', '    if (r.act==regional_ui::adjust)') + r'''
    cc_mark(r.act * 4096 + r.arg + 1);
    const int c=r.arg;
    switch(r.act){
''' + part('    case A_PAIR: {','    if (reset)  // without a line') + r'''
    cc_touch();
}

std::string profile(){
    auto f=tmpfile();assert(f);
''' + part('        if (g_finish!=finish::Settings{}) {','        if (g_cc_wet)') + \
    part('        for (auto& [id, v] : g_cc_over)','        for (int c = 0; c < FS_N; ++c)') + r'''
    rewind(f);char b[256];std::string text;
    while(fgets(b,sizeof b,f))text+=b;
    fclose(f);return text;
}
void load(const std::string& data){
    g_cc_over.clear();g_finish={};
    std::istringstream in(data);
    std::string row;
    while(std::getline(in,row)){
        auto line=row.c_str();unsigned id;float v;
''' + part('        if (row.starts_with("finish1 "))',' else if (!strncmp(line,"bodypreset') + \
    part('        else if (sscanf(line, "c %x %f", &id, &v)','bool cc_load_from(') + r'''
CcView menu(){
    CcView v;v.tab=3;v.who=g_cc_who;v.view_session=1;
    if(lab::active())lab::rows(v);else lab::entry(v);
    return v;
}
void send(CcPadHit pad={},std::vector<CcEv> events={},int key=0){
    auto v=menu();
    lab::input(v,events,pad,true,key==1,key==2,key==3,key==4,key==5,key==6);
}
CcEv event(int type,int i,float x=-1){
    CcEv e{type,i,x};assert(e.bind(menu()));return e;
}
void openBody(const CcRow& r){
    const int chip=-1;
    switch(r.act){
''' + part('    case body_lab::Browse:', '    case A_SHAPES_REFRESH: case A_SHAPES_HIDE:') + r'''
    default:assert(false);
    }
}
void begin(){
    look_mix::drain=false;
    auto v=menu();
    for(auto& r:v.rows)if(r.act==lab::Browse){lab::open(r,-1);assert(lab::active());return;}
    assert(false);
}
void pass(){
    g_now+=1./60.;
    do_shape(g_subj.ptr);
}
void checkMap(const Map& expected){
    for(auto [id,x]:body.at(g_subj.ptr)){
        float y=expected.count(id)?expected.at(id):cc_base_of(id);
        assert(std::abs(x-y)<.00011f);
    }
}
''' + wardrobe_code + r'''
''' + (root/'tests/_body_directions.inc').read_text() + r'''
''' + (root/'tests/_body_targets.inc').read_text() + r'''
using HWND=void*;
using UINT=unsigned;
using WPARAM=unsigned;
using LPARAM=unsigned;
using LRESULT=int;
enum {WM_MOUSEWHEEL=1,WM_LBUTTONDOWN,WM_RBUTTONDOWN,WM_MBUTTONDOWN,WM_MOUSEMOVE,
    WM_MOUSEACTIVATE,WM_SETCURSOR,WM_ERASEBKGND,WM_CAPTURECHANGED,WM_LBUTTONUP,
    MA_NOACTIVATE,VK_SHIFT,TRUE};
bool shiftHeld=false,g_cg_on=false;
int GetAsyncKeyState(int){return shiftHeld?-1:0;}
int cc_px(int i){return i;}
void SetCursor(int){}
int LoadCursorW(void*,int i){return i;}
int MAKEINTRESOURCEW(int i){return i;}
void SetCapture(HWND){}
void ReleaseCapture(){}
void cc_view_touched(int){}
int DefWindowProcW(HWND,UINT,WPARAM,LPARAM){return 0;}
unsigned HIWORD(unsigned x){return x>>16;}
unsigned LOWORD(unsigned x){return x&65535;}
std::vector<CcEv> dotQueue;
void cc_ev(int type,int a=0,float f=0){
    static editor_input::Queue queue;
    queue.push(dotQueue,CcEv{type,a,f},menu());
}
namespace look_mix {bool active(){return false;}}
''' + part('constexpr int CG_MAX =','std::atomic<HWND> g_cc_wnd') + \
    part('struct CgWin {','constexpr COLORREF CG_KEY') + \
    part('LRESULT cg_catch(HWND h', '#include "panel_float_view.inc"') + \
    part('struct CgRegion {','void cg_tick()') + \
    (root/'tests/_body_dots.inc').read_text() + r'''
void camera(){
    using namespace body_camera;
    g_ccam={};g_ccam.held=true;cc_cam_view(2);g_ccam.focus.at=g_now;
    g_cc_groups={"Back","Arms and shoulders","Hips and butt","Belly and waist"};
    auto& m=g_ccam.focus;
    auto target=[&](int page,int act,int n){
        CcView view;CcRow r;r.act=act;r.arg=n;view.rows.push_back(r);
        g_cc.page=m.page=page;g_cc.sel=0;m.selection=cc_focus_zone(view);
    };
    auto advance=[&](double dt){
        auto start=m.read(g_ccam);g_now+=dt;cc_auto_frame();
        auto end=m.read(g_ccam);
        assert(std::abs(std::remainder(start.yaw-end.yaw,360.f))<78);
        assert(end.distance>0 && m.feet+m.legs<1.001f && std::isfinite(end.lift));
    };
    target(P_FACE,A_FS,0);
    advance(1./60);assert(g_ccam.dist<3.7f && g_ccam.dist>3.1f);
    printf("60 Hz body to face first step %.4f m, ",3.7f-g_ccam.dist);
    int pass95=1;
    while(g_ccam.dist>1.135f && pass95<60){advance(1./60);++pass95;}
    assert(pass95<=17);
    printf("95%% at frame %d\n",pass95);
    for(int i=0;i<60;i++)advance(1./60);
    assert(g_ccam.dist==1);
    for(auto [key,zone]:{std::pair{"ear_s",FaceSide},{"eye_f",EyeLine},{"throat",Neck},
            {"chin_s",LowerFace},{"occ",Nape},{"nose_u",FaceDetail}}){
        auto it=std::find_if(std::begin(FS_CTLS),std::end(FS_CTLS),[&](auto& c){return !strcmp(c.key,key);});
        target(P_FACE,A_FS,int(it-FS_CTLS));advance(.016);assert(m.last==zone);
    }
    g_su_autoframe=false;
    cc_cam_choose(2);
    for(int i=0;i<60;i++)advance(1./60);
    assert(g_ccam.dist==3.7f);
    g_su_autoframe=true;m.follow();
    for(int i=0;i<50;i++){
        target(P_BODY,A_FINISH,finish::CalfL);advance(.016);
        assert(m.last==Calf);
        target(P_BODY,A_FINISH,finish::ThighR);advance(.016);assert(m.last==Thigh);
        target(0,A_NONE,0);advance(.016);assert(m.last==Rear);
        target(P_BODY,A_FINISH,finish::Waist);advance(.016);assert(m.last==Waist);
    }
    portrait::busy=true;
    auto p=m.read(g_ccam);advance(30);assert(g_ccam.head==p.yaw && g_ccam.dist==p.distance);
    portrait::busy=false;rack=true;advance(.1);assert(g_ccam.head==p.yaw);
    rack=false;cc_cam_turn(17,-5);cc_cam_zoom(1);
    const auto held=m.read(g_ccam);
    for(int i=0;i<100;++i){target(P_FACE,A_FS,i);advance(.05);}
    assert(g_ccam.head==held.yaw && g_ccam.dist==held.distance && m.legs==held.legs);
    g_cc.page=P_WD-3;g_cc.search="jack";g_cc.sel=6;
    lab::open(menu().rows[0],-1);assert(lab::fromClothes() && g_cc.page==P_BODY);
    m.follow();target(P_BODY,A_CF,7);
    for(int i=0;i<65;i++)advance(.02);
    assert(g_ccam.dist==framing(Arms).distance);
    lab::wardrobe();g_cc.search.clear();assert(g_cc.page==P_WD-3 && lab::restoreClothes() && g_cc.search=="jack");
    for(int i=0;i<70;++i)advance(.02);
    assert(g_ccam.head==held.yaw && g_ccam.dist==held.distance && m.legs==held.legs && m.manual);
    g_cc.page=P_BODY;g_cc.sel=0;
    puts("PASS 200 interrupted retargets, portrait and rack pause, 100 manual frames and exact wardrobe return");
}
int main(int argc,char** argv){
    assert(argc==2);
    std::string saved[2];
    for(int male:{0,1}){
        const auto who=male?PERSCHAR_JASON:PERSCHAR_LUCIA;
        g_cc_who=g_who_played=g_subj.who=g_subj.real_who=g_doll.who=who;
        g_subj.on=g_subj.tick=true;g_doll.ptr=g_subj.ptr=male?2:3;
        g_subj.since=g_now;g_cc.page=P_BODY;g_cc.sel=0;g_cc.search.clear();
        g_cc_ctls.clear();shape_base.clear();g_cc_over.clear();g_finish={};
        g_cc_undo.clear();g_cc_dirty=false;
        std::ifstream f(std::filesystem::path(argv[1])/(male?"modmee_controls_default_072b3ff4.txt":"modmee_controls_default.txt"));
        std::string row;unsigned id;
        while(getline(f,row))if(sscanf(row.c_str(),"%x",&id)==1){
            g_cc_ctls.push_back({id});
            body[g_subj.ptr][id]=0;
            if(id!=0x33c4e1eau)shape_base.emplace_back(id,0);
        }
        g_dir=std::filesystem::current_path();
        cc_ctl_load();  // actual builtin list, names, Hidden and per-lead rules
        assert(g_cc_ctls.size()>30);
        roundtrip();unavailableDirections(male);targetChecks(male);dotChecks(male);
        // Simulate only the IDs in the corresponding bundled list.
        // Check the actual write destination, sign and reset for each request.
        int accepted=0,missing=0;
        for(auto& ch:modmee::shapes::channels)if(!male || ch.male){
            for(float x:{.4f,-.4f}){
                modmee::shapes::Shape s;
                s.values.push_back({&ch,x});
                uint32_t id=ch.less && x<0?ch.less:ch.more;
                bool exists=body[g_subj.ptr].count(id);
                auto result=modmee::sculpt::mix(s,100,g_cc_over,g_finish,cg_has,cc_base_of,CC_MIN_CTL,CC_MAX_CTL);
                if(!exists){
                    assert(result.over.empty() && result.skipped==1);++missing;continue;
                }
                assert(result.changed==1 && result.over.size()==1 && result.over.at(id)==(ch.less?fabs(x):x));
                g_body_display={g_subj.ptr,who,g_subj.since,&result.over};
                pass();checkMap(result.over);++accepted;
                g_body_display={};pass();checkMap({});
            }
        }
        printf("%s signed requests applied %d, unsupported %d, exact destination and reset\n",male?"Jason":"Lucia",accepted,missing);
        assert(accepted==(male?58:65) && missing==(male?2:5));
        // A preview-only channel must stop writing after its reset lands.
        pass();body.at(g_subj.ptr)[0x33c4e1eau]=.17f;pass();
        assert(body.at(g_subj.ptr).at(0x33c4e1eau)==.17f);
        body.at(g_subj.ptr)[0x33c4e1eau]=0;
        // Direct row -> exact slider setter -> game-facing store.
        pass();
        int strokes=0;
        for(auto& ch:modmee::shapes::channels){
            if((male && !ch.male) || !cg_has(ch.more))continue;
            CcRow r;r.kind=1;
            auto pair=cc_pair_of(ch.more);
            if(pair){
                assert(ch.more==pair->m && ch.less==pair->l);
                r.act=A_PAIR;r.arg=int(pair-CC_PAIRS);
            }else{
                assert(!ch.less);
                r.act=A_CTL;
                r.arg=int(std::find_if(g_cc_ctls.begin(),g_cc_ctls.end(),[&](auto& c){return c.id==ch.more;})-g_cc_ctls.begin());
            }
            for(int sign:{-1,1}){
                bool missingHalf=sign<0 && ch.less && !cg_has(ch.less);
                direct(r,false,0,sign,false);pass();
                if(missingHalf)assert(g_cc_over.empty());
                else{
                    const auto id=sign<0 && ch.less?ch.less:ch.more;
                    const float value=ch.less?.05f:sign*.05f;
                    assert(g_cc_over.size()==1 && g_cc_over.at(id)==value);
                    checkMap({{id,value}});++strokes;
                }
                direct(r,false,0,0,true);pass();checkMap({});
            }
            direct(r,true,1,0,false);pass();checkMap({{ch.more,CC_MAX_CTL}});
            direct(r,false,0,0,true);pass();checkMap({});
            r.rest=true;direct(r,true,1,0,false);assert(g_cc_over.empty());
            r.rest=false;direct(r,true,NAN,0,false);assert(g_cc_over.empty());
            g_subj.cross=true;direct(r,true,1,0,false);g_subj.cross=false;assert(g_cc_over.empty());
        }
        assert(strokes==accepted);
        printf("PASS %d signed direct slider strokes, pointer high limit, reset and guards\n",strokes);
        g_cc_undo.clear();g_cc_undo_key=0;g_cc_dirty=false;
        g_finish.v[finish::Tier]=finish::Auto;
        begin();
        lab::draft.list[0].extra[finish::Tier]=finish::Auto;
        for(auto& x:lab::draft.list[0].values)x.value=1.3f;
        lab::update();
        lab::render([&]{assert(finish::visible(g_finish).v[finish::Tier]==finish::Abs);});
        assert(lab::draft.output.skin.v[finish::Tier]==finish::Auto);
        lab::leave(true);g_finish={};
        g_cc_over={{0xefc858c0u,.21f},{0x74a5940eu,.11f},{0x9e37dc2eu,.137f}};
        g_finish.v[finish::ThighR]=101+male;
        auto start=g_cc_over;
        const auto original=profile();
        auto& lib=shape_library::active();
        lib.shown=true;lib.entries.emplace_back();
        assert(lib.entries.back().read(std::string("Modmee shape 1 ")+(male?"male":"female")+
            "\nCustom\ngcweightbelly -0.2\ngcmusclebiceps 0.3\n@3 120\nend\n",male));
        camera();
        pass();checkMap(start);
        begin();pass();checkMap(lab::draft.output.over);
        assert(lab::draft.output.changed>=10);
        const auto relay=lab::draft.output.over;
        assert(profile()==original && g_cc_undo.empty() && !g_cc_dirty);
        auto stale=event(editor_input::Press,4);
        CcPadHit pad;pad.rt=true;send(pad);pass();
        assert(lab::draft.index==1 && !stale.matches_row(menu()));
        send({}, {stale});assert(lab::active());
        send({}, {},3);pass();checkMap(relay);
        auto drag=event(editor_input::Slider,2,.5f);
        send({}, {event(editor_input::Slider,2,.3f),drag});pass();
        assert(lab::draft.amount==50);
        const auto half=lab::draft.output.over;checkMap(half);
        send({}, {event(editor_input::Press,3,0)});pass();checkMap(start);
        send({}, {event(editor_input::Press,3,1)});pass();checkMap(half);
        send({}, {event(editor_input::Slider,2,0)});pass();checkMap(start);
        send({}, {event(editor_input::Slider,2,1)});pass();checkMap(relay);
        send({}, {event(editor_input::Slider,1,1)});pass();
        assert(lab::draft.index==6 && lab::draft.output.skipped==!male);
        lab::render([&]{assert(finish::visible(g_finish).v[finish::ThighL]==120);});
        assert(finish::visible(g_finish).v[finish::ThighL]==100);
        assert(profile()==original);
        send({}, {},6);pass();checkMap(start);assert(!lab::active() && !g_cc_dirty);
        begin();
        auto before=std::chrono::steady_clock::now();
        for(int k=0;k<700;++k){
            send(pad);pass();checkMap(lab::draft.output.over);
            assert(lab::draft.output.changed && profile()==original);
        }
        auto dt=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-before).count();
        printf("%s 700/700 first pass, %.3f ms/replay incl. fixture and profile IO\n",male?"Jason":"Lucia",dt/700.);
        send({}, {event(editor_input::Slider,2,.65f)});pass();
        auto target=lab::draft.output.over;
        send({}, {event(editor_input::Press,4+male)});pass();checkMap(target);
        assert(savedLooks==male);
        assert(!lab::active() && g_cc_dirty && g_cc_undo.size()==1 && g_cc_undo.front().over==start);
        saved[male]=profile();load(saved[male]);checkMap(g_cc_over);
        assert(g_finish.v[finish::Tier]==finish::Athletic);
        for(bool* flag:{&g_load_now,&g_load_screen,&g_game_cut,&g_pe.on,&g_npc_browse,&g_subj.cross,&g_wear_cross,&g_doll.veiled,&g_doll.model,&g_bs_on,&pending}){
            begin();*flag=true;lab::sync();*flag=false;assert(!lab::active() && !g_body_display.values);
        }
        begin();++g_subj.since;assert(!g_body_display.matches(g_subj.ptr));lab::sync();assert(!lab::active());
        begin();++g_doll.h.id;lab::sync();assert(!lab::active());
        begin();++g_load_over_gen;lab::sync();assert(!lab::active());
        begin();++lib.revision;lab::sync();assert(!lab::active());
        begin();g_cc.page=P_WD-3;lab::sync();assert(!lab::active());
        assert(g_cc_undo.size()==1);
    }
    for(int i:{0,1,0,1}){
        g_cc_who=i?2:1;load(saved[i]);assert(g_finish.v[finish::ThighR]==101+i);
    }
    puts("PASS staged previews, imported directions, camera, commit, per-lead profile fields, stale events and 32 rollback cases");
}
'''
code=code.replace('FACE_KEYS',','.join('{"'+k+'"}' for k in keys))
with tempfile.TemporaryDirectory() as temp:
    exe=Path(temp)/'replay'
    subprocess.run(['clang++','-std=c++20','-fsanitize=address,undefined','-fno-sanitize-recover=all','-I',src,'-x','c++','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe,root/'plugins'],cwd=temp,check=True)
