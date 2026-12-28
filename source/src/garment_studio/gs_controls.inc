// SPDX-License-Identifier: GPL-3.0-or-later
// Inside Studio. The host still owns input, file workers, cancellation and actor checks.
    struct Revision {fs::path dir; std::string label,digest,resources; Plan model;};
    std::vector<Revision> projects_;
    std::optional<Revision> reopening_;
    Plan model_, before_parts_;
    std::vector<Plan> history_;
    bool avatar_parts_=false;
    int part_=0, drag_=-1;
    double drag_at_=-1;
    uint64_t visit_=0;
    lib::Entry linked_;
    design::Draft draft_,stored_;
    std::string revision_,writing_;
    double armed_=0;
    std::string slot_hash_,slot_credit_;
    int slot_number_=-1;
    Plan& working(){return avatar_parts_?model_:plan;}
    bool selected(int i){auto& ids=working().parts;return std::find(ids.begin(),ids.end(),i)!=ids.end();}
    void record(int control=-1){
        redo_parts_.clear();
        if(control<0 || drag_!=control || h_.now()-drag_at_>.65){
            if(history_.size()>=24)history_.erase(history_.begin());
            history_.push_back(working());
        }
        drag_=control;drag_at_=h_.now();
    }
    void open_parts(bool character) {
        if(inspected.parts.empty() || (character&&(!characterFile()||!stable_model())))return;
        avatar_parts_=character;
        part_=working().parts.empty()?0:working().parts[0];
        history_.clear();redo_parts_.clear();drag_=-1;
        before_parts_=working();
        region=-1;page=Page::Parts;
    }
    void pick_layer(const fs::path& path){
        page=Page::Parts;
        if(!avatar_parts_||path==model_.source){note="Choose a separate, permitted GLB.";return;}
        go_on<piece::Layer>("attach|"+u8(path),"extra layer","Checking GLB...",[path](piece::Layer& m){
            if(is_link(path))fail("Use a local GLB.");
            m={path,sha256_hex(read_file(path,64u<<20,"extra layer")),0};
            m.validate();
        },[this](piece::Layer& m){
            if(page!=Page::Parts||!avatar_parts_)return;
            record();model_.garment=m;
            note="Choose how to fit this layer. Checked again on preview.";
        },Way::Files);
    }
    void pick_map(const fs::path& path) {
        const int id=part_;
        const bool mask=browsing==For::Mask;
        page=Page::Parts;
        go_on<piece::Map>("map|"+u8(path),"selected PNG","Checking PNG...",[path](piece::Map& m){
            m={path,sha256_hex(read_file(path,32u<<20,"private PNG"))};
            piece::load(m);
        },[this,id,mask](piece::Map& m){
            if(page!=Page::Parts||part_!=id)return;
            record();
            auto& edit=working().edits[id];
            (mask?edit.mask:edit.texture)=m;
            note="Map selected. Preview to see the change.";
        },Way::Files);
    }
    void design_rows(const std::function<void(const Row&)>& out,auto row) {
        if(!note.empty())row(4,note);
        if(page==Page::Projects){
            row(2,"Private model revisions");
            row(4,"Rebuilds from the original and selected PNGs. Keep those files in place.");
            if(!slot_credit_.empty()){
                row(4,"A slot has one merged mesh and atlas. Use the original for separate parts or avatar conditions.");
                row(0,"I may edit this slot / Make copy",SlotSource,0,"Private merged model");
            }
            if(!slot_hash_.empty())row(0,"Locate original model",Original,0,"Checks the slot fingerprint");
            for(size_t i=0;i<projects_.size();++i)
                row(6,projects_[i].label,Reopen,int(i),u8(projects_[i].dir.filename()));
            if(projects_.empty())row(4,"No matching revisions for this lead.");
            row(0,"Back",Back);return;
        }
        if(page==Page::Draft){
            row(2,"VF wardrobe draft",0,0,linked_.label);
            row(4,linked_.label+" / "+lead_name(linked_.sex));
            if(draft_.rack<0)row(4,"No verified VF shop preset for this item and actor.");
            else{
                auto& r=design::racks[draft_.rack];
                row(4,draft_.ns(linked_)+" / "+draft_.key());
                slider(out,"Item number",40,float(draft_.item),1,999,1,draft_.key());
                row(0,"Layer",Cycle,0,r.layer);
                row(0,"Shop and rack",Cycle,1,r.shop);
                row(0,"Stock template",Cycle,2,design::racks[draft_.base].anchor);
                row(4,std::string("Supplier ")+r.supplier+" / "+r.rack+" / "+r.anchor);
                row(0,"Appearance",Cycle,3,draft_.picture?"Picture":"Plain");
                slider(out,"Shop price",41,float(draft_.price),1,100000,350,"$"+std::to_string(draft_.price));
                row(4,"Save creates a private revision. Reopen this garment to edit the latest draft.");
                row(0,"Save VF draft",WriteDraft);
                if(!revision_.empty()&&draft_.text()==stored_.text()){
                    row(4,"Restart for VF discovery. Check the rack and matching kit. Staging gives no ownership.");
                    row(0,armed_>h_.now()?"Confirm new VF pack":"Apply on next start",StageDraft,0,"No overwrite");
                }
            }
            row(0,"Back",Back);return;
        }
        auto& p=working();
        const auto& part=inspected.parts.at(part_);
        const auto it=p.edits.find(part_);
        const auto edit=it==p.edits.end()?piece::Edit{}:it->second;
        row(2,avatar_parts_?"Character parts and materials":"Garment parts and materials");
        row(4,avatar_parts_?"Source pose preview. Fit uses the character rig. Each build uses a new slot.":
            "Adjust each selected mesh after automatic fitting. The garment preview uses approximate colours.");
        slider(out,"Selected mesh",20,float(part_),0,float(inspected.parts.size()-1),0,std::to_string(part_+1)+" / "+std::to_string(inspected.parts.size()));
        row(0,part.name,Visible,0,selected(part_)?"Included":"Hidden");
        row(4,std::to_string(part.triangles)+" triangles / "+(part.picture?"Texture":"Solid")+" / "+(part.skinned?"Rigged":"Static"));
        if(selected(part_)){
            const char* labels[]={"Mesh width","Mesh height","Mesh depth","Mesh X","Mesh Y (up)","Mesh Z","Colour strength"};
            for(int i=0;i<6;++i){
                int v=i<3?edit.scale[i]:edit.mm[i-3];
                slider(out,labels[i],21+i,float(v),i<3?60.f:-150.f,150,i<3?100.f:0.f,std::to_string(v)+(i<3?"%":" mm"));
            }
            row(2,"Private diffuse material");
            row(4,"White mask areas take the edit. Black keeps the file. Use maps you may adapt.");
            row(0,"Replace texture",MapPick,0,edit.texture.active()?label_text(u8(edit.texture.path.filename())):"PNG");
            row(0,"Region mask",MapPick,1,edit.mask.active()?label_text(u8(edit.mask.path.filename())):"PNG");
            row(4,"Limit paint to a rectangle on the texture. Select a colour or PNG first.");
            const char* sides[]={"UV left","UV top","UV right","UV bottom"};
            for(int k=0;k<4;++k)
                slider(out,sides[k],31+k,float(edit.area[k]),k<2?0.f:float(edit.area[k-2]+1),
                       k<2?float(edit.area[k+2]-1):100.f,k<2?0.f:100.f,std::to_string(edit.area[k])+"%");
            if(edit.texture.active()){
                row(0,"PNG mode",Overlay,0,edit.overlay?"Overlay by alpha":"Replace");
                row(0,"Clear replacement",ClearMap,0);
            }
            if(edit.mask.active())row(0,"Clear mask",ClearMap,1);
            unsigned rgb=edit.rgb<0?part.rgb:unsigned(edit.rgb);
            row(0,"Material colour",Paint,0,edit.rgb<0?"From file":"#"+rgb_hex(rgb));
            for(int i=0;i<3;++i){
                int v=(rgb>>(16-i*8))&255;
                slider(out,i==0?"Red":i==1?"Green":"Blue",28+i,float(v),0,255,float((part.rgb>>(16-8*i))&255),std::to_string(v));
            }
            slider(out,labels[6],27,float(edit.strength),0,100,100,std::to_string(edit.strength)+"%");
        }
        if(avatar_parts_){
            row(2,"One extra model layer");
            row(0,"I may adapt this GLB / Choose layer",Attach,0,p.garment.active()?label_text(u8(p.garment.path.filename())):"Optional");
            if(p.garment.active()){
                slider(out,"Layer fitting or joint",35,float(p.garment.mode),0,float(std::size(piece::Layer::modes)-1),0,piece::Layer::modes[p.garment.mode]);
                row(4,"Preview shows the base. The build fits clothing or binds a static part at its origin. No finished rigs.");
                row(0,"Remove extra layer",Unlink);
            }
        }
        if(!history_.empty())row(0,"Undo part change",UndoPart);
        if(!redo_parts_.empty())row(0,"Redo part change",RedoPart);
        row(0,"Reset this mesh",ResetPart);
        if(!p.parts.empty()){
            row(0,avatar_parts_?"Preview edited model":"Fit and preview edits",PreviewParts);
            if(avatar_parts_){
                row(0,"Name a private copy",RenameCopy,0,p.label);
                row(0,"Save private revision",SaveModel);
                row(0,"Review character build",ReviewModel);
            }
        }else row(4,"Include at least one mesh.");
        row(0,"Cancel part edits",DiscardParts);
    }
    void design_slide(int arg,auto pick){
        if(page==Page::Draft){
            if(step_)return;
            if(arg==40)draft_.item=int(pick(float(draft_.item),1,999,1,1));
            if(arg==41)draft_.price=int(pick(float(draft_.price),1,100000,350,1));
            armed_=0;h_.changed();return;
        }
        if(page==Page::Parts&&arg==35&&avatar_parts_&&model_.garment.active()){
            record(arg);auto& l=model_.garment;
            l.mode=int(pick(float(l.mode),0,float(std::size(piece::Layer::modes)-1),0,1));
            h_.changed();return;
        }
        if(page!=Page::Parts||arg<20||arg>34||inspected.parts.empty())return;
        if(arg==20)part_=int(pick(float(part_),0,float(inspected.parts.size()-1),0,1)),drag_=-1;
        else if(selected(part_)){
            record(arg);
            auto& edit=working().edits[part_];
            if(arg>=31){
                auto& b=edit.area;
                int k=arg-31;
                b[k]=int(pick(float(b[k]),k<2?0.f:float(b[k-2]+1),k<2?float(b[k+2]-1):100.f,k<2?0.f:100.f,1));
            }else if(arg>=28){
                int shift=(30-arg)*8,original=int(inspected.parts.at(part_).rgb);
                if(edit.rgb<0)edit.rgb=original;
                int c=int(pick(float((edit.rgb>>shift)&255),0,255,float((original>>shift)&255),1));
                edit.rgb=(edit.rgb&~(255<<shift))|(c<<shift);
            }else{
                int& v=edit.value(arg-21);
                v=int(pick(float(v),arg==27?0.f:arg<24?60.f:-150.f,arg==27?100.f:150.f,arg<24||arg==27?100.f:0.f,1));
            }
        }
        h_.changed();
    }
    void open_draft(int i){
        if(page!=Page::Home||i<0||size_t(i)>=saved.size()||!saved[i].ok||!saved[i].has_kit()||saved[i].sex!=h_.lead())return;
        linked_=saved[i];
        draft_={};draft_.cycle(linked_,1);draft_.picture=linked_.has_picture();
        page=Page::Draft;revision_.clear();armed_=0;
        using Loaded=std::pair<std::string,design::Draft>;
        go_on<Loaded>("draft|"+linked_.id,"saved draft","Reading drafts...",[plugins=h_.plugins(),e=linked_](Loaded& o){
            auto dir=design::drafts(plugins,e);
            if(!fs::exists(dir))return;
            fs::file_time_type latest=fs::file_time_type::min();
            size_t count=0;
            for(auto& f:fs::directory_iterator(dir)){
                if(++count>512)fail("Too many draft revisions.");
                auto file=f.path()/"fields.txt";
                auto id=u8(f.path().filename());
                if(!lib::valid_id(id)||is_link(f.path())||!fs::is_regular_file(file)||is_link(file))continue;
                auto t=fs::last_write_time(file);
                if(t>latest)latest=t,o.first=id;
            }
            if(!o.first.empty())o.second=design::parse(e,read_text(dir/o.first/"fields.txt",256));
        },[this](Loaded& o){
            if(!o.first.empty())revision_=o.first,draft_=stored_=o.second,note="Latest VF draft opened.";
        },Way::Files);
    }
    void submit_draft(bool apply){
        if(page!=Page::Draft||!draft_.valid(linked_)||linked_.sex!=h_.lead()||visit_!=h_.identity())return;
        if(apply){
            if(revision_.empty()||draft_.text()!=stored_.text())return;
            if(!h_.can_stage()){
                armed_=0;
                note="Draft kept. Check VF adapter mode in Outfits and wait for the player to settle.";
                return;
            }
            if(armed_<=h_.now()){armed_=h_.now()+4;note="Press again within four seconds to add a pack.";return;}
        }
        armed_=0;
        writing_=apply?revision_:lib::stamp();
        start(apply?Run::Stage:Run::Draft,{apply?"stage":"draft","--plugins",u8(h_.plugins()),"--sex",std::to_string(linked_.sex),
            "--id",linked_.id,"--plan",linked_.plan_sha256,"--fit",linked_.fit_sha256,"--fields",draft_.text(),"--revision",writing_});
    }

