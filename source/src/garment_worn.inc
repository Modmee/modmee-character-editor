// SPDX-License-Identifier: GPL-3.0-or-later
// Script thread only. Never spawn, relink or repartition a layer here.
using Mirror=mgs::worn::Mirror;
Mirror mirrors[WdOuter::limit];
uint64_t fitSequence=0;
int indexOf(const Layer& a){return int(&a-layers);}
mgs::worn::Binding binding(int i){
    const auto& x=g_wd_outer.rows[i];
    auto h=real_player_ped();
    return {g_cc_who,g_load_over_gen,x.extra.h,x.extra.v,x.base.h,x.base.v,x.outer,x.depth,real_player_ptr(),uint64_t(h.lo),uint64_t(h.hi)};
}
bool distinctStore(const Layer& a,uintptr_t dst){
    for(const auto& other:layers)if(&other!=&a&&other.view.model&&
        (other.view.model==a.view.model||store_of(other.view.model)==dst))return false;
    return true;
}
bool candidate(int i){
    auto& set=g_wd_outer;
    if(i>=set.count||!g_cfg.additem||!g_stack_clothes||set.failed||!set.selected(g_wear)||
       set.who!=g_cc_who||set.who!=g_who_played||set.load!=g_load_over_gen||
       !real_player_ptr()||g_cc.cmp||g_pe.on||g_wear_cross||g_npc_browse||in_load())return false;
    auto h=real_player_ped();
    if(!h.valid()||ped_ptr_by_handle(h)!=real_player_ptr())return false;
    const auto& r=set.rows[i];
    if(!r.extra.h||r.extra.h==r.base.h||!wd_outer_eligible(r.extra)||
       !mgs::worn::fit_category(r.outer)||wd_kind_of(r.extra.h)!=r.outer)return false;
    int count=0;
    for(const auto& [k,items]:g_wear.kinds)
        for(const auto& item:items)if(item.h==r.extra.h)++count;
    for(int j=0;j<set.count;++j)if(j!=i&&set.rows[j].extra.h==r.extra.h)return false;
    return count==1;
}
Mirror* editing(const mgs::worn::Choice& x){
    if(x.vf()||!g_cc.open||g_cc.page!=P_WD-3||!g_subj.on||!g_shape_ok||g_subj.cross)return nullptr;
    for(int i=0;i<g_wd_outer.count;++i){
        auto& m=mirrors[i];auto& a=layers[i];
        if(!m.matches(x)||m.key!=binding(i)||!candidate(i)||g_now<m.audit||g_now-m.audit>.75||
           a.phase!=Following||!a.posing||!a.view.linked||a.view.source!=g_subj.ptr||
           a.view.load!=g_load_over_gen||a.view.lead!=g_cc_who||g_wd_outer.rows[i].shown!=a.view.source||
           a.item!=g_wd_outer.rows[i].extra||a.base!=g_wd_outer.rows[i].base||
           !m.store||store_of(a.view.model)!=m.store||store_of(a.view.source)==m.store||
           store_of(real_player_ptr())==m.store||!distinctStore(a,m.store))continue;
        return &m;
    }
    return nullptr;
}
// syncFit already required the maker, current player or preview, ownership,
// attachment, live pose, separate stores and a single garment. Require its
// exact state as well, including states the ordinary mirror treats as equal.
template<class List>
Mirror* observe(Layer& a,uintptr_t dst,const List& from,const List& to){
    int i=indexOf(a);auto& m=mirrors[i];
    if(!candidate(i)||a.item!=g_wd_outer.rows[i].extra||a.base!=g_wd_outer.rows[i].base||
       !a.posing||a.phase!=Following||a.view.load!=g_load_over_gen||a.view.lead!=g_cc_who||
       g_wd_outer.rows[i].shown!=a.view.source||!distinctStore(a,dst)){
        m.detach();return nullptr;
    }
    bool complete=false;
    auto copy=capture(a.view.copy,&complete);
    if(!complete||copy.size()!=1||copy.front()!=a.item){m={};return nullptr;}
    std::vector<mgs::worn::Axis> axes;
    auto one=[](const auto& list,uint32_t id)->const Dof*{
        const Dof* result=nullptr;
        for(const auto& d:list)if(d.id==id){
            if(result||!d.has||!std::isfinite(d.value)||d.value<CC_MIN_CTL||d.value>CC_MAX_CTL)return nullptr;
            result=&d;
        }
        return result;
    };
    for(const auto& c:CC_NAMES){
        auto* s=one(from,c.id);auto* d=one(to,c.id);
        if(s&&d)axes.push_back({c.id,c.label,c.group,s->value,d->value});
    }
    m.bind(binding(i),dst,std::move(axes),g_now,fitSequence);
    if(!g_cc.open||g_cc.page!=P_WD-3)m.preview.reset();
    if(!m.supports(m.current())){m.blocked=true;return nullptr;}
    return &m;
}
