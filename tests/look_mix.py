"""Replay the F5 mix transaction on both leads, over the body_presets synthetic game.
Real menu stamps, slot files, section reader, wardrobe catalog, Compare, undo and serialization.
Run python3 tests/look_mix.py. No game or user files are opened.
"""
from pathlib import Path
import subprocess
import tempfile

fixture = Path(__file__).with_name("body_presets.py")
ns = {"__file__": str(fixture)}
exec(compile(fixture.read_text().split("with tempfile.TemporaryDirectory()")[0], str(fixture), "exec"), ns)
src, editor, wear, catalog, tools, fn, part = (ns[k] for k in ("src", "editor", "wear", "catalog", "features", "fn", "part"))
shop = (src / "shopui.inc").read_text()
assert 'look_mix::entry(v);' in part(editor, "        su_who_build(v);", "    } else if (g_cc.page == P_FACE)")
assert 'look_mix::entry(v);' in part(editor, '        cc_row(v, 0, "Save current character"', '        sharing::rows(v);')
assert 'look_mix::open(r);' in part(editor, '    case A_LOOK_MIX:', '    case A_KEEP_PART:')
assert 'cc_cmp(false);' in part(editor, "void cc_toggle()\n{", "void cc_reset_all()")
assert 'look_mix::sync();' in part(editor, "void cc_tick()\n{", "    cc_who_sync();")
assert 'look_mix::input(' in part(editor, '    auto row_ok = ', '    if (finder_ui::input(')
code = ns["code"].split("void saved_sections()")[0]


def swap(old, new):
    global code
    assert code.count(old) == 1, old
    code = code.replace(old, new)


swap("void cc_cmp(bool){}", "void cc_cmp(bool);")
swap("struct CmVals{}", "struct CmVals{bool operator==(const CmVals&)const=default;}")
swap("struct HcSpec{}", "struct HcSpec{bool operator==(const HcSpec&)const=default;}")
swap("void cc_touch(){}", fn(editor, "void cc_touch()\n{"))
swap('std::filesystem::path cc_slot_file(int){return "slot.txt";}',
     'std::filesystem::path cc_slot_file(int n){return "look"+std::to_string(n)+".txt";}')
