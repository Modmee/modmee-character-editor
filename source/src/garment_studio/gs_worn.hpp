// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "gs_design.hpp"
namespace mgs::worn {
// Refuse fit-only entries before any build, clothing mode change or equip.
inline bool private_fit(const lib::Entry& e)
{
    return (e.kind==Kind::Bag && e.kit_name.size()==14 && e.kit_name.rfind("sb",0)==0) ||
           (e.source_name.size()==73 && lib::hex64s(e.source_sha256) && e.source_name==e.source_sha256+".fit-only");
}
struct Choice {
    uint32_t item=0,fit=0,base=0,anchor=0,layer=0;
    int category=-1;
    std::string title;
    // Script-only observations. Never serialize a runtime pointer.
    uintptr_t copy=0;
    uint32_t revision=0,slot=0,cut=0;
    // Runtime binding for named stock accessories. An unresolved row is informational only.
    uint64_t visit=0,lo=0,hi=0;
    double since=0;
    std::string locked{};
    bool accessory()const{return !vf()&&(category==19||category==23);}
    bool vf()const{return base!=0;}
    bool operator==(const Choice&)const=default;
};
inline int cut(const Choice& x){
    if(x.vf())return x.layer==3?2:x.layer==4||x.layer==5?4:1;
    if(x.category==4||x.category==3)return 2;
    if(x.category==5)return 3;
    if(x.category==11)return 5;
    return x.category>=10&&x.category<=14?4:1;
}
// A registration alone never grants an import. Match a local draft to the
// installed manifest, product identity, actor, layer and original template.
// No paths or commands from manifests are used. Only library entries can open.
inline std::string linked(const fs::path& plugins,int sex,const Choice& x,const std::vector<lib::Entry>& entries){
    if(!x.vf()||x.layer<1||x.layer>7)return {};
    constexpr const char* roles[]={"","under_top","top","outerwear","under_bottom","bottom","one_piece","accessory"};
    const auto packs=plugins/"ViceFramework"/"packs";
    if(is_link(plugins)||is_link(packs.parent_path())||is_link(packs))return {};
    std::string match;
    size_t count=0;
    for(const auto& e:entries){
        if(e.sex!=sex||!e.ok||!e.has_kit())continue;
        auto root=design::drafts(plugins,e);
        if(!fs::exists(root))continue;
        for(const auto& f:fs::directory_iterator(root)){
            if(++count>4096)fail("Too many local drafts.");
            if(!lib::valid_id(u8(f.path().filename()))||is_link(f.path())||!f.is_directory())continue;
            try{
                auto fields=f.path()/"fields.txt";
                if(is_link(fields)||!fs::is_regular_file(fields))continue;
                auto d=design::parse(e,read_text(fields,256));
                const auto ns=d.ns(e);
                if(joaat("vf."+ns+"."+d.key())!=x.item)continue;
                auto a=f.path()/ns/"wardrobe.json",b=packs/ns/"wardrobe.json";
                if(is_link(a.parent_path())||is_link(b.parent_path())||is_link(a)||is_link(b))continue;
                auto text=read_text(a,65536);
                if(text!=read_text(b,65536))continue;
                auto doc=json::parse(text);
                const auto& m=doc["items"][size_t(0)];
                if(doc["namespace"].str()!=ns||doc["items"].size()!=1||m["id"].str()!=d.key()||
                    m["source"]["type"].str()!="modmee"||m["source"]["entry"].str()!=e.id||
                    m["actor"].str()!=lib::lead_key(sex)||m["layer"].str()!=roles[x.layer]||
                    lower(m["template"].str())!=hex32(x.base)||lower(m["shop"]["anchor"].str())!=hex32(x.anchor))continue;
                if(!match.empty()&&match!=e.id)return {};
                match=e.id;
            }catch(const Error&){continue;}
        }
    }
    return match;
}
} // namespace mgs::worn
