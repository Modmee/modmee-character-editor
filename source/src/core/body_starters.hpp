// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "shape_library.hpp"
#include <unordered_map>

namespace modmee::sculpt {
using namespace shapes;
// Original stock-relative curves. Set only the listed axes. Preserve all other
// custom work, including asymmetric proportions, height, face and clothes.
struct Recipe {
    const char* name;
    float back, shoulder, arm, core, thigh, calf, waist, hip, leg;
    int definition;
};
inline constexpr Recipe lucia[]={
    {"Relay",.16f,.20f,.22f,.25f,.42f,.36f,-.12f,.04f,.10f,finish::Athletic},
    {"Harbour",.12f,.10f,.10f,.09f,.14f,.08f,.18f,.24f,.19f,finish::Smooth},
    {"Climber",.40f,.45f,.38f,.38f,.22f,.18f,-.16f,-.04f,-.03f,finish::Abs},
    {"Ballet",.12f,.08f,.10f,.20f,.20f,.25f,-.17f,-.08f,-.10f,finish::Smooth},
    {"Rowing",.56f,.42f,.32f,.35f,.40f,.30f,.05f,.09f,.16f,finish::Athletic},
    {"Power",.68f,.64f,.60f,.58f,.74f,.55f,.11f,.18f,.22f,finish::Abs}
};
inline constexpr Recipe jason[]={
    {"Relay",.20f,.25f,.24f,.30f,.48f,.38f,-.15f,-.04f,.05f,finish::Athletic},
    {"Harbour",.16f,.10f,.14f,.12f,.12f,.11f,.26f,.20f,.17f,finish::Smooth},
    {"Climber",.54f,.50f,.48f,.40f,.23f,.17f,-.19f,-.10f,-.08f,finish::Abs},
    {"Distance",.12f,.14f,.10f,.24f,.24f,.32f,-.22f,-.15f,-.13f,finish::Athletic},
    {"Rowing",.60f,.54f,.40f,.46f,.44f,.29f,.08f,.05f,.13f,finish::Athletic},
    {"Power",.78f,.70f,.75f,.61f,.69f,.52f,.16f,.15f,.21f,finish::Abs}
};
inline std::vector<Shape> starters(bool male){
    std::vector<Shape> out;
    for(const auto& r:male?jason:lucia){
        auto& s=out.emplace_back();
        s.name=r.name;
        auto add=[&](std::string_view name,float x){
            for(const auto& ch:channels) if(name==ch.name){
                s.values.push_back({&ch,x});
                return;
            }
        };
        add("gcmuscleback",r.back);
        add("gcmuscleshoulder",r.shoulder);
        add("gcmuscleupperarm",r.arm);
        add("gcmuscleforearm",r.arm*.72f);
        add("gcmusclebelly",r.core);
        add("gcmusclethigh",r.thigh);
        add("gcmusclecalf",r.calf);
        add("gcweightbelly",r.waist);
        add("gcweighthip",r.hip);
        add("gcweightthigh",r.leg);
        s.extra[finish::Tier]=r.definition;
    }
    return out;
}
using Map=std::unordered_map<uint32_t,float>;
// A paired direction is an increase of its own channel, while a single
// control can move below its baseline. Ignore dormant halves in both cases.
struct Axis {
    bool more=false,less=false,valid=false;
    float bm=0,bl=0,om=0,ol=0,lo=0,hi=0;
    float current()const{return (om-bm)-(ol-bl);}
    bool accepts(float v) const {
        return valid && std::isfinite(v) && (v==0 || (v>0?hi>0:lo<0));
    }
};
template<class Has,class Base>
Axis axis(const Channel& ch,const Map& start,Has has,Base base,float floor,float ceiling){
    Axis a;
    a.more=has(ch.more);a.less=ch.less && has(ch.less);
    if(!a.more && !a.less)return a;
    if(a.more){
        a.bm=base(ch.more);
        a.om=start.count(ch.more)?start.at(ch.more):a.bm;
    }
    if(a.less){
        a.bl=base(ch.less);
        a.ol=start.count(ch.less)?start.at(ch.less):a.bl;
    }
    auto valid=[&](float v){return v>=floor && v<=ceiling;};
    if(!valid(a.bm) || !valid(a.bl) || !valid(a.om) || !valid(a.ol))return a;
    a.valid=true;
    a.lo=ch.less?(a.less?a.bl-ceiling:0.f):floor-a.bm;
    a.hi=a.more?ceiling-a.bm:0.f;
    return a;
}
// A region remembers the old values to restore at zero. A new absolute
// shape replaces only the affected group's baseline. Preserve independent
// groups, including both when changing only proportions or a non-region axis.
template<class Regions>
void adopt(Regions& state,const Map& before,const Map& after){
    auto changed=[&](uint32_t id){
        auto a=before.find(id),b=after.find(id);
        return a==before.end()?b!=after.end():b==after.end() || a->second!=b->second;
    };
    for(const auto& ch:channels){
        if(!changed(ch.more) && (!ch.less || !changed(ch.less)))continue;
        const std::string_view key=ch.name;
        if(key.starts_with("gcweight"))state[0]={};
        if(key.starts_with("gcmuscle"))state[1]={};
    }
}
struct Issue {
    Value request;
    bool skipped;
    float limit;
};
struct Result {
    Map over;
    finish::Settings skin;
    int changed=0,skipped=0,limited=0;
    std::vector<Issue> issues;
    std::string receipt()const{
        return std::to_string(changed)+" controls changed, "+std::to_string(skipped)+" unavailable"+
            (limited?", "+std::to_string(limited)+" limited":"")+".";
    }
};
// Rebuild from the *committed* inputs each time. In particular 0% preserves
// duplicate directions on a pair, explicit zeroes and missing overrides.
template<class Has,class Base>
Result mix(const Shape& shape,int amount,const Map& start,const finish::Settings& skin,
           Has has,Base base,float floor,float ceiling,bool direct=false){
    Result result;result.over=start;result.skin=skin;
    const float t=std::clamp(amount,0,100)*.01f;
    if(!t)return result;
    // Direct import uses quarter steps and selects the requested tier immediately.
    const int step=std::clamp(amount/25,1,4);
    if(direct)result.skin=shape.mix(skin,step);
    for(int i=0;i<finish::Count;++i) if(shape.extra[i]>=0){
        if(direct){result.changed+=result.skin.v[i]!=skin.v[i];continue;}
        const int x=skin.v[i],y=shape.extra[i];
        // Catalogue tiers are discrete. Switch halfway through the blend.
        const int z=i==finish::Tier ? (t>=.5f?y:x) : x+int(std::round(t*(y-x)));
        if(x!=z){result.skin.v[i]=z;++result.changed;}
    }
    for(auto [channel,value]:shape.values){
        const auto m=channel->more,l=channel->less;
        const Axis a=axis(*channel,start,has,base,floor,ceiling);
        if(!a.accepts(value)){
            ++result.skipped;
            result.issues.push_back({{channel,value},true,0});
            continue;
        }
        const float targetValue=std::clamp(value,a.lo,a.hi);
        if(std::fabs(value-targetValue)>.000001f){
            ++result.limited;
            result.issues.push_back({{channel,value},false,targetValue});
        }
        const bool more=a.more,less=a.less;
        const float bm=a.bm,bl=a.bl,om=a.om,ol=a.ol;
        float scale=t;
        if(direct && l){
            // Keep the legacy direct slider's signed blend across zero. The
            // audition instead interpolates individual overrides from Before.
            const float now=(om-bm)-(ol-bl);
            value=blend(now,value,step,a.lo,a.hi);
            if(std::fabs(value-now)<.0001f)continue;
            scale=1.f;
        }
        auto set=[&](uint32_t id,float b,float old,float delta){
            const float target=std::clamp(b+delta,floor,ceiling);
            const float x=old+(target-old)*scale;
            if(std::fabs(x-old)<.0001f)return false;
            if(std::fabs(x-b)<.0001f){
                if(!result.over.erase(id))return false;
            }
            else result.over[id]=x;
            return true;
        };
        bool edited=more && set(m,bm,om,l?std::max(0.f,value):value);
        if(less && set(l,bl,ol,std::max(0.f,-value)))edited=true;
        result.changed+=edited;
    }
    return result;
}
}
