// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "gs_fit.hpp"
#include <charconv>
namespace mgs::piece {
struct Map {
    fs::path path;
    std::string sha;
    bool active() const { return !path.empty(); }
    std::vector<uint8_t> bytes() const {
        auto b = read_file(path, 32u << 20, "private PNG");
        if (sha256_hex(b) != sha) fail("PNG changed. Pick the map again.");
        return b;
    }
};
struct Layer {
    fs::path path;
    std::string sha;
    int mode=0;
    static constexpr const char* modes[]={"Fit clothing","Aligned clothing","Head","Neck","Chest","Spine","Hips",
        "Hand_L","Hand_R","Foot_L","Foot_R","LowerArm_L","LowerArm_R","UpperArm_L","UpperArm_R",
        "UpperLeg_L","UpperLeg_R","LowerLeg_L","LowerLeg_R"};
    bool active() const {return !path.empty();}
    void validate() const {
        auto file=u8(path);
        if(!path.is_absolute()||file.size()>1024||file.find_first_of("\r\n|")!=file.npos||file.find(char(0))!=file.npos||
           lower(u8(path.extension()))!=".glb"||sha.size()!=64||sha.find_first_not_of("0123456789abcdef")!=sha.npos||
           mode<0||size_t(mode)>=std::size(modes))fail("Select a local clothing or accessory GLB.");
#ifdef _WIN32
        if(path.root_name().native().size()!=2||file.find(':',2)!=file.npos)fail("Use a local GLB.");
#endif
    }
};
struct Edit {
    // Independent of whole-garment sizing. Y is up in glTF, Z in clothing space.
    int scale[3]{100,100,100}, mm[3]{}, rgb=-1, strength=100;
    Map texture, mask;
    bool overlay=false;
    std::array<int,4> area{0,0,100,100};
    bool clipped() const {return area!=std::array<int,4>{0,0,100,100};}
    bool paint() const {return rgb>=0 || texture.active() || mask.active();}
    int& value(int i) {return i<3?scale[i]:i<6?mm[i-3]:strength;}
};
using Edits = std::map<int,Edit>;
inline int integer(const std::string& s, int lo, int hi) {
    int v=0;
    auto [end,ec]=std::from_chars(s.data(),s.data()+s.size(),v);
    if(ec!=std::errc{} || end!=s.data()+s.size() || v<lo || v>hi) fail("Invalid studio setting.");
    return v;
}
inline void validate_map(const Map& m) {
    const auto path=u8(m.path);
    if (!m.path.is_absolute() || path.size()>1024 || path.find_first_of("\r\n|")!=path.npos ||
        path.find('\0')!=path.npos || lower(u8(m.path.extension()))!=".png" ||
        m.sha.size()!=64 || m.sha.find_first_not_of("0123456789abcdef")!=m.sha.npos)
        fail("Choose a local PNG file.");
#ifdef _WIN32
    if(m.path.root_name().native().size()!=2 || path.find(':',2)!=path.npos) fail("Choose a local PNG file.");
#endif
}
inline std::string encode(const Edits& edits) {
    std::string text;
    for(const auto& [index,e]:edits) {
        auto id=std::to_string(index);
        text+="piece "+id;
        for(int x:{e.scale[0],e.scale[1],e.scale[2],e.mm[0],e.mm[1],e.mm[2],e.rgb,e.strength}) text+=" "+std::to_string(x);
        if(e.clipped())for(int value:e.area)text+=" "+std::to_string(value);
        if(e.overlay)text+=" overlay";
        text+="\n";
        for(auto m:{&e.texture,&e.mask}) if(m->active()) {
            validate_map(*m);
            text+=std::string(m==&e.texture?"texture ":"mask ")+id+"|"+m->sha+"|"+u8(m->path)+"\n";
        }
    }
    if(edits.size()>64 || text.size()>48000) fail("Too many edits. Reset a part first.");
    return text;
}
inline void decode(Edits& edits, const std::string& key,const std::string& rest) {
    auto w=key=="piece"?words(rest):split(rest,'|');
    const bool overlay=key=="piece"&&!w.empty()&&w.back()=="overlay";
    if(overlay)w.pop_back();
    if(key=="piece"?(w.size()!=9&&w.size()!=13):w.size()!=3) fail("Incomplete part edit.");
    int i=integer(w[0],0,int(src::MAX_PARTS)-1);
    if(key=="piece") {
        if(edits.count(i)||edits.size()>=64) fail("Duplicate or excess part edits.");
        auto& e=edits[i];
        e.overlay=overlay;
        if(w.size()==13){
            for(int k=0;k<4;++k)e.area[k]=integer(w[9+k],0,100);
            if(e.area[0]>=e.area[2]||e.area[1]>=e.area[3])fail("Empty colour region.");
        }
        for(int k=0;k<6;++k)e.value(k)=integer(w[k+1],k<3?60:-150,k<3?150:150);
        e.rgb=integer(w[7],-1,16777215);
        e.strength=integer(w[8],0,100);
    } else {
        if(!edits.count(i))fail("Missing material.");
        auto& m=key=="mask"?edits.at(i).mask:edits.at(i).texture;
        if(m.active())fail("Duplicate map.");
        m={from_u8(w[2]),w[1]};
        validate_map(m);
    }
}
inline image::Rgba load(const Map& m) {
    validate_map(m);
    auto b=m.bytes();
    if(b.size()<24 || image::be32(b.data()+16)>4096 || image::be32(b.data()+20)>4096) fail("Use a PNG up to 4096 by 4096.");
    return image::png(b.data(),b.size());
}
// Clone shared materials and bake the edited diffuse only for this primitive.
// White mask pixels take the edit, black keeps the source, grey blends.
inline void surface(src::Source& s,src::Part& p,const Edit& e) {
    if(!e.paint())return;
    if(e.mask.active() && !e.texture.active() && e.rgb<0) fail("Choose a colour or a replacement for this mask.");
    if(p.uv.empty() && (e.texture.active()||e.mask.active()||e.clipped()))fail("This part needs UVs for a PNG.");
    const auto replacement=e.texture.active()?load(e.texture):image::Rgba{};
    const auto mask=e.mask.active()?load(e.mask):image::Rgba{};
    const image::Picture* original=p.picture<0?nullptr:&s.pictures.at(size_t(p.picture));
    if(original && size_t(p.picture)<s.large.size() && !s.large[p.picture].px.empty())original=&s.large[p.picture];
    uint32_t w=original?original->w:1,h=original?original->h:1;
    if(replacement.w)w=replacement.w,h=replacement.h;
    else if(mask.w)w=mask.w,h=mask.h;
    if(e.clipped()){w=std::max(256u,w);h=std::max(256u,h);}
    const unsigned step=(std::max(w,h)+2047)/2048;
    w=std::max(1u,w/step);h=std::max(1u,h/step);
    image::Rgba out{w,h,{}};
    out.px.resize(size_t(w)*h*4);
    for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x) {
        auto at=[&](const image::Rgba& im,int k){return im.px[4*((y*im.h/h)*im.w+x*im.w/w)+k];};
        auto old=original?original->px[(y*original->h/h)*original->w+x*original->w/w]:std::array<uint8_t,4>{255,255,255,255};
        int a=mask.w?at(mask,0)*at(mask,3)/255:255;
        if(e.overlay&&replacement.w)a=a*at(replacement,3)/255;
        if(e.clipped()){
            int u=int(x*100/w),v=int(y*100/h);
            if(u<e.area[0]||v<e.area[1]||u>=e.area[2]||v>=e.area[3])a=0;
        }
        auto* dst=out.px.data()+4*(y*w+x);
        for(int k=0;k<3;++k) {
            const int base=int(old[k])*p.colour[k]/255;
            int v=replacement.w?at(replacement,k):base;
            if(e.rgb>=0)v=(v*(100-e.strength)+((e.rgb>>(16-k*8))&255)*e.strength+50)/100;
            dst[k]=uint8_t((base*(255-a)+v*a+127)/255);
        }
        dst[3]=uint8_t((old[3]*(255-a)+(replacement.w&&!e.overlay?at(replacement,3):old[3])*a+127)/255);
    }
    p.tint.clear();
    if(w*h==1) {
        p.picture=-1;
        std::copy_n(out.px.begin(),3,p.colour.begin());
    } else {
        p.colour={255,255,255};
        p.picture=int(s.pictures.size());
        s.add_picture(out);
    }
}
inline void move(V3& v,const V3& center,const Edit& e,bool clothing) {
    for(int i=0;i<3;++i){
        int k=clothing && i?3-i:i;
        v[k]=center[k]+(v[k]-center[k])*float(e.scale[i])/100.f+float(e.mm[i])*(clothing&&i==2?-.001f:.001f);
    }
}
inline void place(Work& w,const Edits& edits,const std::vector<int>& parts) {
    if(edits.empty())return;
    std::vector<Box> boxes(parts.size());
    for(size_t i=0;i<w.pos.size();++i)boxes.at(w.part.at(i)).add(w.pos[i]);
    for(size_t i=0;i<w.pos.size();++i){
        auto id=w.part[i];
        auto it=edits.find(parts.at(id));
        if(it!=edits.end())move(w.pos[i],boxes[id].centre(),it->second,true);
    }
}
} // namespace
