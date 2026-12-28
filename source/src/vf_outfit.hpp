// SPDX-License-Identifier: GPL-3.0-or-later
// Modmee's independent client of the value-only wardrobe v1 protocol.
// Contract and test pin in GARMENT-STUDIO.md. No VF code or link dependency.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace mmvf {
using Id = uint32_t;
struct Profile {
    Id abi, actor, item, base, anchor, slot, layer, cut;
    bool operator==(const Profile&) const = default;
};
struct Row {
    Id item, fit, slot, family, layer, group, bundled, eligible;
    bool operator==(const Row&) const = default;
};
struct Request {
    Id abi, action, selected, prior, next;
    Row before[32], incoming[32];
};
struct Edit { Id side, slot, drop, oldFit, add, newFit; };
struct Plan { Id abi, count; Edit edits[7]; };
static_assert(sizeof(Profile)==32 && sizeof(Row)==32 && sizeof(Request)==2068 && sizeof(Plan)==176);
// The v1 status is a mode, not a version or a registration receipt.
enum class Mode { Unavailable, Idle, Planner, Active, Delegated, Paused, Unknown };
struct Api {
    Id (*status)() = nullptr;
    Id (*lookup)(Id, Profile*) = nullptr;
    Id (*plan)(const Request*, Plan*) = nullptr;
    Mode mode(bool disabled) const {
        if(!status || !lookup || !plan) return Mode::Unavailable;
        switch(status()){
        case 0: return disabled ? Mode::Planner : Mode::Idle;
        case 1: return Mode::Active;
        case 2: return Mode::Delegated;
        case 3: return Mode::Paused;
        default:return Mode::Unknown;
        }
    }
    bool available() const { return status && lookup && plan && status() <= 2; }
    // Idle alone can mean starting up. Also require VF's documented opt-out.
    bool writer(bool disabled) const { return mode(disabled)==Mode::Planner; }
    bool get(Id id, Id actor, Profile& p) const {
        p={};
        return id && (actor==1 || actor==2) && lookup && lookup(id,&p)==1 &&
               p.abi==1 && p.item==id && p.actor==actor && p.slot && p.base && p.anchor &&
               p.layer && p.layer<=7;
    }
};
inline const char* layer(Id id) {
    constexpr const char* names[]{"Unknown","Inner top","Top","Outerwear","Inner bottom","Bottom","One-piece","Accessory"};
    return names[id<=7?id:0];
}
struct Stamp {
    uintptr_t player, copy, module;
    Id actor, load, generation;
    bool operator==(const Stamp&) const = default;
};
struct Piece {
    Row row{};
    Profile product{}; // Zero for a verified stock row.
    bool operator==(const Piece&) const = default;
};
using Set=std::vector<Piece>;
inline const Piece* find(const Set& s,Id id) {
    for(const auto& p:s) if(p.row.item==id) return &p;
    return nullptr;
}
inline bool replaces(const Row& a,const Row& b) {
    if(a.slot==b.slot || (a.family && a.family==b.family)) return true;
    if(a.layer==b.layer) return a.layer!=7;
    return (a.layer==6 && (b.layer==2 || b.layer==5)) ||
           (b.layer==6 && (a.layer==2 || a.layer==5));
}
inline bool valid(const Set& s,Id actor) {
    if(s.size()>32 || (actor!=1 && actor!=2)) return false;
    for(size_t i=0;i<s.size();++i){
        const auto& r=s[i].row;
        const auto& p=s[i].product;
        if(!r.item || !r.fit || !r.slot || !r.layer || r.layer>7 || r.eligible>1) return false;
        if(p.item && (p.item!=r.item || p.abi!=1 || p.actor!=actor || !p.base || !p.anchor ||
                      p.layer!=r.layer || p.slot!=r.slot)) return false;
        for(size_t j=0;j<i;++j){
            const auto& b=s[j].row;
            if(b.item==r.item || replaces(r,b) || (r.group && r.group==b.group)) return false;
        }
    }
    return true;
}
// The caller re-resolves rows (including ownership) against the current
// player before submission. Never mutate an existing set on a failed plan.
inline bool arrange(const Api& api,Id actor,const Set& before,Set next,Id remove,Set& result,bool exact=false) {
    if(!api.available() || !valid(before,actor) || !valid(next,actor) ||
       (remove && !find(before,remove))) return false;
    Request q{};
    q.abi=1; q.action=remove?1:0; q.selected=remove;
    for(const auto& p:before){
        q.before[q.prior]=p.row;
        if(exact) q.before[q.prior].eligible=0;
        ++q.prior;
    }
    for(const auto& p:next) q.incoming[q.next++]=p.row;
    Plan out{};
    const Id rc=api.plan(&q,&out);
    if(out.abi!=1 || out.count>7 || rc!=(out.count?2u:1u) || (exact && out.count)) return false;
    for(Id i=0;i<out.count;++i){
        const auto& e=out.edits[i];
        if(!e.slot || e.side>3 || (!e.drop && !e.add) || (!e.drop && e.oldFit) || (!e.add && e.newFit)) return false;
        if(e.drop){
            const auto* d=find(next,e.drop);
            if(!d || d->row.fit!=e.oldFit || (!e.add && d->row.slot!=e.slot) ||
               (remove ? e.drop!=remove : (d->row.layer!=1 && d->row.layer!=4))) return false;
            std::erase_if(next,[&](const Piece& p){return p.row.item==e.drop;});
        }
        if(e.add){
            const auto* a=find(before,e.add);
            if(!a || !a->row.eligible || a->row.fit!=e.newFit || a->row.slot!=e.slot ||
               find(next,e.add) || e.add==remove) return false;
            next.push_back(*a);
        }
    }
    if(!valid(next,actor) || (remove && find(next,remove))) return false;
    result=std::move(next);
    return true;
}
inline bool toggle(const Api& api,Id actor,const Set& before,const Piece& pick,Set& result) {
    if(!pick.product.item || !valid({pick},actor)) return false;
    if(auto* worn=find(before,pick.row.item))
        return worn->product==pick.product && arrange(api,actor,before,before,pick.row.item,result);
    auto next=before;
    std::erase_if(next,[&](const Piece& p){return replaces(p.row,pick.row);});
    next.push_back(pick);
    Set planned;
    if(!arrange(api,actor,before,next,0,planned) || !find(planned,pick.row.item)) return false;
    result=std::move(planned);
    return true;
}
// Exact actor, product and fit IDs. Bind custom items to the original
// template, anchor, slot and layer even if a pack reuses a product key.
inline std::string encode(Id actor,const Set& s) {
    if(!valid(s,actor) || s.empty()) return {};
    std::string text="Modmee VF 1 "+std::to_string(actor)+" "+std::to_string(s.size())+"\n";
    for(const auto& p:s){
        char b[96]{};
        std::snprintf(b,sizeof b,"%08x %08x %08x %08x %08x %08x %08x\n",p.row.item,p.row.fit,
                      p.row.slot,p.row.layer,p.product.base,p.product.anchor,p.product.cut);
        text+=b;
    }
    return text;
}
template<class Resolve>
bool restore(const std::string& data,Id actor,Resolve resolve,Set& out) {
    if(data.empty() || data.size()>2200) return false;
    size_t pos=data.find('\n');
    if(pos==data.npos || pos>24) return false;
    Set next;
    while(++pos<data.size()){
        const auto end=data.find('\n',pos);
        if(end==data.npos || end-pos!=62 || next.size()>=32) return false;
        Id id=0,fit=0;
        if(std::sscanf(data.c_str()+pos,"%8x %8x",&id,&fit)!=2 || !id || !fit) return false;
        Piece p{};
        if(!resolve(id,fit,p)) return false;
        next.push_back(p);
        pos=end;
    }
    if(encode(actor,next)!=data) return false;
    out=std::move(next);
    return true;
}
} // namespace mmvf
