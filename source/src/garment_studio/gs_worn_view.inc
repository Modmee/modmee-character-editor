// SPDX-License-Identifier: GPL-3.0-or-later
// Included inside gstudio. The native wardrobe still owns preview, Keep and
// Undo. This shortcut only offers the exact compatible stock family.
struct WornRoute {
    mgs::worn::Choice origin;
    int prior=0;
    std::string search;
    int angle=-1;
    uint64_t request=0;
    Item confirmed()const{
        const int k=origin.category;
        const auto* prior=g_sup.committed(su_owner());
        const auto& kept=prior?*prior:wd_cur();
        const auto items=kept.has(k)?kept.kinds.at(k):wd_worn_in(prior?g_sup.cover_base:g_wd_seen,k);
        if(items.size()!=1||!wd_find(items[0].h)||!wd_marked(items,wd_catalog_item(items[0].h)))return {};
        for(const auto& [other,rows]:kept.kinds)
            if(other!=k&&wd_item_in(rows,items[0].h))return {};
        return items.front();
    }
    bool pending(Item item)const{
        if(g_sup.committed(su_owner()))return false;
        if(g_wd_copy_gen!=g_wd_gen||wd_copy_asking()||wd_awaiting_read()||g_wd_fitting.current())return true;
        bool complete=false;
        const auto items=wd_worn_in(capture(g_subj.h,&complete),origin.category);
        return !complete||items.size()!=1||items.front()!=item;
    }
    bool active()const{
        return origin.item && g_cc.page==P_WD-4 && g_wd_sel[4]==origin.category &&
               g_clothcolour.kind==origin.category && g_clothcolour.who==g_cc_who &&
               !g_clothcolour.cross;
    }
} worn_route;
void remember_colours(const mgs::worn::Choice& x){
    worn_route={x,g_wd_sel[4],g_cc.search,g_studio.angle(),g_studio.frame_request()};
}
void accessory_focus(){
    if(tb_busy())return; // the thumbnail rack owns the camera and copy
    auto& close=g_ccam.closeup;
    const auto* x=g_open&&g_cc.page==P_WD-3?g_studio.accessory():nullptr;
    if(worn_route.active())x=&worn_route.origin;
    else if(worn_route.origin.item)worn_route={};
    if(!x||!g_cfg.additem||!g_host.owns_accessory(*x)||
       (g_open&&x->revision!=g_wd_gen)){
        close.leave(g_ccam,g_ccam_behind);
        if(worn_route.origin.item){worn_route={};g_clothcolour={};}
        return;
    }
    if(!g_ccam.held)return;
    using Aim=body_camera::CloseUp;
    const int angle=g_open?g_studio.angle():worn_route.angle;
    const auto target=x->category==23?(angle==1?Aim::Right:Aim::Left):(angle==1?Aim::Side:Aim::Front);
    close.select(g_ccam,g_ccam_behind,x->copy,target,g_open?g_studio.frame_request():worn_route.request,
                 g_su_autoframe,angle>=0);
}

