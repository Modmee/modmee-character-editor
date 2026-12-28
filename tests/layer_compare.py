"""Exercise F5 comparison rows, dispatch, copy script, backend and close guard offline."""
from pathlib import Path
import subprocess
import tempfile

fixture = Path(__file__).with_name('garment.py')
ctx = {'__file__': str(fixture)}
exec(fixture.read_text().split('with TemporaryDirectory() as d:')[0], ctx)
src, section = ctx['src'], ctx['section']
code = ctx['code'].split('// A hover can finish')[0]
def change(a,b):
    global code
    assert code.count(a)==1, a
    code = code.replace(a,b)

change('struct CcRow {int act,arg;bool on=false;};','#include "core/view.hpp"')
change('struct CcView {int sel;std::vector<CcRow> rows;};','')
change('void wd_extra_refused(uint32_t){}','int learned=0;void wd_extra_refused(uint32_t){++learned;}')
change('void insert_items(uint32_t,const Outfit& items,int*,std::string*,std::vector<uint32_t>*){queue=items;}',
       'bool insertFail=false;void insert_items(uint32_t,const Outfit& items,int* bad,std::string*,std::vector<uint32_t>* ids){queue=items;if(insertFail){*bad=1;ids->push_back(items.back().h);}}')
# Simulate a kit which expands to extra entries and is normally allowed.
change('bool wd_preview_complete(const Outfit& a,const Outfit& b){return a==b;}',
       'bool wd_preview_complete(const Outfit& a,const Outfit& b){return a==b||b.size()>a.size();}')
