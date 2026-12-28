// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "gs_fitfile.hpp"

namespace mgs::worn {
// Invertible cross sections in fitted coordinates. Upper edge fixed in Z.
// The two halves meet at x=0; ease and rotation depend only on normalized
// height, so coincident vertices stay together across material/UV seams.
inline constexpr const char* fields[]={
    "Lower width","Middle width","Upper width","Lower depth","Middle depth","Upper depth",
    "Left ease","Right ease","Lower front shift","Middle front shift","Upper front shift",
    "Twist at bottom","Length from top"
};
static_assert(std::size(fields)==std::tuple_size_v<Contour>);
inline void reshape(std::vector<V3>& points,const Contour& c,bool inverse){
    if(points.empty())fail("Empty fitted garment.");
    if(c==Contour{})return;
    float lo=points.front()[2],hi=lo;
    for(auto p:points){
        for(float v:p)if(!std::isfinite(v)||std::abs(v)>8.f)fail("Invalid fitted position.");
        lo=std::min(lo,p[2]);hi=std::max(hi,p[2]);
    }
    const float length=1.f+.01f*c[12];
    for(auto& p:points){
        const float t=hi-lo>.00001f?(p[2]-lo)/(hi-lo):.5f;
        const float u=t<.5f?2*t:2*t-1;
        const float mix=u*u*(3-2*u);
        auto band=[&](int i){
            if(t>=.5f)++i;
            return (1-mix)*c[i]+mix*c[i+1];
        };
        const float width=1+.01f*band(0),depth=1+.01f*band(3),shift=-.001f*band(8);
        const float rad=.01745329252f*c[11]*(1-t);
        const float cs=std::cos(rad),sn=std::sin(rad);
        if(inverse){
            const float x=p[0]*cs+p[1]*sn,y=p[1]*cs-p[0]*sn;
            p={x/(width+.01f*c[x<0?6:7]),(y-shift)/depth,hi+(p[2]-hi)/length};
        }else{
            const float x=p[0]*(width+.01f*c[p[0]<0?6:7]),y=p[1]*depth+shift;
            p={x*cs-y*sn,x*sn+y*cs,hi+(p[2]-hi)*length};
        }
        for(float v:p)if(!std::isfinite(v)||std::abs(v)>8.f)fail("Shape outside the fitted range.");
    }
}
inline void contour(Fitted& f,const Contour& from,const Contour& to){
    if(from==to)return;
    Work w;
    w.pos=f.pos;w.idx=f.idx;w.weld=f.weld;
    // Earlier simplification can leave sparse weld IDs. Compact by identity
    // instead of allocating by the largest number in a user file.
    std::unordered_map<uint32_t,uint32_t> welds;
    for(auto& id:w.weld)id=welds.emplace(id,uint32_t(welds.size())).first->second;
    w.nweld=uint32_t(welds.size());
    reshape(w.pos,from,true);
    reshape(w.pos,to,false);
    normals(w);
    f.pos=std::move(w.pos);f.nrm=std::move(w.nrm);
}
} // namespace mgs::worn
