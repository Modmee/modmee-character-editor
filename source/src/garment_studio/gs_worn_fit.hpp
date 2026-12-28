// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "gs_worn.hpp"

namespace mgs::worn {
struct Style {
    int arg;
    uint32_t state;
    std::string title;
    bool operator==(const Style&) const = default;
};
// Only named control IDs seen once in BOTH stores. Values are hundredths of
// the game's control, relative to the wearer's current setting, not lengths.
using Offsets = std::map<uint32_t,int>;
struct Axis {
    uint32_t id;
    const char *label, *group;
    float base, seen;
    float target(const Offsets& values) const {
        auto it=values.find(id);
        return base+(it==values.end()?0.f:float(it->second)*.01f);
    }
};
struct Binding {
    uint32_t who=0, load=0, item=0, fit=0, anchor=0, under=0;
    int kind=-1, depth=0;
    uintptr_t player=0;
    uint64_t lo=0,hi=0;
    bool operator==(const Binding&) const = default;
};
struct Mirror {
    Binding key;
    uint64_t serial=0;
    uintptr_t store=0;
    std::vector<Axis> axes;
    Offsets kept;
    std::optional<Offsets> preview;
    double audit=-1;
    bool blocked=false;
    const Offsets& current() const { return preview ? *preview : kept; }
    bool supports(const Offsets& values) const {
        for(auto [id,v]:values){
            auto a=std::find_if(axes.begin(),axes.end(),[id](const Axis& x){return x.id==id;});
            if(a==axes.end()||!v||v< -50||v>50||a->target(values)<-.5f||a->target(values)>1.5f)return false;
        }
        return true;
    }
    bool confirmed()const{
        const auto& values=current();
        if(!supports(values))return false;
        for(const auto& a:axes)if((values.count(a.id)||kept.count(a.id))&&
            std::abs(a.target(values)-a.seen)>.0001f)return false;
        return true;
    }
    bool matches(const Choice& x) const {
        return serial && !x.vf() && key.item==x.item && key.fit==x.fit && key.kind==x.category && !axes.empty();
    }
    // A new helper after the preview/player handoff may retain committed
    // choices. A draft belongs only to the actual copy and store it opened on.
    void detach(){
        serial=store=0;axes.clear();preview.reset();audit=-1;blocked=false;
    }
    void bind(Binding next,uintptr_t dst,std::vector<Axis> seen,double now,uint64_t& sequence){
        if(key!=next){detach();kept.clear();key=next;}
        if(store!=dst||seen.size()!=axes.size()||
           !std::equal(seen.begin(),seen.end(),axes.begin(),[](auto& a,auto& b){return a.id==b.id;})){
            detach();store=dst;serial=++sequence;
        }
        axes=std::move(seen);audit=now;blocked=false;
    }
};

// Individual clothing categories on WD_PAGES[3] that the stock selector
// accepts. A complete outfit (29) is not a single garment.
inline bool fit_category(int k){return (k>=0&&k<=16)||(k>=26&&k<=28)||k==30;}
inline std::string token(int sex,const Choice& x){
    if((sex!=1&&sex!=2)||!x.item||x.vf()||!fit_category(x.category))fail("Unsupported garment.");
    return std::string(lib::lead_key(sex))+"-"+hex32(x.item)+"-"+hex32(x.fit)+"-"+std::to_string(x.category);
}
inline fs::path preset_path(const fs::path& plugins,const std::string& key){
    auto root=lib::root(plugins),dir=root/"layer-fits",file=dir/(key+".txt");
    if(is_link(plugins)||is_link(root)||is_link(dir)||is_link(file))fail("Linked fit folder refused.");
    return file;
}
inline std::string encode_fit(const std::string& key,const Offsets& values){
    std::string text="Layer fit 1 "+key+"\n";
    for(auto [id,v]:values)text+=hex32(id)+" "+std::to_string(v)+"\n";
    return text+sha256_hex(text)+"\n";
}
inline void save_fit(const fs::path& plugins,int sex,const Choice& x,const Offsets& values){
    auto key=token(sex,x);
    auto file=preset_path(plugins,key);
    fs::create_directories(file.parent_path());
    write_text_atomic(preset_path(plugins,key),encode_fit(key,values));
}
inline Offsets read_fit(const fs::path& plugins,int sex,const Choice& x){
    auto key=token(sex,x);
    auto file=preset_path(plugins,key);
    if(!fs::exists(file))fail("No saved fit for this item and style.");
    auto text=read_text(file,4096);
    auto lines=split(text,'\n');
    Offsets values;
    for(size_t i=1;i<lines.size()&&lines[i].size()!=64;++i){
        auto w=words(lines[i]);uint64_t id=0;
        if(w.size()!=2||w[0].size()!=8||!parse_hex(w[0],id)||!id||values.size()>=128)fail("Invalid layer fit.");
        values.emplace(uint32_t(id),piece::integer(w[1],-50,50));
    }
    if(text!=encode_fit(key,values))fail("Wrong or damaged layer fit.");
    return values;
}
} // namespace mgs::worn
