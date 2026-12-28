// Real event stamps, modal input and writes into the stand-in's synthetic
// store. Do not infer actual deformation from a successful control write.
int targetRow(uint32_t id){
    auto v=menu();
    for(int i=0;i<int(v.rows.size());++i){
        const auto& r=v.rows[i];
        if(r.act==lab::Target && modmee::shapes::channels[r.arg].more==id)return i;
    }
    return -1;
}
void custom(){
    look_mix::drain=false;
    auto v=menu();
    for(auto& r:v.rows)if(r.act==lab::Browse && r.arg==1){
        openBody(r);assert(lab::active() && lab::draft.custom && lab::draft.expanded);
        return;
    }
    assert(false);
}
void targetChecks(bool male){
    using namespace editor_input;
    const auto copy=g_subj.ptr;
    auto& store=body.at(copy);
    const auto stock=store;
    constexpr uint32_t back=0x083e8443,arm=0x37657a6b,m=0xefc858c0,l=0x74a5940e;
    constexpr uint32_t round=0x8a7d0c78,minus=0xb2efcb7f,hip=0x6c83d62b,biceps=0xc0fd5915;
    const uint32_t dormant=male?hip:biceps;
    auto reset=[&](){
        g_cc.page=P_BODY;g_cc.sel=0;g_cc_undo_key=0;
        g_cc_undo.clear();g_cc_redo={cc_snap_take()};g_cc_dirty=false;g_cc_note.clear();
    };
    auto clean=[](){assert(g_cc_undo.empty() && g_cc_redo.size()==1 && !g_cc_dirty);};
    auto abort=[](){CcPadHit b;b.b=true;send(b);assert(!lab::active() && !g_body_display.values);};
    g_cc_over={};g_finish={};
    reset();custom();
    int accepted=0,skipped=0,targets=0;
    for(const auto& ch:modmee::shapes::channels){
        const int row=targetRow(ch.more);
        if(male && !ch.male){assert(row==-1);continue;}
        if(row>=0)++targets;
        for(int sign:{1,-1}){
            const auto id=ch.less && sign<0?ch.less:ch.more;
            if(row<0){assert(!stock.count(id));++skipped;continue;}
            g_cc.sel=row;CcPadHit pad;pad.rt=sign>0;pad.lf=sign<0;
            send(pad);pass();clean();
            if(!stock.count(id)){
                ++skipped;assert(lab::draft.output.over.empty() && g_cc_note=="Unavailable");
                continue;
            }
            ++accepted;
            const float x=ch.less?.05f:.05f*sign;
            assert(lab::draft.output.over.size()==1 && std::abs(lab::draft.output.over.at(id)-x)<1.e-6f);
            checkMap({{id,x}});
            pad={};pad.a=true;send(pad);pass();checkMap({});
            assert(!lab::draft.output.changed && !menu().rows.at(row).changed);
        }
    }
    assert(accepted==(male?58:65) && skipped==(male?2:5) && targets==(male?29:33));
    assert(targetRow(dormant)==-1 && targetRow(0xf9dc7b4c)==-1);
    if(!male){
        const auto r=menu().rows.at(targetRow(round));
        assert(r.base==0 && r.value.ends_with("(+)"));
    }
    clean();abort();
    printf("PASS %s current-body targets %d, signed strokes and A resets %d, unsupported %d\n",
        male?"Jason":"Lucia",targets,accepted,skipped);
    g_cc_over={{m,.41f},{l,.26f},{dormant,.23f},{arm,.32f}};
    g_finish.v[finish::Fit]=67;g_finish.v[finish::ThighR]=112;
    g_regions[0].amount=.25f;g_regions[1].amount=-.3f;
    const auto start=g_cc_over;
    const auto finishStart=g_finish;
    const auto bytes=profile();
    reset();worn.item=44;
    g_cc.page=P_WD-3;g_cc.search="sleeve";g_wd_sel[3]=13;
    auto enter=menu().rows.front();assert(enter.act==lab::Enter);openBody(enter);
    assert(lab::fromClothes() && g_cc.page==P_BODY);
    const auto gen=g_wd_gen;
    custom();pass();checkMap(start);
    const auto row=targetRow(m);
    auto drag=event(Slider,row,0);
    auto stale=event(Press,4);
    send({}, {event(Slider,row,.75f),drag,stale});pass();
    assert(lab::active() && lab::draft.output.over.at(l)==1.5f && !lab::draft.output.over.count(m));
    g_cc.sel=row;assert(cc_focus_zone(menu())==body_camera::Waist);
    send({}, {event(Reset,row)});pass();checkMap(start);assert(!lab::draft.output.changed);
    send({}, {event(Slider,row,NAN)});assert(!lab::draft.output.changed);
    send({}, {drag,event(Slider,2,.65f)});pass();
    auto result=lab::draft.output.over;
    assert(std::abs(result.at(m)-.1435f)<.0001f && std::abs(result.at(l)-1.066f)<.0001f);
    assert(result.at(arm)==start.at(arm) && result.at(dormant)==start.at(dormant));
    CcPadHit y;y.y=true;send(y);pass();checkMap(start);
    send({}, {event(Press,5)});assert(lab::active());clean();
    send(y);pass();checkMap(result);
    for(bool* flag:{&asking,&delayed}){
        auto old=event(Press,4);*flag=true;lab::sync();send({}, {old});pass();
        assert(lab::draft.waiting && lab::draft.amount==65);checkMap(result);
        send({}, {event(Press,5)});clean();assert(worn.item==44 && profile()==bytes);
        auto late=event(Press,4);*flag=false;lab::sync();send({}, {late});
        assert(!lab::draft.waiting && lab::active());clean();
    }
    send({}, {event(Press,4)});pass();checkMap(result);
    assert(!lab::active() && g_cc_undo.size()==1 && g_cc_undo.front().over==start &&
        g_cc_redo.empty() && g_cc_dirty && g_cc_over==result && g_finish==finishStart);
    assert(g_regions[0].amount==0 && g_regions[1].amount==-.3f);
    load(profile());checkMap(g_cc_over);assert(g_finish==finishStart);
    openBody(menu().rows.front());assert(lab::restoreClothes() && !lab::fromClothes());
    assert(g_cc.search=="sleeve" && g_wd_sel[3]==13 && worn.item==44 && g_wd_gen==gen);
    g_cc.search.clear();g_cc_over=start;reset();
    custom();send({}, {drag});assert(!lab::draft.output.changed);
    for(int fault:{0,1,2,3,4}){
        if(!lab::active())custom();
        send({}, {event(Slider,targetRow(back),1)});
        auto old=event(Press,4);
        if(fault==0)++g_doll.h.id;
        if(fault==1)++g_load_over_gen;
        if(fault==2)++g_subj.since;
        if(fault==3)++g_wd_gen;
        if(fault==4)store.erase(back);
        send({}, {old});assert(!lab::active() && !g_body_display.values);
        clean();assert(profile()==bytes && worn.item==44);store=stock;
    }
    puts("PASS queued drag/Keep, exact pair reset, Y, 65% delayed delivery, stale actor/load/visit/wardrobe/store, fit, reload and Clothes return");
    auto& lib=shape_library::active();
    modmee::shapes::Shape imported;
    const std::string head=male?"Modmee shape 1 male\n":"Modmee shape 1 female\n";
    assert(imported.read(head+"Transfer\ngcmuscleback -1.2\n"+
        (male?"gchipwidth -0.5\n":"gcplasticbreasts -0.5\n")+"end\n",male));
    lib.entries={imported};lib.shown=true;++lib.revision;
    CcView directRows;shape_library::rows(directRows);
    delayed=true;shape_library::press(directRows.rows.back(),-1);clean();delayed=false;
    g_regions[0].amount=.15f;
    shape_library::press(directRows.rows.back(),-1);
    assert(g_regions[0].amount==.15f && g_regions[1].amount==0 && g_cc_over.at(back)==-.5f);
    g_cc_over=start;reset();
    begin();send({}, {event(Slider,1,1)});
    assert(lab::draft.output.limited==1 && lab::draft.output.skipped==1);
    auto issue=menu();
    assert(issue.rows[8].text=="Limited Back muscle -1.20 to -0.50");
    assert(issue.rows[9].text==(male?"Skipped Hip width -0.50":"Skipped Breast roundness -0.50"));
    send({}, {event(Press,7)});
    auto tune=event(Slider,targetRow(back),1);send({}, {tune});
    assert(!lab::draft.output.limited && lab::draft.output.over.at(back)==1.5f);
    send({}, {event(Slider,1,0),tune});assert(lab::draft.index==0 && lab::draft.output.over.at(back)!=1.5f);
    send({}, {event(Slider,1,1)});assert(lab::draft.output.over.at(back)==1.5f);
    if(!male){
        const auto r=targetRow(round);
        send({}, {event(Slider,r,.4f)});pass();
        assert(!lab::draft.output.skipped && std::abs(store.at(round)-.6f)<.0001f);
        send({}, {event(Reset,r)});assert(lab::draft.output.skipped==1);
    }
    send({}, {event(Reset,targetRow(back))});assert(lab::draft.output.limited==1);
    assert(lib.entries.front().values.front().value==-1.2f);
    send({}, {event(Press,5)});
    assert(g_cc_note.find("1 unavailable, 1 limited")!=std::string::npos);
    assert(g_cc_undo.size()==1 && g_cc_over.at(back)==-.5f && g_finish==finishStart);
    --savedLooks;
    reset();CcRow single;single.kind=1;single.act=A_CTL;
    single.arg=int(std::find_if(g_cc_ctls.begin(),g_cc_ctls.end(),[&](auto& c){return c.id==back;})-g_cc_ctls.begin());
    direct(single,false,0,-1,false);clean();
    store.erase(arm);CcRow macro;macro.kind=1;macro.act=A_MUSCLE;
    direct(macro,true,1,0,false);assert(g_cc_over.at(arm)==start.at(arm) && g_cc_over.at(back)==1.2f);
    assert(g_cc_undo.size()==1 && g_cc_note.find(male?"1 unavailable":"2 unavailable")!=std::string::npos);
    reset();direct(macro,true,1,0,false);clean();
    delayed=true;direct(macro,true,0,0,false);clean();delayed=false;
    assert(g_cc_over.at(dormant)==.23f && g_finish==finishStart && worn.item==44);
    puts("PASS signed limits, partial import details, per-shape drag ownership, slot receipt, macro bounds and dormant overrides");
    store=stock;g_regions={};g_finish={};g_cc_over.clear();lib={};reset();pass();checkMap({});
}
