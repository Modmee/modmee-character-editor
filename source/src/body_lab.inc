// SPDX-License-Identifier: GPL-3.0-or-later
// Audition only on the current editor copy. The profile, wardrobe, save lane
// and undo history continue to see the committed body until Keep.
namespace body_lab {
namespace sculpt=modmee::sculpt;
enum Action { Browse=19361, Camera, Enter, Return, Cycle, Blend, Compare, Keep, SaveLook, Cancel, Expand, Target };
struct Owner {
    uint32_t who=0,load=0;
    double visit=0;
    uintptr_t copy=0,player=0;
    vise::NativeHandle standin{},lead{};
    void capture(){
        who=g_cc_who;load=g_load_over_gen;visit=g_subj.since;
        copy=g_subj.ptr;player=real_player_ptr();
        standin=g_doll.h;lead=real_player_ped();
    }
    bool same()const{
        return who && g_cc.open && who==g_cc_who && who==g_who_played && load==g_load_over_gen &&
            !g_load_now && !g_load_screen && !g_game_cut && shape_library::regular() && !g_npc_browse &&
            g_subj.on && g_subj.who==who && g_subj.real_who==who && g_doll.who==who && visit==g_subj.since && copy==g_subj.ptr && copy==g_doll.ptr &&
            same_h(standin,g_doll.h) && same_h(lead,real_player_ped()) && player==real_player_ptr();
    }
};
bool inventoryPending(){return wd_copy_asking() || wd_awaiting_read();}
bool ready(bool allowPending=false){
    return look_mix::regular() && !g_cc.cmp && g_cc.loaded && !g_cc_busy && !g_ccm.st &&
        !g_su_surp.on && !lc_unconfirmed() && !fc_pending() && !full_pending(g_cc_who) &&
        !g_wd_fitting.current() && (allowPending || !inventoryPending()) &&
        wd_played_copy(g_doll) && !g_doll.mir && (!g_doll.want_who || g_doll.want_who==g_cc_who) &&
        cc_pose_target() && real_player_ped().valid();
}
struct Back {
    Owner owner;
    int kind=0;
    std::string search;
    body_camera::Frame view{};
    bool manual=false,behind=false,returning=false;
} back;
bool fromClothes(){return back.owner.who!=0 && !back.returning;}
void wardrobe(){
    if(!fromClothes())return;
    if(!back.owner.same()){back={};return;}
    // The row list can change during a visit (for example, an index warning
    // appears). Resolve by action after rebuilding, never by the old index.
    back.returning=true;
    g_cc.page=P_WD-3;
    g_cc.sel=0;
    ++g_cc.top;
}
bool restoreClothes(){
    if(!back.returning)return false;
    auto saved=std::exchange(back,Back{});
    if(g_cc.page!=P_WD-3 || !saved.owner.same())return false;
    g_wd_sel[3]=saved.kind;
    g_cc.search=std::move(saved.search);
    if(saved.manual){
        g_ccam.focus.restore(saved.view);
        g_ccam_behind=saved.behind;
    }else g_ccam.focus.follow();
    return true;
}
struct Draft {
    Owner owner;
    int index=0,amount=100,row=0;
    bool before=false,expanded=false,custom=false,waiting=false;
    uint32_t wardrobe=0;
    uint64_t fields=0;
    std::vector<sculpt::Shape> original;
    uint32_t library=0;
    uint64_t session=0;
    std::vector<sculpt::Shape> list;
    std::unordered_set<uint32_t> present;
    sculpt::Result output;
    std::vector<std::pair<uint32_t,float>> base;
    sculpt::Map start;
    finish::Settings skin,display;
} draft;
uint64_t revision=0;
bool active(){return draft.owner.who!=0;}
void hide(){
    g_body_display={};
    g_cf_dirty=true;
}
void leave(bool focus){
    hide();
    if(focus){g_cc.sel=draft.row;++g_cc.top;}
    draft={};
    ++revision;
    look_mix::drain=true; // common input handoff, held keys cannot reach the next page
}
void sync(){
    if(back.owner.who && (!back.owner.same() || (back.returning ? g_cc.page!=P_WD-3 :
        g_cc.page<0 && g_cc.page!=P_BODY && g_cc.page!=P_FACE && g_cc.page!=P_EXTRA)))back={};
    if(!active())return;
    if(g_cc.page!=P_BODY || !draft.owner.same() || draft.wardrobe!=g_wd_gen || !ready(true) || !g_cfg.shape || !g_shape_ok || draft.library!=shape_library::active().revision ||
       draft.start!=g_cc_over || draft.skin!=g_finish || draft.base!=*g_shape_base){
        leave(false);
        g_cc_note="Preview ended. Your body was kept.";
    }else if(draft.waiting!=inventoryPending()){
        // A pending read of the same wardrobe is transient. Do not drop a
        // blend or accept an old click on Keep during the handoff.
        draft.waiting=inventoryPending();
        draft.fields=draft.session=++revision;
        g_cc_note=draft.waiting?"Wait for the character preview to settle.":"";
    }
}
bool showing(){
    return active() && !draft.before && g_cc.page==P_BODY && g_subj.tick &&
        draft.owner.same() && !g_cc.cmp && !g_doll.veiled && !g_doll.model &&
        g_doll.st==CcDoll::On && g_doll.want && g_subj.ptr==cc_pose_target();
}
template<class Fn> void render(Fn fn){
    finish::Scope use(showing()?&draft.display:nullptr);
    fn();
}
void update(){
    auto& d=draft;
    ++revision;
    hide();
    if(!active() || d.before)return;
    d.output=sculpt::mix(d.list.at(d.index),d.amount,d.start,d.skin,
        [&](uint32_t id){return d.present.count(id)!=0;},cc_base_of,CC_MIN_CTL,CC_MAX_CTL);
    d.display=d.output.skin;
    // Skin Auto follows staged muscle and fat immediately. Do not change the
    // saved tier or the committed body's normal sampling interval.
    if(d.display.v[finish::Tier]==finish::Auto){
        auto delta=[&](uint32_t id){
            const auto it=d.output.over.find(id);
            return it==d.output.over.end()?0.f:it->second-cc_base_of(id);
        };
        int muscles=0,fats=0;
        float muscle=0,fat=0;
        for(auto id:CC_MUSCLE)if(d.present.count(id)){muscle+=delta(id);++muscles;}
        for(auto& p:CC_PAIRS)if(p.fat && (d.present.count(p.m) || d.present.count(p.l))){
            fat+=(d.present.count(p.m)?delta(p.m):0.f)-(d.present.count(p.l)?delta(p.l):0.f);
            ++fats;
        }
        d.display.v[finish::Tier]=d.display.resolved(d.owner.who==PERSCHAR_JASON,
            muscle/std::max(muscles,1),fat/std::max(fats,1));
    }
    g_body_display={d.owner.copy,d.owner.who,d.owner.visit,&d.output.over};
}
void keep(bool save){
    sync();
    if(!active())return;
    auto& d=draft;
    if(d.waiting){g_cc_note="Wait for the character preview to settle.";return;}
    if(!d.before && !d.output.changed && !d.output.issues.empty()){
        g_cc_note=d.output.receipt();return;
    }
    if(d.before || !d.output.changed){
        g_cc_note="Choose a different preview first.";
        return;
    }
    // Refuse a commit if a body channel went away after opening the list.
    const auto store=store_of(d.owner.copy);
    if(!store){leave(true);g_cc_note="Preview ended. Your body was kept.";return;}
    const auto now=shape_library::available(store);
    auto changed=[&](uint32_t id){
        auto a=d.start.find(id),b=d.output.over.find(id);
        return a==d.start.end()?b!=d.output.over.end():b==d.output.over.end() || a->second!=b->second;
    };
    // A half which appeared since opening would change the interpretation
    // of a signed edit, even when its own override was left untouched.
    for(auto& item:d.list[d.index].values){
        const auto m=item.channel->more,l=item.channel->less;
        if(l && (changed(m) || changed(l)) &&
           (now.count(m)!=d.present.count(m) || now.count(l)!=d.present.count(l))){
            leave(true);g_cc_note="Preview ended. Your body was kept.";return;
        }
    }
    for(auto id:d.present)if(changed(id) && !now.count(id)){
        leave(true);g_cc_note="Preview ended. Your body was kept.";return;
    }
    g_cc_undo_key=0;
    cc_mark(-188);
    g_cc_undo.back().what="shape "+d.list[d.index].name;
    g_finish=d.output.skin;
    g_cc_over=d.output.over;
    if(d.start!=g_cc_over){
        modmee::sculpt::adopt(g_regions,d.start,g_cc_over);
        for(auto id:d.present)if(changed(id))cc_retry_slider(id);
    }
    cc_touch();
    const bool partial=d.output.skipped!=0;
    const auto receipt=d.output.receipt();
    const bool limited=d.output.limited!=0;
    leave(true);
    g_cc_note=partial?"Shape kept. Some controls were unavailable. Undo goes back.":"Shape kept. Undo goes back.";
    if(limited || partial)g_cc_note=receipt+" Undo goes back.";
    if(save){
        cc_slot_new();
        if(partial || limited)g_cc_note+=" "+receipt;
    }
}
void entry(CcView& v){
    if(!shape_library::regular() || g_npc_browse)return;
    auto action=[&](int id,const char* label){
        cc_row(v,0,label,id);
        v.rows.back().transaction=g_cc_who;
    };
    if(g_cc.page==P_WD-3){action(Enter,"Edit body");return;}
    if(fromClothes())action(Return,"Back to clothes");
    action(Browse,"Try body shapes");
    action(Browse,"Sculpt current body");
    v.rows.back().arg=1;
    cc_row(v,7,"Framing\x1f" "Follow|Manual",Camera,0,cc_flags(2,int(g_ccam.focus.manual)));
    v.rows.back().transaction=g_cc_who;
}
void open(const CcRow& r,int chip){
    if(r.transaction!=g_cc_who || !shape_library::regular() || g_npc_browse || active() || g_cc.cmp)return;
    if(r.act==Return && g_cc.page==P_BODY){wardrobe();return;}
    if(r.act==Camera && g_cc.page==P_BODY){
        if(chip<0 ? g_ccam.focus.manual : chip==0)g_ccam.focus.follow();
        else g_ccam.focus.stop();
        return;
    }
    if(r.act==Enter && g_cc.page==P_WD-3){
        if(su_tryon_on())su_prev_back("body editor");
        if(!ready()){
            g_cc_note="Wait for the character preview to settle.";return;
        }
        back.owner.capture();
        back.kind=g_wd_sel[3];back.search=g_cc.search;
        back.manual=g_ccam.focus.manual;back.view=g_ccam.focus.read(g_ccam);back.behind=g_ccam_behind;
        g_cc.page=P_BODY;g_cc.sel=0;++g_cc.top;
        return;
    }
    if(r.act!=Browse || g_cc.page!=P_BODY)return;
    if(!ready() || !g_cfg.shape || !g_shape_ok || g_shape_base->empty()){
        g_cc_note="Wait for the character preview to settle.";return;
    }
    const auto store=store_of(g_subj.ptr);
    if(!store){g_cc_note="Wait for the character preview to settle.";return;}
    Draft d;
    d.present=shape_library::available(store);
    if(d.present.empty()){g_cc_note="Wait for the character preview to settle.";return;}
    d.owner.capture();d.row=g_cc.sel;
    d.base=*g_shape_base;d.start=g_cc_over;d.skin=g_finish;
    d.wardrobe=g_wd_gen;
    d.custom=d.expanded=r.arg==1;
    if(d.custom)d.list.emplace_back().name="Current body";
    else d.list=sculpt::starters(g_cc_who==PERSCHAR_JASON);
    const auto& lib=shape_library::active();
    d.library=lib.revision;
    if(!d.custom && lib.shown)d.list.insert(d.list.end(),lib.entries.begin(),lib.entries.end());
    d.original=d.list;
    d.fields=d.session=++revision;
    draft=std::move(d);
    g_cc.sel=draft.custom?2:1;++g_cc.top;g_cc_note.clear();
    update();
}
const char* label(const sculpt::Channel& ch){
    if(const auto* pair=cc_pair_of(ch.more))return pair->label;
    for(auto& n:CC_NAMES)if(n.id==ch.more)return n.label;
    return ch.name;
}
std::string number(float x){
    char buf[32];
    snprintf(buf,sizeof buf,"%+.2f",x);
    return buf;
}
auto findValue(auto& shape,const sculpt::Channel& ch){
    return std::find_if(shape.values.begin(),shape.values.end(),[&](auto& x){return x.channel==&ch;});
}
struct Field {
    sculpt::Axis axis;
    float target=0,original=0;
    bool edited=false;
};
Field field(const sculpt::Channel& ch){
    auto& d=draft;
    Field f;
    f.axis=sculpt::axis(ch,d.start,[&](uint32_t id){return d.present.count(id)!=0;},
        cc_base_of,CC_MIN_CTL,CC_MAX_CTL);
    const auto& now=d.list[d.index];
    const auto& was=d.original[d.index];
    auto a=findValue(now,ch),b=findValue(was,ch);
    f.target=a==now.values.end()?f.axis.current():a->value;
    f.original=b==was.values.end()?f.axis.current():b->value;
    f.edited=(a==now.values.end())!=(b==was.values.end()) || f.target!=f.original;
    return f;
}
void targets(CcView& v){
    const bool male=draft.owner.who==PERSCHAR_JASON;
    cc_row(v,4,"Set targets before blending. Enter / A restores one target. Y compares.");
    for(const auto& ch:sculpt::channels){
        if(male && !ch.male)continue;
        const auto f=field(ch);
        const auto& a=f.axis;
        if(!a.valid || a.lo==a.hi){
            cc_row(v,4,std::string(label(ch))+" - unavailable");
            continue;
        }
        auto bound=[&](float x){return std::clamp(x,a.lo,a.hi);};
        // An unsupported imported sign is still a skipped request until
        // explicitly replaced. Never display it as a successful zero.
        auto value=!a.accepts(f.target)?"Skipped":number(bound(f.target));
        if(a.accepts(f.target) && std::fabs(f.target-bound(f.target))>.000001f)value+=" *";
        if(a.lo==0)value+=" (+)";
        if(a.hi==0)value+=" (-)";
        cc_row_slider(v,label(ch),value,bound(f.target),a.lo,a.hi,bound(f.original),f.edited,
                      Target,int(&ch-sculpt::channels));
    }
}
void change(const CcRow& r,bool reset,int delta,float fraction=-1){
    auto& d=draft;
    if(!active() || !d.expanded || d.waiting || r.transaction!=d.fields ||
       r.arg<0 || r.arg>=int(std::size(sculpt::channels)) || !std::isfinite(fraction))return;
    const auto& ch=sculpt::channels[r.arg];
    if(d.owner.who==PERSCHAR_JASON && !ch.male)return;
    const auto f=field(ch);
    const auto& a=f.axis;
    if(!a.valid || a.lo==a.hi)return;
    auto& shape=d.list[d.index];
    auto it=findValue(shape,ch);
    const auto& was=d.original[d.index];
    auto orig=findValue(was,ch);
    if(reset){
        if(!f.edited)return;
        if(orig==was.values.end())shape.values.erase(it);
        else *it=*orig;
    }else{
        float x=std::clamp(f.target,a.lo,a.hi);
        if(fraction>=0)x=fraction==0?a.lo:fraction>=1?a.hi:
            std::round((a.lo+fraction*(a.hi-a.lo))*100.f)/100.f;
        else{
            if((delta<0 && x<=a.lo) || (delta>0 && x>=a.hi)){
                g_cc_note="Unavailable";return;
            }
            x=std::round((x+delta*.05f)*100.f)/100.f;
        }
        x=std::clamp(x,a.lo,a.hi);
        if(it==shape.values.end()){
            if(x==f.target)return;
            shape.values.push_back({&ch,x});
        }else it->value=x;
    }
    d.before=false;g_cc_note.clear();update();
}
void rows(CcView& v){
    const auto& d=draft;
    const auto count=int(d.list.size());
    cc_row(v,2,d.custom?"Sculpt current body":d.index<int(std::size(sculpt::lucia))?"Starter shapes":"Imported presets");
    if(d.custom)cc_row(v,4,"Only the targets you edit will change.");
    else cc_row_slider(v,d.list[d.index].name,std::to_string(d.index+1)+" / "+std::to_string(count),
                  float(d.index),0,float(count-1),0,false,Cycle,0);
    cc_row_slider(v,"Blend",std::to_string(d.amount)+"%",float(d.amount),0,100,100,d.amount!=100,Blend,0);
    cc_row(v,7,"Compare shape\x1f" "Before|After",Compare,0,cc_flags(2,!d.before));
    cc_row(v,0,"Keep shape",Keep);
    cc_row(v,0,"Keep and save new look",SaveLook);
    cc_row(v,0,"Cancel",Cancel);
    cc_row(v,0,d.expanded?"Hide targets":"Fine-tune shape",Expand,0,std::to_string(d.output.changed)+" changed");
    if(d.expanded)targets(v); // keep field indices stable while a drag clears a warning
    for(const auto& issue:d.output.issues){
        std::string line=issue.skipped?"Skipped ":"Limited ";
        line+=label(*issue.request.channel);
        line+=" "+number(issue.request.value);
        if(!issue.skipped)line+=" to "+number(issue.limit);
        cc_row(v,4,line);
    }
    if(!d.expanded)cc_row(v,4,"Left / Right cycles shapes. Each blend starts from your current body.");
    for(auto& r:v.rows)r.transaction=r.act==Target?d.fields:r.kind==1?d.session:revision;
}
void adjust(int act,int delta,float fraction=-1){
    const bool cycle=act==Cycle;
    auto& x=cycle?draft.index:draft.amount;
    const int maxValue=cycle?int(draft.list.size())-1:100;
    const int next=fraction>=0 ? int(std::round(std::clamp(fraction,0.f,1.f)*maxValue)) :
        cycle ? (x+delta+maxValue+1)%(maxValue+1) : std::clamp(x+delta*5,0,100);
    if(next!=x || draft.before){
        if(cycle && next!=x)draft.fields=++revision;
        x=next;draft.before=false;g_cc_note.clear();update();
    }
}
void press(const CcRow& r,int chip){
    if(!active())return;
    if(r.act==Target){change(r,true,0);return;}
    if(r.transaction!=(r.kind==1?draft.session:revision))return;
    if(r.act==Cancel)leave(true);
    else if(draft.waiting){g_cc_note="Wait for the character preview to settle.";return;}
    else if(r.act==Expand){draft.expanded=!draft.expanded;draft.fields=++revision;}
    else if(r.act==Keep || r.act==SaveLook)keep(r.act==SaveLook);
    else if(r.act==Compare){draft.before=chip<0?!draft.before:chip==0;g_cc_note.clear();update();}
    else if(r.act==Cycle || r.act==Blend)adjust(r.act,1);
}
void input(const CcView& v,const std::vector<CcEv>& events,const CcPadHit& pad,bool front,
           bool up,bool down,bool left,bool right,bool enter,bool escape){
    sync();
    if(!front || !active())return;
    if(escape || pad.b){leave(true);return;}
    if(pad.y && !draft.waiting){
        draft.before=!draft.before;g_cc_note=draft.before?"Before":"After";update();return;
    }
    if(pad.r3){
        constexpr int views[]={1,3,0,4,2};
        cc_cam_choose(g_ccam.view<0 || g_ccam.view>4?0:views[g_ccam.view]);
    }
    if(pad.turn)cc_cam_turn(-pad.turn*140.f,0);
    if(pad.zoom)cc_cam_zoom(pad.zoom*5.f);
    for(auto& e:events){
        if(!e.matches_row(v))continue;
        switch(e.type){
        case editor_input::Back:leave(true);return;
        case editor_input::Tab:leave(false);g_cc.page=cc_page_of(e.a);g_cc.sel=0;return;
        case editor_input::Camera:cc_cam_choose(e.a);break;
        case editor_input::Rotate:cc_cam_turn(-180.f*e.f,0);break;
        case editor_input::Tilt:cc_cam_turn(0,90.f*e.f);break;
        case editor_input::Zoom:cc_cam_zoom(e.f);break;
        case editor_input::Select:if(v.rows[e.a].act)g_cc.sel=e.a;break;
        case editor_input::Press:
            if(std::isfinite(e.f) && e.f>=-1 && e.f<=1){g_cc.sel=e.a;press(v.rows[e.a],int(e.f));}
            return;
        case editor_input::Slider:case editor_input::Reset:{
            auto& r=v.rows[e.a];
            if(draft.waiting || !std::isfinite(e.f))return;
            if(r.act==Target){
                if(r.transaction!=draft.fields)return;
                g_cc.sel=e.a;change(r,e.type==editor_input::Reset,0,std::clamp(e.f,0.f,1.f));
                break;
            }
            if((r.act!=Cycle && r.act!=Blend) || r.transaction!=draft.session)return;
            g_cc.sel=e.a;adjust(r.act,0,e.type==editor_input::Reset?r.base:std::clamp(e.f,0.f,1.f));
            break;
        }}
    }
    if(!active())return;
    const int count=int(v.rows.size());
    if(!count || g_cc.sel<0 || g_cc.sel>=count)return;
    if(up||down||pad.up||pad.dn){
        const int step=up||pad.up?-1:1;
        for(int n=0;n<count;++n){
            g_cc.sel=(g_cc.sel+step+count)%count;
            if(v.rows[g_cc.sel].act)break;
        }
        return;
    }
    auto& r=v.rows[g_cc.sel];
    if(enter || pad.a)press(r,-1);
    else if(!draft.waiting && (left||right||pad.lf||pad.rt)){
        const int delta=left||pad.lf?-1:1;
        if(r.act==Target)change(r,false,delta);
        else if(r.act==Compare)press(r,delta<0?0:1);
        else if(r.act==Cycle || r.act==Blend)adjust(r.act,delta);
    }
}
} // namespace body_lab