change('uintptr_t ptr=0;Handle h;}g_subj;', 'uintptr_t ptr=0;Handle h;uint32_t who=0;}g_subj;')
change('if(ok)*ok=true;return h.lo==1', 'if(ok)*ok=completeReadForTest;return h.lo==1')
change('Outfit playerList;', 'bool completeReadForTest=true;Outfit playerList;')
change('bool cc_ui3_on(){return false;}', 'bool cc_ui3_on(){return true;}')
code += r"""
constexpr int P_OUTFITS=-21,A_NONE=0;
bool fc_pending(){return false;}
bool lc_unconfirmed(){return false;}
""" + section('creator.inc','void cc_row(CcView& v, int kind,','// clothmesh.inc:') + section(
    'creator.inc','bool su_pp_ready()','void su_pp_guard()') + r"""
#include "layer_compare_ui.inc"
""" + section('creator.inc','void cc_press_do(const CcRow& r, int chip)\n{','    if (variants::press(r)) return;') + r"""
    assert(false);
}
void esc(){
    if(false){
""" + section('creator.inc','            } else if (g_cc.page == P_OUTFITS && layer_compare::state.active()) {',
              '            } else if (cc_ui3_on() && g_sup.active()') + r"""
    }else assert(false);
}
using namespace layer_compare;
int main(){
    const Item jacket{0x5e57d8fb,0x44e21c90},shirt{0xb0413688,0x44e21c90},gloves{0xbe26785d,0x6fa34840},top{0xe244eee5,0x44e21c90};
    for(auto [it,k]: std::vector<std::pair<Item,int>>{{jacket,4},{shirt,1},{gloves,26}}){
        g_wd_extra_of[it.h]=g_wd_extra.size();
        g_wd_extra.push_back({it.h,it.v,k,1,123,"Extra"});
    }
    assert(wd_find(top.h)&&wd_kind_of(top.h)==6);
    const Outfit original={{2,2},{3,3},{3,3},{5,5},{6,6},{7,7},{8,8},jacket,shirt,gloves,top};
    auto duplicate=original;duplicate.push_back({jacket.h,9});
    assert(!eligible(duplicate,jacket)&&!eligible(original,original[0]));
    auto& d=g_doll; d.h.lo=2;playerList={{100,23}};
    auto tick=[&](double dt=.02){g_now+=dt;wd_copy_tick(d);};
    auto press=[&](int a){CcRow r;r.act=a;cc_press_do(r,-1);};
    auto select=[&](Item x){
        CcView page{},v{};page.who=1;page.view_session=7;rows(page);
        assert(publish_panel(v,std::move(page)));
        for(auto& r:v.rows)if(r.act==Hide&&r.transaction==identity(x)){
            CcEv ev{editor_input::Press,int(&r-v.rows.data())};
            assert(ev.bind(v)&&ev.matches_row(v));
            CcView moved=v;
            moved.rows[ev.a].transaction^=1;assert(!ev.matches_row(moved));
            moved=v;++moved.view_session;assert(!ev.matches_row(moved));
            moved=v;++moved.rows[ev.a].arg;assert(!ev.matches_row(moved));
            assert(r.value==ids(x));
            auto old=r;old.arg--;cc_press_do(old,-1);assert(state.phase==Phase::Choose);
            auto corrupt=r;corrupt.transaction^=1;cc_press_do(corrupt,-1);
            assert(state.phase==Phase::Choose);
            cc_press_do(r,-1);assert(state.phase==Phase::Hide);return;
        }
        assert(false);
    };
    for(auto who:{PERSCHAR_JASON,PERSCHAR_LUCIA}){
        auto setup=[&](){
            wd_copy_reset();g_cc.open=g_subj.on=true;g_cc.page=P_OUTFITS;
            d.who=g_subj.who=g_subj.real_who=g_cc_who=g_who_played=who;
            g_subj.ptr=d.ptr;g_cc.cmp=g_load_now=g_pe.on=g_wear_cross=false;
            g_wear={};g_wear.kinds[4]={jacket};g_wear.kinds[26]={gloves};
            g_wear.tattoo_off={{54,80}};g_wear.was[1]={shirt};
            response=Response::OK;completeReadForTest=true;
            g_wd_copy_gen=++g_wd_gen;
            g_wd_seen=worn=original;
            g_wd_copy_settled={who,worn,g_wear,g_now};
        };
        auto open=[&](){press(Open);assert(state.phase==Phase::Read);tick();assert(state.phase==Phase::Choose);};
        auto hidden=[&](){tick();assert(wd_copy_asking());tick();tick(.61);assert(state.phase==Phase::Hidden);};
        for(int control=0;control<4;++control){
            setup();open();select(jacket);hidden();
            int calls=0;
            auto cc_cmp=[&](bool){++calls;};
            auto cc_undo=[&](bool){++calls;};
            struct {int type=14;} e;
            struct {bool l3=false;} ph;
            bool viewHeld=true;
            auto fire=[&]{
                switch(control){
                    case 0: """ + section('creator.inc','if (!layer_compare::cancel_for_edit()) cc_cmp(true);','\n') + r""" break;
                    case 1: """ + section('creator.inc','if (!viewHeld || !layer_compare::cancel_for_edit()) cc_cmp(viewHeld);','\n') + r""" break;
                    case 2: """ + section('creator.inc','if (!layer_compare::cancel_for_edit()) cc_undo(e.type == 15);','\n') + r""" break;
                    case 3: """ + section('creator.inc','if (!layer_compare::cancel_for_edit()) cc_undo(ph.l3);','\n') + r""" break;
                }
            };
            fire();assert(!calls&&state.leaving&&wd_close_list(d)==original);
            tick();tick();tick(.61);assert(!state.active()&&worn==original);
            fire();assert(calls==1);
        }
        puts("PASS restore before body comparison and undo on both input paths");
        for(auto piece:{jacket,shirt,top,gloves}){
            setup();
            auto draft=g_wear;auto revision=g_wd_gen;
            auto reduced=original;std::erase(reduced,piece);
            open();select(piece);tick();assert(queue==reduced&&wd_close_list(d)==original);
            std::reverse(worn.begin(),worn.end());tick();assert(worn==reduced&&wd_close_list(d)==original);
            tick(.61);assert(state.phase==Phase::Hidden);
            for(int i=0;i<8;++i)tick(.3);
            assert(worn==reduced&&wd_close_list(d)==original);
            if(piece==top)esc();else press(Back);
            tick();assert(queue==original&&wd_close_list(d)==original);tick();tick(.61);
            assert(state.phase==Phase::Choose&&worn==original);esc();tick();assert(!state.active());
            assert(wd_set_same(su_wear_for_file(),draft)&&g_wd_gen==revision&&g_wd_seen==original);
            assert(g_wear.kinds==draft.kinds&&g_wear.was==draft.was&&g_wear.tattoo_off==draft.tattoo_off);
            assert(!collections&&playerList.size()==1&&playerList[0].h==100);
        }
        setup();g_ui3_try.n=-2;press(Open);assert(!state.active());g_ui3_try.n=0;
        g_wd_outer.count=1;press(Open);assert(!state.active());g_wd_outer.count=0;
        completeReadForTest=false;press(Open);tick();assert(!state.active());
        for(int i=0;i<16;++i){
            setup();open();select(jacket);tick();assert(wd_copy_asking());
            const auto before=applies;
            switch(i){
                case 0:esc();break;
                case 1:++g_load_over_gen;break;
                case 2:++d.ptr;break;
                case 3:++g_wd_gen;break;
                case 4:++g_cc_who;break;
                case 5:g_cc.open=false;break;
                case 6:g_cc.page=0;break;
                case 7:g_cc.cmp=true;break;
                case 8:worn[1].v++;break;
                case 9:completeReadForTest=false;break;
                case 10:queue.pop_back();break;
                case 11:response=Response::Fail;break;
                case 12:response=Response::Timeout;g_now+=11;break;
                case 13:queue.push_back({132,456});break;
                case 14:++d.at;break;
                case 15:g_pe.on=true;break;
            }
            tick();assert(!collections&&applies==before);
        }
        setup();open();select(jacket);tick();
        auto entry=g_wd_extra_of.extract(jacket.h);
        CcView unavailable{};rows(unavailable);assert(name(jacket).empty());
        tick();assert(!state.active()&&!collections&&worn==original);
        g_wd_extra_of.insert(std::move(entry));
        setup();open();select(shirt);insertFail=true;tick();insertFail=false;
        assert(!learned&&!collections&&!state.active()&&worn==original);
        setup();open();select(shirt);response=Response::Refuse;tick();
        assert(!collections&&!state.active()&&worn==original);
        setup();open();select(top);hidden();g_cc.open=false;tick();
        assert(wd_close_list(d)==original&&!collections);
        setup();open();select(top);hidden();g_cc.page=0;tick();tick();tick(.61);
        assert(!state.active()&&worn==original);
        setup();open();select(shirt);hidden();worn.pop_back();tick(.3);tick();tick();tick(.61);
        assert(state.phase==Phase::Choose&&worn==original);
        setup();open();select(gloves);hidden();press(Back);response=Response::Refuse;tick();
        assert(state.phase==Phase::Retry&&wd_close_list(d)==original);
        response=Response::OK;press(Back);tick();tick();tick(.61);assert(worn==original&&state.phase==Phase::Choose);
        setup();open();select(top);response=Response::Delayed;tick();tick();tick(.61);
        assert(state.phase==Phase::Check);worn=queue;tick(.1);assert(state.phase==Phase::Hidden);
        response=Response::OK;press(Back);tick();worn[1].v++;auto newer=worn;tick();
        assert(state.phase==Phase::Retry&&worn==newer&&!collections);
        assert(wd_close_list(d).empty());
        ++g_load_over_gen;assert(wd_close_list(d)==newer);tick();assert(!state.active());
        setup();open();select(shirt);hidden();assert(cancel_for_edit());tick();tick();tick(.61);
        assert(!state.active()&&worn==original);
        puts("PASS copy isolation, exact variants, saved draft, Esc, early close, page, stale, refusal, late and partial reads");
    }
}
"""
with tempfile.TemporaryDirectory() as t:
    exe = Path(t)/'compare'
    subprocess.run(['clang++','-std=c++20','-Wno-pragma-once-outside-header','-I',src,'-x','c++','-','-o',exe],
                   input=code,text=True,check=True)
    subprocess.run([exe],check=True)
