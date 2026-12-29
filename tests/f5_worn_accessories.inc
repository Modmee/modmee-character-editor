// SPDX-License-Identifier: GPL-3.0-or-later
// The script host and UI are real. Only the two actors and their requested
// outfits, model pointers and slot publication are synthetic.
void exercise(int k,int index,bool native,bool longSleeve){
    using namespace gstudio;
    namespace ui=mgs::ui;
    auto& s=g_studio;
    auto rows=[&](){
        CcView v;
        s.rows([&](const ui::Row& r){cc_row(v,r.kind,r.text,r.act,r.arg,r.value);});
        accessory_info(v);
        return v;
    };
    auto find=[](const CcView& v,int act,int arg=-1){
        for(int i=0;i<int(v.rows.size());++i)
            if(v.rows[i].act==act&&(arg<0||v.rows[i].arg==arg))return i;
        return -1;
    };
    auto line=[](const CcView& v,const std::string& match){
        return std::any_of(v.rows.begin(),v.rows.end(),[&](auto& r){return r.text.find(match)!=std::string::npos;});
    };
    auto item=wd_arg_item(index);
    if(longSleeve)item.v^=0x1133u; // exact non-default state on an unindexed ID
    g_cfg.page_scroll=!longSleeve;
    const int sleeve=longSleeve?4:0;
    const auto& tops=wd_kind_list(sleeve);
    auto match=std::find_if(tops.begin(),tops.end(),[](auto i){return wd_fits(wd::PIECES[i],sex)&&wd::PIECES[i].name;});
    assert(match!=tops.end());
    const auto top=wd_arg_item(*match);
    g_cc.page=P_WD-3;g_cc.search="shirt";g_wd_sel[3]=4;g_wd_sel[4]=17;g_clothcolour={};
    g_wear={};g_open=true;g_sup={};g_wd_all=!native;g_wd_wear_any=native;
    if(!native)g_wear.kinds[k]={item};
    g_wear.kinds[sleeve]={top};::worn=g_wd_seen={item,top};playerList=::worn;
    auto original=g_wear.kinds;
    model(actor,item.h,true);model(g_doll.ptr,item.h,false);
    s.tick();
    auto select=[&](){
        settled();
        s.press(ui::WornList,0);
        auto v=rows();int i=find(v,ui::ChooseWorn,1);
        if(i<0)for(auto& r:v.rows)fprintf(stderr,"row %d %d %s\n",r.act,r.arg,r.text.c_str());
        assert(i>=0 && v.rows[i].text.find(wd_label(wd::PIECES[index]))!=std::string::npos);
        s.press(ui::ChooseWorn,v.rows[i].arg);accessory_focus();
        assert(s.accessory()&&s.accessory()->item==item.h&&s.accessory()->fit==item.v);
    };
    select();
    auto detail=rows();assert(find(detail,ui::WornOptions)>=0);
    assert(line(detail,"Player - model present   /   Preview - waiting for model"));
    model(g_doll.ptr,item.h,true);assert(line(rows(),"Preview - model present"));
    model(actor,item.h,false);assert(line(rows(),"Player - waiting for model   /   Preview - model present"));
    model(actor,top.h,true);assert(line(rows(),"Player - not worn   /   Preview - model present"));
    model(actor,item.h,true);
    model(g_doll.ptr,top.h,true);assert(line(rows(),"Preview - not worn"));
    memory.erase(g_doll.ptr+0x610);assert(line(rows(),"Preview - waiting for readback"));
    model(g_doll.ptr,item.h,true);
    for(int action:{ui::FitLayer,ui::NativeStyle,ui::Replacement,ui::LinkedWorn}){
        assert(find(detail,action)<0);s.press(action,1);
        assert(s.accessory()&&g_wear.kinds==original);
    }
    using Aim=body_camera::CloseUp;
    assert(g_ccam.closeup.aim==(k==23?Aim::Left:Aim::Front));
    int switchRow=find(detail,ui::ViewTurn,3);assert(switchRow>=0);
    s.press(ui::ViewTurn,3);accessory_focus();
    assert(g_ccam.closeup.aim==(k==23?Aim::Right:Aim::Side));
    s.press(ui::Back,0);accessory_focus();assert(!g_ccam.closeup.actor);
    auto v=rows();
    assert(ui::aim(s,v.rows,0).pick==find(v,ui::ChooseWorn,1));
    if(!g_cfg.page_scroll){
        assert(g_cc.sel==find(v,ui::ChooseWorn,1));
        g_cc.sel=0;rows();assert(g_cc.sel==0);
    }
    // The sleeve changes while a read is outstanding. No pending shortcut
    // or late completion may open the rack, put anything on or steal focus.
    select();
    const auto applied=applies;
    const auto beforePlayer=playerList;
    const auto otherKind=longSleeve?0:4;
    const auto& otherTops=wd_kind_list(otherKind);
    auto other=std::find_if(otherTops.begin(),otherTops.end(),[](auto i){
        return wd_fits(wd::PIECES[i],sex)&&wd::PIECES[i].name;
    });
    assert(other!=otherTops.end());
    completeRead=false;
    g_now+=.2;g_host.t+=.2;s.tick();
    assert(line(rows(),"Pending")&&find(rows(),ui::WornOptions)<0);
    s.press(ui::WornOptions,1);
    assert(g_cc.page==P_WD-3);
    s.press(ui::Back,0);accessory_focus();
    assert(!g_ccam.closeup.actor&&s.page==ui::Page::Wearing);
    if(longSleeve)s.press(ui::Back,0);
    ::worn[1]=wd_arg_item(*other);
    completeRead=true;settled();accessory_focus();
    assert(s.page==(longSleeve?ui::Page::Home:ui::Page::Wearing));
    assert(!s.accessory()&&!g_ccam.closeup.actor&&!worn_route.active());
    if(!longSleeve){
        auto returned=rows();
        assert(s.worn_focus()>=0&&returned.rows[ui::aim(s,returned.rows,0).pick].key==item.h);
    }
    assert(g_wear.kinds==original&&playerList==beforePlayer&&applies==applied&&!g_sup.active());
    ::worn[1]=top;
    select();
    auto selected=*s.accessory();
    for(int test=0;test<14;++test){
        auto before=g_wear;
        switch(test){
            case 0:g_subj.ptr++;break;
            case 1:g_subj.h.hi++;break;
            case 2:g_load_now=true;break;
            case 3:g_game_cut=true;break;
            case 4:g_cc.cmp=true;break;
            case 5:g_wd_gen++;break;
            case 6:completeRead=false;break;
            case 7:++::worn[0].v;break;
            case 8:g_wear.kinds[k]={item,item};break;
            case 9:g_wear.kinds[24]={item};break;
            case 10:++g_load_over_gen;break;
            case 11:g_wear_cross=true;break;
            case 12:++g_subj.since;break;
            case 13: ::worn.push_back(item);break;
        }
        assert(!g_host.open_options(selected)&&g_cc.page==P_WD-3&&g_clothcolour.kind==-1);
        if(test==5)--g_wd_gen;
        if(test==10)--g_load_over_gen;
        if(test==12)--g_subj.since;
        g_wear=before;g_wear_cross=g_cc.cmp=g_game_cut=g_load_now=false;completeRead=true;
        g_subj.ptr=g_doll.ptr;g_subj.h=g_doll.h;::worn=g_wd_seen;
    }
    auto open=[&](){
        settled();
        s.press(ui::WornOptions,1);accessory_focus();
        assert(!g_open&&g_cc.page==P_WD-4&&g_wd_sel[4]==k&&g_clothcolour.kind==k&&g_cc.search.empty());
        assert(g_ccam.closeup.actor==g_doll.ptr);
        CcView rack;
        assert(accessory_colours(rack));
        return rack;
    };
    auto rack=open();int alt=-1,base=find(rack,A_WD_PIECE,index);
    assert(base>=0&&rack.rows[base].on&&accessory_press(rack.rows[base])&&g_wear.kinds==original);
    rack.sel=base;rack.enter="Take off";rack.esc="Close";accessory_hints(rack);
    assert(rack.enter=="Current"&&rack.esc=="Back");
    for(int i=0;i<int(rack.rows.size());++i){
        const auto& r=rack.rows[i];
        if(r.act!=A_WD_PIECE)continue;
        const auto& p=wd::PIECES[r.arg];
        assert(p.cat==k&&p.sex==wd::PIECES[index].sex&&p.name==wd::PIECES[index].name);
        if(!r.on)alt=i;
    }
    assert(alt>=0);
    assert(accessory_press(rack.rows[find(rack,ui::ViewTurn)]));accessory_focus();
    assert(g_ccam.closeup.aim==(k==23?Aim::Right:Aim::Side)&&g_wear.kinds==original);
    auto change=rack.rows[alt];
    auto stale=change;++stale.transaction;assert(accessory_press(stale)&&g_wear.kinds==original);
    stale=change;stale.arg=int(wd_find(top.h)-wd::PIECES);assert(accessory_press(stale));
    auto changed=item;++changed.v;
    g_wear.kinds[k]={changed};::worn[0]=changed;
    assert(accessory_press(change));g_wear.kinds=original;::worn[0]=item;
    const auto pick=wd_arg_item(change.arg);
    // No hover may change focus or apply a pick before the dwell expires.
    for(int i=0;i<40;++i){rack.sel=i%2?base:alt;g_now+=.02;su_prev_tick(rack);}
    assert(!g_sup.active()&&g_wear.kinds==original);
    auto hover=[&](){
        rack.sel=alt;g_now+=.01;su_prev_tick(rack);g_now+=.31;su_prev_tick(rack);
        assert(g_sup.active()&&g_sup.piece==change.arg&&g_wear.kinds.at(k)==Outfit{pick});
        assert(g_wear.kinds.at(sleeve)==Outfit{top}&&playerList==g_wd_seen);
        CcView preview;assert(accessory_colours(preview)&&line(preview,"Preview - "+wd_arg_label(change.arg)));
        preview.sel=alt;preview.rows[base].on=false;accessory_hints(preview);
        assert(preview.enter=="Keep");
        assert(find(preview,A_WD_PIECE,change.arg)==alt&&preview.rows[base].on);
    };
    hover();
    g_tb.on=true;g_wd_bake_saved=&g_tb.saved;
    accessory_focus();assert(worn_route.active()&&g_ccam.closeup.actor==g_doll.ptr);
    assert(accessory_back());accessory_focus();
    assert(!g_tb.on&&!g_wd_bake_saved&&!g_sup.active()&&g_wear.kinds==original&&g_open&&s.page==ui::Page::Wearing);
    assert(g_cc.page==P_WD-3&&g_wd_sel[4]==17&&g_wd_sel[3]==4&&g_cc.search=="shirt"&&!g_ccam.closeup.actor);
    g_cc.search.clear(); // cc_build drops the filter when a page changes
    settled();v=rows();assert(g_cc.search=="shirt"&&ui::aim(s,v.rows,0).pick==find(v,ui::ChooseWorn,1));
    if(!g_cfg.page_scroll)assert(g_cc.sel==find(v,ui::ChooseWorn,1));
    if(native){
        // The trial is still on the copy when Back arrives. No delayed row
        // may identify the cancelled colour as worn, even after a new list.
        select();rack=open();hover();
        ::worn[0]=g_wd_seen[0]=pick;
        assert(accessory_back());accessory_focus();
        settled();auto waiting=rows();
        assert(line(waiting,"Restoring the preview")&&!line(waiting,wd_arg_label(change.arg)));
        assert(waiting.rows[ui::aim(s,waiting.rows,0).pick].act==ui::WornList);
        s.press(ui::WornList,0);
        assert(line(rows(),"Restoring the preview")&&find(rows(),ui::ChooseWorn,1)<0);
        ::worn[0]=g_wd_seen[0]=item;
    }
    select();rack=open();hover();
    assert(!accessory_press(change)&&su_prev_press(change));
    assert(!g_sup.active()&&g_wear.kinds.at(k)==Outfit{pick});
    CcView pending;assert(accessory_colours(pending));
    pending.sel=find(pending,A_WD_PIECE,change.arg);
    assert(pending.sel>=0);accessory_hints(pending);
    assert(line(pending,"Pending - ")&&!pending.rows[pending.sel].on&&pending.enter=="Pending");
    assert(accessory_press(pending.rows[pending.sel])&&g_wear.kinds.at(k)==Outfit{pick});
    ::worn[0]=pick;
    assert(accessory_press(rack.rows[find(rack,ui::Back)]));accessory_focus();
    assert(g_wear.kinds.at(k)==Outfit{pick}&&g_wear.kinds.at(sleeve)==Outfit{top});
    settled();v=rows();assert(line(v,wd_arg_label(change.arg)));
    assert(s.worn_focus()>=0&&v.rows[ui::aim(s,v.rows,0).pick].key==pick.h);
    for(auto bad:{Outfit{item,item},Outfit{item,pick},Outfit{item,{0xf1331234,1}},Outfit{{0xf1331234,1}}}){
        g_wear.kinds[k]=bad;s.press(ui::WornList,0);v=rows();
        assert(line(v,"Read only")&&find(v,ui::ChooseWorn,1)<0);
        s.press(ui::ChooseWorn,1);assert(!s.accessory()&&s.page==ui::Page::Wearing);
    }
    printf("PASS %s %s %s %s sleeves. Family, focus, status, manual switch, Back, cancellation, Keep, 14 stale guards, sleeve switch during read, pending Keep, stacks and unknown IDs\n",
        sex==1?"Lucia":"Jason",WD_SHORT[k],native?"native":"picked",longSleeve?"long":"short");
}
