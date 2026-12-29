"""Replay F5's stock host against Modmee's synthetic wardrobe and real shop catalogue."""
from pathlib import Path
import os, subprocess, tempfile
here = Path(__file__).resolve().parent
def load(name, until):
    path=here/name
    env={'__file__':str(path)}
    exec(path.read_text().split(until)[0],env)
    return env

game=load("garment.py","with TemporaryDirectory() as d:")
panel=load("page_scroll.py","with TemporaryDirectory() as tmp:")
part,src=game["section"],game["src"]
cut=panel["cut"]
creator=panel['creator']
wear=panel['wear']
assert 'gstudio::accessory_press(r)' in creator and 'gstudio::accessory_back()' in creator
assert creator.index('cc_try_marks(v);')<creator.index('gstudio::accessory_hints(v);')
assert 'gstudio::accessory_focus();' in creator
assert 'if(page==4 && gstudio::accessory_colours(v))' in wear and 'gstudio::accessory_info(v);' in wear
def block(file,sign):
    return cut((src/file).read_text(),sign,'\n}',True)+'\n'
s=game['code'].split('// A hover can finish')[0].replace('#pragma once','')
s=s.replace('int page=0;}g_cc;', 'int page=0,sel=0;unsigned top=0;std::string search;}g_cc;')
s=s.replace('bool enabled=true;', 'bool enabled=true,additem=true,page_scroll=true;')
s=s.replace("if(k==23)return {0x7fe84e9e};","if(k==19)return {19}; if(k==23)return {0x7fe84e9e};")
s=s.replace('Handle h;}g_subj;', 'Handle h;double since=0;}g_subj;')
s=s.replace("enum { A_WD_PIECE,", "enum { A_WD_PIECE=101,")
s=s.replace('struct CcRow {int act,arg;bool on=false;};\nstruct CcView {int sel;std::vector<CcRow> rows;};','#include "core/view.hpp"')
s=s.replace('if(ok)*ok=true;return h.lo==1','if(ok)*ok=completeRead;return h.lo==1').replace('Outfit playerList;', 'bool completeRead=true; Outfit playerList;')
s='#include "garment_studio/gs_aim.hpp"\n'+s+r'''
constexpr int P_OUTFITS=-90,A_SEARCH=902;
bool tb_busy(){return g_tb.on;}
bool g_su_autoframe=true;
void cc_view_touched(){}
std::unordered_map<uintptr_t,uint64_t> memory;
template<class T>bool rd(uintptr_t p,T& value){
    if(!memory.count(p))return false;
    value=memory.at(p);return true;
}
void model(uintptr_t p,uint32_t id,bool loaded){
    memory[p+0x28]=p+0x100;memory[p+0x250]=p+0x400;
    memory[p+0x41c]=memory[p+0x428]=1;
    memory[p+0x420]=p+0x600;memory[p+0x430]=p+0x800;
    memory[p+0x610]=id;
    for(int k:{0,24,48})memory[p+0x800+k]=loaded&&k==24?p+0xa00:0;
}
namespace clothing_rgb {
'''+part("garment_rgb.inc","bool valid(uintptr_t a)", "// A layout mismatch") + r'''
}
'''+part('creator.inc','#include "core/body_camera.hpp"','int g_ccam_show') + r'''
int g_wd_sel[5]={};
bool g_wd_slots_done=true;
bool wd_kits_ready(){return true;}
uintptr_t cc_pose_target(){return g_subj.ptr;}
int wd_body_sex(){return sex;}
uintptr_t ped_ptr_by_handle(Handle h){return h.lo==1?actor:g_subj.ptr;}
bool in_load(){return g_load_now;}
'''
s+=part('wear_ui.inc','bool g_wd_all = true;', 'int wd_main_sex(')
s+=part('wear_ui.inc','const std::vector<uint16_t>& wd_kind_list(', "// ---- People's own pieces")
s+=part('wear_ui.inc','bool wd_extra_visible(', '// A main character')
s+=block('creator.inc','std::string cc_upper(std::string s)')+block('creator.inc','std::string cc_flags(int n, int on)\n{')
s+=cut(panel['code'],'void cc_row(CcView&','void vw_rows(')
s+=part('clothcolour.inc','constexpr int A_CLOTH_VIEW', '#include "material_colours.inc"')
s+='''
namespace material_rgb {
bool matching=false;
constexpr int stockTrack=3;
struct {void draw(CcView&,std::string,int){}} stock;
}
float clothcolour_score(uint16_t){return 2.f;}
'''
s+=block('clothcolour.inc','bool clothcolour_rows(')
s+=r'''
namespace garment_visual {}
namespace vfhost {
struct Product {struct {uint32_t item,base,anchor,layer,slot,cut;}product;struct {uint32_t fit;}row;};
std::vector<Product> worn_products(){return {};}
bool focus_worn(...){return false;}
}
namespace mmvf {const char* layer(int){return "";}}
namespace gstudio {
using namespace mgs;
'''
s+=cut(panel['code'],'struct Host : ui::Host {','// ---- F5 around it').replace('return 2;', 'return 3-sex;').replace('uint64_t identity() override { return 1; }',part("garment_studio.inc","uint64_t identity() override","bool free_to_wear("))
# Exercise the same two-read confirmation as the real played copy.
styles=(src/'garment_worn_styles.inc').read_text()
s=s.replace('namespace garment_visual {}',cut((here/'f5_worn_styles.py').read_text(),'namespace garment_visual {','uintptr_t ped_ptr_by_handle('))
s+='struct GameHost:Host {\n    std::vector<int> g_pending;\n'
s+=styles[:styles.index('    // Published single-piece')]
s+=part('garment_studio.inc','    std::vector<mgs::worn::Choice> outfit() override','    bool characters_ready()')
s+='};\n'+part('garment_studio.inc','GameHost g_host;', 'mgs::ui::Opening g_opening;')+'}\n'
s+=r'''
void settled(){
    using namespace gstudio;
    g_wd_copy_gen=g_wd_gen;
    g_now+=.2;g_host.t+=.2;g_studio.tick();
    g_host.outfit_ready();
    g_now+=.2;g_host.t+=.2;g_studio.tick();
    assert(g_host.outfit_ready());
}
#include "f5_worn_accessories.inc"
int main(int argc,char** argv){
    assert(argc==2);setbuf(stdout,nullptr);
    using namespace gstudio;
    g_host.plugins_=argv[1];actor=0x20000;g_doll.ptr=0x40000;
    g_subj.on=g_cc.open=true;g_subj.h=g_doll.h={2,3};g_subj.ptr=g_doll.ptr;
    g_wd_kits.resize(std::size(wd::PIECES));
    for(size_t i=0;i<g_wd_kits.size();++i)g_wd_kits[i].items={wd::PIECES[i].h};
    g_wd_extra_kind.resize(WD_N);g_ccam.held=true;
    int failed=0;
    for(sex=1;sex<=2;++sex){
        g_doll.who=g_subj.real_who=g_cc_who=g_who_played=sex==1?PERSCHAR_LUCIA:PERSCHAR_JASON;
        for(int k:{19,23}){
            auto& shop=wd_kind_list(k);
            auto row=std::find_if(shop.begin(),shop.end(),[&](auto i){
                const auto& p=wd::PIECES[i];
                return p.name&&wd_fits(p,sex)&&std::any_of(shop.begin(),shop.end(),[&](auto j){
                    const auto& q=wd::PIECES[j];return q.name==p.name&&q.sex==p.sex&&q.var!=p.var;
                });
            });
            assert(row!=shop.end());
            Item item=wd_arg_item(*row);
            g_cc.page=P_WD-3;g_wd_sel[3]=4;g_wd_sel[4]=17;g_clothcolour={};
            g_wear={};g_wear.kinds[k]={item};::worn=g_wd_seen={item};g_open=true;
            settled();auto list=g_host.outfit();
            auto found=std::find_if(list.begin(),list.end(),[&](auto x){return x.item==item.h&&x.fit==item.v&&x.category==k;});
            auto choice=found==list.end()?mgs::worn::Choice{item.h,item.v,0,0,0,k,"probe"}:*found;
            bool opened=g_host.open_options(choice);
            bool ok=opened&&g_cc.page==P_WD-4&&g_wd_sel[4]==k&&g_wd_sel[3]==4&&g_clothcolour.kind==k;
            printf("%s %s %08x/%08x found=%d reportedOpen=%d page=%d colours=%d expected=4/%d\n",
                sex==1?"Lucia":"Jason",WD_SHORT[k],item.h,item.v,int(found!=list.end()),opened,cc_wd_index(g_cc.page),g_clothcolour.kind,k);
            failed+=!ok||found==list.end();
            if(ok){
                CcView rack;
                assert(accessory_colours(rack));
                assert(std::count_if(rack.rows.begin(),rack.rows.end(),[](auto& r){return r.act==A_WD_PIECE;})>=2);
                assert(accessory_back());
                for(bool native:{false,true})for(bool longSleeve:{false,true})exercise(k,*row,native,longSleeve);
            }
        }
    }
    return failed;
}
'''
with tempfile.TemporaryDirectory() as t:
    path=Path(t)/'accessory.cpp'
    path.write_text(s)
    subprocess.run([os.getenv('CXX','clang++'),'-std=c++20','-DMGS_TEST_PINS','-I',src,'-I',here,path,'-o',path.with_suffix('')],check=True)
    subprocess.run([path.with_suffix(''),t],check=True)
