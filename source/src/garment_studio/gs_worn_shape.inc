// SPDX-License-Identifier: GPL-3.0-or-later
    static constexpr int ContourSelect=401, ContourValue=402;
    Contour contour_{};
    int field_=0;
    bool before_=false;
    std::vector<Contour> contour_back_,contour_next_;
    std::vector<V3> unshaped_;
    bool can_contour()const{
        return !editing_.empty()&&lead_&&lead_==plan.sex&&fit.sex==lead_&&
               fitted&&exact&&run==Run::None&&!dirty_&&!fit.pos.empty()&&fit_is_of_plan();
    }
    void show_contour(){
        if(before_||contour_==plan.contour)shown=fit.pos;
        else{
            shown=unshaped_;
            worn::reshape(shown,contour_,false);
        }
        ++preview_version;h_.changed();
    }
    void set_contour(Contour next){
        if(next==contour_&&!before_)return;
        if(next!=contour_){
            if(contour_back_.size()>=96)contour_back_.erase(contour_back_.begin());
            contour_back_.push_back(contour_);contour_next_.clear();
        }
        before_=false;contour_=next;show_contour();
    }
    void contour_rows(auto out,auto row){
        row(2,"Shape fitted copy");
        Row image;
        image.kind=4;image.pic=PREVIEW_PIC;image.key=preview_version;
        image.text=before_?"Before / saved fit":"After / private shape";
        out(image);
        slider(out,"Control",ContourSelect,float(field_),0,float(contour_.size()-1),0,worn::fields[field_]);
        const auto value=contour_[field_];
        const char* unit=field_==11?" deg":field_>=8&&field_<=10?" mm":"%";
        slider(out,worn::fields[field_],ContourValue,float(value),-20,20,0,std::to_string(value)+unit);
        slider(out,"Turn the preview",11,view_yaw,-180,180,20,std::to_string(int(view_yaw))+" degrees");
        if(!note.empty())row(4,note);
        row(0,before_?"Show edited shape":"Compare with original",CompareContour);
        row(0,"Undo shape",UndoContour,0,std::to_string(contour_back_.size()));
        row(0,"Redo shape",RedoContour,0,std::to_string(contour_next_.size()));
        row(0,"Reset all contours",ClearContour);
        row(4,"Edits the saved vertices after fitting. Check for clipping. Skin weights and other layers stay unchanged.");
        if(!before_&&contour_!=plan.contour)row(0,"Save shaped copy",SaveContour,0,"New private garment");
        row(0,"Back",Back,0,"Discard preview");
    }
    void contour_slide(int arg,auto pick){
        if(arg==ContourSelect){
            field_=int(pick(float(field_),0,float(contour_.size()-1),0,1));h_.changed();
        }else if(arg==ContourValue){
            auto next=contour_;
            next[field_]=int(pick(float(next[field_]),-20,20,0,1));set_contour(next);
        }else if(arg==11){
            view_yaw=pick(view_yaw,-180,180,20,5);++preview_version;h_.changed();
        }
    }
    void contour_press(int act){
        if(act==StartContour&&page==Page::Adjust&&can_contour()){
            unshaped_=fit.pos;
            worn::reshape(unshaped_,plan.contour,true);
            contour_=plan.contour;before_=false;field_=0;region=-1;
            contour_back_.clear();contour_next_.clear();page=Page::ContourEdit;show_contour();return;
        }
        if(page!=Page::ContourEdit)return;
        if(act==Back){
            unshaped_.clear();shown=fit.pos;++preview_version;page=Page::Adjust;return;
        }
        if(act==ClearContour)set_contour({});
        if(act==CompareContour){before_=!before_;show_contour();}
        if(act==UndoContour||act==RedoContour){
            auto& from=act==UndoContour?contour_back_:contour_next_;
            auto& to=act==UndoContour?contour_next_:contour_back_;
            if(from.empty())return;
            to.push_back(contour_);contour_=from.back();from.pop_back();before_=false;show_contour();
        }
        if(act!=SaveContour||before_||!can_contour()||contour_==plan.contour)return;
        if(!still_worn())return;
        if(shown==fit.pos){note="This control did not move any vertices.";return;}
        // Use a separate job. Cancelling or failing cannot turn the original
        // job into a different shape, even during an asynchronous helper start.
        const auto job=new_job(),plugins=h_.plugins();
        auto edited=plan;edited.contour=contour_;
        start(Run::Save,{"save","--job",u8(job),"--plugins",u8(plugins),"--fresh","yes","--copy","yes"},
            [verify=verify_link(linked_origin_,editing_),prior=prior_plan_,hash=prior_fit_,id=editing_,plugins,job,base=plan.contour,
             from=job_,edited,model=std::make_shared<Fitted>(fit),preview=std::make_shared<std::vector<V3>>(shown)]{
                verify();
                auto e=lib::check(lib::lead_dir(plugins,edited.sex)/id);
                if(!e.ok||e.plan_sha256!=prior||e.fit_sha256!=hash||e.sex!=edited.sex||
                   sha256_hex(read_text(e.dir/"plan.txt",65536))!=prior)
                    fail("The original garment changed. Reopen it.");
                pipe::FitOut out;
                out.f=*model;
                worn::contour(out.f,base,edited.contour);
                if(out.f.pos!=*preview)fail("Shape preview changed. Reopen the fit.");
                const auto picture=from/picnote::PICTURE_NAME;
                if(fs::is_regular_file(picture))out.picture=read_file(picture,64<<20);
                out.summary=std::string(pipe::FIT_TITLE)+"\nplan_sha256 "+sha256_hex(edited.text())+
                    "\nshape_key "+edited.shape_key()+"\nsource_sha256 "+edited.source_sha256+
                    "\nsex "+std::to_string(edited.sex)+"\nkind "+kind_key(edited.kind)+
                    "\nvertices "+std::to_string(out.f.pos.size())+"\ntriangles "+std::to_string(out.f.triangles())+
                    "\nnote Private contour after fitting. Check for clipping.\n";
                make_job(job,edited.source)();
                write_text_atomic(job/"plan.txt",edited.text());
                pipe::write_fit(out,job);
            });
    }