public:
    void projects(int slot=-1){
        follow_lead();
        if(run!=Run::None||!h_.lead()||slot< -1||slot>7)return;
        step_.reset();then_=nullptr;page=Page::Projects;projects_.clear();slot_hash_.clear();slot_credit_.clear();slot_number_=slot;note.clear();
        struct List {std::string first,credit;std::vector<Revision> second;};
        go_on<List>("projects|"+std::to_string(slot)+"|"+std::to_string(h_.lead()),"model revisions","Reading revisions...",
          [plugins=h_.plugins(),sex=h_.lead(),slot](List& o){
            if(slot>=0){
                auto dir=plugins/"modmee_characters"/std::to_string(slot);
                if(is_link(dir)||is_link(dir.parent_path())||is_link(dir/"CREDIT.json")||fs::exists(dir/"remove-pending.txt"))fail("Slot unavailable.");
                auto raw=read_text(dir/"CREDIT.json",1<<20);
                auto meta=json::parse(raw.data(),raw.size());
                o.first=meta["sha256"].str();
                if(!meta["meta"].size())o.credit=meta["source"].str();
                if(o.credit.size()>1800||o.credit.find_first_of("\r\n|\t")!=o.credit.npos)o.credit.clear();
                if(!lib::hex64s(o.first))fail("No original fingerprint. Use Import local file with your own original.");
            }
            auto root=design::folder(plugins,"models",sex);
            if(!fs::exists(root))return;
            size_t n=0;
            for(auto& f:fs::directory_iterator(root)){
                if(++n>256)fail("Too many model revisions.");
                if(!lib::valid_id(u8(f.path().filename()))||is_link(f.path())||!f.is_directory())continue;
                if(!fs::exists(f.path()/"model.txt"))continue;
                if(is_link(f.path()/"model.txt")||is_link(f.path()/"resources.txt"))continue;
                auto raw=read_text(f.path()/"model.txt",65536);
                auto p=parse_plan(raw);
                if(p.sex!=sex||p.credit.empty()||(!o.first.empty()&&o.first!=p.source_sha256))continue;
                o.second.push_back({f.path(),p.label,sha256_hex(raw),read_text(f.path()/"resources.txt",65536),std::move(p)});
            }
            std::sort(o.second.begin(),o.second.end(),[](auto& a,auto& b){return a.dir>b.dir;});
        },[this](List& o){slot_hash_=o.first;slot_credit_=o.credit;projects_=std::move(o.second);},Way::Files);
    }
