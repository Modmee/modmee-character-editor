"""Exercise the real F5 rows, guards, slider math and mixed shape action for both leads."""
from pathlib import Path
import subprocess,tempfile
src=Path(__file__).resolve().parents[1]/'source/src'
editor=(src/'creator.inc').read_text()
def part(start,stop):
    a=editor.index(start)
    return editor[a:editor.index(stop,a)]
code=r'''
#include <cassert>
#include <filesystem>
#include <fstream>
#include "core/view.hpp"
#include "core/body_starters.hpp"
#include "core/regional.hpp"
regional::State g_regions;
#include <unordered_set>
namespace finish=modmee::finish;
finish::Settings g_finish;
constexpr unsigned PERSCHAR_LUCIA=1,PERSCHAR_JASON=2;
unsigned g_cc_who=1;
enum {A_NONE,A_FINISH,A_FINISH_OPEN,A_SHAPES_APPLY,A_SHAPES_REFRESH,A_SHAPES_HIDE,A_SHAPES_BLEND,P_BODY,P_EXTRA,A_CF};
struct {int page=P_BODY;bool cmp=false,loaded=true;} g_cc;
struct {bool on=false;} g_pe,g_su_surp;
struct {bool on=true,cross=false;unsigned who=1;uintptr_t ptr=1;} g_subj;
unsigned missingMask=0;
unsigned cf_missing(uintptr_t){return missingMask;}
struct CcDoll{enum {On}st=On;bool model=false,veiled=false,want=false,mir=false;unsigned want_who=0;} g_doll;
constexpr int CF_N=8;
float g_cf_v[CF_N]{};
constexpr float FIT_HI=10;
struct {float lo;} CF_CTLS[CF_N]{};
bool g_cf_dirty=false,g_load_now=false,g_load_screen=false,g_wear_cross=false,g_bs_on=false;
bool su_look_busy(bool){return false;} bool lc_unconfirmed(){return false;}bool fc_pending(){return false;}
bool cc_face_wait(){return g_doll.want;}
std::filesystem::path g_dir;
std::string g_cc_note;
struct Snap {finish::Settings before;std::string what;};
std::vector<Snap> g_cc_undo;
int g_cc_undo_key=0;
void cc_mark(int k){if(g_cc_undo_key!=k)g_cc_undo.push_back({g_finish,{}});g_cc_undo_key=k;}
void cc_touch(){}
std::string cc_flags(int,int){return {};}
namespace look_mix{bool regular(){return true;}}
bool full_pending(unsigned){return false;}
bool wd_copy_asking(){return false;}
bool wd_awaiting_read(){return false;}
struct {bool current(){return false;}}g_wd_fitting;
uintptr_t cc_pose_target(){return g_subj.ptr;}
bool wd_played_copy(const CcDoll&){return true;}
bool g_cc_busy=false,g_shape_ok=true;
struct{int st=0;}g_ccm;
struct{bool shape=true;}g_cfg;
struct TestControl {unsigned id;bool dead=false;};
std::vector<TestControl> g_cc_ctls={{0x083e8443u},{0x8a7d0c78u}};
bool cc_hidden(const TestControl& c){return c.dead;}
uintptr_t store_of(uintptr_t p){return p;}
auto dofs_of(uintptr_t){return g_cc_ctls;}
modmee::sculpt::Map g_cc_over;
float cc_base_of(unsigned){return 0;}
void cc_retry_slider(unsigned){}
constexpr float CC_MIN_CTL=-.5f,CC_MAX_CTL=1.5f;
''' + part('void cc_row_slider(', '// the skin tone slider') + part('void cc_row(CcView& v, int kind','// clothmesh.inc: no shape') + r'''
#include "shape_library.inc"
std::string finish_status(){return {};}
namespace surface {int automatic(){return finish::Athletic;}}
''' + part('bool g_finish_open=false;', 'void cc_build(CcView& v)') + part('void cc_set_row(', '    if (r.act == A_FS') + part('    cc_mark(r.act * 4096', '    case A_FS: {') + part('    case A_FINISH: {', '    case A_SIZE:') + r'''
    }
}
int main(){
    for(bool male:{false,true}){
        g_cc_who=g_subj.who=male?2:1;g_finish={};
        g_finish_open=true;
        CcView view;
        finish_rows(view);
        int count=0;
        for(auto& row:view.rows) if(row.act==A_FINISH){
            int i=row.arg;
            assert(row.kind==1 && row.transaction==g_cc_who && !row.changed);
            cc_set_row(row,true,1,0,false);
            assert(g_finish.v[i]==finish::high(i,male));
            cc_set_row(row,true,0,0,false);
            assert(g_finish.v[i]==finish::low(i));
            cc_set_row(row,false,0,0,true);
            assert(g_finish==finish::Settings{});
            g_subj.who=3;
            cc_set_row(row,true,.1f,0,false);
            assert(g_finish==finish::Settings{});
            g_subj.who=g_cc_who;
            ++count;
        }
        assert(count==(male?13:15));
        CcRow fit;fit.kind=1;fit.act=A_CF;fit.arg=6;fit.transaction=g_cc_who;
        g_cc.page=P_EXTRA;
        for(auto* blocked:{&g_subj.cross,&g_wear_cross,&g_bs_on,&g_load_screen,&g_doll.veiled,&g_doll.want}){
            *blocked=true;cc_set_row(fit,true,.75f,0,false);*blocked=false;assert(g_cf_v[6]==0);
        }
        fit.transaction=3;cc_set_row(fit,true,.75f,0,false);assert(g_cf_v[6]==0);
        fit.transaction=g_cc_who;cc_set_row(fit,true,.75f,0,false);assert(g_cf_v[6]==7.5f);
        cc_set_row(fit,false,0,0,true);assert(g_cf_v[6]==0);
        g_cc.page=P_BODY;
        assert(view.rows.front().act==A_FINISH_OPEN);
        for(auto blocked:{&g_subj.cross,&g_wear_cross,&g_bs_on}){
            *blocked=true;view.rows.clear();finish_rows(view);
            assert(view.rows.size()==1 && view.rows.front().kind==4 && view.rows.front().act==A_NONE);
            *blocked=false;
        }
        missingMask=1u<<finish::CalfL;view.rows.clear();finish_rows(view);
        assert(view.rows.at(1).kind==4);
        int warned=0;
        for(const auto& row:view.rows)if(row.act==A_FINISH){
            assert((row.value=="Unavailable")==(row.arg==finish::CalfL));
            warned+=row.value=="Unavailable";
        }
        assert(warned==1);missingMask=0;
        g_finish_open=false;view.rows.clear();finish_rows(view);
        assert(view.rows.size()==1 && view.rows.front().act==A_FINISH_OPEN);
        g_finish_open=true;
        g_cc_undo.clear();
        auto& lib=shape_library::active();
        lib.shown=true;lib.strength=1;
        modmee::shapes::Shape shape;
        std::string prefix=male?"Modmee shape 1 male":"Modmee shape 1 female";
        assert(shape.read(prefix+"\nTest\ngcmuscleback 0.8\n@3 120\n@10 6\n@13 60\nend\n",male));
        lib.entries.push_back(shape);
        view.rows.clear();shape_library::rows(view);
        g_cc_over.clear();
        shape_library::press(view.rows.back(),-1);
        assert(g_cc_undo.size()==1 && g_cc_undo.back().before==finish::Settings{} && g_cc_over.at(0x083e8443u)==.4f);
        assert(g_finish.v[finish::Tier]==(male?finish::Abs:finish::Ripped));
        assert(g_finish.v[finish::ThighL]==110 && g_finish.v[finish::Tan]==30);
        ++lib.revision;
        shape_library::press(view.rows.back(),-1);
        assert(g_cc_undo.size()==1);
        if(!male){
            for(auto request:{"0.4","-0.4"}){
                modmee::shapes::Shape partial;
                assert(partial.read(prefix+"\nRound\ngcplasticbreasts "+request+"\nend\n",false));
                lib.entries.push_back(partial);
                view.rows.clear();shape_library::rows(view);
                g_cc_over.clear();
                shape_library::press(view.rows.back(),-1);
                assert(*request=='-'?g_cc_over.empty():g_cc_over.at(0x8a7d0c78u)==.2f);
                assert(g_cc_undo.size()==2);
            }
        }
    }
    puts("PASS 28 F5 sliders, two leads, reset, wrong character, grouped half blend and stale row");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe=Path(tmp)/'panel'
    subprocess.run(['clang++','-std=c++20','-fsanitize=address,undefined','-I',str(src),'-x','c++','-','-o',exe],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
