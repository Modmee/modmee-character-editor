// SPDX-License-Identifier: GPL-3.0-or-later
    std::vector<worn::Choice> wearing_;
    std::vector<worn::Style> styles_;
    int choice_=-1;
    int angle_=-1,return_kind_=-1;
    uint64_t frame_request_=0;
    std::optional<std::string> returning_;
public:
    const worn::Choice* listed_accessory(int index)const{
        if(page!=Page::Wearing||index<0||size_t(index)>=wearing_.size())return nullptr;
        return wearing_[index].accessory()?&wearing_[index]:nullptr;
    }
    const worn::Choice* accessory()const{
        const auto* x=listed_accessory(choice_);
        return x&&x->locked.empty()?x:nullptr;
    }
    int angle()const{return angle_;}
    uint64_t frame_request()const{return frame_request_;}
    void return_to_worn(const worn::Choice& origin,const std::string& filter){
        press(WornList,0);
        if(page!=Page::Wearing)return;
        back_item_=origin;++back_visit_;
        return_kind_=origin.category;
        returning_=filter;
    }
    bool take_worn_return(std::string& filter){
        if(!returning_)return false;
        if(!returning_->empty())filter=*returning_;
        if(reading_){returning_->clear();return false;}
        returning_.reset();
        return true;
    }
    int worn_focus()const{
        // A pending return may outlive the item. Never move the cursor to
        // an unrelated piece or an ambiguous stack in the same category.
        if(page!=Page::Wearing||return_kind_<0)return -1;
        const int index=worn_row();
        return index>=0&&wearing_[index].category==return_kind_?index:-1;
    }