// Read only the selected ID, independently on the played body and copy.
// As in garment_picture.inc, model presence says nothing about occlusion.
const char* accessory_model(uintptr_t body,uint32_t item){
    using clothing_rgb::ptrAt;
    uintptr_t handler=0,look=0,list=0,models=0;
    uint32_t n=0,count=0;
    if(!clothing_rgb::valid(body)||!ptrAt(body+0x28,handler)||!ptrAt(handler+0x150,look)||
       !rd(look+0x1c,n)||!n||n>224||!ptrAt(look+0x20,list)||!rd(look+0x28,count)||
       count<n||!ptrAt(look+0x30,models))return "waiting for readback";
    bool found=false,present=false;
    for(uint32_t i=0;i<n;++i){
        uint32_t h=0;
        if(!rd(list+0x110*i+0x10,h))return "waiting for readback";
        if(h!=item)continue;
        if(found)return "ambiguous";
        found=true;
        for(int j=0;j<3;++j){
            uintptr_t model=0;
            if(!rd(models+80*i+24*j,model)||(model&&!clothing_rgb::valid(model)))return "waiting for readback";
            present|=model!=0;
        }
    }
    return !found?"not worn":present?"model present":"waiting for model";
}
std::string accessory_status(const mgs::worn::Choice& x,Item item){
    if(!g_host.owns_accessory(x))return "Preview changed. Return to worn items.";
    const auto player=real_player_ptr();
    const auto* real=player&&ped_ptr_by_handle(real_player_ped())==player?
        accessory_model(player,item.h):"waiting for readback";
    const auto* copy=wd_copy_asking()||wd_awaiting_read()?"waiting for readback":accessory_model(x.copy,item.h);
    return std::string("Player - ")+real+"   /   Preview - "+copy;
}
void accessory_info(CcView& v){
    if(g_studio.page!=mgs::ui::Page::Wearing)return;
    // The main page builder clears search on a tab change. Restore it here,
    // and aim once even if opening pages at their first studio row is off.
    if(g_studio.take_worn_return(g_cc.search)&&!g_cfg.page_scroll&&g_studio.worn_focus()>=0)
        g_cc.sel=mgs::ui::aim(g_studio,v.rows,std::max(0,v.studio)).pick;
    const auto* x=g_studio.accessory();
    for(auto& r:v.rows){
        if(r.act!=mgs::ui::ChooseWorn&&r.act!=mgs::ui::WornOptions&&r.act!=mgs::ui::ViewTurn)continue;
        const auto* item=r.act==mgs::ui::ChooseWorn?g_studio.listed_accessory(r.arg):x;
        if(!item)continue;
        r.key=item->item;r.transaction=(uint64_t(item->revision)<<32)|item->fit;
    }
    if(x){
        cc_row(v,4,accessory_status(*x,{x->item,x->fit}));
        const auto next=std::find_if(v.rows.begin(),v.rows.end(),[](const auto& r){return r.act==mgs::ui::WornOptions;});
        if(next!=v.rows.end())std::rotate(next,v.rows.end()-1,v.rows.end());
    }
}
bool accessory_allowed(int i){
    const auto& x=worn_route.origin;
    if(i<0||size_t(i)>=std::size(wd::PIECES))return false;
    const auto* base=wd_find(x.item);
    const auto& p=wd::PIECES[i];
    if(!base||p.cat!=x.category||p.name!=base->name||p.sex!=base->sex||!wd_usable(p))return false;
    if(wd_own_cut(i,wd_clothing_body())!=i)return false;
    if(p.h==x.item)return true;
    // Watches toggle in a stack. Without a shared place a second colour
    // would be added beside the original instead of replacing it.
    return x.category!=23||wd_share_place(wd_places(p.h),wd_places(x.item));
}
bool accessory_colours(CcView& v){
    if(!worn_route.active())return false;
    const auto& x=worn_route.origin;
    const int k=x.category;
    cc_row(v,2,std::string(WD_SHORT[k])+" / Colours & patterns");
    cc_row(v,0,"Back to worn items",mgs::ui::Back);
    if(!g_host.owns_accessory(x)){
        cc_row(v,4,"Preview changed. Reopen worn items.");return true;
    }
    // Hover changes wd_cur(). The committed rack, including a native item
    // from before the first hover, determines the family and the on mark.
    const auto kept=worn_route.confirmed();
    const auto* base=wd_find(kept.h);
    if(!base||!accessory_allowed(int(base-wd::PIECES))||(k!=19&&!wd_fits(*base,wd_ui_sex()))){
        cc_row(v,4,"Item changed. Go back and select it again.");return true;
    }
    Item shown=kept;
    const bool trying=g_sup.committed(su_owner())&&accessory_allowed(g_sup.piece);
    if(trying)shown=wd_arg_item(g_sup.piece);
    const bool pending=!trying&&worn_route.pending(kept);
    cc_row(v,4,std::string(trying?"Preview - ":pending?"Pending - ":"Worn - ")+wd_label(*wd_find(shown.h)));
    cc_row(v,4,accessory_status(x,shown));
    const bool other=worn_route.angle==1;
    cc_row(v,0,k==23?(other?"View left wrist":"View right wrist"):(other?"View front":"View side"),
           mgs::ui::ViewTurn,other?0:1,"Close-up");
    cc_row(v,3,g_cc.search,A_SEARCH,0,"Search presets");
    WearSet anchor;
    anchor.kinds[k]={kept};
    const auto first=v.rows.size();
    clothcolour_rows(v,k,k==19?0:wd_ui_sex(),anchor,accessory_allowed);
    for(size_t i=first;i<v.rows.size();++i)if(v.rows[i].act==A_WD_PIECE)
        v.rows[i].transaction=(uint64_t(kept.h)<<32)|kept.v;
    v.keys="Enter keeps a preset   Esc / B back to worn items";
    return true;
}
// The ordinary watch rack offers Add / Take off and only marks explicit
// picks during a try-on. In this shortcut the native watch is an anchor too.
void accessory_hints(CcView& v){
    if(!worn_route.active())return;
    if(v.esc=="Close")v.esc="Back";
    const auto kept=worn_route.confirmed();
    if(!kept.h)return;
    const bool pending=worn_route.pending(kept);
    for(int i=0;i<int(v.rows.size());++i){
        auto& r=v.rows[i];
        if(r.act!=A_WD_PIECE||!wd_arg_ok(r.arg))continue;
        if(wd_arg_item(r.arg).h==kept.h){
            r.on=!pending;r.value=pending?"pending":"on now";
        }
        if(v.sel==i)v.enter=r.on?"Current":wd_arg_item(r.arg).h==kept.h?"Pending":"Keep";
    }
}
bool accessory_back(){
    if(!worn_route.active())return false;
    if(tb_busy())tb_stop("back to worn items");
    const auto route=std::exchange(worn_route,WornRoute{});
    g_clothcolour={};
    if(!g_host.owns_accessory(route.origin))return true;
    const auto* prior=g_sup.committed(su_owner());
    const bool nativeTrial=prior&&!prior->has(route.origin.category);
    su_prev_back("back to worn items");
    if(nativeTrial){
        g_host.restoring=route.origin;
        g_host.restoring.revision=g_wd_gen;
    }
    g_wd_sel[4]=route.prior;g_cc.page=P_WD-3;
    g_cc.search=route.search;g_wd_keep_search=true;
    g_cc.sel=0;++g_cc.top;
    g_open=true;
    auto back=route.origin;
    if(const Item kept=route.confirmed();!nativeTrial&&kept.h){
        back.item=kept.h;
        back.fit=kept.v;
    }
    g_studio.return_to_worn(back,route.search);
    return true;
}
bool accessory_press(const CcRow& r){
    if(!worn_route.active())return false;
    if(r.act==mgs::ui::Back)return accessory_back();
    if(!g_host.owns_accessory(worn_route.origin))return true;
    if(r.act==mgs::ui::ViewTurn){
        if(r.arg==0||r.arg==1){worn_route.angle=r.arg;++worn_route.request;}
        return true;
    }
    if(r.act!=A_WD_PIECE)return false;
    const auto kept=worn_route.confirmed();
    if(!kept.h||r.transaction!=((uint64_t(kept.h)<<32)|kept.v)||!accessory_allowed(r.arg))return true;
    // A second press on an equipped watch normally removes it. This is
    // the colour picker, so returning to that row just cancels the trial.
    if(r.on||wd_arg_item(r.arg).h==kept.h){su_prev_back("original accessory");return true;}
    return false;
}
