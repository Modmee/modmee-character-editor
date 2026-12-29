"""#173. Real F5 preview, copy delivery, fit and profile view against garment's script double."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess

fixture = Path(__file__).with_name("garment.py")
env = {"__file__": str(fixture)}
exec(fixture.read_text().split("with TemporaryDirectory() as d:")[0], env)
code = env["code"].split("int main(int argc,char**){")[0]
code = code.replace("if(ok)*ok=true;return h.lo", "if(ok)*ok=readable;return h.lo").replace(
    "Outfit playerList;", "bool readable=true; Outfit playerList;")
code += r"""
int main(){
    simulateSlot=g_wd_slots_done=g_ol_clothing=true;
    g_wd_kits.resize(std::size(wd::PIECES));
    for(size_t i=0;i<g_wd_kits.size();++i)g_wd_kits[i].items={wd::PIECES[i].h};
    int cases=0,checks=0,fails=0;
    for(sex=1;sex<=2;++sex){
        auto piece=[](int k,int nth){
            for(const auto& p:wd::PIECES)
                if(p.cat==k&&p.name&&wd_fits(p,sex)&&wd_kind_of(p.h)==k&&wd_slot(p.h)==p.h&&!nth--)
                    return Item{p.h,WD_BASE};
            assert(false);return Item{};
        };
        const Item top=piece(0,0),pants=piece(10,0),oldTop=piece(0,1),oldPants=piece(10,1),foreign=piece(0,2);
        auto check=[&](bool ok,const char* reason){
            ++checks;if(!ok){++fails;if(fails<30)printf("FAIL body %d %s\n",sex,reason);}
        };
        auto& d=g_doll;d={};
        d.who=g_cc_who=g_who_played=g_subj.real_who=sex==1?PERSCHAR_LUCIA:PERSCHAR_JASON;
        const Outfit original={{d.who,7},oldTop,oldPants};
        auto reset=[&]{
            wd_copy_reset();g_wear={};g_sup={};g_tb={};++g_wd_gen;
            g_wd_outer={};g_stack_clothes=false;g_wd_changed_in_subj=false;
            gate=keep=g_wear_cross=g_pe.on=g_subj.cross=g_cc.cmp=g_game_cut=g_bs_on=false;
            g_subj.ptr=d.ptr;g_subj.on=g_cc.open=true;g_cc.page=P_WD-3;
            readable=true;response=Response::OK;g_wd_copy_skip.clear();g_wd_copy_skip_who=0;
            g_wear.kinds[0]={oldTop};g_wear.kinds[10]={oldPants};
            g_wd_seen=worn=original;g_wd_copy_settled={d.who,original,g_wear,g_now};
        };
        auto frames=[&](int n){while(n--){g_now+=1./60;wd_copy_tick(d);}};
        auto card=[&](Item x,bool save,int wait){
            CcView page{0,{{A_WD_PIECE,int(wd_find(x.h)-wd::PIECES),false}}};
            auto old=g_wear;
            assert(su_preview_click(page,0)&&su_tryon_on());
            frames(wait);
            if(save){
                assert(!su_preview_click(page,0)&&su_prev_press(page.rows[0]));
                wd_track_pick(wd_kind_of(x.h),old);
                if(g_stack_clothes)wd_offer_outer(wd_kind_of(x.h));
            }
            su_prev_back("Back");assert(!su_tryon_on());
        };
        for(bool stack:{false,true})for(bool first:{false,true})for(bool second:{false,true})
        for(bool reverse:{false,true})for(int wait:{0,1,60})for(int pause:{0,1,100}){
            reset();g_stack_clothes=stack;
            card(reverse?pants:top,first,wait);frames(pause);
            card(reverse?top:pants,second,wait);frames(150);
            const Item a=(reverse?second:first)?top:oldTop,b=(reverse?first:second)?pants:oldPants;
            const auto& saved=su_wear_for_file();
            const auto close=wd_close_list(d);
            check(saved.has(0)&&wd_item_in(saved.kinds.at(0),a.h)&&saved.has(10)&&wd_item_in(saved.kinds.at(10),b.h),"profile after Back");
            check(contains(close,a.h)&&contains(close,b.h)&&contains(worn,a.h)&&contains(worn,b.h),"copy and close after Back");
            ++cases;
        }
        auto saved=[&](Item x){return wd_item_in(su_wear_for_file().kinds.at(0),x.h);};
        reset();card(top,true,0);card(pants,false,0);
        check(saved(oldTop),"cancel of another preview cannot commit an unread keep");
        frames(160);check(saved(top)&&contains(worn,oldPants.h),"pending keep after cancelled preview");
        reset();card(top,true,0);frames(1);assert(wd_copy_asking());
        unsigned start=applies;
        worn={{d.who,7},foreign,oldPants};frames(180);
        check(applies==start&&contains(worn,foreign.h)&&contains(wd_close_list(d),foreign.h)&&saved(oldTop),"foreign change on ready tick wins");
        reset();card(top,true,0);frames(2);assert(wd_awaiting_read());
        readable=false;frames(54);check(saved(oldTop),"partial read does not confirm");
        readable=true;frames(125);check(saved(top),"complete read confirms");
        reset();response=Response::Delayed;card(top,true,0);frames(43);
        check(saved(oldTop),"late arrival still pending");
        worn=queue;frames(80);check(saved(top)&&contains(worn,top.h),"late arrival without another click");
        for(auto flag:{&g_game_cut,&g_bs_on}){
            reset();card(top,true,0);frames(1);start=applies;*flag=true;frames(65);
            check(start==applies&&saved(oldTop),"scene or swap cannot apply or save a pending edit");
            *flag=false;frames(120);check(saved(oldTop)&&!contains(worn,top.h),"scene or swap cannot replay later");
        }
        reset();card(top,true,0);frames(1);start=applies;
        g_wear.kinds[0]={foreign};++g_wd_gen;worn={{d.who,7},foreign,oldPants};frames(160);
        check(start==applies&&saved(foreign)&&contains(worn,foreign.h),"new revision wins");
        reset();card(top,true,0);frames(2);
        worn={{d.who,7},foreign,oldPants};start=applies;frames(190);
        check(start==applies&&contains(worn,foreign.h)&&saved(oldTop),"replacement before first read wins");
        reset();card(top,true,0);frames(140);assert(saved(top));
        worn={{d.who,7},foreign,oldPants};start=applies;frames(190);
        check(start==applies&&contains(worn,foreign.h)&&contains(wd_close_list(d),foreign.h)&&saved(top),"outside change after confirmation wins without a profile edit");
        reset();card(top,true,0);frames(2);readable=false;wd_finish_fitting();
        check(saved(oldTop),"unreadable close is not consent");
        reset();card(top,true,0);frames(2);g_game_cut=true;wd_finish_fitting();
        check(saved(oldTop),"scene before close never confirms");
        reset();
        CcView hover{0,{{A_WD_PIECE,int(wd_find(top.h)-wd::PIECES),false}}};
        assert(su_preview_click(hover,0));frames(1);
        g_wear.kinds[0]={foreign};++g_wd_gen;
        check(saved(foreign),"preview does not mask newer profile revision");
        su_prev_back("Back");frames(120);
        check(saved(foreign)&&contains(worn,foreign.h),"Back does not rewind a newer edit");
        reset();assert(su_preview_click(hover,0));++g_wd_gen;
        check(saved(oldTop),"unrelated revision never promotes the hover");
        su_prev_back("Back");check(saved(oldTop),"unrelated revision can discard its own draft");
        reset();assert(su_preview_click(hover,0));frames(1);start=applies;
        g_game_cut=true;frames(30);g_game_cut=false;frames(90);
        check(saved(oldTop)&&!su_tryon_on()&&applies==start,"scene drops preview before apply");
        for(int mode=0;mode<5;++mode){
            reset();card(top,true,0);frames(1);start=applies;
            if(mode==0)++actor;
            if(mode==1)++g_load_over_gen;
            if(mode==2)++g_outfit_epoch;
            if(mode==3){++d.ptr;g_subj.ptr=d.ptr;}
            if(mode==4)++d.at;
            frames(150);
            check(start==applies&&saved(oldTop)&&!contains(worn,top.h),"owner, load, epoch or copy replaced");
        }
        reset();card(top,true,0);frames(2);++g_story_dresses;frames(100);
        check(saved(oldTop),"player dress overtook pending read");
        reset();assert(su_preview_click(hover,0));frames(1);start=applies;
        worn={{d.who,7},foreign,oldPants};frames(2);
        su_prev_back("Back");frames(120);
        check(start==applies&&saved(oldTop)&&contains(worn,foreign.h),"outside change wins over unkept preview and Back");
        reset();card(top,true,0);frames(1);start=applies;
        ++g_wd_gen;frames(170);
        check(start==applies&&saved(oldTop)&&!contains(worn,top.h),"revision alone cannot promote pending Keep");
        reset();card(top,true,0);start=applies;
        worn={{d.who,7},foreign,oldPants};frames(150);
        check(start==applies&&saved(oldTop)&&contains(worn,foreign.h),"outside change before first request");
        for(int age:{0,1,2,130}){
            reset();assert(su_preview_click(hover,0));frames(age);start=applies;
            worn={{d.who,7},foreign,oldPants};
            su_prev_back("Back");frames(150);
            check(start==applies&&saved(oldTop)&&contains(worn,foreign.h)&&contains(wd_close_list(d),foreign.h),
                  "outside change and Back on the same tick");
        }
        for (int age:{1,2,120})for(int mode:{0,1,2,3,4}){
            reset();assert(su_preview_click(hover,0));frames(age);start=applies;
            if(mode==0)++actor;
            if(mode==1)++g_load_over_gen;
            if(mode==2)++g_outfit_epoch;
            if(mode==3){++d.ptr;g_subj.ptr=d.ptr;}
            if(mode==4)++d.at;
            worn={{d.who,7},foreign,oldPants};
            frames(2);su_prev_back("Back");frames(120);
            const auto ok=start==applies&&saved(oldTop)&&contains(worn,foreign.h)&&!su_tryon_on();
            check(ok,"preview across copy replacement");
        }
        wd_copy_reset();assert(!collections);
    }
    printf("%s #173 %d two-card cases, both leads, quick Keep, Back, cancelled preview, outside edits, delayed reads: %d checks, %d failed\n",
        fails?"FAIL":"PASS",cases,checks,fails);
    return fails?1:0;
}
"""
with TemporaryDirectory() as folder:
    exe = Path(folder)/"cards"
    subprocess.run(["clang++", "-std=c++20", "-I", env["src"], "-x", "c++", "-", "-o", exe],
                   input=code, text=True, check=True)
    raise SystemExit(subprocess.run([exe], cwd=folder).returncode)
