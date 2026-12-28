// SPDX-License-Identifier: GPL-3.0-or-later
// Inside Studio. Camera and edits are memory only. Save and open use the
// existing file lane and hand off to the same verified inspector as imports.
public:
    bool creating()const{return page==Page::Patterns||page==Page::Construct;}
    void draw_creation(preview::Image& image)const{create::camera(shape_,float(orbit_),float(elevation_),image);}
    void create_menu(bool model){
        follow_lead();
        if(!lead_||run!=Run::None||page!=Page::Home)return;
        note.clear();note_bad=false;
        step_.reset();then_={};region=-1;pattern_model_=model;page=Page::Patterns;
        show_library();
    }
private:
    using Records=std::vector<create::Record>;
    Records patterns_;
    bool pattern_model_=false,named_copy_=false,precision_=false;
    int fine_=create::Width;
    Page name_from_=Page::Adjust;
    std::string new_name_;
    void name_rows(const std::function<void(const Row&)>& out,auto row){
        row(2,"Name a private copy");
        row(4,new_name_.empty()?"Untitled":new_name_);
        slider(out,"Letter",53,float(letter_),0,float(sizeof(create::letters)-2),1,letter_?std::string(1,create::letters[letter_]):"Space");
        row(0,"Append letter",TypeLetter,1);
        row(0,"Backspace",TypeLetter,-1);
        row(0,"Clear name",TypeLetter,0);
        if(!trim(new_name_).empty())row(0,"Use name",KeepName,0,trim(new_name_));
        row(0,"Back",Back);
    }
    void name_press(int act,int arg){
        if(run!=Run::None||!lead_)return;
        if(act==RenameCopy&&(page==Page::Adjust||(page==Page::Parts&&avatar_parts_))){
            name_from_=page;page=Page::NameCopy;new_name_.clear();letter_=1;return;
        }
        if(page!=Page::NameCopy)return;
        if(act==Back)page=name_from_;
        else if(act==KeepName&&!trim(new_name_).empty()){
            page=name_from_;
            if(page==Page::Parts){record();model_.label=trim(new_name_);}
            else{plan.label=trim(new_name_);named_copy_=true;}
        }else if(act==TypeLetter){
            if(!arg)new_name_.clear();
            else if(arg<0&&!new_name_.empty())new_name_.pop_back();
            else if(arg>0&&new_name_.size()<28)new_name_+=create::letters[letter_];
        }
    }
    int panel_=0,group_=0,orbit_=12,elevation_=6,letter_=1,first_pattern_=0;
    create::Project shape_,at_entry_;
    Page return_to_=Page::Patterns;
    std::vector<create::Project> past_,future_;
    std::vector<Plan> redo_parts_;
    void show_library(){
        patterns_.clear();first_pattern_=0;
        go_on<Records>("library|"+std::to_string(lead_)+std::to_string(pattern_model_),"creations","Reading creations...",
            [plugins=h_.plugins(),lead=lead_,model=pattern_model_](Records& r){r=create::library(plugins,lead,model);},
            [this](Records& r){patterns_=std::move(r);},Way::Files);
    }
    void construct(const create::Project& p,Page back){
        shape_=at_entry_=p;return_to_=back;page=Page::Construct;
        past_.clear();future_.clear();drag_=-1;group_=0;
        panel_=p.bottom()?create::Hip:create::Shell;
        orbit_=12;elevation_=6;letter_=1;region=-1;precision_=false;fine_=create::Width;
        ++preview_version;
    }
    void remember_shape(int field=-1){
        if(field<0||drag_!=field||h_.now()-drag_at_>.55){
            if(past_.size()>=64)past_.erase(past_.begin());
            past_.push_back(shape_);
        }
        drag_=field;drag_at_=h_.now();future_.clear();
    }
    std::vector<int> available_panels()const{
        std::vector<int> result;
        for(int i=0;i<create::Count;++i)if(shape_.available(i))result.push_back(i);
        return result;
    }
    void creation_rows(const std::function<void(const Row&)>& out,auto row){
        using namespace create;
        if(!note.empty())row(4,note);
        if(page==Page::Patterns){
            row(2,pattern_model_?"Create model":"Create garment");
            row(4,pattern_model_?"Assemble a rigged character or start with a complete design.":"Start from parts or edit a cut. No file needed.");
            for(int i=pattern_model_?firstRig:0;i<(pattern_model_?int(std::size(cuts)):firstRig);++i)
                row(0,cuts[i],StartShape,i);
            row(2,"Your creations");
            if(first_pattern_>0)row(0,"Previous creations",ShapeList,-1);
            for(int i=first_pattern_;i<int(patterns_.size())&&i<first_pattern_+16;++i){
                const auto& r=patterns_[i];
                row(6,r.project.name,OpenShape,i,std::string(cuts[r.project.cut])+" / "+r.id);
            }
            if(first_pattern_+16<int(patterns_.size()))row(0,"More creations",ShapeList,1);
            if(patterns_.empty()&&!step_)row(4,"No creations for this lead yet.");
            row(0,"Back",Back);return;
        }
        row(2,shape_.name.empty()?"Untitled":shape_.name);
        Row pic;pic.text=names[panel_];pic.kind=4;pic.pic=PREVIEW_PIC;pic.key=preview_version;out(pic);
        if(step_){row(4,"Saving a new revision. The previous one stays intact.");row(0,"Back",Back);return;}
        auto& current=shape_.parts[panel_];
        if(precision_){
            const auto& f=info[fine_];
            slider(out,"Control",54,float(fine_),1,float(Fields-1),1,f.label);
            slider(out,f.label,60+fine_,float(current[fine_]),float(f.lo),float(f.hi),float(f.def),
                   fine_==Pattern?std::string(prints[current[fine_]]):std::to_string(current[fine_])+f.suffix);
            slider(out,"Orbit",51,float(orbit_),-180,180,12,std::to_string(orbit_)+" deg");
            row(0,"All controls",Precision);
            return;
        }
        auto slots=available_panels();
        auto index=std::find(slots.begin(),slots.end(),panel_)-slots.begin();
        slider(out,"Section",50,float(index),0,float(slots.size()-1),0,names[panel_]);
        Row tabs;tabs.kind=7;tabs.act=ToolGroup;tabs.text="Tools\x1f" "Shape|Position|Fabric|Name";
        tabs.value="0000";tabs.value[group_]='1';out(tabs);
        if(group_==3){
            slider(out,"Letter",53,float(letter_),0,float(sizeof(letters)-2),1,letter_?std::string(1,letters[letter_]):"Space");
            row(0,"Append letter",Letter,1,shape_.name);
            row(0,"Backspace",Letter,-1);
            row(0,"Clear name",Letter,0);
        }else{
            row(0,current[Enabled]?"Remove section":"Add section",ToggleShape,panel_,names[panel_]);
            if(current[Enabled]){
                row(0,"Fine tune in preview",Precision);
                for(int i=1;i<Fields;++i){
                    if((i>=Pattern?2:i>=X&&i<=Twist?1:0)!=group_)continue;
                    auto& f=info[i];int value=current[i];
                    slider(out,f.label,60+i,float(value),float(f.lo),float(f.hi),float(f.def),
                        i==Pattern?std::string(prints[value]):std::to_string(value)+f.suffix);
                }
                if(mate(panel_)>=0)row(0,"Mirror to other side",MirrorShape,0,names[mate(panel_)]);
            }
        }
        slider(out,"Orbit",51,float(orbit_),-180,180,12,std::to_string(orbit_)+" deg");
        slider(out,"Camera tilt",52,float(elevation_),-80,80,6,std::to_string(elevation_)+" deg");
        if(!past_.empty())row(0,"Undo",UndoShape);
        if(!future_.empty())row(0,"Redo",RedoShape);
        row(0,"Reset section",ResetShape,0,names[panel_]);
        row(0,"Reset creation",ResetShape,1);
        row(0,"Save as new creation",WriteShape,0,shape_.name);
        row(4,"Each save or build makes a new revision. Reopen it from Your creations.");
        if(shape_.ready())row(0,shape_.rig()?"Save and review character":"Save and fit garment",WriteShape,1,lead_name(lead_));
        else if(!shape_.rig())row(4,"Add a section before fitting.");
        else{
            for(int i=0;i<Count;++i)if(shape_.required(i)&&!shape_.parts[i][Enabled]){
                row(0,"Add next required section",RequiredShape,i,names[i]);break;
            }
        }
        row(0,"Cancel changes",Back);
    }
    static int mate(int i){
        for(int left:{create::SleeveL,create::LegL,create::GloveL,create::BootL,create::EarL})
            if(i==left||i==left+1)return 2*left+1-i;
        return -1;
    }
    void creation_slide(int id,auto pick){
        using namespace create;
        if(step_||page!=Page::Construct||run!=Run::None)return;
        auto get=[&](int v,int lo,int hi,int def){return int(pick(float(v),float(lo),float(hi),float(def),1));};
        if(id==50){
            auto slots=available_panels();
            int index=int(std::find(slots.begin(),slots.end(),panel_)-slots.begin());
            panel_=slots[get(index,0,int(slots.size()-1),0)];drag_=-1;
        }else if(id==51)orbit_=get(orbit_,-180,180,12);
        else if(id==52)elevation_=get(elevation_,-80,80,6);
        else if(id==53)letter_=get(letter_,0,int(sizeof(letters))-2,1);
        else if(id==54&&precision_){fine_=get(fine_,1,Fields-1,1);drag_=-1;}
        else if(id>60&&id<60+Fields&&shape_.parts[panel_][Enabled]){
            int i=id-60;
            auto& f=info[i];auto& value=shape_.parts[panel_][i];
            int v=get(value,f.lo,f.hi,f.def);
            if(value!=v){remember_shape(id);value=v;}
        }else return;
        ++preview_version;h_.changed();
    }
    void creation_press(int act,int arg,int chip){
        using namespace create;
        if(!lead_||run!=Run::None)return;
        if(act==CreateGarment||act==CreateModel){create_menu(act==CreateModel);return;}
        if(act==Rework&&(page==Page::Adjust||page==Page::Avatar||page==Page::Meshes)&&local(h_.plugins(),lead_,plan.source)){
            go_on<Record>("shape|"+u8(plan.source),"creation","Opening creation...",
                [plugins=h_.plugins(),sex=lead_,id=u8(plan.source.parent_path().filename())](Record& r){r=load(plugins,sex,id);},
                [this](Record& r){
                    if(r.digest!=plan.source_sha256){note_bad=true;note="Creation changed. Reopen from Your creations.";return;}
                    construct(r.project,page);
                },Way::Files);return;
        }
        if(page==Page::Patterns){
            if(act==Back)page=Page::Home;
            else if(act==ShapeList&&(arg==1||arg==-1)&&first_pattern_+arg*16>=0&&first_pattern_+arg*16<int(patterns_.size()))first_pattern_+=arg*16;
            else if(act==StartShape&&arg>=0&&size_t(arg)<std::size(cuts)&&(arg>=firstRig)==pattern_model_)construct(preset(arg),page);
            else if(act==OpenShape&&arg>=0&&size_t(arg)<patterns_.size())construct(patterns_[arg].project,page);
            return;
        }
        if(page!=Page::Construct)return;
        drag_=-1;
        auto& part=shape_.parts[panel_];
        if((act==Precision&&part[Enabled])||(act==Back&&precision_)){
            precision_=!precision_;
            if(precision_)fine_=group_==1?X:group_==2?Pattern:Width;
            return;
        }
        if(act==Back){
            shape_=at_entry_;page=return_to_;
            if(page==Page::Patterns)show_library();
        }else if(act==ToolGroup)group_=chip>=0&&chip<4?chip:(group_+1)%4;
        else if(act==ToggleShape&&arg==panel_){remember_shape();part[Enabled]^=1;}
        else if(act==RequiredShape&&shape_.required(arg)&&shape_.available(arg)){remember_shape();panel_=arg;shape_.parts[arg][Enabled]=1;}
        else if(act==MirrorShape&&mate(panel_)>=0){
            remember_shape();auto& other=shape_.parts[mate(panel_)];other=part;
            for(int i:{X,Roll,Twist})other[i]=-other[i];
        }else if(act==Letter&&group_==3){
            remember_shape();
            if(!arg)shape_.name.clear();
            else if(arg<0&&!shape_.name.empty())shape_.name.pop_back();
            else if(arg>0&&shape_.name.size()<28)shape_.name+=letters[letter_];
        }else if(act==ResetShape){
            remember_shape();
            if(arg)shape_=at_entry_;else part=preset(shape_.cut).parts[panel_];
        }else if(act==UndoShape&&!past_.empty()){
            future_.push_back(shape_);shape_=past_.back();past_.pop_back();
        }else if(act==RedoShape&&!future_.empty()){
            past_.push_back(shape_);shape_=future_.back();future_.pop_back();
        }else if(act==WriteShape){
            if(trim(shape_.name).empty()){note="Name your creation first.";return;}
            if(arg&&!shape_.ready())return;
            go_on<Record>("write-shape|"+lib::stamp(),"new creation","Saving creation...",
                [plugins=h_.plugins(),sex=lead_,p=shape_,build=arg!=0](Record& r){r=create::save(plugins,sex,p,build);},
                [this,arg](Record& r){
                    if(page!=Page::Construct||lead_!=h_.lead()||visit_!=h_.identity())return;
                    if(!arg){note="New creation saved.";return;}
                    auto path=root(h_.plugins(),lead_)/r.id/"original.glb";
                    from_download(path,r.digest,"Original / Modmee F5",r.project.name,r.project.rig());
                    if(run==Run::Inspect)constructing_=r;
                },Way::Files);
        }
        ++preview_version;
    }
    std::optional<create::Record> constructing_;
