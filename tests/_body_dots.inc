// Simulated projection. The real pointer handler, queue and region dispatch
// receive ordinary window messages, without opening any platform window.
void dotChecks(bool male){
    auto& b=body_dots::binding;
    auto& store=body.at(g_subj.ptr);
    const auto stock=store;
    constexpr unsigned m=0xefc858c0,l=0x74a5940e,arm=0x37657a6b;
    auto clear=[](){
        g_cc_undo.clear();g_cc_undo_key=0;g_cc_redo={cc_snap_take()};
        g_cc_dirty=false;g_cc_note.clear();
    };
    auto clean=[](){assert(!g_cc_dirty && g_cc_undo.empty() && g_cc_redo.size()==1);};
    g_cc.page=P_BODY;g_cg_on=true;clear();
    auto project=[&](const char* name){
        assert(b.bind());
        CgPub p;
        for(int i=0;i<CG_N;++i)b.publish(p,i);
        for(int k=0;k<p.n;++k)if(!strcmp(p.name[k],name)){
            p.ok[k]=1;p.x[k]=p.y[k]=.5f;
            g_cgw.p=p;g_cgw.GW=g_cgw.GH=1000;
            return k;
        }
        assert(false);return -1;
    };
    auto mouse=[](int msg,int x=500,int y=500){cg_catch(nullptr,msg,0,x|(y<<16));};
    auto flush=[](){
        auto v=menu();
        for(auto& e:dotQueue)if(e.matches_row(v))cg_event(e);
        dotQueue.clear();
    };
    auto drag=[&](int dx,int dy,bool shift=false){
        shiftHeld=shift;mouse(WM_LBUTTONDOWN);mouse(WM_MOUSEMOVE,500+dx,500+dy);mouse(WM_LBUTTONUP);
        shiftHeld=false;
    };
    const int k=project(male?"Hips":"Upper arm");
    assert(!(g_cgw.p.has[k]&(male?4:8)));
    drag(male?48:2,male?2:48,true);flush();clean();assert(g_cc_over.empty());
    project("Back");drag(48,1,true);flush();clean();assert(g_cc_over.empty());
    project("Belly");drag(24,0);drag(24,0);
    assert(dotQueue.size()==1);flush();pass();checkMap({{m,.2f}});
    assert(g_cc_undo.size()==1 && g_cc_undo.front().over.empty());
    mouse(WM_RBUTTONDOWN);flush();pass();checkMap({});
    assert(g_cc_undo.size()==2 && g_cc_over.empty());
    clear();mouse(WM_RBUTTONDOWN);flush();clean();
    store.erase(m);g_cc_over[m]=.31f;
    const int j=project("Belly");
    assert((g_cgw.p.negative[j]&1) && !(g_cgw.p.positive[j]&1));
    drag(48,1);flush();clean();assert(g_cc_over.at(m)==.31f);
    drag(-48,1);flush();pass();checkMap({{l,.2f}});
    assert(g_cc_over.at(m)==.31f && g_cc_undo.size()==1);
    mouse(WM_RBUTTONDOWN);flush();pass();checkMap({});
    assert(g_cc_over.size()==1 && g_cc_over.at(m)==.31f);clear();
    store=stock;g_cc_over.clear();
    for(int fault=0;fault<8;++fault){
        project("Upper arm");drag(0,-48);assert(dotQueue.size()==1);
        if(fault==0)++g_doll.h.id;
        if(fault==1)++g_load_over_gen;
        if(fault==2)++g_subj.since;
        if(fault==3)++g_wd_gen;
        if(fault==4)store.erase(arm);
        if(fault==5)delayed=true;
        if(fault==6)dotQueue.front().f=NAN;
        if(fault==7)custom();
        flush();clean();assert(g_cc_over.empty());
        store=stock;delayed=false;if(lab::active())lab::leave(false);
    }
    project("Belly");mouse(WM_LBUTTONDOWN);++g_subj.since;project("Belly");
    mouse(WM_MOUSEMOVE,548,500);assert(dotQueue.empty() && g_cgw.drag<0);clean();
    project("Upper arm");drag(0,-48);flush();pass();checkMap({{arm,.2f}});
    g_cc_over.clear();clear();g_cg_on=false;assert(!b.bind());pass();checkMap({});
    puts("PASS body dots: pointer axis, Shift refusal, merged drag, reset, negative-only projection, dormant opposite, 8 stale cases and mid-drag replacement");
}