private:
    void design_press(int act,int arg){
        if(!h_.lead()||run!=Run::None)return;
        if(act!=StageDraft)armed_=0;
        if(act==NewDraft){open_draft(arg);return;}
        if(page==Page::Draft){
            if(act==Cycle&&draft_.rack>=0){
                if(arg==3){if(linked_.has_picture())draft_.picture^=1;else note="No picture kit.";}
                else draft_.cycle(linked_,arg);
            }
            if(act==WriteDraft||act==StageDraft)submit_draft(act==StageDraft);
            return;
        }
        if(act==Projects){projects();return;}
        if(page==Page::Projects){
            if(act==SlotSource&&!slot_credit_.empty()&&slot_number_>=0){
                start(Run::SlotSource,{"slot-source","--slot",std::to_string(slot_number_),"--plugins",u8(h_.plugins()),
                    "--sex",std::to_string(lead_),"--sha",slot_hash_});
                return;
            }
            if(act==Original&&!slot_hash_.empty()){from_local(slot_credit_.empty()?"Local file / independently acquired":slot_credit_,true);expected_hash=slot_hash_;}
            if(act==Reopen&&arg>=0&&size_t(arg)<projects_.size()){
                auto rev=projects_[arg];
                from_download(rev.model.source,rev.model.source_sha256,rev.model.credit,rev.model.label,true);
                if(run==Run::Inspect)reopening_=std::move(rev);
            }
            return;
        }
        if(act==Parts&&(page==Page::Meshes||page==Page::Avatar)){
            open_parts(page==Page::Avatar);return;
        }
        if(page!=Page::Parts)return;
        auto& p=working();
        if(act==Attach&&avatar_parts_){
            browsing=For::LayerFile;folder=p.source.parent_path();first_place_=false;page=Page::Browse;list_folder();
        }else if(act==Unlink&&avatar_parts_){
            record();p.garment={};
        }else if(act==Visible){
            record();
            if(selected(part_))std::erase(p.parts,part_);
            else {p.parts.push_back(part_);std::sort(p.parts.begin(),p.parts.end());}
        }else if(act==MapPick){
            browsing=arg?For::Mask:For::Texture;
            folder=p.source.parent_path();first_place_=false;page=Page::Browse;list_folder();
        }else if(act==ClearMap){
            record();auto& e=p.edits[part_];(arg?e.mask:e.texture)={};if(!arg)e.overlay=false;
        }else if(act==Overlay){
            record();auto& e=p.edits[part_];e.overlay=!e.overlay;
        }else if(act==Paint){
            record();auto& e=p.edits[part_];e.rgb=e.rgb<0?int(inspected.parts.at(part_).rgb):-1;
        }else if(act==ResetPart){
            record();p.edits.erase(part_);
            std::erase(p.parts,part_);
            if(std::find(before_parts_.parts.begin(),before_parts_.parts.end(),part_)!=before_parts_.parts.end()){
                p.parts.push_back(part_);std::sort(p.parts.begin(),p.parts.end());
            }
        }else if(act==UndoPart&&!history_.empty()){
            redo_parts_.push_back(p);p=std::move(history_.back());history_.pop_back();drag_=-1;
        }else if(act==RedoPart&&!redo_parts_.empty()){
            history_.push_back(p);p=std::move(redo_parts_.back());redo_parts_.pop_back();drag_=-1;
        }else if(act==DiscardParts){
            p=before_parts_;page=avatar_parts_?Page::Avatar:Page::Meshes;
        }else if(!p.parts.empty()){
            if(act==ReviewModel&&avatar_parts_){plan.label=model_.label;page=Page::Avatar;}
            if(act==PreviewParts&&!avatar_parts_){exact=false;start_fit();}
            if((act==PreviewParts||act==SaveModel)&&avatar_parts_){
                start(act==SaveModel?Run::Revision:Run::Preview,{act==SaveModel?"save-model":"preview-model","--job",u8(job_),"--plugins",u8(h_.plugins())},
                    [job=job_,text=p.text()]{write_text_atomic(job/"model.txt",text);});
            }
        }
    }
