// SPDX-License-Identifier: GPL-3.0-or-later
    std::vector<worn::Choice> wearing_;
    std::vector<worn::Style> styles_;
    int choice_=-1;
    std::string vf_link_;
    bool copy_only_=false;
    // A cancelled file read must never answer a subsequent worn selection.
    uint64_t worn_request_=0;
    std::optional<worn::Choice> linked_origin_;
    // Run on the file worker at open and save. Ownership is checked again
    // on the script thread; a draft or registered product alone never suffices.
    std::function<void()> verify_link(const std::optional<worn::Choice>& x,const std::string& id){
        if(!x)return []{};
        return [plugins=h_.plugins(),lead=lead_,x=*x,id,entries=saved]{
            if(worn::linked(plugins,lead,x,entries)!=id)fail("VF source changed. Refresh worn items.");
        };
    }
    bool still_worn(){
        if(!copy_only_)return true;
        if(linked_origin_)return current_choice(*linked_origin_);
        for(const auto& entry:saved)if(entry.id==editing_&&entry.plan_sha256==prior_plan_&&entry.fit_sha256==prior_fit_&&
            unique_worn(entry)&&h_.confirm_worn(entry))return true;
        note="Garment changed or taken off. Reopen the saved entry.";return false;
    }
    bool unique_worn(const lib::Entry& e){
        if(!e.ok||e.sex!=lead_||!e.has_kit()||!h_.worn(e))return false;
        auto id=[](const lib::Entry& a,const std::string& name){
            return name.empty()?0u:joaat("modmee_imp_"+name+"_"+(a.sex==2?"f":"m"));
        };
        const auto plain=id(e,e.kit_name),pic=id(e,e.picture_kit);
        if(!plain||pic==plain)return false;
        int matches=0;
        for(const auto& a:saved)if(a.ok&&a.sex==lead_&&a.has_kit()){
            auto x=id(a,a.kit_name),y=id(a,a.picture_kit);
            if(plain==x||plain==y||(pic&&(pic==x||pic==y))){
                if(a.id!=e.id||a.plan_sha256!=e.plan_sha256||a.fit_sha256!=e.fit_sha256)return false;
                ++matches;
            }
        }
        return matches==1;
    }
    bool current_choice(const worn::Choice& x){
        auto current=h_.outfit();
        if(x.item&&std::count_if(current.begin(),current.end(),[&](const auto& y){return y.item==x.item;})==1&&
           std::find(current.begin(),current.end(),x)!=current.end())return true;
        choice_=-1;vf_link_.clear();wearing_=std::move(current);
        note="Outfit or ownership changed. Select again.";return false;
    }
    void worn_rows(auto row){
        row(2,"Edit worn item");
        if(!note.empty())row(4,note);
        if(choice_<0){
            row(4,"Imports have private fit and material edits. Stock and VF options depend on the source.");
            for(size_t i=0;i<saved.size();++i)
                if(saved[i].ok&&saved[i].sex==lead_&&h_.worn(saved[i])){
                    if(unique_worn(saved[i]))row(0,"Edit worn garment",EditWorn,int(i),saved[i].label);
                    else row(4,"Shared kit identity. Open the intended saved entry from Custom clothing.");
                }
            for(size_t i=0;i<wearing_.size();++i)
                row(0,wearing_[i].title,ChooseWorn,int(i),wearing_[i].vf()?"VF":"Stock");
            row(0,"Refresh worn items",WornList);
        }else{
            const auto& x=wearing_.at(choice_);
            row(2,x.title);
            row(4,"Item "+hex32(x.item)+" / "+hex32(x.fit));
            if(x.vf()){
                if(!vf_link_.empty())row(0,"Edit linked garment",LinkedWorn,choice_,"Private copy");
                else if(!step_)row(4,"No verified local source. This product has layer controls only.");
                row(0,"Edit VF layers",WornOptions,choice_,"Outfits");
            }else{
                if(auto* m=h_.mirror(x);m&&m->matches(x))
                    row(0,"Private layer fit",FitLayer,choice_,"Live copy");
                else row(4,"No private stock mesh. Fit controls need a confirmed single-item Layered copy.");
                if(!styles_.empty()){
                    row(4,"Native styles keep this item. Use wardrobe Undo to go back.");
                    for(const auto& style:styles_)row(0,style.title,NativeStyle,style.arg,"Same item / "+hex32(style.state));
                }
                row(0,"Colours & patterns",WornOptions,choice_,"Stock variants");
            }
            row(0,"Design a separate replacement",Replacement,choice_,create::cuts[worn::cut(x)]);
            row(4,"Starts a new shape. Remove the old piece separately if needed.");
        }
        row(0,"Back",Back);
    }
    void worn_press(int act,int arg){
        if(!lead_||run!=Run::None){
            note="Wait for the played character and converter to be ready.";return;
        }
        if(act==WornList&&(page==Page::Home||page==Page::Wearing)){
            listed(lead_);choice_=-1;vf_link_.clear();wearing_=h_.outfit();region=-1;
            page=Page::Wearing;return;
        }
        if(page!=Page::Wearing)return;
        if(act==Back){
            if(choice_<0)page=Page::Home;
            choice_=-1;vf_link_.clear();return;
        }
        if(act==EditWorn&&choice_<0){
            if(arg>=0&&size_t(arg)<saved.size()&&unique_worn(saved[arg])&&h_.confirm_worn(saved[arg]))
                entry_action(Edit,arg,lead_,true);
            else note="Worn garment changed. Select again.";
            return;
        }
        if(act==NativeStyle&&choice_>=0){
            auto x=wearing_.at(choice_);
            if(x.vf()||!current_choice(x))return;
            for(const auto& style:styles_)if(style.arg==arg){
                if(h_.change_style(x,style)){
                    choice_=-1;wearing_.clear();
                    note="Style requested. Refresh after the wardrobe confirms it.";
                }else note="Style no longer available. Refresh worn items.";
                return;
            }
            return;
        }
        if(arg<0||size_t(arg)>=wearing_.size())return;
        auto x=wearing_[arg];
        if(!current_choice(x))return;
        if(act==ChooseWorn&&choice_<0){
            choice_=arg;vf_link_.clear();styles_.clear();
            if(!x.vf())styles_=h_.styles(x);
            if(x.vf()){
                go_on<std::string>("vf-link|"+std::to_string(++worn_request_),"local VF source","Checking local drafts...",
                    [plugins=h_.plugins(),lead=lead_,x,entries=saved](std::string& id){id=worn::linked(plugins,lead,x,entries);},
                    [this,x](std::string& id){if(current_choice(x))vf_link_=id;},Way::Files);
            }
        }else if(arg==choice_){
            if(act==FitLayer&&!x.vf()){
                auto* m=h_.mirror(x);
                if(!m||!m->matches(x)){note="Layer unavailable. Refresh worn items.";return;}
                layer_serial_=m->serial;m->preview=m->kept;page=Page::LayerFit;
            }else if(act==Replacement)construct(create::preset(worn::cut(x)),Page::Wearing);
            else if(act==WornOptions){
                if(h_.open_options(x))page=Page::Home;
                else note="Cannot edit this outfit now. Refresh worn items.";
            }else if(act==LinkedWorn&&x.vf()&&!vf_link_.empty()){
                for(size_t i=0;i<saved.size();++i)
                    if(saved[i].ok&&saved[i].id==vf_link_&&saved[i].sex==lead_){entry_action(Edit,int(i),lead_,true);return;}
            }
        }
    }