swap("bool mir=false,veiled=false;", "Ped h{3,4};uintptr_t ptr=456;unsigned who=0,want_who=0;uint64_t model=0;int st=1;bool want=true,mir=false,veiled=false;")
swap("struct CcDoll{Ped h", "struct CcDoll{enum {On=1};Ped h")
swap("double since=1;", "double since=1;uintptr_t ptr=456;Ped h{3,4};")
swap("bool wait_for(int) { return false; }", "int pending=0; bool wait_for(int n) { return n==pending; }")
swap("bool cc_saved_ready(){return true;}", "bool cc_saved_ready();")
swap("void wd_write_both(FILE*,const WearSet&){}", "void wd_write_both(FILE*,const WearSet&);")
swap("bool su_undo_wd_take(std::map<int,List>&,uint32_t& owner,bool&,List*){owner=g_cc_who;return false;}",
     """int su_owner(){return 0;}
struct {const WearSet* committed(int){return nullptr;}}g_sup;
""" + fn(editor, "bool su_undo_wd_take(std::map<int, std::vector<Item>>& kinds, uint32_t& owner, bool& cross, std::vector<Item>* off = nullptr)"))
# Get actual menu stamps, including their check for stale file identities.
swap(part(code, "struct CcRow{", '#include "core/menu.hpp"'), '#include "core/view.hpp"\n')
swap("int fs_find(const char*){return 0;}", 'int fs_find(const char* s){return !strcmp(s,"shape")?0:-1;}')
code += fn(catalog, "void wd_write(FILE*") + fn(catalog, "void wd_write_both(FILE*") + \
    part(editor, "CcSnap g_cc_cmp_keep;", "uint32_t g_cc_rng") + \
    part(editor, "struct CcSlot {", "std::filesystem::path cc_slot_file(int n,") + \
    part(editor, "struct CcPadHit {", "// \"RB+RIGHT\"") + \
    part(editor, "inline std::string su_look_title(", "struct Ui3Try {") + r"""
constexpr int P_WHO=-30,P_SAVED=-5;
bool g_npc_browse=false,g_ui3_more=false;
int g_ui3_slot_more=0,g_ui3_try=0;
struct {bool on=false;}g_su_surp;
bool tb_busy(){return false;}
bool wd_usable(const wd::Piece&){return true;}
bool wd_extra_usable(uint32_t){return false;}
bool su_look_busy(bool){return false;}
// Synthetic verified donor. All other donors must fail, including unknown places.
bool fc_checked(const facecopy::Face& f){return f.on() && f.model==42 && f.pieces.size()==1 && f.pieces[0].h==91;}
bool same_h(Ped a,Ped b){return bs_same(a,b);}
Ped liveCopy{3,4};
uintptr_t cc_doll_ptr(){return g_doll.st==CcDoll::On?g_doll.ptr:0;}
bool cc_doll_unseen(){return g_doll.veiled;}
bool gt_ped_live(uintptr_t p){return p==g_doll.ptr;}
Ped entity_guid(uintptr_t p){assert(p==g_doll.ptr);return liveCopy;}
""" + fn(editor, "uintptr_t cc_pose_target()\n{") + r"""
std::string fc_why_not_here(){return {};}
namespace sharing {
int calls=0;
bool allow=true;
bool beforeLoad(){++calls;assert(!g_cc.cmp && g_fs_v[0]==.2f);return allow;}
bool backup(const std::filesystem::path&,uint32_t){return true;}
}
void cc_slots_page(){}
void cc_slots_scan(){} void cc_start_name(int){} void street_note(){} void tb_after_slot_save(int){}
constexpr int SU_STRIP_N=8;
void cc_cam_zoom(float){} void cc_cam_turn(float,float){} void cc_view_touched(){} void cc_cam_view(int){}
int cc_page_of(int){return P_PEOPLE;}
#include "core/panel.hpp"
struct {float s=1;}g_ccw;
int su_card_line_h(){assert(false);return 0;}
int su_help_h(const std::string&){return 90;}  // wrapped copy, no DirectWrite
""" + part(editor, 'int cc_px(float v) {', '\n') + '\n' + part(shop, 'inline bool su_is_tile(', '// Panel thread only.') + \
    fn(editor, "void cc_slot_new(int want = 0)") + fn(tools,"bool cc_saved_page()\n{") + fn(tools,"bool cc_saved_ready()\n{") + r"""
#include "look_mix.inc"
namespace m=look_mix;
using namespace modmee::editor;
std::string bytes(const std::filesystem::path& p){
    std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});
}
void slot(int n,std::string name,const std::string& text){
    CcSlot s;s.n=n;s.custom=name;s.content=std::hash<std::string>{}(text);
    g_cc_slots.push_back(s);std::ofstream(cc_slot_file(n))<<text;
}
CcView view(){
    CcView v;v.who=sex;v.tab=1;
    m::sync();
    if(m::active())m::rows(v);else m::entry(v);
    assert(!v.rows.empty() && v.rows.size()<=43);
    for(int h:{720,1080}){
        g_ccw.s=modmee::panel::window_size(h);
        modmee::panel::Layout layout;
        layout.build(int(v.rows.size()),[&](int i){return cc_row_h(v.rows[i]);});
        for(int i=0;i<int(v.rows.size());++i){
            int top=layout.top(i),height=layout.extent(i);
            assert(height>0 && layout.hit(top)==i && layout.hit(top+height-1)==i);
            if(v.rows[i].act==A_LOOK_MIX)assert(height>=39 && !v.rows[i].shareable);
        }
    }
    return v;
}
int find(const CcView& v,int arg){
    for(int i=0;i<int(v.rows.size());++i)
        if(v.rows[i].act==A_LOOK_MIX && v.rows[i].arg==arg)return i;
    fprintf(stderr,"Missing %d: %s\n",arg,g_cc_note.c_str());abort();
}
void begin(){
    auto v=view();m::open(v.rows[find(v,m::Open)]);
    assert(m::active() && g_cc.page==P_SAVED && view().rows.size()==10);
}
CcEv click(int arg){
    auto v=view();CcEv e{editor_input::Press,find(v,arg),-1};assert(e.bind(v));return e;
}
void mouse(int arg){auto e=click(arg);assert(!m::input(view(),{e},true,{},false,false,false,false));}
void key(bool pad,char c){
    CcPadHit h;
    if(pad){h.a=c=='a';h.b=c=='b';h.dn=c=='d';h.up=c=='u';c=0;}
    assert(!m::input(view(),{},true,h,c=='u',c=='d',c=='a',c=='b'));
}
void choose(int part,int n){mouse(part);mouse(m::Source+n);}
void original(){
    assert(!g_cc.cmp && !m::preview && g_fs_v[0]==.2f && g_cc_size==1.04f && g_cc_skin==13);
    assert(g_wear.kinds.size()==2 && g_wear.kinds.at(38).front().h==0xeae86823u && g_wear.kinds.at(31).empty());
    assert(g_wear.tattoo_off.size()==1 && !g_wear.tattoo_off.front().h);
    assert(g_wear_alt.kinds.at(31).front().h==445 && g_cpy_from.part[0].name=="Start");
}
int main(){
    auto shirt=std::find_if(std::begin(wd::PIECES),std::end(wd::PIECES),[](const auto& p){return p.cat==0;});
    assert(shirt!=std::end(wd::PIECES));
    char line[100];snprintf(line,sizeof line,"wear 0 %08x:44e21c90\n",shirt->h);
    std::string a="# Modmee profile 2\nlook Somebody\nsize 1.20\nface shape 0.65\nskin -9\n# End Modmee profile 2\n";
    std::string b=std::string("size 1.16\nface shape -1\ncopyfrom clothes 0000000000000011 Evening\n")+line+
       "wear 38 384ff72e:44e21c90\nwearoff 38 a5cb7a04:44e21c90\nwearwas 0 00000abc:44e21c90\nxwear 31 00000077:00000000\n";
    for(auto who:{PERSCHAR_LUCIA,PERSCHAR_JASON}){
        sex=who==PERSCHAR_JASON?2:1;g_cc_who=g_game_open_who=g_who_played=g_doll.who=g_subj.real_who=g_subj.who=who;
        g_cfg={};g_ol={};g_ol.who=who;g_bc_want=-1;
        g_cc.open=g_subj.on=true;g_cc.page=P_SAVED;g_cc.sel=0;
        g_cc_undo.clear();g_cc_redo.clear();g_cc_redo.emplace_back().what="previous";
        g_cc_dirty=g_wd_changed_in_subj=false;sharing::calls=0;g_cc_slots.clear();
        g_fs_v[0]=.2f;g_cc_size=1.04f;g_cc_skin=13;g_wear={};g_wear_alt={};
        g_wear_alt.kinds[31]={{445,0}};g_wear.kinds[31]={};g_wear.kinds[38]={{0xeae86823u,WD_BASE}};g_wear.tattoo_off={{}};
        g_cpy_from.part[0].name="Start";
        slot(1,"Rose",a);slot(2,"Evening",b);slot(3,"Broken","# Modmee profile 2\nsize 1\n");
        slot(4,"Wrong","size 1\nwear 0 384ff72e:44e21c90\n");
        slot(5,"Empty","size 1\n");slot(6,"Unchecked","size 1\ncopyface 1 00000001:00000001:00000000\n");
        slot(7,"Invalid","size 1\nface shape nan\n");
        slot(8,"Missing","size 1\nwear 31 ffffffff:44e21c90\n");
        slot(9,"Same","size 1\nface shape 0.2\nwear 42 eae86823:44e21c90\ninkonly 38\n");
        slot(10,"Portrait","size 1\ncopyface 2a 0000005b:00000001:378ad10c\ncopyfacename Rowan\ncopyfacebefore jaw_width 0.3\n");
        for(int i=11;i<=40;++i)slot(i,"Other",b);
        std::ofstream("live.txt")<<"untouched";
        auto entry=view().rows.front();
        g_bs_on=true;m::open(entry);assert(!m::active());g_bs_on=false;
        g_subj.cross=true;m::open(entry);assert(!m::active());g_subj.cross=false;
        g_pe.on=true;m::open(entry);assert(!m::active());g_pe.on=false;
        whole_loading=true;m::open(entry);assert(!m::active());whole_loading=false;
        g_wear_cross=true;m::open(entry);assert(!m::active());g_wear_cross=false;
        original();
        begin();choose(Face,9);choose(Cosmetics,9);mouse(m::Try);
        assert(m::preview && !view().rows[4].on && !view().rows[5].on);
        for(int type:{editor_input::Save,editor_input::ResetAll,editor_input::Undo,editor_input::Surprise}){
            m::input(view(),{CcEv{type}},true,{},false,false,false,false);
            assert(m::preview && g_cc_undo.empty() && !g_cc_dirty);
        }
        mouse(m::Cancel);original();
        for(bool pad:{false,true}){
            begin();key(pad,'a');assert(view().rows.size()==43);
            key(pad,'d');key(pad,'a');key(pad,'d');key(pad,'a');
            key(pad,'d');key(pad,'d');key(pad,'a');
            assert(view().rows[1].value=="1  Rose" && view().rows[2].value=="2  Evening");
            original();for(int i=0;i<4;++i)key(pad,'d');key(pad,'a');
            assert(m::preview && g_cc.cmp && g_fs_v[0]==.65f && g_wear.kinds.at(0).front().h==shirt->h);
            assert(g_wear.tattoo_off.size()==1 && !g_wear.tattoo_off[0].h && g_cc_skin==13);
            assert(!cc_save_to("live.txt",false) && !cc_save_to(cc_slot_file(1),true));
            key(pad,'b');original();assert(!m::active());
        }
        begin();choose(Hair,8);assert(m::draft.choosing==Hair && !g_cc_note.empty());
        key(true,'b');mouse(Face);
        for(int i:{3,5,6,7}){mouse(m::Source+i);assert(m::draft.choosing==Face && !g_cc_note.empty());}
        slotsave::pending=1;mouse(m::Source+1);assert(m::draft.choosing==Face);slotsave::pending=0;
        auto old=click(m::Source+1);
        mouse(m::Source+1);mouse(Clothes);assert(!old.matches_row(view()));
        mouse(m::Source+4);assert(m::draft.choosing==Clothes);
        mouse(m::Source+2);mouse(m::Reset);mouse(m::Try);original();assert(!m::preview);
        choose(Face,1);choose(Clothes,2);
        std::ofstream(cc_slot_file(2))<<a;mouse(m::Try);original();assert(!g_cc_note.empty());
        std::ofstream(cc_slot_file(2))<<b;mouse(m::Try);assert(m::preview);
        std::filesystem::remove(cc_slot_file(1));mouse(m::Keep);original();assert(!sharing::calls);
        std::ofstream(cc_slot_file(1))<<a;
        sharing::allow=false;mouse(m::Try);mouse(m::Keep);original();sharing::allow=true;
        mouse(m::Try);mouse(m::Edit);original();assert(m::active());
        mouse(m::Try);mouse(Clothes);original();mouse(m::Source);
        assert(!m::draft.from[Clothes].n && m::draft.from[Face].n==1);
        mouse(m::Try);mouse(m::Cancel);original();assert(!m::active());
        begin();choose(Face,10);choose(Cosmetics,2);mouse(m::Try);
        assert(g_wear.face.on() && g_wear.face.name=="Rowan" && g_wear.face.before.size()==1);
        assert(g_wear.tattoo_off.size()==1 && g_wear.tattoo_off.front().h==0xa5cb7a04u);
        auto staleKeep=click(m::Keep);const int backups=sharing::calls;
        mouse(m::Cancel);original();assert(!g_wear.face.on());
        begin();choose(Face,1);mouse(m::Try);
        assert(!staleKeep.matches_row(view()));
        m::input(view(),{staleKeep},true,{},false,false,false,false);
        assert(m::preview && sharing::calls==backups);
        mouse(m::Cancel);original();
        for(int i=0;i<9;++i){
            begin();choose(Face,1);choose(Clothes,2);mouse(m::Try);assert(m::preview);
            if(i==0){cc_cmp(false);g_cc.open=false;}
            if(i==1)++g_load_over_gen;
            if(i==2)g_who_played=who==PERSCHAR_JASON?PERSCHAR_LUCIA:PERSCHAR_JASON;
            if(i==3)g_cc.page=P_PEOPLE;
            if(i==4)++g_subj.ptr;
            if(i==5)++g_subj.since; // same address, new preview
            if(i==6)++liveCopy.hi;  // replaced pool slot
            if(i==7)++me.hi;
            if(i==8){++g_doll.h.hi;++g_subj.h.hi;++liveCopy.hi;} // new matching pair
            m::sync();original();assert(!m::active());
            assert(m::drain);m::drain=false;
            me={1,2};liveCopy=g_subj.h=g_doll.h={3,4};
            g_who_played=who;g_subj.ptr=g_doll.ptr;g_cc.open=true;g_cc.page=P_SAVED;
        }
        assert(g_cc_undo.empty() && g_cc_redo.size()==1 && g_cc_redo.back().what=="previous");
        assert(!g_cc_dirty && !g_wd_changed_in_subj && bytes("live.txt")=="untouched");
        su_mark_outfit(g_wear);
        assert(g_style_pick.current(who) && g_style_pick.includes(31));
        g_cc.page=P_WHO;begin();choose(Face,1);choose(Clothes,2);choose(Cosmetics,2);mouse(m::Try);
        auto v=view();assert(v.rows.size()==8 && v.rows[4].value=="1  Rose");
        assert(v.rows[4].on && v.rows[5].on && v.rows[6].on);
        assert(!g_cc_dirty && g_cc.cmp && g_cc_undo.empty());
        mouse(m::Keep);
        assert(!m::active() && !g_cc.cmp && g_cc_dirty && g_cc_undo.size()==1 && g_cc_redo.empty());
        assert(g_cc_undo.back().entire && g_cc_undo.back().what=="Mixed look" && sharing::calls==2);
        assert(g_style_pick.current(who) && g_style_pick.includes(31) && g_style_pick.includes(38));
        auto mixed=[&]{
            assert(g_wear.kinds.at(31).empty());
            assert(g_cc_skin==13 && g_cc_size==1.04f && g_fs_v[0]==.65f && g_cpy_from.part[0].name=="Evening");
            assert(g_wear_alt.kinds.at(31).front().h==445 && !g_wear.was.count(0));
            assert(g_wear.kinds.at(0).front().h==shirt->h && g_wear.kinds.at(38).front().h==0x384ff72eu);
            assert(g_wear.tattoo_off.size()==1 && g_wear.tattoo_off.front().h==0xa5cb7a04u);
        };
        mixed();cc_undo(false);original();cc_undo(true);mixed();
        assert(m::focus_save);
        cc_slot_new();assert(g_cc_note.starts_with("All 40 places"));
        std::filesystem::remove(cc_slot_file(40));cc_slot_new();
        modmee::Document out;assert(out.read(fopen(cc_slot_file(40).c_str(),"rb"),WD_N));
        g_wear={};g_wear_alt={};std::string ignored;cc_apply_profile(out,&ignored);mixed();
        assert(bytes(cc_slot_file(1))==a && bytes(cc_slot_file(2))==b && bytes("live.txt")=="untouched");
        printf("PASS %s: 40 slots, mouse/keys/pad, preview, cancellation, stale input, switches, one undo/redo, tattoo round trip\n",sex==1?"Lucia":"Jason");
    }
}
"""
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/"mix"
    subprocess.run(["clang++", "-std=c++20", "-O0", "-I"+str(src), "-x", "c++", "-", "-o", str(exe)],
                   input=code, text=True, check=True)
    subprocess.run([exe], cwd=tmp, check=True)
