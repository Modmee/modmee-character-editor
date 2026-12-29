"""The wardrobe transaction, selection and page fragments used by body_lab."""
def wardrobe(src, part):
    wear=(src/'wear_ui.inc').read_text()
    def cut(a,b):
        i=wear.index(a)
        return wear[i:wear.index(b,i)]
    regular=(src/'look_mix.inc').read_text().split('bool regular()')[1].split('void focus(')[0]
    head=r'''
struct WearSet { int item=0, kinds=0, was=0, base=0, face=0, tattoo_off=0; } worn;
using Item=int;
bool cc_file_blocked=false,g_wd_bake_saved=false,g_wd_changed_in_subj=false;
bool tb_busy();
void tb_stop(const char*){}
void cc_touch();
int cancelled=0;
void wd_cancel_preview(const std::vector<Item>& = {}, int = -1){++cancelled;}
WearSet& wd_cur(){return worn;}
unsigned g_wd_gen=1;
struct OutfitPick{unsigned revision=0;}g_outfit_pick,g_style_pick;
struct {OutfitPick outfit,style;bool outfitOn=false,styleOn=false;}g_sup_picks;
''' + part('#include "wardrobe_preview.hpp"','// Both the wardrobe and autosave') + \
    part('void su_prev_back(const char* why)\n{','// A load may replace') + \
    cut('bool wd_played_copy(const CcDoll& d)\n{','// A shop entry can fit') + \
    'namespace look_mix {bool drain=false;bool regular()'+regular+'}\n'
    code=r'''
enum {P_PELOOK=-40,A_WD_CLOTHES_FILTER=101,A_WD_PIECE,A_WD_OWN,A_WD_DEFAULT,A_WD_NONE};
bool cc_people_edit(){return false;}
bool g_su_reselect=false,g_wd_wear_any=false,g_wd_keep_search=false;
int g_clothcolour=0;
void lk_write(const char*,bool value){g_wd_wear_any=value;}
void load_cfg(bool){}
namespace finder_ui{int quietPage=0,quietRow=-1;}
''' + cut('void wd_clothes_filter_row(', 'bool wd_hidden_fit(') + part('void su_open_on_worn(', '#include "keys_kept.inc"') + r'''
CcView page(bool warning=false){
    CcView v;
    v.who=g_cc_who;v.view_session=1;v.tab=g_cc.page==P_BODY?1:2;
''' + part('    {\n        static int was = -1, was_page = 1;', '    char b[96];') + \
    part('    body_lab::sync();\n    const bool returningToClothes=', '    const int look') + r'''
    if(g_cc.page==P_WD-3){
        const int page=3;
        std::vector<int> kinds{0,4,13};
''' + cut('    int& sel = g_wd_sel[page];','    v.keys = "Type to search') + r'''
        cc_row(v,2,"Clothes");
        if(warning)cc_row(v,4,"Index warning");
        cc_row(v,0,"Defaults",A_WD_DEFAULT);
''' + cut('    if (page == 3){\n        wd_clothes_filter_row(v);','    const bool wheel') + r'''
        cc_row(v,3,g_cc.search);
        cc_row(v,6,"First result",A_WD_PIECE,88);
        cc_row(v,6,"Worn",A_WD_PIECE,44,"",true);
    }else lab::entry(v);
''' + part('    if(returningToClothes){\n        g_wd_keep_search=false;', '    if (material_rgb::garmentActive())') + \
    part('    if(finder_ui::quietPage!=g_cc.page', '#ifdef MODMEE_LOCAL_GARMENTS') + r'''
    return v;
}
void backKey(){
    bool bk=true,g_ui3_more=false;
    auto cc_publish=[](){};
''' + part('        if(bk && body_lab::fromClothes()', '        if (bk && tb_esc()') + r'''
    assert(false);
}
void roundtrip(){
    int n=0;
    for(bool any:{false,true})for(bool filtered:{false,true})for(bool warning:{false,true})for(bool key:{false,true}){
        g_cc.page=P_WD-3;g_wd_sel[3]=13;
        page();
        wd_clothes_filter_press(any);
        std::string query=filtered?"jack":"";
        g_cc.search=query;
        auto v=page(warning);
        int pos=warning?4:3;
        assert(v.rows[pos].act==lab::Enter && v.rows[pos-1].act==A_WD_CLOTHES_FILTER);
        assert(v.rows[pos-1].value==(any?"01":"10"));
        // Begin a real rack session, with a simulated garment and native cancellation.
        worn.item=44;
        assert(g_sup.transition({SuPrev::Command::Focus,su_owner(),g_cc.page,88,pos+2,g_now,true,false,false,true})==SuPrev::Effect::Begin);
        const auto old=cancelled;
        g_sup.preview(worn,{},false,false);worn.item=88;
        g_cc.sel=pos;lab::open(v.rows[pos],-1);
        assert(!su_tryon_on() && worn.item==44 && cancelled==old+1 && lab::fromClothes());
        auto b=page();
        assert(g_cc.search.empty() && b.rows.front().act==lab::Return);
        begin();send({}, {},6);assert(!lab::active() && lab::fromClothes());
        g_wd_sel[3]=0;
        if(key){g_cc.page=P_FACE;backKey();}else lab::open(b.rows.front(),-1);
        g_su_reselect=key;
        auto restored=page(!warning);
        assert(g_cc.page==P_WD-3 && g_wd_sel[3]==13 && g_cc.search==query && g_wd_wear_any==any);
        assert(restored.sel==g_cc.sel && restored.sel!=pos && restored.rows.at(restored.sel).act==lab::Enter);
        assert(finder_ui::quietRow==g_cc.sel && !g_su_reselect && !g_wd_keep_search);
        assert(!lab::fromClothes() && !su_tryon_on() && worn.item==44);
        g_cc.sel=int(restored.rows.size())-2;assert(page(!warning).rows[g_cc.sel].act==A_WD_PIECE && finder_ui::quietRow<0);
        ++n;
    }
    for(int change=0;change<6;++change){
        g_cc.page=P_WD-3;g_cc.search="old";g_cc.sel=3;auto v=page();
        lab::open(v.rows.at(3),-1);page();assert(lab::fromClothes());
        if(change%2)lab::wardrobe();
        const auto who=g_cc_who;
        if(change<2)g_cc_who=g_who_played=who==1?2:1;
        else if(change<4)++g_subj.since;
        else g_cc.open=false;
        g_wd_sel[3]=4;
        lab::sync();
        assert(!lab::back.owner.who && !lab::restoreClothes() && g_cc.search.empty() && g_wd_sel[3]==4);
        g_cc_who=g_who_played=who;g_cc.open=true;
    }
    g_cc.page=P_BODY;page();g_cc_undo.clear();g_cc_dirty=false;
    printf("PASS %d Clothes returns: filter, search, index shift, real preview cancel, shortcut, Back and 6 stale handoffs\n",n);
}
'''
    return head,code
