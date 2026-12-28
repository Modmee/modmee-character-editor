// SPDX-License-Identifier: GPL-3.0-or-later
void geometry(fs::path helper,fs::path plugins,int lead,bool reopen){
    using namespace mgs::ui;
    MockHost h;h.lead_=lead;h.plugins_=plugins;h.helper=helper;
    Studio s(h);s.tick();rows_of(s);
    auto click=[&](int act,std::string name=""){
        auto rows=rows_of(s);int i=find_row(rows,act,name);
        if(i<0)fprintf(stderr,"missing action %d page %d %s\n",act,int(s.page),s.note.c_str());
        press(s,rows,i);settle(s,h);
        if(s.note_bad)fprintf(stderr,"error %d page %d %s\n",act,int(s.page),s.note.c_str());
        CHECK(!s.note_bad);
    };
    auto shade=[&]{
        preview::Image im;
        preview::render(s.fit,s.shown,preview::View{},im,300,360);
        return sha256_hex(reinterpret_cast<const uint8_t*>(im.bgra.data()),im.bgra.size()*4);
    };
    auto slide=[&](int arg,int step){
        auto rows=rows_of(s);
        CHECK(std::any_of(rows.begin(),rows.end(),[&](auto& r){return r.act==Slider&&r.arg==arg;}));
        s.slide(arg,false,0,step,false);
    };
    if(reopen){
        CHECK(s.saved.size()==2);
        auto edited=std::find_if(s.saved.begin(),s.saved.end(),[](const auto& e){
            return parse_plan(read_text(e.dir/"plan.txt",65536)).contour!=Contour{};
        });
        CHECK(edited!=s.saved.end());
        auto base=s.saved[size_t(edited==s.saved.begin())];
        auto original=mgf_read(read_file(base.dir/"fit.mgf",64<<20));
        auto key=edited->fit_sha256;
        h.equips={edited->id};
        click(WornList);click(EditWorn);CHECK(s.plan.contour[0]==15&&s.plan.contour[11]==8);
        CHECK(sha256_hex(mgf_write(s.fit))==key&&!fs::exists(s.plan.source));
        auto start=s.fit.pos;
        click(StartContour);click(ClearContour);float error=0;
        for(size_t i=0;i<s.shown.size();i++)error=std::max(error,len(sub(s.shown[i],original.pos[i])));
        CHECK(error<.000002f);
        click(UndoContour);CHECK(s.shown==start);click(Back);CHECK(s.shown==start);
        click(StartContour);slide(402,-3);++h.ident;s.press(SaveContour,0);
        CHECK(s.page==Page::Home&&s.run==Run::None&&!h.starts);
        printf("PASS lead %d process restart source absent, saved contour and kit identity, reset error %.9f m, actor swap refused\n",lead,error);
        return;
    }
    CHECK(s.saved.empty()&&s.refs_ready);
    click(CreateGarment);click(StartShape,"Jacket");click(WriteShape,"fit");
    CHECK(s.exact&&s.fit.real_body);auto source=s.plan.source;
    auto sourceHash=sha256_hex(read_file(source,64<<20));
    click(Save);rows_of(s);CHECK(s.saved.size()==1);
    const auto base=s.saved[0];CHECK(base.kit_there&&base.picture_kit_there);
    click(WearNow);CHECK(h.worn(base));
    // Only this freshly generated test GLB is moved. The initial entry stays intact.
    auto held=plugins/"test-held.glb";fs::rename(source,held);
    click(WornList);
    auto alias=base;alias.id="same-kit";
    s.saved.push_back(alias);
    CHECK(find_row(rows_of(s),EditWorn)<0);s.press(EditWorn,0);CHECK(s.page==Page::Wearing);
    s.saved.pop_back();click(EditWorn);CHECK(s.page==Page::Adjust&&s.note.find("unavailable")!=std::string::npos);
    auto before=s.fit;auto pixels=shade();
    click(StartContour);CHECK(s.page==Page::ContourEdit);
    {
        const auto version=s.preview_version;const auto image=s.shown;
        for(int a=FitLayer;a<=StartContour;++a)s.press(a,0);
        for(int a:{CheckSlot,PlaySlot,NativeStyle,AvatarNew,StageDraft})s.press(a,1);
        CHECK(s.page==Page::ContourEdit&&s.preview_version==version&&s.shown==image&&!s.waiting()&&s.run==Run::None);
    }
    float roundoff=0;
    for(size_t field=0;field<std::size(worn::fields);++field){
        if(field)slide(401,1);
        for(int value:{-20,20}){
            slide(402,value);CHECK(s.shown!=before.pos);
            Contour c{};c[field]=value;
            auto expected=before.pos;
            worn::reshape(expected,c,false);CHECK(s.shown==expected);
            worn::reshape(expected,c,true);
            for(size_t i=0;i<expected.size();++i)
                roundoff=std::max(roundoff,len(sub(expected[i],before.pos[i])));
            click(UndoContour);CHECK(s.shown==before.pos);
        }
    }
    CHECK(roundoff<.000002f);
    printf("PASS 13 contour fields at both limits, exact preview undo, inverse max error %.9f m\n",roundoff);
    click(Back);click(StartContour);
    slide(402,15);auto lower=s.shown;CHECK(lower!=before.pos&&shade()!=pixels);
    click(UndoContour);CHECK(s.shown==before.pos&&shade()==pixels);
    click(RedoContour);CHECK(s.shown==lower);
    slide(401,11);slide(402,8);auto shaped=s.shown;
    CHECK(lower!=shaped);
    click(CompareContour);CHECK(s.shown==before.pos&&find_row(rows_of(s),SaveContour)<0);
    click(CompareContour);CHECK(s.shown==shaped);click(ClearContour);CHECK(s.shown==before.pos);
    click(UndoContour);CHECK(s.shown==shaped);
    auto afterPixels=shade();CHECK(afterPixels!=pixels);
    h.equips.clear();s.press(SaveContour,0);CHECK(s.run==Run::None&&s.page==Page::ContourEdit);
    h.equips.push_back(base.id);
    auto originalPlan=read_text(base.dir/"plan.txt",65536);
    write_text_atomic(base.dir/"plan.txt",originalPlan+" ");
    bool refused=false;
    try{s.press(SaveContour,0);}catch(const Error&){refused=true;}
    CHECK(refused&&s.run==Run::None&&s.page==Page::ContourEdit);
    write_text_atomic(base.dir/"plan.txt",originalPlan);
    puts("PASS duplicate kit and stale entry plan refused");
    click(SaveContour);rows_of(s);
    CHECK(s.page==Page::Home&&s.saved.size()==2&&h.equips==std::vector<std::string>{base.id});
    auto edited=s.saved[size_t(s.saved.front().id==base.id)];
    CHECK(edited.ok&&edited.kit_there&&edited.picture_kit_there&&edited.id!=base.id);
    CHECK(edited.kit_name!=base.kit_name&&edited.picture_kit!=base.picture_kit);
    auto saved=mgf_read(read_file(edited.dir/"fit.mgf",64<<20));
    CHECK(saved.pos==shaped&&saved.idx==before.idx&&saved.weld==before.weld&&saved.joint==before.joint&&
          saved.weight==before.weight&&saved.uv==before.uv&&saved.region==before.region&&
          saved.nrm!=before.nrm&&saved.body_pos==before.body_pos&&saved.colours==before.colours);
    CHECK(sha256_hex(read_file(base.dir/"fit.mgf",64<<20))==base.fit_sha256);
    CHECK(sha256_hex(read_file(held,64<<20))==sourceHash&&edited.source_sha256==base.source_sha256);
    size_t moved=0;float largest=0;
    for(size_t i=0;i<shaped.size();++i){
        auto delta=len(sub(shaped[i],before.pos[i]));moved+=delta>1e-6f;largest=std::max(largest,delta);
    }
    CHECK(moved>100&&largest>.005f);
    auto decode=[](const lib::Entry& e,const std::string& name,const Fitted& f){
        size_t files=0,levels=0;
        Box want=box_of(f.pos.begin(),f.pos.end());
        float error=0;
        for(const auto& file:fs::directory_iterator(e.dir/("additem-"+name))){
            if(file.path().extension()!=".zdd")continue;
            auto data=read_file(file.path(),64<<20);
            size_t size=Bytes(data).u32(8)&0x7ffffff0u;
            zdd::Drawable back(std::vector<uint8_t>(data.begin()+16,data.end()),size,u8(file.path().stem()));
            ++files;
            for(size_t i=0;i<back.geos.size();++i){
                auto g=back.geometry(i);++levels;
                auto actual=box_of(g.pos.begin(),g.pos.end());
                error=std::max({error,len(sub(want.lo,actual.lo)),len(sub(want.hi,actual.hi))});
            }
        }
        CHECK(files>=3&&levels>=4&&error<.0001f);
        printf("PASS decoded %s %zu files %zu detail levels, max bounds error %.9f m\n",name.c_str(),files,levels,error);
    };
    decode(base,base.kit_name,before);decode(base,base.picture_kit,before);
    decode(edited,edited.kit_name,saved);decode(edited,edited.picture_kit,saved);
    auto plan=parse_plan(read_text(edited.dir/"plan.txt",65536));
    CHECK(plan.contour[0]==15&&plan.contour[11]==8);
    for(int mode=0;mode<3;++mode){
        auto t=plan.text();auto start=t.find("contour ");CHECK(start!=t.npos);
        if(!mode)t.insert(start,t.substr(start,t.find('\n',start)-start+1));
        if(mode==1)t.replace(start+8,2,"99");
        if(mode==2)t.erase(start+8,3);
        bool refused=false;try{(void)parse_plan(t);}catch(const Error&){refused=true;}CHECK(refused);
    }
    fs::rename(held,source);
    auto refit=mgs::pipe::fit(plan,plugins,Job{});CHECK(refit.f.pos==shaped);
    fs::rename(source,held);
    printf("lead %d before %s after %s\npreview %s -> %s\n",lead,base.fit_sha256.c_str(),edited.fit_sha256.c_str(),pixels.c_str(),afterPixels.c_str());
    printf("PASS %zu/%zu moved max %.3f mm triangles %zu plain %s -> %s picture %s -> %s\n",
        moved,shaped.size(),1000*largest,saved.triangles(),base.kit_name.c_str(),edited.kit_name.c_str(),base.picture_kit.c_str(),edited.picture_kit.c_str());
    puts("PASS exact saved and refitted positions, original source and fit preserved, UV, weld, topology, skin, body and colours stable, malformed plans refused");
}
