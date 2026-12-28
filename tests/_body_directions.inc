// Both real lead lists and synthetic measured files. Synthetic IDs are a
// compatibility test, never evidence that a retail rig has those channels.
void unavailableDirections(bool male){
    namespace shapes=modmee::shapes;
    namespace fs=std::filesystem;
    auto& lib=shape_library::active();
    const auto savedDir=g_dir;
    const auto copy=g_subj.ptr;
    const auto stock=body.at(copy);
    const auto base=shape_base;
    constexpr uint32_t other=0x083e8443u;
    const auto sex=male?"male":"female";
    const std::string prefix=std::string("Modmee shape 1 ")+sex+"\nTest\n";
    g_dir=savedDir/sex;
    auto folder=g_dir/"modmee_shapes"/sex;
    fs::create_directories(folder);
    auto choose=[&](const std::string& line){
        std::ofstream(folder/"test.shape",std::ios::binary)<<prefix<<line<<"\nend\n";
        shape_library::reload();
        assert(lib.entries.size()==1);
        CcView v;shape_library::rows(v);
        assert(v.rows.back().act==A_SHAPES_APPLY);
        return v.rows.back();
    };
    auto clear=[&](){
        g_cc.page=P_BODY;g_cc.sel=0;
        g_cc_over={{other,.17f}};g_finish={};g_cc_dirty=false;
        g_cc_undo_key=0;g_cc_undo.clear();g_cc_redo={cc_snap_take()};
    };
    auto unchanged=[&](const Map& prior){
        assert(g_cc_over==prior && g_cc_undo.empty() && g_cc_redo.size()==1 && !g_cc_dirty);
    };
    auto audition=[&](){
        begin();send({}, {event(editor_input::Slider,1,1)});
        assert(lab::draft.index==6);
    };
    int missing=0;
    for(auto& ch:shapes::channels)if(!male || ch.male)for(int sign:{-1,1}){
        const auto id=sign<0 && ch.less?ch.less:ch.more;
        if(stock.count(id))continue;
        ++missing;
        const std::string line=std::string(ch.name)+(sign<0?" -0.4":" 0.4");
        // Original list: even a stored value from another rig must survive.
        g_dir=savedDir;cc_ctl_load();g_dir=savedDir/sex;body[copy]=stock;
        clear();g_cc_over[id]=.19f;
        if(ch.less && stock.count(ch.more))g_cc_over[ch.more]=.24f;
        const auto before=g_cc_over;
        const auto row=choose(line);
        for(int i=0;i<4;i++){
            lib.strength=i;shape_library::press(row,-1);
            assert(g_cc_note.starts_with("0 controls changed, 1 unavailable"));unchanged(before);
        }
        audition();pass();checkMap(before);
        assert(!lab::draft.output.changed && lab::draft.output.skipped==1);
        const int saves=savedLooks;
        lab::keep(true);assert(lab::active() && savedLooks==saves);
        send({}, {},6);pass();unchanged(before);
        load(profile());assert(g_cc_over==before);
        // List alone, store alone, or a measured Hidden entry with Show all.
        body[copy][id]=0;
        shape_library::press(row,-1);unchanged(before);
        auto own=cc_ctl_file(true);
        auto measured=[&](bool hidden){
            {std::ofstream out(own);
             out<<"# modmee-measure 2\n083e8443 1 Back | Anchor\n"<<std::hex<<id<<" 1 "<<(hidden?"Hidden":"Chest")<<" | Measured\n";}
            cc_ctl_load();
        };
        measured(true);g_cc_more_all=true;
        assert(!cg_has(id) && !cc_hidden(g_cc_ctls.back()));
        shape_library::press(row,-1);unchanged(before);
        audition();assert(lab::draft.output.skipped==1);lab::leave(true);
        g_cc_more_all=false;measured(false);
        body[copy].erase(id);shape_library::press(row,-1);unchanged(before);
        assert(g_cc_note.starts_with("0 controls changed, 1 unavailable"));
        CcRow slider;slider.kind=1;
        if(ch.less){
            auto pair=cc_pair_of(id);assert(pair);
            slider.act=A_PAIR;slider.arg=int(pair-CC_PAIRS);
            float lo,hi;cg_pair_range(ch.more,ch.less,lo,hi);
            assert(lo==(sign<0?-1.5f:0.f) && hi==(sign>0?1.5f:0.f));
            g_cc.page=int(std::find(g_cc_groups.begin(),g_cc_groups.end(),"Chest")-g_cc_groups.begin());
            const auto controls=cc_page_ctls();assert(controls.size()==1 && controls[0]->id==id);
            g_cc.page=P_BODY;
        }else{slider.act=A_CTL;slider.arg=1;}
        direct(slider,false,0,sign,false);unchanged(before);
        // A confirmed named list and matching store allow the exact channel.
        body[copy][id]=0;clear();
        if(ch.less){
            const auto opposite=id==ch.more?ch.less:ch.more;
            g_cc_over[opposite]=.16f;
            direct(slider,false,0,-sign,false);assert(g_cc_undo.empty() && !g_cc_dirty && g_cc_redo.size()==1);
        }
        const auto prior=g_cc_over;
        direct(slider,false,0,sign,false);pass();checkMap(g_cc_over);
        assert(g_cc_over.at(id)==(ch.less?.05f:sign*.05f));
        direct(slider,false,0,0,true);pass();assert(g_cc_over==prior);
        for(int i=1;i<=4;i++){
            clear();g_cc_over=prior;lib.strength=i-1;
            shape_library::press(row,-1);pass();checkMap(g_cc_over);
            assert(g_cc_undo.size()==1 && g_cc_undo[0].over==prior && g_cc_redo.empty());
            const auto v=g_cc_over.at(id);
            assert(std::abs(v-(ch.less?1:sign)*i*.1f)<.0001f);
            load(profile());assert(std::abs(g_cc_over.at(id)-v)<.0001f);
            g_cc_over.erase(id);assert(g_cc_over==prior);
        }
        clear();g_cc_over=prior;audition();pass();
        assert(lab::draft.output.changed==1 && lab::draft.output.skipped==0);
        auto target=lab::draft.output.over;checkMap(target);
        body[copy].erase(id);lab::keep(false);assert(!lab::active());unchanged(prior);
        body[copy][id]=0;audition();pass();lab::keep(false);pass();checkMap(target);
        assert(g_cc_over==target && g_cc_undo.size()==1 && g_cc_undo.front().over==prior);
        printf("PASS %s %s %+d %08x: stock unavailable, hidden, list/store mismatch, custom both paths, loss at Keep, reload\n",
               sex,ch.name,sign,id);
    }
    assert(missing==(male?2:5));
    g_dir=savedDir;cc_ctl_load();g_dir=savedDir/sex;
    body[copy]=stock;clear();
    constexpr uint32_t m=0xefc858c0u,l=0x74a5940eu;
    auto old=choose("gcweightbelly -0.4");
    auto current=choose("gcweightbelly -0.8");
    shape_library::press(old,-1);unchanged({{other,.17f}});
    // Two live overrides. Direct import blends the signed value, audition
    // blends individual raw values. The pre-edit body is exact on Cancel.
    g_cc_over[m]=.6f;g_cc_over[l]=.2f;
    auto original=g_cc_over;
    audition();lab::adjust(lab::Blend,0,.5f);pass();
    assert(std::abs(body[copy].at(m)-.3f)<.0001f && std::abs(body[copy].at(l)-.5f)<.0001f);
    lab::leave(true);pass();checkMap(original);unchanged(original);
    lib.strength=1;shape_library::press(current,-1);
    assert(!g_cc_over.count(m) && std::abs(g_cc_over.at(l)-.2f)<.0001f && g_cc_undo.front().over==original);
    clear();g_cc_over=original;
    for(auto& [id,x]:shape_base)if(id==l)x=2.f;
    shape_library::press(current,-1);unchanged(original);
    assert(g_cc_note.starts_with("0 controls changed, 1 unavailable"));
    audition();assert(!lab::draft.output.changed && lab::draft.output.skipped==1);lab::leave(true);
    for(auto& [id,x]:shape_base)if(id==l)x=CC_MAX_CTL;
    shape_library::press(current,-1);unchanged(original);
    audition();assert(!lab::draft.output.changed && lab::draft.output.skipped==1);lab::leave(true);
    shape_base=base;
    // Pair availability changes between preview and Keep.
    body[copy].erase(m);audition();body[copy][m]=0;lab::keep(false);
    assert(!lab::active());unchanged(original);
    audition();g_cfg.shape=false;lab::sync();g_cfg.shape=true;
    assert(!lab::active());unchanged(original);
    shape_library::press(choose("gcweightbelly -0.8\n"+std::string(male?"gchipwidth":"gcmusclebiceps")+" 0.4"),-1);
    assert(g_cc_note.starts_with("1 controls changed, 1 unavailable") && g_cc_undo.size()==1);
    clear();audition();lab::keep(false);
    assert(g_cc_note.find("unavailable")!=std::string::npos && g_cc_undo.size()==1);
    // A negative-only fat list contributes to the macro only in its
    // available direction. A positive macro must not erase it.
    g_cc_ctls={{l,1.f}};g_cc_over={{m,.14f},{l,.2f}};
    assert(cc_macro_n(A_FAT)==1 && cc_macro(A_FAT)==-.2f);
    cc_macro_set(A_FAT,.3f);assert(g_cc_over.at(l)==.2f);
    cc_macro_set(A_FAT,-.3f);assert(g_cc_over.at(l)==.3f && g_cc_over.at(m)==.14f);
    g_dir=savedDir;cc_ctl_load();lib={};g_cc_over.clear();g_cc_undo.clear();g_cc_redo.clear();
    g_cc_undo_key=0;g_cc_dirty=false;pass();checkMap({});
    puts("PASS stale reload, opposite overrides, legacy direct vs audition, invalid base, changing pair and partial receipts");
}
