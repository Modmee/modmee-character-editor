namespace pn=played_npc;
namespace ei=editor_input;
void key(int k=116){
    keys[k]=true;frame();keys[k]=false;frame();
}
void event(int type,int a=0,float f=0){
    editor_input::Queue queue;
    queue.push(g_ccui.ev,CcEv{type,a,f},g_ccui.view);
    frame();
}
int rowIndex(int action,int arg=0){
    int i=find(g_ccui.view,action,arg);
    assert(i>=0);return i;
}
void button(int action,int arg=0){event(ei::Press,rowIndex(action,arg));}
void slider(int action,float f,int arg=0){event(ei::Slider,rowIndex(action,arg),f);}
void tab(int page){event(ei::Tab,page);}
void openNpc(){
    frame();frame(.6);key();
    assert(pn::visible() && g_ccui.view.open && camera==player && controls);
    assert(!g_cc.open && !g_pe.on && !g_subj.on && !g_story_open.until && !g_npc_edits.size());
    assert(g_ccui.view.who==3 && g_ccui.view.npc=="Royce");
}
void closed(){
    assert(!pn::visible() && !g_ccui.view.open && !controls && camera==-1);
    assert(!g_pe.on && !g_subj.on && !g_cc.open && g_npc_edits.empty() && !collections);
}
void shirt(int i=0){
    tab(pn::Clothes);button(pn::Category);button(pn::Wear,i);
    assert(pn::pending());
}
int main(){
    setbuf(stdout,nullptr);
    // INIT RIG
    arch[0].model=g_lucia_model; arch[5].model=CC_DOLL_JASON;
    arch[1].model=arch[2].model=arch[3].model=royce;
    g_cc.open=false;g_doll.want=false;
    auto original=outfit;
    frame();assert(storyTicks==1);
    player=1;identity=0;key();closed(); // not yet stable
    front=false;frame(.6);key();closed();front=true;
    openNpc();
    assert(!edits && !writes[1] && !dressed[1] && g_cc_who==PERSCHAR_LUCIA && syncs==0);
    assert(pn::s.base.size()==1 && !pn::s.base.count(CC_HEAD_SIZE_2));
    CcEv old{ei::Slider,rowIndex(pn::Control),.9f};assert(old.bind(g_ccui.view));
    slider(pn::Control,.75f);assert(ctl[1]==1 && !ctl[2]);
    slider(pn::Size,.8f);assert(std::fabs(sizes[1]-1.2f)<1e-5 && sizes[2]==1);
    event(ei::Undo);assert(sizes[1]==1 && ctl[1]==1);
    key(VK_ESCAPE);closed();assert(!ctl[1]);
    openNpc();g_ccui.ev.push_back(old);frame();assert(!ctl[1]);
    slider(pn::Control,NAN);assert(!ctl[1]);
    slider(pn::Control,.75f);
    tab(pn::Motion);slider(pn::Wet,.54f);assert(wet[1]==.54f && !wet[2]);
    slider(pn::Spring,.8f,JG_HEIGHT);poseAt(1);still(2);assert(buf[1].pose[2][6]>0);
    assert(!npc_motion::probe(ptr(1),royce).mask); // ordinary NPC lane still rejects player
    puts("PASS external F5, exact actor, named body, size, undo, cancel, stale input, wetness and pose");
    shirt();frame();assert(!dressed[1]);
    loaded=true;frame();frame();
    assert(dressed[1]==1 && outfit.back().h==201 && !dressed[2] && !pn::pending());
    tab(pn::Private);button(pn::SavePrivate);
    auto path=pn::profile();auto data=pn::encode(pn::s.current);
    assert(std::filesystem::exists(path) && data.find("ModmeePlayer1")==0);
    event(ei::ResetAll);frame();frame();assert(outfit==original && !ctl[1] && !wet[1]);
    deny=true;event(ei::Save);deny=false;
    button(pn::LoadPrivate);frame();frame();
    assert(pn::encode(pn::s.current)==data && ctl[1]==1 && wet[1]==.54f && outfit.back().h==201);
    key();closed();assert(ctl[1]==1 && player==1 && wet[1]==.54f);
    openNpc();assert(pn::encode(pn::s.current)==data);
    tab(pn::Private);button(pn::ResetPrivate);frame();frame();key();closed();
    assert(!ctl[1] && !wet[1] && outfit==original);
    player=2;identity=PERSCHAR_JASON;openNpc();
    assert(!ctl[2] && !dressed[2] && !writes[2] && !syncs && !pn::s.current.fx.any());
    tab(pn::Private);
    auto bad=pn::s.current;
    bad.body[CC_HEAD_SIZE_2]=.6f;
    for(auto bytes:{data+"junk",pn::encode(bad),data.substr(0,data.size()-1),std::string(9000,'x')}){
        std::ofstream(path)<<bytes;
        button(pn::LoadPrivate);assert(!ctl[2] && !dressed[2] && !writes[2]);
    }
    std::ofstream(path)<<data;
    assert(std::distance(std::filesystem::directory_iterator("."),std::filesystem::directory_iterator{})==1);
    assert(!g_pe.saved && !g_npc_edits.size());
    puts("PASS streamed wardrobe, manual private save/reload, failed replacement, tamper rejection and same-model isolation");
    loaded=false;shirt();loaded=true;key(VK_ESCAPE);closed();loaded=true;frame();assert(!dressed[2]);
    openNpc();shirt();++high[2];frame();closed();assert(!dressed[2]);
    openNpc();shirt();assert(collections==1);collections=0;built.clear();++g_load_over_gen;frame();closed();assert(!dressed[2]);
    openNpc();shirt();appearance={{17}};frame();closed();assert(!dressed[2]);appearance.clear();
    openNpc();shirt();player=3;frame();closed();assert(!dressed[3] && !dressed[2]);
    openNpc();shirt();outfit[0].h=91;frame();closed();assert(!dressed[3]);outfit=original;
    openNpc();tab(pn::Motion);slider(pn::Spring,.8f,JG_HEIGHT);
    ++states[3];still(3);states[3]=3;
    player=2;still(3);frame();closed();assert(!npc_motion::live);
    openNpc();swapDuringRead=true;slider(pn::Control,.75f);swapDuringRead=false;closed();
    assert(!ctl[2] && !ctl[3]);
    puts("PASS cancel, delayed delivery, generation, GUID high half, pool reuse, adult and outfit changes");
    auto refuse=[](){frame();frame(.7);key();closed();assert(!g_story_open.until);};
    for(auto m:{uint64_t(7),CHILD_MODELS[0],uint64_t(0x8E4888A9487A0089ull)}){arch[2].model=m;refuse();}
    arch[2].model=royce;
    arch[2].model=7;appearance={{11}};refuse(); // even a generic adult head needs a known model
    arch[2].model=0xf8f1e574579fd5c0ull;appearance={{0xdd2c4a8d,0x44e21c90}};
    frame();frame(.6);key();assert(pn::visible()); // specific stock evidence
    appearance.clear();frame();closed();arch[2].model=royce;
    openNpc();states[2]+=2;frame();closed();
    openNpc();front=false;slider(pn::Control,.75f);closed();front=true;assert(!ctl[2]);
    for(int i:{-1,0}){human=i;refuse();}human=1;
    for(int i:{-1,1}){clock_still::missionFlag=i;refuse();}clock_still::missionFlag=0;
    for(auto q:{bsn::IS_CUTSCENE_PLAYING,bsn::CHARACTER_SWAP_ACTIVE,bsn::IS_PLAYER_SWITCH_IN_PROGRESS,
        bsn::IS_SAVE_IN_PROGRESS,bsn::IS_AUTOSAVE_QUEUED,clock_still::FADING_OUT}){
        clock_still::block=q;refuse();
    }
    clock_still::block=0;
    complete=false;refuse();complete=true;appComplete=false;refuse();appComplete=true;
    appearance={{17}};refuse();appearance.clear();stature=1.1f;refuse();stature=1.5f;
    dead=true;refuse();dead=false;
    openNpc();load=true;frame();closed();load=false;++g_load_over_gen;
    openNpc();clock_still::missionFlag=1;frame();closed();clock_still::missionFlag=0;
    openNpc();identity=PERSCHAR_LUCIA;frame();closed();
    for(int lead:{0,5}){
        player=2;openNpc();player=lead;identity=lead?PERSCHAR_JASON:PERSCHAR_LUCIA;
        frame();closed();assert(g_cc_who==identity && g_who_played==identity && !ctl[lead] && !writes[lead]);
    }
    puts("PASS blocked and unknown states, human, age, story handoffs to Lucia and Jason");
    player=3;g_bs_on=true;g_bs={BodySwap::On,royce,id(3),id(5),90,91,PERSCHAR_JASON};
    frame();frame(.6);owner=false;key();closed();owner=true;frame();assert(pn::visible() && !handbacks);
    slider(pn::Control,.75f);assert(ctl[3]==1 && !ctl[5] && !ctl[2] && !handbacks);
    loaded=false;shirt();owner=false;loaded=true;frame();assert(!dressed[3]);
    g_bs.owner_key=99;frame();closed();assert(!dressed[3]);
    owner=true;g_bs.owner_key=91;openNpc();key();closed();assert(!handbacks && player==3);
    openNpc();tab(pn::Private);button(pn::Story);closed();assert(handbacks==1);
    assert(!ctl[0] && !ctl[5] && !dressed[0] && !dressed[5] && !writes[0] && !writes[5]);
    puts("PASS Modmee swap pinned to maker, no automatic hand-back, explicit story exit");
}
