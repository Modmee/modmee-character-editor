// The watch case and strap hang from Watch_Root under SKEL_ROOT. The two
// possible mount points hang from RB_*_Wrist01, beside (not under) the hand.
// Bind only these chains. A prop, a finger or a bracelet below a corrected
// parent already follows it through the game's usual skeleton update.
namespace wrist_fit {
enum Index { Clavicle, Upper, Forearm, Hand, Roll, Volume, Mount, Width };
constexpr const char* names[]={
    "skel_l_clavicle","skel_l_upperarm","skel_l_forearm","skel_l_hand","rb_l_wrist01","mh_l_wrist","watch_l_wrist",
    "skel_r_clavicle","skel_r_upperarm","skel_r_forearm","skel_r_hand","rb_r_wrist01","mh_r_wrist","watch_r_wrist",
    "skel_root","watch_root"
};
constexpr int Root=Width*2, Watch=Root+1;
struct Joint { int bone=-1,slot=-1; };
struct Shift {
    float base[3]{},last[3]{};
    bool seen=false;
    bool put(float* local,const float* delta){
        float* t=local+4;
        if(!delta){
            if(!seen)return false;
            seen=false;
            if(memcmp(t,last,sizeof last))return false;
            memcpy(t,base,sizeof base);
            return true;
        }
        if(!pose_base(seen,t,last,base,3))return false;
        for(int k=0;k<3;++k)last[k]=base[k]+delta[k];
        memcpy(t,last,sizeof last);
        seen=true;
        return true;
    }
};
struct Binding {
    Joint joint[Watch+1];
    Shift sibling[2][2],watch;
    bool arm[2]{},mount[2]{};
    void bind(StSkel& s,const int16_t* map,const bool* shared){
        for(int i=0;i<=Watch;++i){
            int b=un_bone_idx(s.obj,st_bone_id(names[i]));
            if(b<0 || b>=int(s.count))continue;
            // Two names can resolve to one bone even with a unique slot map.
            for(int k=0;k<i;++k)if(joint[k].bone==b)return;
            int j=map[b];
            if(j>=0 && j<s.n && !shared[j])joint[i]={b,j};
        }
        auto child=[&](int a,int p){
            return joint[a].slot>=0 && joint[p].slot>=0 && joint[a].bone!=joint[p].bone &&
                fs_parent(s,joint[a].bone)==joint[p].bone;
        };
        for(int i:{0,1}){
            int b=i*Width;
            arm[i]=child(b+Upper,b+Clavicle) && child(b+Forearm,b+Upper) && child(b+Hand,b+Forearm);
            for(int k:{Roll,Volume})
                if(!arm[i] || !child(b+k,b+Forearm))joint[b+k]={};
            mount[i]=child(Watch,Root) && child(b+Mount,b+Roll);
        }
    }
    void inherit(const Binding& old){
        auto same=[&](int k){return joint[k].bone>=0 && joint[k].bone==old.joint[k].bone;};
        for(int i:{0,1})for(int k:{0,1})
            if(same(i*Width+Roll+k))sibling[i][k]=old.sibling[i][k];
        if(same(Watch) && same(Root))watch=old.watch;
    }
};
bool frame(const float* d){
    float n=0;
    for(int k=0;k<4;++k)n+=d[k]*d[k];
    if(!(n>.998f && n<1.002f))return false;
    for(int k=0;k<3;++k)
        if(!std::isfinite(d[k+4]) || !(d[k+8]>.15f && d[k+8]<3.5f))return false;
    return true;
}
// A worn watch has the marker's position AND orientation before the edit.
// Reject parked watches, either missing transform and ambiguous crossings.
bool matches(const float* a,const float* b){
    if(!frame(a) || !frame(b))return false;
    float dot=0;
    for(int k=0;k<4;++k)dot+=a[k]*b[k];
    for(int k=0;k<4;++k)if(std::fabs(a[k]-(dot<0?-b[k]:b[k]))>.0001f)return false;
    for(int k=4;k<7;++k)if(std::fabs(a[k]-b[k])>.0001f)return false;
    return true;
}
struct Pass {
    Binding& fit;
    float* local;
    int n;
    int side=-1;
    float before[3][3]{};
    float* at(int k)const{return local+12*fit.joint[k].slot;}
    const float* world(int k)const{return at(k)+12*(n+1);}
    Pass(Binding& f,float* buf,int slots):fit(f),local(buf),n(slots){
        for(int i:{0,1})if(fit.mount[i] && matches(world(Watch),world(i*Width+Mount))){
            if(side>=0){side=-1;return;}
            side=i;
        }
        if(side<0)return;
        int j=0;
        for(int k:{Upper,Forearm,Roll})memcpy(before[j++],at(side*Width+k)+4,12);
    }
    bool ready()const{
        for(int i:{0,1})for(int k:{Upper,Forearm,Hand}){
            const auto* t=at(i*Width+k)+4;
            const float length2=t[0]*t[0]+t[1]*t[1]+t[2]*t[2];
            if(!std::isfinite(length2) || length2<.0001f)return false;
        }
        return true;
    }
    // The hand and the wrist helpers share a parent, so their local
    // translations use exactly the same axes, even in a bent pose.
    bool hand(const CfEnt& e){
        bool changed=false;
        for(int i:{0,1})if(fit.arm[i] && e.slot==fit.joint[i*Width+Hand].slot){
            float delta[3];
            for(int k=0;k<3;++k)delta[k]=e.lt[k]-e.bt[k];
            for(int j:{0,1}){
                const int k=i*Width+Roll+j;
                if(fit.joint[k].slot>=0)changed|=fit.sibling[i][j].put(at(k),e.release?nullptr:delta);
            }
        }
        return changed;
    }
    // All edits are translations. Sum only what changed THIS pass, in
    // posed axes, and undo the root transform once. No second engine update.
    void follow(bool reset){
        if(side<0)return;
        auto* watch=at(Watch);
        if(reset && fit.watch.put(watch,nullptr))return;
        const float* root=world(Root);
        if(!frame(root))return;
        float diff[3]{};
        int j=0;
        for(int k:{Upper,Forearm,Roll}){
            const auto* parent=world(side*Width+(k==Roll?Forearm:k-1));
            if(!frame(parent))return;
            float v[3],out[3];
            for(int a=0;a<3;++a)v[a]=(at(side*Width+k)[a+4]-before[j][a])*parent[8+a];
            st_qrot(parent,v,out);
            for(int a=0;a<3;++a)diff[a]+=out[a];
            ++j;
        }
        if(!diff[0] && !diff[1] && !diff[2])return;
        float q[4]={-root[0],-root[1],-root[2],root[3]},step[3];
        st_qrot(q,diff,step);
        auto& h=fit.watch;
        if(!h.seen || memcmp(watch+4,h.last,12))memcpy(h.base,watch+4,12);
        float next[3];
        for(int k=0;k<3;++k){
            next[k]=watch[4+k]+step[k]/root[8+k];
            if(!std::isfinite(next[k]))return;
        }
        memcpy(h.last,next,12);
        memcpy(watch+4,next,12);
        h.seen=!reset;
    }
};
}
