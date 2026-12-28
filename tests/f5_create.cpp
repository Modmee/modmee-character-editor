// SPDX-License-Identifier: GPL-3.0-or-later
#define main garment_replay_main
#include "garment_studio.cpp"
#undef main
struct CreationHost:MockHost{
    bool can_stage()override{return true;}
    std::vector<mgs::worn::Choice> items;
    uint32_t options=0;
    std::vector<mgs::worn::Choice> outfit()override{return items;}
    bool open_options(const mgs::worn::Choice& x)override{options=x.item;return true;}
    int pickers=0;
    std::vector<std::pair<std::string,fs::path>> places()override{++pickers;return {};}
};
int main(int argc,char** argv){
    CHECK(argc==5);setbuf(stdout,nullptr);
    CreationHost h;h.helper=argv[1];h.plugins_=argv[2];h.lead_=std::atoi(argv[3]);
    const int lead=h.lead_;const bool resume=std::string(argv[4])=="resume";
    using namespace mgs::ui;
    Studio s(h);s.tick();
    auto click=[&](int act,std::string name="",int chip=-1){
        auto rows=rows_of(s);
        int n=find_row(rows,act,name);
        if(n<0){
            fprintf(stderr,"missing %d %s page %d %s\n",act,name.c_str(),int(s.page),s.note.c_str());
            for(auto& r:rows)fprintf(stderr,"%d %s %s\n",r.act,r.text.c_str(),r.value.c_str());
        }
        press(s,rows,n,chip);settle(s,h);
        if(s.note_bad)fprintf(stderr,"action %d: %s\n",act,s.note.c_str());
        CHECK(!s.note_bad&&s.page!=Page::Browse);
    };
    auto slide=[&](int id,int step,bool mouse=false){
        auto r=rows_of(s);CHECK(std::any_of(r.begin(),r.end(),[&](auto& x){return x.act==Slider&&x.arg==id;}));
        s.slide(id,mouse,.77f,step,false);
    };
    auto photo=[&]{
        preview::Image im;s.draw_creation(im);CHECK(im.w==300&&im.h==360);
        CHECK(std::count_if(im.bgra.begin(),im.bgra.end(),[](auto x){return x!=0;})>300);
        return sha256_hex(reinterpret_cast<const uint8_t*>(im.bgra.data()),im.bgra.size()*4);
    };
    rows_of(s);CHECK(s.refs_ready);
    if(!resume){
        CHECK(s.saved.empty()&&create::library(h.plugins_,lead,false).empty()&&create::library(h.plugins_,lead,true).empty());
        click(CreateGarment);click(StartShape,"Blank top");CHECK(find_row(rows_of(s),WriteShape,"fit")<0);
        click(ToggleShape);auto initial=photo();
        click(Precision);slide(54,1);slide(60+create::Depth,7);CHECK(photo()!=initial);
        click(Precision,"All controls");click(UndoShape);CHECK(photo()==initial);
        slide(60+create::Width,0,true);auto wide=photo();CHECK(initial!=wide);
        click(UndoShape);CHECK(photo()==initial);click(RedoShape);CHECK(photo()==wide);
        click(ResetShape,"creation");CHECK(find_row(rows_of(s),WriteShape,"fit")<0);
        click(UndoShape);slide(50,1);click(ToggleShape);click(MirrorShape);
        click(ToolGroup,"",1);slide(60+create::Roll,5);click(MirrorShape);
        click(ToolGroup,"",2);auto before=photo();slide(60+create::Pattern,3);CHECK(photo()!=before);
        slide(60+create::Blue,40);click(MirrorShape);
        click(ToolGroup,"",3);click(Letter,"Clear");click(Letter,"Append");slide(53,lead);click(Letter,"Append");
        click(WriteShape,"new");click(Back);click(OpenShape,lead==1?"AB":"AC");
        click(ToolGroup,"",0);slide(60+create::Lining,3);slide(60+create::Room,5);
        auto view=photo();slide(51,60);slide(52,21);CHECK(view!=photo());
        click(WriteShape,"fit");
        CHECK(s.fitted&&s.exact&&s.fit.posed&&s.fit.real_body&&s.fit.sex==lead&&s.fit.triangles()>500&&s.page==Page::Adjust);
        auto pos=s.fit.pos;auto source=s.plan.source;
        CHECK(s.plan.parts.size()==3&&s.plan.label==(lead==1?"AB":"AC"));
        printf("lead %d fit %zu vertices %zu triangles, posed and real body, preview %s\n",lead,pos.size(),s.fit.triangles(),view.c_str());
        click(Save);rows_of(s);CHECK(s.saved.front().label==(lead==1?"AB":"AC"));CHECK(s.saved.size()==1&&s.saved[0].kit_there&&s.saved[0].picture_kit_there);
        auto saved=s.saved[0];click(WearNow);CHECK(h.worn(saved));
        click(WornList);click(EditWorn);CHECK(s.fit.pos==pos&&find_row(rows_of(s),Save)<0);click(Rework);slide(60+create::Length,-11);click(Back);CHECK(s.fit.pos==pos&&s.page==Page::Adjust);
        click(Meshes);click(Parts);slide(21,12);click(UndoPart);click(RedoPart);CHECK(s.plan.edits.at(0).scale[0]==112);
        click(PreviewParts);CHECK(s.fit.pos!=pos);
        click(RenameCopy);slide(53,25);click(TypeLetter,"Append");click(KeepName);CHECK(s.plan.label=="Z");click(SaveCopy);rows_of(s);CHECK(s.saved.size()==2&&h.worn(saved));
        CHECK(sha256_hex(read_file(saved.dir/"fit.mgf",64<<20))==saved.fit_sha256&&sha256_hex(read_file(source,8<<20))==saved.source_sha256);
        CHECK(std::any_of(s.saved.begin(),s.saved.end(),[](auto& x){return x.label=="Z";}));
        click(Saved,"Z");click(NewDraft);slide(41,42);click(WriteDraft);click(StageDraft);click(StageDraft);click(Back);
        const auto& z=*std::find_if(s.saved.begin(),s.saved.end(),[](auto& x){return x.label=="Z";});
        design::Draft draft;draft.cycle(z,1);
        const auto& rack=design::racks[draft.rack];
        auto item=joaat("vf."+draft.ns(z)+"."+draft.key());
        auto base=uint32_t(std::stoul(rack.anchor,nullptr,16));
        h.items={{item,9,base,base,lead==1?3u:2u,-1,"Local VF"},{22,6,0,0,0,4,"Stock jacket"}};
        click(WornList);click(ChooseWorn,"Local");click(LinkedWorn);
        CHECK(s.page==Page::Adjust&&find_row(rows_of(s),Save)<0&&s.plan.label=="Z");
        auto old=s.plan.adjust.width;
        slide(1,3);click(Undo);CHECK(s.plan.adjust.width==old);click(RedoFit);CHECK(s.plan.adjust.width>old);
        click(Back);
        click(WornList);click(ChooseWorn,"Local");h.items[0].fit++;
        click(WornOptions);CHECK(!h.options&&s.page==Page::Wearing);
        h.items[0].base++;click(WornList);click(ChooseWorn,"Local");CHECK(find_row(rows_of(s),LinkedWorn)<0);
        click(WornOptions);CHECK(h.options==item&&s.page==Page::Home);
        click(WornList);click(ChooseWorn,"Stock");click(Replacement);CHECK(s.page==Page::Construct);
        click(Back);click(WornOptions);CHECK(h.options==22&&s.page==Page::Home);
        puts("PASS stock variant dispatch and isolated replacement, local VF linked fit, stale and mismatched rejection, VF planner dispatch, named copy");
        puts("PASS blank, paired sleeves, pattern, lining, named reopen, fit, plain and picture kits, wear queue, edit worn, copy, undo/redo, VF draft and stage");
        click(CreateModel);click(StartShape,"Blank rig");CHECK(find_row(rows_of(s),WriteShape,"review")<0);
        click(RequiredShape);click(Back);CHECK(create::library(h.plugins_,lead,true).empty());
        click(StartShape,lead==2?"Courier":"Sentinel");auto model=photo();slide(60+create::Depth,9);CHECK(model!=photo());
        click(WriteShape,"review");CHECK(s.page==Page::Avatar&&s.inspected.parts.size()>=15);
        click(Parts);slide(24,8);click(PreviewParts);click(SaveModel);click(ReviewModel);click(AvatarNew);
        if(fs::exists(h.plugins_/"modmee_characters"/"0"/"studio-v1.txt")){
            CHECK(s.page==Page::SlotReview&&find_row(rows_of(s),CheckSlot)>=0&&find_row(rows_of(s),PlaySlot)<0);
            click(Back);
        }
        CHECK(s.page==Page::Home&&fs::exists(h.plugins_/"modmee_characters"/"0"/"CREDIT.json"));
        puts("PASS model construction, preview, edited assembly, revision and new character slot");
    }else{
        CHECK(s.saved.size()==2);
        click(CreateModel);click(StartShape,"Blank rig");
        int n=0;
        while(find_row(rows_of(s),RequiredShape)>=0){click(RequiredShape);CHECK(++n<=create::Count);}
        CHECK(n==12);click(WriteShape,"review");CHECK(s.page==Page::Avatar);
        click(AvatarNew);CHECK(fs::exists(h.plugins_/"modmee_characters"/"1"/"CREDIT.json"));
        if(fs::exists(h.plugins_/"modmee_characters"/"1"/"studio-v1.txt")){
            CHECK(s.page==Page::SlotReview&&find_row(rows_of(s),PlaySlot)<0);
            click(Back);
        }
        puts("PASS assembled empty rig into second independent slot");
        click(CreateModel);click(OpenShape,lead==2?"Courier":"Sentinel");auto orig=photo();slide(50,1);slide(60+create::Width,9);CHECK(photo()!=orig);
        click(WriteShape,"new");click(Back);click(Back);click(Projects);click(Reopen);click(PreviewParts);click(ReviewModel);click(Rework);CHECK(photo()==orig);click(Back);
        click(Back);click(Back);
        click(CreateGarment);click(OpenShape);slide(60+create::Length,6);click(WriteShape,"fit");
        CHECK(s.exact&&s.fit.real_body);click(Back);
        for(auto cut:{"Jacket","Trousers","Shorts","Vest","Tee"}){
            click(CreateGarment);click(StartShape,cut);click(WriteShape,"fit");CHECK(s.fitted&&s.exact&&s.fit.posed&&s.fit.real_body&&s.fit.triangles()>500);
            printf("lead %d %s %zu triangles\n",lead,cut,s.fit.triangles());
            click(Back);
        }
        click(CreateGarment);click(StartShape,"Tee");h.ident++;s.press(WriteShape,1);CHECK(s.page==Page::Home&&s.run==Run::None);
        click(CreateModel);h.lead_=3-lead;rows_of(s);CHECK(s.page==Page::Home&&s.saved.empty());
        puts("PASS process restart, duplicate, model and garment reopen, all cuts, stale actor and lead isolation");
    }
    CHECK(h.pickers==0);
    puts("PASS no file picker");
}
