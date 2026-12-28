// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "gs_library.hpp"
namespace mgs::design {
// Catalog IDs verified against the VF 0.4.0 Creator Kit. Each choice binds
// supplier, rack, anchor, actor and layer together. No free-form paths.
struct Rack { int sex; const char *shop,*supplier,*rack,*anchor,*layer; };
inline constexpr Rack racks[]={
    {2,"MID / Tanks","64C9E6B1","19ED5F51","56D431CB","top"},
    {2,"Suburban / Crops","B93EBC57","6B1C6491","3AFB1023","top"},
    {2,"Swim / Crops","0059FB7F","6B1C6491","2EE664F4","top"},
    {2,"Swim / Tops","0059FB7F","880328CF","2F87AADA","under_top"},
    {2,"MID / Denim","64C9E6B1","F60C2713","26ACDD66","outerwear"},
    {2,"Nola / Skirts","9156F9F0","97B486C5","DF709AA2","bottom"},
    {2,"Eris / Shorts","7B6E1091","B7333D34","AF0D4246","bottom"},
    {2,"Swim / Bottoms","0059FB7F","E12DA19C","6C1C0671","under_bottom"},
    {2,"Nola / Dresses","9156F9F0","135436DA","E832A1B2","one_piece"},
    {2,"Swim / Suits","0059FB7F","382EA121","0E99BF60","one_piece"},
    {2,"WHS / Boots","218C1CB4","958979C0","161FE7D1","accessory"},
    {2,"Flip Flop / Sandals","09908DEC","C05A7488","01732501","accessory"},
    {2,"Aline / Headscarves","FA3B44D3","5409EC47","258122D1","accessory"},
    {1,"Dr Froogal / Leather","383E56DB","85F1E418","058C8F69","outerwear"},
    {1,"Nola / Jackets","CF8E24BD","57719501","2520B585","outerwear"},
    {1,"Bargain / Tees","9ACEB354","4B9C0141","684CDDEB","top"},
    {1,"Nifty / Jeans","EB285406","53F76CF7","310A1C54","bottom"},
    {1,"Drip Drops / Sweats","39DBF813","EC1C81D5","0100FAEF","bottom"},
    {1,"Swim / Briefs","C4970F3E","4CCBCD70","8211522F","under_bottom"},
    {1,"Swim / Glasses","C4970F3E","BC41C7C2","42A35536","accessory"},
    {1,"Suburban / Hats","96160525","48C6D7C5","7C5B810F","accessory"},
    {1,"This / That / Boots","D91A3A15","958979C0","5356C6B2","accessory"},
    {1,"Swim / Sandals","C4970F3E","47A883E1","44C0C9B2","accessory"}
};
inline bool compatible(const lib::Entry& e,int i) {
    if(i<0||size_t(i)>=std::size(racks)||racks[i].sex!=e.sex)return false;
    const std::string layer=racks[i].layer;
    switch(e.kind) {
    case Kind::Vest:return layer=="outerwear";
    case Kind::Top:return layer=="top"||layer=="under_top"||layer=="outerwear";
    case Kind::Bottom:return layer=="bottom"||layer=="under_bottom";
    case Kind::Full:return layer=="one_piece";
    case Kind::Shoes:return i==10||i==11||i==21||i==22;
    case Kind::Hat:return i==12||i==20;
    case Kind::Glasses:return i==19;
    default:return false;
    }
}
struct Draft {
    int rack=-1,base=-1,item=1,price=350,picture=0;
    std::string key() const {return "look_"+std::to_string(item);}
    std::string ns(const lib::Entry& e)const{return "private.g"+sha256_hex(std::to_string(e.sex)+e.id+":"+key()).substr(0,16);}
    std::string text()const{
        return std::to_string(rack)+" "+std::to_string(base)+" "+std::to_string(item)+" "+std::to_string(price)+" "+std::to_string(picture);
    }
    bool valid(const lib::Entry& e)const{
        return compatible(e,rack)&&compatible(e,base)&&std::string(racks[rack].layer)==racks[base].layer&&(!picture||e.has_picture());
    }
    void cycle(const lib::Entry& e,int field) {
        const int n=int(std::size(racks));
        for(int k=1;k<=n;++k){
            int i=((field==2?base:rack)+k)%n;
            if(!compatible(e,i))continue;
            if(rack>=0){
                bool same=std::string(racks[i].layer)==racks[rack].layer;
                if((field==0)==same)continue;
            }
            if(field==2)base=i;else base=rack=i;
            return;
        }
    }
};
inline Draft parse(const lib::Entry& e,const std::string& raw){
    auto w=words(raw);
    if(w.size()!=5)fail("Incomplete VF draft.");
    auto num=[&](int k,int lo,int hi){return piece::integer(w[k],lo,hi);};
    Draft d{num(0,0,99),num(1,0,99),num(2,1,999),num(3,1,100000),num(4,0,1)};
    if(!d.valid(e)||raw!=d.text())fail("Check VF actor, layer, template and picture.");
    return d;
}
inline fs::path folder(const fs::path& plugins,const char* name,int sex){
    auto p=lib::root(plugins)/name/lib::lead_key(sex);
    for(auto f:{plugins,lib::root(plugins),p.parent_path(),p})if(is_link(f))fail("Linked studio folder refused.");
    return p;
}
inline fs::path drafts(const fs::path& plugins,const lib::Entry& e){
    if(!lib::valid_id(e.id))fail("Invalid library entry.");
    auto p=folder(plugins,"drafts",e.sex)/e.id;
    if(is_link(p))fail("Linked draft folder refused.");
    return p;
}
inline void fresh(const fs::path& p){
    fs::create_directories(p.parent_path());
    if(!fs::create_directory(p))fail("That revision exists. Choose another.");
}
} // namespace
