// SPDX-License-Identifier: GPL-3.0-or-later
    uint64_t layer_serial_=0;
    std::vector<worn::Offsets> layer_undo_,layer_redo_;
    static constexpr int LayerAxis=300;
    void leave_layer(){
        if(layer_serial_)h_.cancel_layer(layer_serial_);
        layer_serial_=0;layer_undo_.clear();layer_redo_.clear();
        if(page==Page::LayerFit)page=Page::Wearing;
    }
    worn::Mirror* layer(){
        if(!layer_serial_||page!=Page::LayerFit||choice_<0||size_t(choice_)>=wearing_.size())return nullptr;
        auto* m=h_.mirror(wearing_[choice_]);
        if(!m||m->serial!=layer_serial_||!m->preview||!m->matches(wearing_[choice_]))return nullptr;
        return m;
    }
    void change_layer(worn::Mirror& m,worn::Offsets next,bool remember_change=true){
        if(next==m.current())return;
        if(!m.supports(next)){note="Outside this copy's current control range.";return;}
        if(remember_change){
            if(layer_undo_.size()>=80)layer_undo_.erase(layer_undo_.begin());
            layer_undo_.push_back(m.current());layer_redo_.clear();
        }
        m.preview=std::move(next);note.clear();h_.changed();
    }
    void layer_slide(int arg,auto pick){
        auto* m=layer();
        if(!m||step_||arg<LayerAxis||size_t(arg-LayerAxis)>=m->axes.size())return;
        auto a=m->axes[arg-LayerAxis];
        auto next=m->current();
        const float lo=std::max(-50.f,std::ceil((-0.5f-a.base)*100.f));
        const float hi=std::min(50.f,std::floor((1.5f-a.base)*100.f));
        int v=int(pick(float(next[a.id]),lo,hi,0,1));
        if(v)next[a.id]=v;else next.erase(a.id);
        change_layer(*m,std::move(next));
    }
    void layer_rows(auto out,auto row){
        row(2,"Private layer fit");
        auto* m=layer();
        if(!m){
            row(4,"The copy changed or stopped reporting. Go back and select it again.");
            row(0,"Back",Back);return;
        }
        row(2,wearing_[choice_].title);
        row(4,"Preview on this layer only. Steps are 0.01 above or below the wearer. Some fabrics ignore controls.");
        if(!note.empty())row(4,note);
        row(0,"Keep this fit",KeepLayer,0,m->confirmed()?"While equipped":"Awaiting readback");
        row(0,"Save fit preset",WriteLayer,0,"Replace this style's preset");
        row(0,"Preview saved preset",ReadLayer);
        row(0,"Undo layer change",UndoLayer,0,std::to_string(layer_undo_.size()));
        row(0,"Redo layer change",RedoLayer,0,std::to_string(layer_redo_.size()));
        row(0,"Reset to wearer",ClearLayer);
        row(0,"Cancel preview",Back);
        if(m->blocked)row(4,"Fit paused. A control is unavailable or out of range.");
        std::string group;
        for(size_t i=0;i<m->axes.size();++i){
            const auto& a=m->axes[i];
            if(group!=a.group){group=a.group;row(2,group);}
            const auto& values=m->current();
            int v=values.count(a.id)?values.at(a.id):0;
            const bool read=std::abs(a.target(values)-a.seen)<=.0001f;
            slider(out,a.label,LayerAxis+int(i),float(v),
                std::min(float(v),std::max(-50.f,std::ceil((-.5f-a.base)*100.f))),
                std::max(float(v),std::min(50.f,std::floor((1.5f-a.base)*100.f))),0,
                (v>0?"+":std::string())+std::to_string(v)+(read?"":" / unconfirmed"));
        }
        row(0,"Back",Back);
    }
    void layer_press(int act){
        if(act==Back){leave_layer();return;}
        auto* m=layer();
        if(!m){leave_layer();choice_=-1;vf_link_.clear();note="Layer changed. Select again.";return;}
        const auto x=wearing_[choice_];
        if(!current_choice(x)){leave_layer();return;}
        if(act==ClearLayer)change_layer(*m,{});
        if(act==UndoLayer||act==RedoLayer){
            auto& from=act==UndoLayer?layer_undo_:layer_redo_;
            auto& to=act==UndoLayer?layer_redo_:layer_undo_;
            if(from.empty()||!m->supports(from.back()))return;
            to.push_back(m->current());change_layer(*m,from.back(),false);from.pop_back();
        }
        if(act==KeepLayer){
            if(!m->supports(m->current())){note="Reset unsupported controls first.";return;}
            if(!m->confirmed()&&!m->current().empty()){note="Waiting for this copy to confirm the controls.";return;}
            m->kept=m->current();leave_layer();note="Fit kept while equipped. Save a preset to reuse later.";
        }else if(act==WriteLayer||act==ReadLayer){
            bool writing=act==WriteLayer;
            if(writing&&!m->supports(m->current())){note="Reset unsupported controls first.";return;}
            go_on<worn::Offsets>("layer|"+lib::stamp(),"private layer fit","Checking fit preset...",
                [writing,plugins=h_.plugins(),lead=lead_,x,values=m->current()](auto& answer){
                    if(writing)worn::save_fit(plugins,lead,x,values);
                    else answer=worn::read_fit(plugins,lead,x);
                },[this,writing,x](auto& values){
                    auto* live=layer();
                    if(!live||!current_choice(x)){leave_layer();choice_=-1;vf_link_.clear();note="Layer changed. Select again.";return;}
                    if(writing)note="Preset saved. Keep this fit to wear it.";
                    else if(!live->supports(values))note="The saved controls are unavailable on this copy.";
                    else{change_layer(*live,values);note="Preset preview. Use Keep this fit or Back.";}
                },Way::Files);
        }
    }
