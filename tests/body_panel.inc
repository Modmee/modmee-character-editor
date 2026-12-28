// Real Direct2D painter and language packs. Fixture stands in for a verified
// actor. No game API, profile read or window.
static int body_panels(const char* folder){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    g_dir=std::filesystem::absolute(folder);
    g_su_still=true;
    unsigned version=0;
    for(const char* language:{"","zh-CN","ko-KR"}){
        g_ui_language.load(language);
        if(*language && g_ui_language.display("Keep shape")=="Keep shape")return 181;
        ui_lang_share(true);
        for(int lead:{1,2})for(bool modern:{false,true})for(int height:{720,1080}){
            auto& w=g_ccw;
            w=CcWin{};w.W=height*16/9;w.H=height;w.s=std::clamp(height/1080.f,.75f,2.5f);
            auto& v=w.v;
            v.open=true;v.ui3=g_cfg.ui3=modern;v.who=lead;v.base=lead==1?"Lucia":"Jason";
            v.tabs={"Character","Face","Body","Clothes"};v.tab=2;v.tab_changed.resize(4);
            auto& d=body_lab::draft;
            d.list=modmee::sculpt::starters(lead==2);
            d.index=3;d.amount=65;d.before=!modern;
            body_lab::rows(v);v.sel=1;v.ver=++version;
            if(v.rows.size()!=9 || v.rows[7].act!=body_lab::Expand || v.rows[1].act!=body_lab::Cycle || v.rows[2].frac!=.65f ||
               v.rows[4].act!=body_lab::Keep || !su_render(v,w,w.W,w.H) || g_suh.boxes.empty())return 182;
            for(int row:{1,2,3,4,5,6,7}){
                editor_input::Event ev{row<=2?editor_input::Slider:editor_input::Press,row};
                if(!ev.bind(v) || !ev.matches_row(v) || cc_row_y(row)>=su_lay().bot)return 183;
            }
            if(!su_save_png((L"body-"+std::to_wstring(version)+L".png").c_str()))return 184;
        }
    }
    printf("PASS %u body panels, 2 actors x 2 layouts x 2 heights x 3 languages\n",version);
    return 0;
}
