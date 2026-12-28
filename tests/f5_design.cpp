// SPDX-License-Identifier: GPL-3.0-or-later
// Reuse the actual execv test host. No live adapter or game.
#define main garment_replay_main
#include "garment_studio.cpp"
#undef main

struct StudioHost : MockHost {
    bool vf=false;
    bool can_stage() override {return vf;}
};
int main(int argc,char** argv){
    CHECK(argc==4);
    StudioHost h;h.helper=argv[1];h.plugins_=argv[2];h.fixtures=argv[3];
    ui::Studio s(h);s.tick();
    auto hit=[&](int act,std::string name="",bool bad=false){
        auto r=rows_of(s);int i=find_row(r,act,name);
        if(i<0){
            fprintf(stderr,"Missing act %d %s on page %d, note %s\n",act,name.c_str(),int(s.page),s.note.c_str());
            for(const auto& x:r)fprintf(stderr,"%d %s\n",x.act,x.text.c_str());
        }
        press(s,r,i);settle(s,h);
        if(bad!=s.note_bad)fprintf(stderr,"action %d, %s\n",act,s.note.c_str());
        CHECK(bad==s.note_bad);
    };
    auto slide=[&](int id,int delta){
        auto r=rows_of(s);CHECK(std::any_of(r.begin(),r.end(),[&](auto& x){return x.act==ui::Slider&&x.arg==id;}));
        s.slide(id,false,0,delta,false);
    };
    using namespace mgs::ui;
    rows_of(s);
    CHECK(s.saved.size()==1);
    hit(Saved);hit(NewDraft);slide(40,2);slide(41,75);
    hit(Cycle,"Shop and rack");hit(Cycle,"Stock template");
    hit(WriteDraft);hit(Back);hit(NewDraft);
    auto fields=rows_of(s);CHECK(fields[find_row(fields,Slider,"Shop price")].value=="$425");
    hit(StageDraft);CHECK(s.note.find("adapter")!=s.note.npos);
    h.vf=true;
    hit(StageDraft);CHECK(s.note.find("again")!=s.note.npos);
    h.vf=false;hit(StageDraft);CHECK(s.note.find("adapter")!=s.note.npos);
    h.vf=true;hit(StageDraft);CHECK(s.note.find("again")!=s.note.npos);
    ++h.ident;s.press(StageDraft,0);CHECK(s.page==Page::Home);
    auto vf=h.plugins_/"ViceFramework";
    CHECK(fs::is_empty(vf/"packs"));
    hit(Saved);hit(NewDraft);hit(StageDraft);hit(StageDraft);
    CHECK(!fs::is_empty(vf/"packs"));
    hit(StageDraft);hit(StageDraft,"",true);
    hit(Back);
    puts("PASS VF save/reopen fields, no VF, changed actor, explicit stage, duplicate rejection");
    auto original=h.fixtures/"sample.glb";
    auto sha=sha256_hex(read_file(original,1<<24));
    s.from_download(original,sha,"Synthetic / permitted","Shirt",false);settle(s,h);
    CHECK(s.page==Page::Meshes);
    hit(Parts);slide(21,9);slide(24,12);hit(UndoPart);
    CHECK(s.plan.edits.at(0).mm[0]==0);
    hit(Visible);CHECK(!std::count(s.plan.parts.begin(),s.plan.parts.end(),0));hit(UndoPart);
    hit(ResetPart);CHECK(s.plan.edits.empty());slide(21,11);hit(DiscardParts);CHECK(s.plan.edits.empty());
    hit(Parts);slide(21,8);slide(24,16);slide(28,51);slide(27,-40);
    hit(MapPick,"Replace");hit(Item,"art.png");hit(Overlay);hit(MapPick,"mask");hit(Item,"mask.png");slide(31,25);
    hit(PreviewParts);CHECK(s.exact&&s.page==Page::Adjust);
    auto pos=s.fit.pos;
    hit(SaveCopy);rows_of(s);
    CHECK(s.saved.size()==2);
    size_t index=s.saved[0].label=="Cotton top"?1:0;
    auto id=s.saved[index].id;
    h.equips={id};
    s.expanded=int(1-index);
    auto controls=rows_of(s);
    CHECK(controls[find_row(controls,Edit)].arg==int(1-index));
    CHECK(controls[find_row(controls,EditWorn)].arg==int(index));
    hit(EditWorn);
    h.equips.clear();
    CHECK(s.plan.edits.at(0).area[0]==25&&s.plan.edits.at(0).overlay&&s.plan.edits.at(0).scale[0]==108&&s.plan.edits.at(0).mm[0]==16&&s.fit.pos==pos);
    auto selected=s.plan.parts;
    hit(Meshes);CHECK(s.plan.parts==selected);
    hit(Parts);hit(ResetPart);hit(PreviewParts);CHECK(s.fit.pos!=pos);
    hit(SaveCopy);rows_of(s);CHECK(s.saved.size()==3&&fs::exists(lib::lead_dir(h.plugins_,2)/id));
    puts("PASS garment visibility, transform, mask, undo, reset, cancel, private fit and copy reopen");
    s.from_download(original,sha,"Synthetic / permitted","Player",true);settle(s,h);
    CHECK(s.page==Page::Avatar);
    hit(Parts);slide(21,4);slide(24,6);
    hit(MapPick,"Replace");hit(Item,"art.png");hit(Overlay);hit(MapPick,"mask");hit(Item,"mask.png");
    slide(30,43);slide(27,-42);
    slide(20,1);hit(Visible);
    hit(PreviewParts);hit(SaveModel);hit(ReviewModel);hit(Back);hit(Back);
    hit(Projects);hit(Reopen);
    CHECK(s.page==Page::Parts);
    hit(PreviewParts);hit(ReviewModel);
    std::string python=std::getenv("MODMEE_MODEL_PYTHON");
    unsetenv("MODMEE_MODEL_PYTHON");hit(AvatarNew,"",true);
    CHECK(s.note.find("PYTHON")!=s.note.npos&&!fs::exists(h.plugins_/"modmee_characters"/"0"));
    setenv("MODMEE_MODEL_PYTHON",python.c_str(),1);
    hit(AvatarNew);
    CHECK(s.page==Page::Home);
    const auto slot=h.plugins_/"modmee_characters"/"0";
    CHECK(fs::exists(slot/"CREDIT.json")&&fs::exists(slot/"diffuse.png"));
    s.projects(0);hit(Reopen);hit(ReviewModel);hit(AvatarNew,"",true);
    CHECK(!fs::exists(h.plugins_/"modmee_characters"/"1"));
    auto old=read_file(h.fixtures/"mask.png",1<<20);
    write_text_atomic(h.fixtures/"mask.png","changed");
    hit(Parts);hit(PreviewParts,"",true);
    write_file_atomic(h.fixtures/"mask.png",old);
    hit(ReviewModel);
    auto backup=read_file(original,1<<24);
    write_text_atomic(original,"changed");hit(AvatarNew,"",true);
    write_file_atomic(original,backup);
    CHECK(!fs::exists(h.plugins_/"modmee_characters"/"1"));
    puts("PASS model preview, save, reopen, edited slot build, slot reopen, duplicate and stale input rejection");
    const auto original_credit=read_text(slot/"CREDIT.json",1<<20);
    s.projects(0);hit(Reopen);hit(Attach);hit(Item,"cap.glb");slide(35,2);
    hit(Unlink);hit(UndoPart);hit(PreviewParts);hit(SaveModel);hit(ReviewModel);
    auto cap=read_file(h.fixtures/"cap.glb",1<<20);
    write_text_atomic(h.fixtures/"cap.glb","changed");hit(AvatarNew,"",true);
    CHECK(!fs::exists(h.plugins_/"modmee_characters"/"1"));
    write_file_atomic(h.fixtures/"cap.glb",cap);
    hit(AvatarNew);CHECK(fs::exists(h.plugins_/"modmee_characters"/"1"/"CREDIT.json"));
    CHECK(read_text(slot/"CREDIT.json",1<<20)==original_credit);
    puts("PASS separate GLB, joint bind, stale refusal and distinct credited slot");
    s.projects(0);hit(SlotSource);
    CHECK(s.page==Page::Avatar);
    hit(Parts);slide(24,9);hit(PreviewParts);hit(SaveModel);
    puts("PASS existing slot merged source, private preview and save");
    h.lead_=1;
    rows_of(s);CHECK(s.page==Page::Home&&s.saved.size()==1&&s.saved.front().sex==1);
    hit(Saved);hit(NewDraft);hit(WriteDraft);
    CHECK(s.page==Page::Draft);
    h.lead_=2;s.press(WriteDraft,0);CHECK(s.page==Page::Home);
    puts("PASS second lead plain draft, dropped cross-actor action");
}
