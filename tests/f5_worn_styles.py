"""Exact same-item F5 dispatch through stock publication and wd_press on synthetic slots."""
from pathlib import Path
import subprocess, tempfile, os
test=Path(__file__).resolve().with_name("garment.py")
env={"__file__":str(test)}
exec(test.read_text().split("with TemporaryDirectory() as d:")[0],env)
src=env['src']
s=env['code'].split('int main(int argc,char**){')[0].replace("#pragma once","")
s='#include "garment_studio/gs_worn_fit.hpp"\n'+s
s+=env['section']('wear_ui.inc','bool wd_extra_visible(', 'std::vector<int> wd_page_kinds(')
s+=env['section']('clothcolour.inc','const wd::Piece* clothcolour_current(', '#include "material_colours.inc"')
s+=r"""
int wd_ui_sex(){return sex;}
bool clothcolour_available(int){return true;}
std::vector<int> wd_page_kinds(int,int){return {0,1,2,3,4,5};}
struct WdSlice {bool expired(){return false;}};
std::unordered_map<uint32_t,int> g_wd_item_piece;
#include "stock_rows.inc"
namespace garment_visual {
enum Phase{Following};
struct Layer {Item item;Phase phase;struct {uintptr_t source;uint32_t lead,load;Handle copy;}view;};
std::vector<Layer> layers;
bool owned=true,linked=true;bool ours(const Layer&){return owned;}
namespace av{bool attached(const decltype(Layer::view)&){return linked;}}
}
uintptr_t ped_ptr_by_handle(Handle){return g_subj.ptr;}
bool in_load(){return false;}
void cc_press(CcRow r,int chip){assert(r.act==A_WD_PIECE);wd_press(r.act,r.arg,chip);}
struct Host {
    std::vector<int> g_pending;
    int lead(){return 3-sex;}
#include "garment_worn_styles.inc"
""" + env['section']('garment_studio.inc','    std::vector<mgs::worn::Choice> outfit()','        accessories(out,wd_cur());').replace(' override','') + r"""
        return out;
    }
};
int main(){
    simulateSlot=g_wd_slots_done=g_wd_extra_done=g_subj.on=g_cc.open=g_stack_clothes=true;
    gate=keep=g_wear_cross=g_pe.on=g_subj.cross=g_cc.cmp=false;
    g_subj.ptr=g_doll.ptr=11;g_subj.h={2,3};
    g_cc.page=P_WD-3;
    g_wd_kits.resize(std::size(wd::PIECES));
    for(size_t i=0;i<g_wd_kits.size();++i)g_wd_kits[i].items={wd::PIECES[i].h};
    g_wd_extra_kind.resize(WD_N);
    WdStockBuild build;
    assert(wd_stock_step(build,{},g_wd_extra,g_wd_extra_of,g_wd_states));
    for(size_t i=0;i<g_wd_extra.size();++i)g_wd_extra_kind[g_wd_extra[i].kind].push_back(i);
    Host host;
    for(sex=1;sex<=2;++sex){
        g_cc_who=g_who_played=g_subj.real_who=sex==1?PERSCHAR_LUCIA:PERSCHAR_JASON;
        size_t actions=0,items=0;
        for(const auto& p:wd::PIECES){
            if(!g_wd_states.count(p.h)||!wd_fits(p,sex))continue;
            const auto on=wd_catalog_item(p.h);
            mgs::worn::Choice x{on.h,on.v,0,0,0,p.cat,"Stock"};
            g_wear={};g_wear.kinds[p.cat]={on};g_wear.kinds[23]={{0x0aad7ffb,WD_BASE}};
            auto start=g_wear.kinds;
            worn=g_wd_seen={on};auto styles=host.styles(x);
            if(styles.empty())continue;
            ++items;
            for(auto a:styles){
                g_wear.kinds=start;worn=g_wd_seen={on,on};
                assert(!host.change_style(x,a)&&g_wear.kinds==start);
                worn=g_wd_seen={{on.h,a.state}};assert(!host.change_style(x,a)&&g_wear.kinds==start);
                worn=g_wd_seen={on};g_cc.cmp=true;assert(!host.change_style(x,a));g_cc.cmp=false;
                g_stack_clothes=false;assert(!host.change_style(x,a));g_stack_clothes=true;
                auto q=x;q.base=42;assert(!host.change_style(q,a));
                auto wrong=a;++wrong.state;assert(!host.change_style(x,wrong));
                if(!actions){
                    g_doll.who=g_cc_who;
                    g_wd_copy_gen=g_wd_gen;
                    // The saved style stays selected throughout. Only the actual
                    // copy, including its variant, can answer the worn picker.
                    assert(!host.outfit_ready());g_now+=.15;
                    assert(host.outfit_ready()&&host.outfit().size()==1&&host.outfit()[0].fit==on.v);
                    worn={{on.h,a.state}};assert(!host.outfit_ready());g_now+=.15;
                    assert(host.outfit_ready()&&host.outfit().size()==1&&host.outfit()[0].fit==a.state&&g_wear.kinds==start);
                    worn.push_back(worn.front());assert(!host.outfit_ready());g_now+=.15;
                    assert(host.outfit_ready()&&host.outfit().empty());
                    worn={on};assert(!host.outfit_ready());g_now+=.15;
                    ++g_load_over_gen;assert(!host.outfit_ready());g_now+=.15;
                    ++g_doll.at;assert(!host.outfit_ready());g_now+=.15;
                    g_game_cut=true;assert(!host.outfit_ready());g_game_cut=false;
                    assert(!host.outfit_ready());g_now+=.15;assert(host.outfit_ready());
                    puts("PASS stable copy evidence, external style, duplicate, load, copy reuse, scene and no profile writes");
                    using namespace garment_visual;
                    g_wd_outer={};g_wd_outer.who=g_cc_who;g_wd_outer.load=g_load_over_gen;
                    g_wd_outer.count=1;auto& plan=g_wd_outer.rows[0];
                    plan.extra=on;plan.base=start[23].front();plan.outer=p.cat;plan.inner=23;plan.shown=g_subj.ptr;
                    layers={{on,Following,{g_subj.ptr,g_cc_who,g_load_over_gen,{1,2}}}};
                    playerList={on};worn={plan.base};
                    assert(!host.outfit_ready());g_now+=.15;
                    assert(host.outfit_ready()&&host.outfit().size()==1&&host.outfit()[0].fit==on.v);
                    linked=false;assert(!host.outfit_ready());g_now+=.15;
                    assert(host.outfit_ready()&&host.outfit().empty());
                    assert(!host.change_style(x,a));linked=true;
                    owned=false;assert(!host.change_style(x,a));owned=true;
                    ++g_wd_outer.load;assert(!host.change_style(x,a));--g_wd_outer.load;
                    layers.push_back(layers.front());assert(!host.change_style(x,a));layers.pop_back();
                    assert(g_wear.kinds==start&&host.change_style(x,a));
                    auto expected=start;expected[p.cat][0].v=a.state;
                    assert(g_wear.kinds==expected);
                    puts("PASS selected separate copy, reject detach, foreign owner, stale plan and duplicate");
                    g_wd_outer={};layers.clear();playerList.clear();worn={on};g_wear.kinds=start;
                }
                assert(host.change_style(x,a));
                auto expected=start;expected[p.cat][0].v=a.state;
                assert(g_wear.kinds==expected);
                if(!actions)printf("body %d target %08x %08x -> %08x -> ",sex,on.h,on.v,a.state);
                q=x;q.fit=a.state;worn=g_wd_seen=expected[p.cat];
                auto back=host.styles(q);
                auto it=std::find_if(back.begin(),back.end(),[&](auto y){return y.state==on.v;});
                assert(it!=back.end()&&host.change_style(q,*it)&&g_wear.kinds==start);
                if(!actions)printf("%08x\n",g_wear.kinds[p.cat][0].v);
                ++actions;
            }
        }
        printf("PASS body %d %zu stock IDs %zu alternates, only selected state changed, exact return, duplicate/stale/VF/compare/refused state\n",sex,items,actions);
        assert(items>0&&actions>=items);
    }
}
"""
s=s.replace('#include "garment_worn_styles.inc"',(src/'garment_worn_styles.inc').read_text().replace(' override',''))
with tempfile.TemporaryDirectory() as d:
    path=Path(d)/'styles.cpp'
    path.write_text(s)
    subprocess.run([os.environ.get("CXX","clang++"),'-std=c++20','-I'+str(src),path,'-o',path.with_suffix('')],check=True)
    subprocess.run([path.with_suffix('')],check=True)
