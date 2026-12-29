// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// The camera object is also saved/restored by the thumbnail rack. Keep the
// transition with that object, including partially blended leg and foot aims.
namespace body_camera {
enum Zone { Face, Upper, Whole, Legs, Feet, Waist, Pelvis, Thigh, Calf, Neck, Arms, Rear, EyeLine, LowerFace, FaceSide, FaceDetail, Nape };
struct Frame {
    float distance, pitch, lift, yaw, legs, feet;
    int button;
};
inline Frame framing(int zone) {
    // lift is relative to the existing head/pelvis interpolation.
    static constexpr Frame views[]={
        {1,2,0,180,0,0,0}, {1.9f,4,0,180,0,0,1}, {3.7f,6,0,180,0,0,2},
        {2.2f,14,0,180,1,0,3}, {1.5f,20,0,180,0,1,4},
        {1.66f,5,-.30f,180,0,0,1}, {1.82f,6,-.45f,180,0,0,2},
        {1.82f,10,.19f,180,1,0,3}, {1.58f,12,-.18f,180,1,0,3},
        {1.20f,3,-.11f,180,0,0,0}, {2.32f,5,-.07f,180,0,0,1},
        {1.95f,4,0,0,0,0,1},
        {.74f,1,.035f,180,0,0,0}, {.81f,1,-.055f,180,0,0,0},
        {.90f,2,0,125,0,0,0}, {.78f,1,0,180,0,0,0},
        {1.15f,2,0,0,0,0,0}
    };
    return views[zone>=Face && zone<=Nape ? zone : Whole];
}
struct Motion {
    float legs=0,feet=0;
    int selection=-1, page=0, last=-1;
    bool manual=false, moving=false, returning=false;
    double at=0;
    Frame target{};
    template<class Camera> Frame read(const Camera& c) const {
        return {c.dist,c.pitch,c.lift,c.head,legs,feet,c.view};
    }
    void stop(){
        manual=true;
        returning=moving=false;
    }
    void follow(){
        manual=returning=moving=false;
        last=-1;
    }
    void restore(Frame f){
        target=f;
        manual=returning=moving=true;
    }
    template<class Camera> void tick(Camera& c,int zone,double now,bool paused) {
        // Bound the first step after a pause, late frame or time discontinuity.
        const float dt=float(std::clamp(now-at,0.,.05));
        at=now;
        if(paused || (!returning && manual)) return;
        if(!manual && last!=zone) {
            last=zone;
            target=framing(zone);
            moving=true;
        }
        if(!moving || !dt) return;
        const float amount=1.f-std::exp(-11.f*dt);
        bool done=true;
        auto ease=[&](float& x,float to,float epsilon){
            if(std::fabs(to-x)<=epsilon) x=to;
            else { x+=(to-x)*amount; done=false; }
        };
        ease(c.dist,target.distance,.001f);
        ease(c.pitch,target.pitch,.01f);
        ease(c.lift,target.lift,.0005f);
        ease(c.head,c.head+std::remainder(target.yaw-c.head,360.f),.05f);
        ease(legs,target.legs,.0005f);
        ease(feet,target.feet,.0005f);
        c.framed=true;
        c.view=target.button;
        if(done){
            c.head=target.yaw;
            c.low=legs==1?1:feet==1?2:0;
            moving=returning=false;
        }
    }
};
// A view of one accessory on the editor copy. No joint, outfit or mesh is
// modified. Keep the transition as well as the current frame across Back.
struct CloseUp {
    enum Aim { Off, Left, Right, Front, Side };
    Aim aim=Off;
    uintptr_t actor=0;
    uint64_t request=0;
    Frame before{};
    Motion previous{};
    int low=0;
    bool framed=false,behind=false,ready=false;

    template<class Camera> void reset(Camera& c,bool& rear){
        c.focus=previous;
        c.dist=before.distance;c.head=before.yaw;c.pitch=before.pitch;c.lift=before.lift;
        c.low=low;c.view=before.button;c.framed=framed;rear=behind;
    }
    template<class Camera> void leave(Camera& c,bool& rear){
        if(actor)reset(c,rear);
        *this={};
    }
    template<class Camera> void select(Camera& c,bool& rear,uintptr_t owner,Aim next,uint64_t serial,bool automatic,bool explicitView=false){
        if(actor && actor!=owner)leave(c,rear);
        if(!actor){
            actor=owner;previous=c.focus;before=c.focus.read(c);
            low=c.low;framed=c.framed;behind=rear;
            request=serial;
            if(explicitView||(automatic&&!previous.manual))aim=next;
        }else if(request==serial)return;
        else{
            request=serial;
            aim=next;
            ready=false;
        }
        if(aim!=Off)c.focus.stop();
    }
    // Use Modmee's wrist and elbow joints (rig_points.inc). Aim just above
    // the hand. Look in from outside the chosen arm, clear of the torso.
    template<class Camera,class Bone>
    bool point(Camera& c,bool& rear,Bone bone,const float* pelvis,const float* head,float* out){
        if(aim==Off)return false;
        const bool hand=aim==Left||aim==Right;
        if(hand){
            float elbow[3];
            if(!bone(aim==Left?"skel_l_hand":"skel_r_hand",out)||
               !bone(aim==Left?"skel_l_forearm":"skel_r_forearm",elbow))return false;
            float span=0;
            for(int j=0;j<3;++j){
                const float d=elbow[j]-out[j];
                span+=d*d;
                out[j]+=.18f*d;
            }
            if(!(span>.0025f&&span<.64f))return false;
        }else{
            if(!head)return false;
            out[0]=head[0]+.055f*std::cos(c.face);
            out[1]=head[1]+.055f*std::sin(c.face);
            out[2]=head[2]-.025f;
        }
        float range=0;
        for(int j=0;j<3;++j)range+=(out[j]-pelvis[j])*(out[j]-pelvis[j]);
        if(!(range<4.f))return false;
        if(!ready){
            c.focus.stop();
            c.dist=hand?.52f:.81f;c.pitch=hand?12.f:2.f;c.lift=0;
            c.head=aim==Left?252.f:aim==Right?108.f:aim==Side?102.f:180.f;
            c.low=0;c.focus.legs=c.focus.feet=0;c.view=-1;c.framed=true;
            rear=false;ready=true;
        }
        return true;
    }
};
}
