// SPDX-License-Identifier: GPL-3.0-or-later
// No filesystem access while playing or scrolling. Refresh explicitly on demand.
namespace shape_library {
using modmee::shapes::Shape;
struct Library {
    std::vector<Shape> entries;
    int strength=3;
    bool shown=false;
    uint32_t revision=0;
};
Library& active() {
    static Library library[2];
    return library[g_cc_who==PERSCHAR_JASON];
}
bool regular() {
    return (g_cc_who==PERSCHAR_LUCIA || g_cc_who==PERSCHAR_JASON) &&
        !g_pe.on && !g_subj.cross && !g_wear_cross && !g_bs_on;
}
void reload() {
    auto& lib=active();
    const bool male=g_cc_who==PERSCHAR_JASON;
    const auto folder=g_dir/L"modmee_shapes"/(male ? L"male" : L"female");
    std::error_code ec;
    std::vector<Shape> staged;
    int skipped=0,seen=0;
    std::filesystem::directory_iterator it(folder,ec),end;
    if (ec && ec!=std::errc::no_such_file_or_directory) {
        g_cc_note="Cannot read shape folder. Previous list kept.";
        return;
    }
    for (;it!=end;it.increment(ec)) {
        if (ec || seen>=256) break;
        if (it->path().extension()!=L".shape") continue;
        ++seen;
        if (!std::filesystem::is_regular_file(it->symlink_status(ec))) { ++skipped; continue; }
        std::ifstream input(it->path(),std::ios::binary|std::ios::ate);
        if (!input || input.tellg()<=0 || input.tellg()>8192) { ++skipped; continue; }
        std::string data(static_cast<size_t>(input.tellg()),'\0');
        input.seekg(0);
        Shape shape;
        if (input.read(data.data(),data.size()) && shape.read(data,male))
            staged.push_back(std::move(shape));
        else ++skipped;
    }
    if (ec && ec!=std::errc::no_such_file_or_directory) { g_cc_note="Shape refresh interrupted. Previous list kept."; return; }
    std::stable_sort(staged.begin(),staged.end(),[](auto& a,auto& b){return a.name<b.name;});
    lib.entries.swap(staged);
    lib.shown=true;
    ++lib.revision;
    g_cc_note=std::to_string(lib.entries.size())+" shapes loaded, "+std::to_string(skipped)+" skipped."+
        (it!=end ? " Showing the first 256 files." : "");
}
uint64_t stamp() {
    return (uint64_t(g_cc_who)<<32) | active().revision;
}
void rows(CcView& v) {
    if (!regular()) return;
    const auto& lib=active();
    cc_row(v,0,lib.shown ? "Refresh shape library" : "Load shape library",A_SHAPES_REFRESH,0,"Imported presets");
    if (!lib.shown) return;
    cc_row(v,0,"Hide shape library",A_SHAPES_HIDE);
    if (lib.entries.empty()) {
        cc_row(v,4,"Import a VICBBE JSON preset in Install Modmee, then refresh here.");
        return;
    }
    cc_row(v,7,"Blend from current shape\x1f" "25%|50%|75%|100%",A_SHAPES_BLEND,0,cc_flags(4,lib.strength));
    for (int i=0;i<int(lib.entries.size());++i) {
        const auto& entry=lib.entries[i];
        cc_row(v,0,entry.name,A_SHAPES_APPLY,i,std::to_string(entry.size())+" controls");
        v.rows.back().transaction=stamp();
    }
}
using Controls=std::unordered_set<uint32_t>;
// Listing a control or showing hidden rows for diagnosis does not make
// an import writable. do_shape can address only IDs on this copy.
Controls available(uintptr_t store) {
    Controls ids;
    if(store)for(auto& x:dofs_of(store))ids.insert(x.id);
    Controls result;
    for(auto& c:g_cc_ctls)
        if(!c.dead && !cc_hidden(c) && ids.count(c.id))result.insert(c.id);
    return result;
}
void apply(const Shape& preset,int step,const Controls& ids) {
    auto next=modmee::sculpt::mix(preset,25*step,g_cc_over,g_finish,
        [&](uint32_t id){return ids.count(id)!=0;},cc_base_of,CC_MIN_CTL,CC_MAX_CTL,true);
    if(next.changed){
        g_cc_undo_key=0;
        cc_mark(-83);
        g_cc_undo.back().what="shape "+preset.name;
        if(next.skin!=g_finish){g_finish=next.skin;g_cf_dirty=true;}
        if(next.over!=g_cc_over){
            modmee::sculpt::adopt(g_regions,g_cc_over,next.over);
            g_cc_over.swap(next.over);
            for(auto id:ids){
                auto a=next.over.find(id),b=g_cc_over.find(id);
                if(a==next.over.end()?b!=g_cc_over.end():b==g_cc_over.end() || a->second!=b->second)
                    cc_retry_slider(id);
            }
        }
        cc_touch();
    }
    g_cc_note=next.receipt()+
        (next.changed ? " Undo goes back." : "");
}
void press(const CcRow& row,int chip) {
    if (g_cc.page!=P_BODY || !regular() || g_cc.cmp) return;
    auto& lib=active();
    if (row.act==A_SHAPES_REFRESH) { reload(); return; }
    if (row.act==A_SHAPES_HIDE) { lib.shown=false; return; }
    if (row.act==A_SHAPES_BLEND) { lib.strength=chip<0 ? (lib.strength+1)%4 : std::min(chip,3); return; }
    if (row.act!=A_SHAPES_APPLY || !lib.shown || row.transaction!=stamp() || row.arg<0 || row.arg>=int(lib.entries.size())) return;
    const auto& preset=lib.entries[row.arg];
    if (!look_mix::regular() || !g_cc.loaded || g_su_surp.on || lc_unconfirmed() || fc_pending() ||
        full_pending(g_cc_who) || wd_copy_asking() || wd_awaiting_read() || g_wd_fitting.current() ||
        !cc_pose_target() || g_cc_busy || g_ccm.st || g_doll.mir || !wd_played_copy(g_doll) ||
        (g_doll.want_who && g_doll.want_who!=g_cc_who) ||
        (!preset.values.empty() && (!g_cfg.shape || !g_shape_ok))) {
        g_cc_note="Wait for the character preview to settle.";
        return;
    }
    const auto store=preset.values.empty()?0:store_of(g_subj.ptr);
    if(!preset.values.empty() && !store){g_cc_note="Wait for the character preview to settle.";return;}
    apply(preset,lib.strength+1,available(store));
}
}
