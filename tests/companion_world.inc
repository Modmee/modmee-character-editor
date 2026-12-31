// Synthetic pool, real mirror, identity filter, fit dispatch and pose callback.
#include <atomic>
#include <filesystem>
#include <fstream>
#include <memory>
#include <unordered_set>
#include <unordered_map>
#include <vector>
#include "core/document.hpp"
constexpr uint32_t PERSCHAR_LUCIA=10,PERSCHAR_JASON=11,WD_N=40;
constexpr float CC_MIN_CTL=-.5f,CC_MAX_CTL=1.5f;
uint32_t g_load_over_gen=1,g_character_revision[2]{},g_who_played=10;
std::filesystem::path cc_char_file_of(unsigned who){return who==10?"L.txt":"J.txt";}
FILE* _wfopen(const char* name,const wchar_t*){return fopen(name,"rb");}
bool cc_saving_of(uint32_t){return false;}  // (tests/save_beside.py has the file written beside the game)
void cc_save_settle(const std::filesystem::path* =nullptr){}
struct {template<class F>bool give(F){return false;}} g_disk;
#include "profile_mirror.inc"
bool alternate=false;
using Handle=vise::NativeHandle;
unsigned state[]={3,5,7};
bool duplicate=false,spawned=true,stale=false,excluded=false,swapping=false,saving=false;
bool g_load_screen=false,g_hl_transition=false,g_game_cut=false,g_wear_cross=false;
bool g_story_editor_hide=false,g_gt_test=false,g_story_manual=false,g_gt_on=true;
int g_gt_pend=-1;
uint64_t g_lucia_model=101,CC_DOLL_JASON=200;
uintptr_t g_doll_leaving=0,g_tw_ptr=0;
std::unordered_set<uintptr_t> g_editor_peds;
struct {bool on=false;} g_pe;
struct {bool open=false;} g_cc;
struct RawPool {uintptr_t storage=1,slots=uintptr_t(state);unsigned capacity=3,stride=1,mask=1;};
bool bs_same(Handle a,Handle b){return a.lo==b.lo&&a.hi==b.hi;}
Handle entity_guid(uintptr_t p){return {p,state[p-1]};}
bool exists(Handle h){return h.hi==state[h.lo-1];}
bool gt_ped_live(uintptr_t p){return p==player_ptr() || spawned;}
uint32_t gt_who_of(uintptr_t p){return p+9;}
bool story_model(uint32_t who,uintptr_t p){return who==gt_who_of(p);}
struct LeadScan{
    static constexpr uint64_t lucia=100;
    static bool readPool(uintptr_t& addr,RawPool& raw){addr=42;raw={};return true;}
    static uint64_t modelAt(uintptr_t p){return p==2?200:(alternate?101:100);}
    bool ready=true;
    std::vector<std::pair<uintptr_t,Handle>> find(uint64_t model,Handle)const{
        if(!spawned)return {};
        auto p=uintptr_t(2-played);auto h=entity_guid(p);
        if(modelAt(p)!=model)return {};
        if(stale)h.hi^=2;
        return {{p,h}};
    }
}g_lead_scan;
template<class Visit>void visit_ped_pool(Visit visit){
    for(uintptr_t p=1;p<=2;++p)visit(RawPool{},p-1,state[p-1],p,LeadScan::modelAt(p));
    if(duplicate)visit(RawPool{},2,7,3,alternate?100:LeadScan::modelAt(2-played));
}
bool shower_active(uint32_t){return false;}
bool wd_at_work(){return false;}
uintptr_t cc_doll_ptr(){return g_subj.on?g_subj.ptr:0;}
bool wself_standin(uintptr_t,Handle){return excluded;}
bool pg_listed(uintptr_t){return false;}
bool bs_is_body(Handle){return false;}
bool who_fresh(){return true;}
bool story_saving(){return saving;}
bool bs_game_switching(){return swapping;}
uintptr_t real_player_ptr(){return player_ptr();}
Handle real_player_ped(){return entity_guid(player_ptr());}
constexpr int PP_BOUNCE=0;
struct {std::atomic<bool> off{false};}g_pose_stops[1];
#include "companion_fit.inc"
void save(unsigned i,std::string row){
    std::ofstream f(cc_char_file_of(10+i));
    f<<"# Modmee profile 2\nsize 1\nc 100 0.77\n"<<row<<"# End Modmee profile 2\n";
    ++g_character_revision[i];
}
void world(){
    std::string row[2];
    for(int i:{0,1}){
        row[i]="finish1";
        for(auto v:settings[i].v)row[i]+=" "+std::to_string(v);
        row[i]+="\n";
        save(i,row[i]);
        const auto& m=cc_mirror(10+i);
        assert(m.validFinish && m.proportions==settings[i] && m.values.at(256)==.77f);
        fresh(i);
    }
    auto frame=[](){
        g_now+=.02;g_who_played=10+played;g_finish=settings[played];g_finish_allowed=true;cf_world_tick();
        pose(0);pose(1);pose(2);
    };
    for(int i:{0,1}){
        played=i;int j=1-i;
        frame();assert(!check(0)&&!check(1));
        // #184: manual garment adjustments can exist without a finish1 row.
        const int waist=st_bone_id("gm_l01_c_spine0_cb");
        const auto y=[&]{return buf[j].local[waist][5];};
        const std::string manual="c fc1aaed3 1.5\nc 9ffec641 1.5\nc 860a629a 1.5\nc 3f088cd7 -0.5\nc 6c83d62b -0.5\nfit waist 1.0\n";
        save(j,manual);fresh(j);frame();
        const auto& mirror=cc_mirror(10+j);
        assert(mirror.values.at(0xfc1aaed3)==1.5f && mirror.values.at(0x9ffec641)==1.5f &&
               mirror.values.at(0x860a629a)==1.5f && mirror.values.at(0x3f088cd7)==-.5f &&
               mirror.values.at(0x6c83d62b)==-.5f);
        assert(near(y(),.17f) && !check(i) && g_cf_v[1]==0);
        for(int k=0;k<20;++k){frame();assert(near(y(),.17f));}
        duplicate=true;fresh(j);frame();assert(near(y(),.16f));
        duplicate=false;frame();assert(near(y(),.17f));
        save(j,"fit waist 99\nfit waist nan\nfit unknown 1\n");frame();assert(near(y(),.26f));
        save(j,"fit waist -999\n");frame();assert(near(y(),.10f));
        save(j,"fit waist inf\nfit arms 1\nfit shoulderw 1\n");frame();assert(near(y(),.16f));
        save(j,"finish1 0\n"+manual);fresh(j);frame();assert(near(y(),.16f));
        save(j,row[j]+manual);frame();
        assert(near(y(),.17f+settings[j].offset("gm_l01_c_spine0_cb",1)));
        save(j,row[j]);frame();assert(!check(0)&&!check(1));
        puts("PASS #184 mirror: five controls read, manual + automatic garment offsets, clamp, duplicate, malformed, clear");
        for(auto bad:{&saving,&swapping,&g_game_cut,&g_load_screen,&g_load_now,&g_hl_transition,
                      &g_bs_on,&g_pe.on,&g_wear_cross,&g_subj.cross}){
            *bad=true;fresh(0);fresh(1);frame();assert(check(0)==11&&check(1)==11);
            *bad=false;frame();assert(!check(0)&&!check(1));
        }
        for(auto bad:{&duplicate,&stale,&excluded,&g_story_editor_hide,&g_gt_test,&g_story_manual}){
            *bad=true;fresh(j);frame();assert(!check(i)&&check(j)==11);
            *bad=false;frame();assert(!check(j));
        }
        fresh(j);state[j]+=2;pose(j);assert(check(j)==11);
        spawned=false;frame();assert(check(j)==11);
        spawned=true;frame();assert(!check(j));
        for(std::string broken:{std::string("finish1 0\n"),row[j]+row[j]}){
            save(j,broken);fresh(j);frame();assert(check(j)==11);
        }
        save(j,row[j]);frame();assert(!check(j));
        save(j,"");frame();assert(check(j)==11);
        save(j,row[j]);frame();assert(!check(j));
        ++g_load_over_gen;fresh(0);fresh(1);frame();assert(!check(0)&&!check(1));
        for(int n=0;n<20;++n){
            // A different garment/armour slot appears, then disappears.
            fresh(j);int coat=st_bone_id("gm_u01_c_pelvis_lb");
            buf[j].map[coat]=(n&1)?-1:coat;g_now+=1.1;frame();
            assert((buf[j].local[coat][5]==.16f)==bool((n&1)||!settings[j].v[finish::Fit]));
            assert(buf[j].local[st_bone_id("bm_l_butt")][9]==settings[j].v[finish::HipL]*.01f);
            assert(buf[j].local[254][9]==1&&buf[j].local[255][9]==1);
        }
        fresh(j);g_now+=2;frame();
    }
    alternate=true;played=1;fresh(0);frame();assert(!check(0));
    duplicate=true;fresh(0);frame();assert(check(0)==11);
    alternate=duplicate=false;
    for(int i:{0,1}){
        // The preview of the other lead has its own pool identity and track.
        played=1-i;g_cc.open=g_subj.on=g_subj.tick=true;g_subj.ptr=i+1;
        g_who_played=g_subj.who=10+i;g_subj.h=entity_guid(i+1);
        g_finish_allowed=true;g_finish=settings[i];
        fresh(played);fresh(i);cf_world_tick();pose(i);pose(played);
        assert(!check(i)&&check(played)==11);
        const int calf=st_bone_id("bm_l_calf");
        assert(!cf_missing(i+1));
        fresh(i);buf[i].map[calf]=-1;pose(i);cf_world_tick();pose(i);
        assert(cf_missing(i+1)==(1u<<finish::CalfL));
        fresh(i);pose(i);cf_world_tick();pose(i);
        assert(!cf_missing(i+1) && !check(i));
        state[i]+=2;fresh(i);pose(i);assert(check(i)==11);
        cf_world_tick();pose(i);assert(check(i)==11);
        g_subj.h=entity_guid(i+1);cf_world_tick();pose(i);assert(!check(i));
        g_subj.who=10+played;fresh(i);cf_world_tick();pose(i);assert(check(i)==11);
        g_subj={};g_cc.open=false;
    }
    puts("PASS alternate Lucia, duplicate stock model, preview routing and recycled handles on both leads");
    for(int n=0;n<256;++n)assert(buf[2].local[n][9]==1 && buf[2].local[n][5]==.16f);
    puts("PASS real two-profile projection and actor routing, duplicate/recycled/excluded actors, 20 transition guards, malformed/default records, 40 garment slot changes");
}
