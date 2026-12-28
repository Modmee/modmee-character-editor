"""Build the actual mirror loop on model_garment's fake script host and the F5 file-work driver."""
import os, subprocess as sp, sys, tempfile, shutil
from pathlib import Path

here = Path(__file__).resolve().parent
src = here.parent/'source/src'
def fragment(name, start, stop):
    text = (src/name).read_text()
    a = text.index(start)
    return text[a:text.index(stop, a)]

def build(folder):
    fixture = (here/'model_garment.cpp').read_text().split('int main(){')[0]
    def replace(a,b):
        nonlocal fixture
        assert fixture.count(a)==1,a
        fixture=fixture.replace(a,b)
    replace('constexpr struct {uint32_t id;} CC_NAMES[]={{1},{2},{3},{4},{5}};',
            fragment('creator.inc','struct CcName {','bool g_cc_ctl_v2 ='))
    replace('struct Item {uint32_t h=0;', 'struct Item {uint32_t h=0,v=0;')
    replace('struct {bool open=true,cmp=false;} g_cc;', 'constexpr int P_WD=6; struct {bool open=true,cmp=false;int page=3;} g_cc;')
    replace('bool g_wear=true;', '''struct {bool additem=true;} g_cfg;
struct WearSet {
    std::map<int,std::vector<Item>> kinds{{0,{{21}}},{1,{{22}}},{11,{{45}}}};
    bool has(int k)const{return kinds.count(k);}
} g_wear;
bool eligible=true;
bool wd_outer_eligible(Item i){return eligible&&i.h==22;}
int fixtureKind=1;int wd_kind_of(uint32_t h){return h==22?fixtureKind:0;}''')
    replace('bool selected(bool x){return x;}','bool selected(const WearSet& x){return x.has(fixtureKind)&&x.kinds.at(fixtureKind)==std::vector<Item>{rows[0].extra};}')
    replace('width[]={0,.7f,1.2f,0}', 'width[]={0,.7f,1.2f,0,.37f}')
    replace('uintptr_t id=0;bool valid()', 'uintptr_t id=0,lo=0,hi=0;bool valid()')
    replace('H real_player_ped(){return {1};}', 'uint64_t generation=12; H real_player_ped(){return {1,generation,1};}')
    replace('std::vector<Dof> dofs_of(uintptr_t p){return {{7,1.f},{1,width[p]},{3,4.f},{4,0.f,false},{5,NAN}};}', '''
bool duplicate=false;
std::vector<Dof> dofs_of(uintptr_t p){
    std::vector<Dof> list{{7,1.f},{CC_NAMES[8].id,width[p]},{CC_NAMES[4].id,4.f},{CC_NAMES[1].id,0.f,false},{CC_NAMES[2].id,NAN}};
    if(duplicate)list.push_back(list[1]);
    return list;
}''')
    replace('p==3 && id==1','p==3 && id==CC_NAMES[8].id')
    replace('std::vector<Item> capture(H h){','bool completeRead=true;uint32_t state=0;\nstd::vector<Item> capture(H h,bool* ok=nullptr){if(ok)*ok=completeRead;')
    replace('std::vector<Item>{{22}};', 'std::vector<Item>{{22,state}};')
    replace('uint64_t entity_model(H){return 10;}','uint64_t entity_model(H){return g_cc_who==8?10:11;}')
    replace('#include "garment_visual.inc"', '''#define MODMEE_LOCAL_GARMENTS
#include "garment_visual.inc"''')
    data = '#define main old_main\n#include "garment_studio.cpp"\n#undef main\n#include "core/wardrobe.hpp"\nnamespace fixture {\n'
    data+='\n'.join(line for line in fixture.splitlines() if not line.startswith('#include') or 'garment_visual.inc' in line)
    data+='\nstd::vector<int> g_pending; namespace ai{bool registered=true;bool added(uint32_t){return registered;}}\n'
    data+=fragment('garment_studio.inc','uint32_t item_of(const mgs::lib::Entry&','// ---------------------------------------------------------------- the host')
    data+='\nstruct LayerHost:MockHost{\n'
    data+=fragment('garment_studio.inc','    bool confirm_worn(','#include "garment_worn_styles.inc"')
    data+=fragment('garment_studio.inc','    mgs::worn::Mirror* mirror(', '    double now() override')+'''
    std::vector<worn::Choice> items{{22,0,0,0,0,1,"Stock shirt"}};
    std::vector<worn::Choice> outfit()override{return items;}
};
}
#include "f5_worn.cpp"
'''
    (folder/'test.cpp').write_text(data)
    flags=['-std=c++20','-Wall','-Wextra','-Werror','-DMGS_TEST_PINS','-I'+str(src),'-I'+str(here)]
    sp.run([os.environ.get('CXX','clang++'),*flags,folder/'test.cpp','-o',folder/'driver'],check=True)

if __name__=='__main__':
    helper=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else None
    ref=Path(os.environ["MODMEE_GAME_REFERENCE"]) if helper else None
    with tempfile.TemporaryDirectory() as t:
        d=Path(t)
        build(d)
        for lead in [1,2]:
            plugins=d/str(lead)/'plugins'
            plugins.mkdir(parents=True)
            phases=["layer","resume"]
            if helper:
                shutil.copytree(ref,plugins/"modmee_garments/reference")
                phases+=["geometry","reopen"]
            for phase in phases:
                sp.run([d/"driver",helper or "unused",plugins,str(lead),phase],check=True)
        if not helper:
            print("Control replay only. Supply the converter path and MODMEE_GAME_REFERENCE for the kit checks.")