private:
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
    struct StyleWait {
        uint32_t fit, revision;
        uintptr_t actor;
        double started;
    };
    std::optional<StyleWait> style_wait_;
    std::optional<worn::Choice> back_item_;
    uint64_t back_visit_=0;
    bool reading_=false;
    double next_read_=0;
    void leave_choice(){
        choice_=-1;
        vf_link_.clear();
        styles_.clear();
        style_wait_.reset();
    }
    // Observe only. A press owns the request, while Back or a new selection
    // owns the focus. Never press a style again to make the readback match.
    void refresh_worn(){
        const double now=h_.now();
        if(style_wait_){
            const auto& w=*style_wait_;
            if(w.revision!=h_.outfit_revision()||w.actor!=h_.outfit_actor()||
               now<w.started||now-w.started>12.){
                leave_choice();
                note="Style unconfirmed. Check the current outfit.";
                next_read_=0;
            }
        }
        if(now<next_read_ && next_read_-now<=.15)return;
        next_read_=now+.12;
        const bool busy=!h_.outfit_ready();
        if(busy!=reading_){reading_=busy;h_.changed();}
        if(busy)return;
        auto current=h_.outfit();
        if(current==wearing_&&!style_wait_)return;
        if(choice_>=0){
            const auto& x=wearing_.at(choice_);
            auto it=std::find_if(current.begin(),current.end(),[&](const auto& y){return y.item==x.item;});
            if(it==current.end()||std::count_if(current.begin(),current.end(),[&](const auto& y){return y.item==x.item;})!=1||
               !it->locked.empty()||x.vf()!=it->vf()||x.category!=it->category||(x.vf()&&x!=*it)){
                leave_choice();
                note="Outfit or ownership changed. Select again.";
            }else{
                choice_=int(it-current.begin());
                if(style_wait_){
                    note=it->fit==style_wait_->fit?"Style confirmed on the F5 copy.":"Outfit changed. Showing the current style.";
                    style_wait_.reset();
                }else if(!x.vf()&&x.fit!=it->fit)note="Showing the current style.";
                if(!x.vf()&&!x.accessory())styles_=h_.styles(*it);
            }
        }
        wearing_=std::move(current);
        h_.changed();
    }
    bool current_choice(const worn::Choice& x){
        if(!h_.outfit_ready())return false;
        auto current=h_.outfit();
        if(x.item&&std::count_if(current.begin(),current.end(),[&](const auto& y){return y.item==x.item;})==1&&
           std::find(current.begin(),current.end(),x)!=current.end())return true;
        leave_choice();wearing_=std::move(current);
        note="Outfit or ownership changed. Select again.";return false;
    }
    void worn_rows(auto row){
        row(2,"Edit worn item");
        if(reading_||style_wait_){
            if(choice_>=0)row(2,wearing_.at(choice_).title);
            row(4,style_wait_?"Pending - checking the style on the F5 copy.":"Pending - reading the current outfit.");
            row(0,"Back",Back);
            return;
        }
        if(!note.empty())row(4,note);
        if(choice_<0){
            row(4,"Imports have private fit and material edits. Stock and VF options depend on the source.");
            for(size_t i=0;i<saved.size();++i)
                if(saved[i].ok&&saved[i].sex==lead_&&h_.worn(saved[i])){
                    if(unique_worn(saved[i]))row(0,"Edit worn garment",EditWorn,int(i),saved[i].label);
                    else row(4,"Shared kit identity. Open the intended saved entry from Custom clothing.");
                }
            for(size_t i=0;i<wearing_.size();++i){
                const auto& x=wearing_[i];
                if(!x.locked.empty()){
                    row(4,x.title+" / "+hex32(x.item)+" / "+hex32(x.fit)+" - Read only. "+x.locked);
                    if(int(i)==worn_focus())row(0,"Refresh this item",WornList,int(i),"Read only");
                }
                else row(0,x.title,ChooseWorn,int(i),x.vf()?"VF":x.accessory()?"Stock colours":"Stock");
            }
            row(0,"Refresh worn items",WornList);
        }else{
            const auto& x=wearing_.at(choice_);
            row(2,x.title);
            row(4,"Item "+hex32(x.item)+" / "+hex32(x.fit));
            if(x.accessory()){
                row(0,"Colours & patterns",WornOptions,choice_,"Stock presets");
                row(0,x.category==23?"Left wrist":"Front view",ViewTurn,choice_*2,"Close-up");
                row(0,x.category==23?"Right wrist":"Side view",ViewTurn,choice_*2+1,"Close-up");
                row(4,"Stock accessories have no private fit, wear styles or replacement pattern.");
                if(x.category==23)row(4,"Sleeves can cover a watch. Switching wrists only moves the camera.");
                row(0,"Back to worn items",Back);
                return;
            }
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
            returning_.reset();return_kind_=-1;
            back_item_.reset();listed(lead_);leave_choice();reading_=!h_.outfit_ready();
            wearing_.clear();
            if(!reading_)wearing_=h_.outfit();
            region=-1;next_read_=0;
            page=Page::Wearing;return;
        }
        if(page!=Page::Wearing)return;
        if(act==Back){
            if(choice_<0){
                page=Page::Home;back_item_.reset();returning_.reset();return_kind_=-1;
            }else{
                back_item_=wearing_[choice_];
                ++back_visit_;
                if(auto* item=accessory()){
                    return_kind_=item->category;
                    returning_.emplace();
                }
                reading_=!h_.outfit_ready();
            }
            leave_choice();next_read_=0;return;
        }
        if(style_wait_||!h_.outfit_ready())return;
        if(act==EditWorn&&choice_<0){
            if(arg>=0&&size_t(arg)<saved.size()&&unique_worn(saved[arg])&&h_.confirm_worn(saved[arg]))
                entry_action(Edit,arg,lead_,true);
            else note="Worn garment changed. Select again.";
            return;
        }
        if(act==NativeStyle&&choice_>=0){
            auto x=wearing_.at(choice_);
            if(x.vf()||x.accessory()||!current_choice(x))return;
            for(const auto& style:styles_)if(style.arg==arg){
                if(h_.change_style(x,style)){
                    style_wait_=StyleWait{style.state,h_.outfit_revision(),h_.outfit_actor(),h_.now()};
                    next_read_=0;
                }else note="Style no longer available. Refresh worn items.";
                return;
            }
            return;
        }
        if(act==ViewTurn){
            if(auto* item=accessory();item&&arg>=0&&arg/2==choice_&&current_choice(*item)){
                angle_=arg%2;++frame_request_;
            }
            return;
        }
        if(arg<0||size_t(arg)>=wearing_.size())return;
        auto x=wearing_[arg];
        if(!x.locked.empty()||!current_choice(x))return;
        if(act==ChooseWorn&&choice_<0){
            back_item_.reset();choice_=arg;vf_link_.clear();styles_.clear();
            returning_.reset();return_kind_=-1;angle_=-1;
            if(!x.vf()&&!x.accessory())styles_=h_.styles(x);
            if(x.vf()){
                go_on<std::string>("vf-link|"+std::to_string(++worn_request_),"local VF source","Checking local drafts...",
                    [plugins=h_.plugins(),lead=lead_,x,entries=saved](std::string& id){id=worn::linked(plugins,lead,x,entries);},
                    [this,x](std::string& id){
                        if(page==Page::Wearing&&choice_>=0&&wearing_.at(choice_)==x&&current_choice(x))vf_link_=id;
                    },Way::Files);
            }
        }else if(arg==choice_){
            if(x.accessory()&&act!=WornOptions)return;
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
