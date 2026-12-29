// SPDX-License-Identifier: GPL-3.0-or-later
// GameHost. A named shop ID is the only anchor we can take into the stock
// colour picker. Never promote an internal kit part, a donor or a shared slot.
    bool owns_accessory(const mgs::worn::Choice& x){
        return lead() && !g_cc.cmp && !in_load() && !g_game_cut && !g_wear_cross && g_cc_who==g_who_played &&
               wd_played_copy(g_doll) && !g_doll.veiled && g_doll.st==CcDoll::On &&
               x.copy && cc_pose_target()==x.copy && x.since==g_subj.since &&
               uint64_t(g_subj.h.lo)==x.lo && uint64_t(g_subj.h.hi)==x.hi &&
               identity()==x.visit;
    }
    // After a native try-on the cancelled colour can still be on the copy.
    // Keep the original identity through repeated refreshes until readback,
    // a new wardrobe change or a new visit.
    mgs::worn::Choice restoring{};
    void accessories(std::vector<mgs::worn::Choice>& out,const WearSet& w){
        // wd_ui_sex() still describes Clothes here. Page 4 has a separate
        // browse filter, and the mask rack always shows both cuts.
        const int sex=g_wd_all?0:wd_body_sex();
        const auto kinds=wd_page_kinds(4,sex);
        if(restoring.item&&(restoring.revision!=g_wd_gen||restoring.visit!=identity()||
           restoring.copy!=g_doll.ptr||restoring.since!=g_subj.since))restoring={};
        std::vector<Item> actual;
        bool read=false,complete=false;
        for(int k:{19,23}){
            const auto items=w.has(k)?w.kinds.at(k):wd_worn_in(observed.items,k);
            if(restoring.item&&restoring.category==k&&!w.has(k)&&
               (items.size()!=1||items.front()!=Item{restoring.item,restoring.fit})){
                auto waiting=restoring;
                waiting.locked="Restoring the preview. Refresh worn items.";
                out.push_back(std::move(waiting));
                continue;
            }
            for(auto i:items){
                if(!w.has(k)&&wd_kind_of(i.h)!=k)continue;
                const auto* p=wd_find(i.h);
                const auto label=p&&p->cat==k?wd_label(*p):mgs::hex32(i.h);
                mgs::worn::Choice x{i.h,i.v,0,0,0,k,std::string(WD_SHORT[k])+" / "+label,g_doll.ptr,g_wd_gen};
                x.visit=identity();x.lo=g_subj.h.lo;x.hi=g_subj.h.hi;x.since=g_subj.since;
                if(items.size()!=1)
                    x.locked="Multiple pieces. Leave one in Accessories to edit colours.";
                else if(!i.h||!p||p->cat!=k||!p->name)
                    x.locked="No verified stock colour family.";
                else if(!owns_accessory(x)||su_tryon_on()||wd_copy_asking()||wd_awaiting_read()||
                        g_wd_fitting.current()||!wd_kits_ready()||!g_wd_slots_done)
                    x.locked="Waiting for the wardrobe. Refresh worn items.";
                else if(std::find(kinds.begin(),kinds.end(),k)==kinds.end()||
                        clothcolour_current(w,k,k==19?0:sex)!=p||!wd_marked(items,wd_catalog_item(i.h))||
                        wd_own_cut(int(p-wd::PIECES),wd_clothing_body())!=int(p-wd::PIECES))
                    x.locked="This variant is unavailable with the current accessory filter.";
                for(const auto& [other,rows]:w.kinds)
                    if(other!=k&&wd_item_in(rows,i.h))x.locked="Shared item identity.";
                if(x.locked.empty()){
                    if(!read){actual=capture(g_subj.h,&complete);read=true;}
                    const auto shown=wd_worn_in(actual,k);
                    if(!complete)x.locked="Waiting for readback. Refresh worn items.";
                    else if(shown.size()>1)x.locked="Multiple pieces on the preview. Leave one before editing.";
                    else if(shown.empty()||shown.front()!=i)x.locked="Preview differs from this pick. Refresh worn items.";
                    else if(restoring.category==k)restoring={};
                }
                out.push_back(std::move(x));
            }
        }
    }
    bool current_accessory(const mgs::worn::Choice& x){
        if(!owns_accessory(x)||g_wd_gen!=x.revision||!outfit_ready())return false;
        std::vector<mgs::worn::Choice> now;
        accessories(now,wd_cur());
        return std::count(now.begin(),now.end(),x)==1;
    }
