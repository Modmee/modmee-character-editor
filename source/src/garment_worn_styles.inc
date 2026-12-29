// SPDX-License-Identifier: GPL-3.0-or-later
    // A separately attached layer is evidence only on this exact owner.
    bool worn_layer(Item on){
        if(g_wd_outer.who!=g_cc_who||g_wd_outer.load!=g_load_over_gen||
           !g_wd_outer.selected(g_wear)||!g_wd_outer.confirmed(g_subj.ptr,on.h))return false;
        int confirmed=0;
        for(const auto& a:garment_visual::layers)if(a.item.h==on.h){
            if(a.phase!=garment_visual::Following||a.item!=on||a.view.source!=g_subj.ptr||
               a.view.lead!=g_cc_who||a.view.load!=g_load_over_gen||!garment_visual::ours(a)||
               !garment_visual::av::attached(a.view))return false;
            bool complete=false;
            auto now=capture(a.view.copy,&complete);
            if(!complete||now.size()!=1||now.front()!=on)return false;
            ++confirmed;
        }
        return confirmed==1;
    }
    // Two complete reads across ticks. A selected row, a submitted collection
    // and a transient hover are never evidence that the item is on the copy.
    struct WornSample {
        wardrobe::Target target{};
        uint32_t revision=0;
        std::vector<Item> items;
        double since=0;
    } observed;
    uint32_t outfit_revision() override {return g_wd_gen;}
    uintptr_t outfit_actor() override {return g_subj.ptr;}
    bool outfit_ready() override {
        auto wait=[&]{observed={};return false;};
        if(!lead()||!g_cc.open||g_cc.page!=P_WD-3||g_cc_who!=g_who_played||g_wear_cross||
           !wd_played_copy(g_doll)||g_doll.st!=CcDoll::On||g_doll.mir||g_doll.veiled||
           g_game_cut||g_bs_on||in_load()||!g_pending.empty()||su_tryon_on()||full_pending(g_cc_who)||
           g_wd_fitting.current()||wd_copy_asking()||wd_awaiting_read()||g_wd_copy_gen!=g_wd_gen||
           !g_subj.h.valid()||ped_ptr_by_handle(g_subj.h)!=g_subj.ptr)return wait();
        const auto target=wd_target(g_doll);
        const auto revision=g_wd_gen;
        bool complete=false;
        auto actual=capture(g_subj.h,&complete);
        if(!complete||actual.empty())return wait();
        for(int i=0;i<g_wd_outer.count;++i){
            const auto& pair=g_wd_outer.rows[i];
            if(!pair.matches(g_wear))continue;
            if(contains(actual,pair.extra.h)||!worn_layer(pair.extra)){
                if(!g_wd_outer.failed&&g_now<g_wd_outer.until)return wait();
                continue;
            }
            actual.push_back(pair.extra);
        }
        if(target!=wd_target(g_doll)||revision!=g_wd_gen||ped_ptr_by_handle(g_subj.h)!=target.actor)return wait();
        if(observed.target!=target||observed.revision!=revision||g_now<observed.since||
           !wd_exact_same(observed.items,actual)){
            observed={target,revision,std::move(actual),g_now};
            return false;
        }
        return g_now-observed.since>=.10;
    }
    // Published single-piece native styles only. Stay on the normal picker
    // path for state changes, including fit confirmation, Undo and rollback.
    std::vector<mgs::worn::Style> styles(const mgs::worn::Choice& x) override {
        std::vector<mgs::worn::Style> out;
        if(x.vf()||!lead()||!g_stack_clothes||g_cc.cmp||g_cc_who!=g_who_played||g_wear_cross||
           !g_subj.on||g_subj.cross||g_subj.ptr!=g_doll.ptr||!g_subj.ptr||
           !g_wd_extra_done||!g_wd_slots_done||g_wd_fitting.current()||su_tryon_on()||
           x.category<0||x.category>5||size_t(x.category)>=g_wd_extra_kind.size())return out;
        const auto* p=wd_find(x.item);
        const int body=wd_clothing_body();
        const Item on{x.item,x.fit};
        if(!p||!p->style||p->cat!=x.category||!wd_fits(*p,body)||!wd_outer_eligible(on))return out;
        auto& w=wd_cur();
        if(w.has(x.category)&&w.kinds.at(x.category).size()!=1)return out;
        for(const auto& [kind,items]:w.kinds)
            if(kind!=x.category&&std::any_of(items.begin(),items.end(),[&](auto i){return i.h==x.item;}))return out;
        auto pieces=wd_worn_in(w.has(x.category)?w.kinds.at(x.category):g_wd_seen,x.category);
        if(pieces.size()!=1||pieces.front()!=on)return out;
        auto offer=[&](int arg,const std::string& label){
            if(!wd_arg_ok(arg)||wd_arg_kind(arg)!=x.category||wd_garment_arg(arg,body)!=arg)return;
            const auto pick=wd_arg_item(arg);
            if(wd_state_change(on,pick))out.push_back({arg,pick.v,label});
        };
        offer(int(p-wd::PIECES),"Original style");
        for(auto index:g_wd_extra_kind[x.category]){
            if(size_t(index)>=g_wd_extra.size())continue;
            const auto& r=g_wd_extra[index];
            if(r.h==x.item&&r.stock&&r.stock->shop&&r.stock->original==p->style&&
               r.stock->family==1+int(p-wd::PIECES)&&wd_extra_visible(r,body)&&wd_stock_ready(r))
                offer(WD_XARG+int(index),r.stock->caption);
        }
        return out;
    }
    bool change_style(const mgs::worn::Choice& x,const mgs::worn::Style& style) override {
        const auto allowed=styles(x);
        if(!g_pending.empty()||g_wd_bake_saved||wd_copy_asking()||wd_awaiting_read()||
           std::find(allowed.begin(),allowed.end(),style)==allowed.end()||g_cc.page!=P_WD-3||
           !g_subj.h.valid()||ped_ptr_by_handle(g_subj.h)!=g_subj.ptr||in_load())return false;
        bool complete=false;
        const auto actual=capture(g_subj.h,&complete);
        if(!complete)return false;
        const Item on{x.item,x.fit};
        auto n=std::count_if(actual.begin(),actual.end(),[&](auto i){return i.h==x.item;});
        if(n==1){
            if(std::find(actual.begin(),actual.end(),on)==actual.end()||g_wd_outer.includes(x.item))return false;
        }else{
            if(n||!worn_layer(on))return false;
        }
        CcRow r;r.act=A_WD_PIECE;r.arg=style.arg;
        const auto revision=g_wd_gen;
        cc_press(r,-1);
        const auto& selected=wd_cur();
        if(g_wd_gen==revision || !selected.has(x.category))return false;
        const auto& row=selected.kinds.at(x.category);
        return row.size()==1 && row.front()==Item{x.item,style.state};
    }
