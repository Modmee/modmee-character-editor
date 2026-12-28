// Both F5 entry points use the same held module, transaction and cancellation.
// A check never arms the loader. Legacy slots retain the original step contract.
using SlotQuery=int(*)(uint64_t,uint32_t,const char*);
ac::State proof(HMODULE h,int n,const ac::Ticket& t){
    const auto query=reinterpret_cast<SlotQuery>(GetProcAddress(h,"modmee_character_studio_v1"));
    if(!t.valid()){
        if(ac::tagged(folder()/std::to_wstring(n)))return ac::Changed;
        if(query&&query(magic,kit32[n],"")!=ac::Legacy)return ac::Changed;
        return ac::Legacy;
    }
    if(n!=t.index||ac::read(g_dir,n)!=t)return ac::Changed;
    using Leads=unsigned(*)();
    const auto leads=reinterpret_cast<Leads>(GetProcAddress(h,"modmee_character_leads_v1"));
    const auto ready=reinterpret_cast<Status>(GetProcAddress(h,"modmee_character_ready_v1"));
    if(!query||!ready||!leads||!(leads()&(g_who_played==PERSCHAR_JASON?1u:2u))||
       !GetProcAddress(h,"modmee_character_view_step_v1"))return ac::Unsupported;
    if(const int status=ready())return status==-6?ac::Blocked:ac::Busy;
    const int result=query(magic,kit32[n],t.id.c_str());
    if(result==ac::Cold&&!library_check::unused(n))return ac::Changed;
    if(result==ac::Bound)return ac::Cold; // registered by this exact module but not submitted yet
    return result>=ac::Changed&&result<=ac::Cold?static_cast<ac::State>(result):ac::Changed;
}
ac::State activate(int i,int action,const ac::Ticket& t){
    if(i<0||i>=8||!modmee::compat::models(g_host.get()))return ac::Unsupported;
    if(importSwitch.busy()||g_subj.cross||!row::lead()||visual::live()||g_bs_on||!allowed()||
       g_bs_sv||g_bs_sq)return ac::Busy;
    if(blocked32[i])return ac::Blocked;
    if(t.valid()&&(i!=t.index||t!=ac::read(g_dir,i)))return ac::Changed;
    if(!action){
        ac::State state=ac::Missing;bool mismatch=false;
        findModule(i,[&](HMODULE h,Step,uintptr_t,const std::wstring&){
            state=proof(h,i,t);
            FreeLibrary(h);
        },&mismatch);
        return mismatch&&state==ac::Missing?ac::Changed:state;
    }
    if(action!=981&&action!=984&&action!=987)return ac::Changed;
    if(!t.valid()&&library_check::pendingEmpty(i)){
        picker=true;fail("Still waiting for 3 meshes. Your character is unchanged.");
        return ac::Waiting0;
    }
    bank=i;
    bool mismatch=false;
    if(!attach(&mismatch)){
        if(mismatch){fail(ac::explain(ac::Changed));return ac::Changed;}
        picker=true;
        library[i].reason="Waiting for the character plugin. Try again shortly.";
        library[i].retry=true;
        fail(library[i].reason);
        return ac::Missing;
    }
    auto reject=[](ac::State state,const std::string& why){
        picker=true;release();fail(why);return state;
    };
    const auto state=proof(heldModule,i,t);
    if(state!=ac::Legacy&&!ac::playable(state))return reject(state,ac::explain(state));
    if(g_who_played==PERSCHAR_JASON && !GetProcAddress(heldModule,"modmee_character_leads_v1"))
        return reject(ac::Unsupported,"Jason needs the updated slot module. Refresh this slot with the game closed.");
    if(auto ready=reinterpret_cast<Status>(GetProcAddress(heldModule,"modmee_character_ready_v1"))){
        const auto result=ready();
        if(result){
            const auto why=modmee::models::problem(result,progress());
            blocked32[i]=true;library[i].reason=why;library[i].retry=false;
            return reject(ac::Busy,why);
        }
    }
    editAfterLoad=action!=984;
    leadBody=modmee::motion::capture_body(CC_PAIRS,CC_MUSCLE,
        [](uint32_t high,uint32_t low){return cg_pair(high,low);});
    for(int k=0;k<modmee::finish::Fit;k++)
        modmee::motion::set(leadBody,30+k,g_finish.v[k]-100);
    if(g_cc_size>0)modmee::motion::set(leadBody,modmee::motion::Height,int(std::lround(1000*(cc_size_now()-1))));
    using Mode=appearance::ImportSwitch::Mode;
    if(!importSwitch.arm(target(),action==984?Mode::SeparateBody:Mode::Model))
        return reject(ac::Busy,"Character changed. Select the character again.");
    choice=i;
    if(t.valid()){
        library[i].name=::mgs::models::slots::line(folder()/std::to_wstring(i)/L"custom.txt",63,true);
        rescan=true;
    }
    panel::begin(folder()/std::to_wstring(i)/L"custom.txt",importSwitch.sequence(),editAfterLoad && viewStep);
    deadline=GetTickCount64()+(g_save_window.soon(GetTickCount64())?38000:18000);
    fail("Preparing the character preview...");
    return ac::Armed;
}
