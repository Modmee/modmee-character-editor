"""Exercise the production fit path with two synthetic story rigs. No game assets needed."""
from pathlib import Path
import subprocess, sys, tempfile
here=Path(__file__).resolve().parent
src=(Path(sys.argv[1]) if len(sys.argv)>1 else here.parent)/'source/src'
def part(file,start,end):
    text=(src/file).read_text()
    a=text.index(start)
    return text[a:text.index(end,a)]
code=r'''
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <immintrin.h>
#include "core/body_finish.hpp"
bool g_bs_on=false,g_load_now=false;
struct {bool on=true,cross=false;} g_subj;
struct {bool fit_holds=true;} g_cfg;
uintptr_t player=1;
uintptr_t player_ptr(){return player;}
double g_now=10;
void logf(const char*,...){}
bool safe_read(uintptr_t p,void* x,size_t n){memcpy(x,(void*)p,n);return true;}
template<class T>bool rd(uintptr_t p,T& x){return safe_read(p,&x,sizeof x);}
''' + part('sculpt.inc','bool pose_base(', 'void fs_adjust(') + part('posehook.inc','inline void st_qrot','constexpr uint64_t ST_HOOK_MAGIC') + r'''
constexpr int N=256;
struct Buffer {float local[N][12],root[12],world[N][12];int16_t map[N];} pool[3];
struct Skel {uintptr_t ptr; char pad[0x1d4-sizeof(uintptr_t)];int count=N,n=N;} sk[2];
struct StSkel {uintptr_t obj;int n=N,count=N,n0=N;
    uintptr_t slot_tab(){return ((Skel*)obj)->ptr+(2*N+1)*48;}};
bool st_open(uintptr_t p,StSkel& s){s.obj=uintptr_t(&sk[p-1]);return true;}
int parent[N];
const char* names[N];
int st_bone_id(const char* name){
    for(int i=0;i<N;i++)if(names[i]&&!strcmp(names[i],name))return i;
    return -1;
}
bool alias=false;
int un_bone_idx(uintptr_t,int n){return alias && n==5?4:n;}
int fs_parent(const StSkel&,int i){return parent[i];}
Buffer& pose(){return *(Buffer*)sk[player-1].ptr;}
float* local(int i){return pose().local[pose().map[i]];}
float* world(int i){return pose().world[pose().map[i]];}
// Stand-in only for the engine's ordinary forward kinematics. No editor offsets.
void update(uintptr_t p){
    assert(p==uintptr_t(&sk[player-1]));
    for(int i=0;i<N;++i)if(names[i] && pose().map[i]>=0){
        const auto a=local(i);
        auto o=world(i);
        if(parent[i]<0){memcpy(o,a,48);continue;}
        const auto b=world(parent[i]);
        o[0]=b[3]*a[0]+b[0]*a[3]+b[1]*a[2]-b[2]*a[1];
        o[1]=b[3]*a[1]+b[1]*a[3]+b[2]*a[0]-b[0]*a[2];
        o[2]=b[3]*a[2]+b[2]*a[3]+b[0]*a[1]-b[1]*a[0];
        o[3]=b[3]*a[3]-b[0]*a[0]-b[1]*a[1]-b[2]*a[2];
        float t[3];
        for(int k=0;k<3;k++){t[k]=a[k+4]*b[k+8];o[k+8]=a[k+8]*b[k+8];}
        st_qrot(b,t,o+4);
        for(int k=0;k<3;k++)o[k+4]+=b[k+4];
    }
}
struct Site{uintptr_t rva;} S_SKEL_UPDATE{uintptr_t(update)},S_BONE_ID_TO_IDX{};
uintptr_t g_base=0;
bool site_ok(Site){return true;}
std::string st_hook_install(){return {};}
void st_hook_attach(){}
void Sleep(int){}
#include "npc_effects.hpp"
struct JgEnt{int slot=-1,pslot=-1,grp=0,side=0;};
struct JgSet{uintptr_t skel=0;int slots=0,n=0;float amt[2]{};int64_t last=0;JgEnt e[4];};
std::string g_jg_bone[2][2];
void jg_solve(JgSet*,uintptr_t,float (*)[3],uintptr_t){abort();}
void jg_tune(JgSet*,const float*,float&,float&){abort();}
std::atomic<JgSet*> g_jg_live{};
float g_jg_out[4][3]{},g_jg_v[2]{};
bool jg_active(int){return false;}
bool jg_any(){return false;}
#include "fit.inc"
uintptr_t obj(){return uintptr_t(&sk[player-1]);}
void add(int i,const char* name,int p,float x=0,float y=0,float z=0,float angle=0){
    names[i]=name;parent[i]=p;
    auto v=local(i);v[2]=sinf(angle*.5f);v[3]=cosf(angle*.5f);
    v[4]=x;v[5]=y;v[6]=z;v[8]=v[9]=v[10]=1;
}
void setup(int lead,int side,float size,float bend){
    player=lead+1;
    sk[lead].ptr=uintptr_t(&pool[lead]);pose()={};
    for(int i=0;i<N;i++){pose().map[i]=(i+lead*31)%N;names[i]=nullptr;}
    add(0,"skel_root",-1,.1f,.2f,.1f,.33f);
    for(int k=8;k<=10;k++)local(0)[k]=size;
    for(int r:{0,1}){
        int j=1+10*r;
        add(j,r?"skel_r_clavicle":"skel_l_clavicle",0,r?-.11f:.11f,0,0,r?3.14f:0);
        add(j+1,r?"skel_r_upperarm":"skel_l_upperarm",j,.12f,0,0,.35f);
        add(j+2,r?"skel_r_forearm":"skel_l_forearm",j+1,lead?.31f:.28f,0,0,bend);
        add(j+3,r?"skel_r_hand":"skel_l_hand",j+2,lead?.259f:.263f);
        add(j+4,r?"rb_r_wrist01":"rb_l_wrist01",j+2,.224f,.001f);
        add(j+5,r?"mh_r_wrist":"mh_l_wrist",j+2,.259f);
        add(j+6,r?"mh_r_bracelet01":"mh_l_bracelet01",j+4,.035f,.006f);
        add(j+7,r?"watch_r_wrist":"watch_l_wrist",j+4,.021f,-.002f);
        add(j+8,r?"ph_r_hand":"ph_l_hand",j+3,.035f);
        add(j+9,r?"skel_r_finger31":"skel_l_finger31",j+3,.06f);
    }
    add(21,"watch_root",0);add(22,"watch_case",21,0,-.024f);add(23,"watch_strap_top",21,0,0,.032f);
    add(24,"bm_stomach",0);add(25,"bm_l_calf",0);add(26,"gm_l01_l_calf01_cb",0,0,.16f);
    add(27,"gm_l01_l_calf01_cf",0,0,.12f);
    add(28,"bm_r_thigh",0);add(29,"mh_necklace_neck",0,.01f,.04f,.38f);
    update(obj());
    const auto m=world(8+side*10),root=world(0);
    float t[3],q[4]={0,0,-root[2],root[3]};
    for(int k=0;k<3;k++)t[k]=(m[4+k]-root[4+k])/size;
    st_qrot(q,t,local(21)+4);
    local(21)[2]=q[3]*m[2]+q[2]*m[3];local(21)[3]=q[3]*m[3]-q[2]*m[2];
    update(obj());
}
float gap(int a,int b,const Buffer& old){
    float sum=0;
    for(int k=4;k<7;k++){
        float x=(world(a)[k]-world(b)[k])-(old.world[old.map[a]][k]-old.world[old.map[b]][k]);
        sum+=x*x;
    }
    return 1000*sqrtf(sum);
}
void edit(float width,float length){
    g_now+=.04;g_cf_v[6]=width;g_cf_v[7]=length;g_cf_dirty=true;
    cf_tick();cf_pose(obj());
}
bool current(const CfIdentity& k){return k.actor==player;}
int failures=0;
void test(int lead){
    float watch=0,bracelet=0,ring=0;
    for(int side:{0,1})for(float scale:{.95f,1.f,1.25f})for(float bend:{0.f,1.23f,-.71f})
    for(auto [w,l]:{std::pair{6.f,0.f},std::pair{0.f,8.f},std::pair{6.f,8.f}}){
        cf_fault();setup(lead,side,scale,bend);
        int hand=4+10*side;
        Buffer before=pose();
        edit(w,l);
        assert(gap(hand,0,before)>10);
        auto check=[&]{
            for(int k:{21,22,23})watch=std::max(watch,gap(k,hand,before));
            for(int h:{4,14}){
                for(int k:{h+1,h+2,h+3,h+4})bracelet=std::max(bracelet,gap(k,h,before));
                for(int k:{h+5,h+6})ring=std::max(ring,gap(k,h,before));
            }
            assert(!gap(29,0,before));
        };
        check();
        auto held=pose();for(int i=0;i<15;i++)cf_pose(obj());
        assert(!memcmp(&pose(),&held,sizeof held));
        pool[2]=pose();sk[lead].ptr=uintptr_t(&pool[2]);
        edit(3,4);check();edit(w,l);check();
        edit(0,0);
        for(int i=0;i<=29;i++)assert(gap(i,0,before)<.001f);
        // Gameplay has its own track. A stale identity and another skeleton cannot receive this edit.
        CfIdentity key{player};key.owner=lead;key.current=current;
        g_cf_v[6]=w;g_cf_v[7]=l;g_cf_dirty=true;cf_frame(key,{},{},false);
        cf_pose(uintptr_t(&sk[1-lead]));auto mine=obj();player=2-lead;cf_pose(mine);player=lead+1;
        assert(gap(hand,0,before)<.001f);
        cf_pose(obj());check();
        g_cf_v[6]=g_cf_v[7]=0;g_cf_dirty=true;cf_frame(key,{},{},false);cf_pose(obj());
        assert(gap(hand,0,before)<.001f);
    }
    printf("%s max drift mm: watch %.6f bracelet/wrist %.6f ring/prop %.6f\n",lead?"Jason":"Lucia",watch,bracelet,ring);
    failures+=watch>.001f || bracelet>.001f || ring>.001f;
}
void support(int lead){
    cf_fault();setup(lead,0,1,0);
    auto& b=pose();const auto slot=b.map[25];
    b.map[25]=-1;
    g_finish_allowed=true;g_finish.v[finish::CalfL]=125;g_finish.v[finish::ThighR]=80;
    edit(0,0);
    bool noPhantom=local(26)[5]==.16f;
    b.map[25]=slot;
    g_now+=1.2;cf_tick();cf_pose(obj());
    bool returned=local(25)[9]==1.25f;
    std::swap(b.map[25],b.map[220]);std::swap(b.local[b.map[25]],b.local[b.map[220]]);
    update(obj());auto old=b;cf_pose(obj());assert(!memcmp(&old,&b,sizeof b));
    g_now+=.05;cf_tick();cf_pose(obj());
    bool remap=local(25)[9]==1.25f;
    b.map[27]=b.map[26];
    g_finish.v[finish::ThighR]=110;edit(0,0);
    bool independent=fabs(local(28)[9]-1.1f)<1e-6;
    g_finish={};edit(0,0);
    bool reset=local(25)[9]==1 && local(28)[9]==1;
    printf("%s missing helper kept garment neutral %d, returned %d, remap %d, independent %d, reset %d\n",
        lead?"Jason":"Lucia",noPhantom,returned,remap,independent,reset);
    failures+=!(noPhantom&&returned&&remap&&independent&&reset);
}
void rangeReset(int lead) {
    int checks=0,lost=0;
    float error=0;
    for(int x=75;x<=135;++x)for(int fit:{0,35,100}){
        cf_fault();setup(lead,0,1,0);
        g_finish_allowed=true;
        g_finish.v[finish::Fit]=fit;
        g_finish.v[finish::CalfL]=x;
        g_finish.v[finish::ThighR]=210-x;
        edit(0,0);
        assert(fabs(local(25)[9]-x*.01f)<1e-6 && fabs(local(28)[10]-(210-x)*.01f)<1e-6);
        assert(fabs(local(26)[5]-(.16f+(x-100)*fit*.000003f))<1e-6);
        local(26)[4]=.003f; // new axial animation while radial output is held
        g_finish={};edit(0,0);
        assert(local(26)[4]==.003f && local(25)[9]==1 && local(28)[10]==1);
        float mm=1000.f*std::abs(local(26)[5]-.16f);
        error=std::max(mm,error);
        ++checks;lost+=mm>.001f;
    }
    printf("%s fit reset residue %d/%d, max %.6f mm\n",lead?"Jason":"Lucia",lost,checks,error);
    failures+=lost;
}
void reject(int lead){
    for(int bad=0;bad<7;bad++){
        cf_fault();setup(lead,0,1,.1f);
        if(bad==0){local(21)[6]-=1;update(obj());}  // parked
        if(bad==1)names[8]=nullptr;                // no marker for this wrist
        if(bad==2)memcpy(world(18),world(8),48);   // ambiguous
        if(bad==3)world(8)[0]=NAN;
        if(bad==4)world(0)[9]=0;
        if(bad==5)parent[8]=4;                   // different hierarchy
        if(bad==6)pose().map[222]=pose().map[21]; // aliased watch slot
        auto old=pose();
        edit(5,6);
        assert(!memcmp(local(21),old.local[old.map[21]],48));
        assert(!memcmp(local(22),old.local[old.map[22]],48));
    }
    cf_fault();setup(lead,0,1,0);
    for(int bad=0;bad<3;bad++){
        setup(lead,0,1,0);
        alias=bad==0;
        if(bad==1)local(14)[4]=NAN;
        if(bad==2)local(2)[4]=0;
        auto before=pose();edit(6,8);
        assert(!memcmp(&before,&pose(),sizeof before));
        cf_fault();alias=false;
    }
    setup(lead,0,1,0);
    names[14]=nullptr;
    auto unsupported=pose();edit(5,8);
    assert(!memcmp(&unsupported,&pose(),sizeof unsupported));
    cf_fault();setup(lead,1,1,1);
    parent[5]=4;parent[6]=4;update(obj());  // both already under the hand
    auto orig=pose();edit(5,8);
    assert(!memcmp(local(5),orig.local[orig.map[5]],48) && gap(7,4,orig)<.001f);
    auto& b=pose();
    for(int i:{14,15,18,21}){
        std::swap(b.map[i],b.map[248]);
        std::swap(b.local[b.map[i]],b.local[b.map[248]]);
    }
    update(obj());auto held=b;cf_pose(obj());assert(!memcmp(&b,&held,sizeof held));
    g_now+=.02;cf_tick();cf_pose(obj());
    assert(gap(21,14,orig)<.001f && gap(17,14,orig)<.001f);
    edit(0,0);
    for(int k:{14,15,16,17,18,21,22})assert(!memcmp(local(k),orig.local[orig.map[k]],48));
    cf_fault();setup(lead,0,1,0);
    g_finish.v[finish::CalfL]=130;
    pose().map[25]=-1;edit(0,0);
    assert(!g_cf_tracks[0].enabled && local(26)[5]==.16f);
    pose().map[25]=orig.map[25];g_now+=2;cf_tick();cf_pose(obj());
    assert(fabs(local(25)[9]-1.3f)<1e-6);
    g_finish={};edit(0,0);assert(local(25)[9]==1);
    puts("PASS parked, missing, ambiguous, invalid, reparented, aliased, held slot swap and unsupported recovery");
}
int main(){
    for(int i:{0,1}){test(i);support(i);rangeReset(i);}
    if(failures)return 1;
    for(int i:{0,1}){
        reject(i);
        cf_fault();setup(i,0,1,0);edit(6,8);
        for(int n=1;n<=80;n++){
            // A new animation supplies a fresh pose, possibly on the other
            // side and at another body size, without another slider action.
            setup(i,n%2,.95f+.003f*n,.02f*n);
            Buffer before=pose();
            cf_pose(obj());
            int hand=4+10*(n%2);
            assert(gap(hand,0,before)>10 && gap(21,hand,before)<.001f && gap(hand+3,hand,before)<.001f);
            if(n==80){
                edit(0,0);
                assert(!memcmp(before.local,pose().local,sizeof before.local));
            }
        }
    }
    puts("PASS 160 freshly animated poses, resize, watch side changes and exact local reset");
    return 0;
}
'''
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'wrist'
    subprocess.run(['clang++','-std=c++20','-fsanitize=address,undefined','-fno-sanitize-recover=all','-I',str(src),'-x','c++','-','-o',exe],
                   input=code,text=True,check=True)
    subprocess.run([exe],check=True,cwd=d)
