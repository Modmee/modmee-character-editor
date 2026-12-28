// Row labels may be translated. Use the channel IDs and action arguments.
int cc_focus_zone(const CcView& view) {
    using namespace body_camera;
    if (g_cc.sel<0 || g_cc.sel>=int(view.rows.size()) || g_pe.on || g_subj.cross || g_wear_cross) return -1;
    const auto& r=view.rows[g_cc.sel];
    if (r.rest) return -1;
    if(r.act==A_FS && r.arg>=0 && r.arg<FS_N){
        std::string_view k=FS_CTLS[r.arg].key;
        if(k.starts_with("eye_") || k=="iris_s" || k=="pupil_s")return EyeLine;
        if(k.starts_with("ear_"))return FaceSide;
        if(k.starts_with("nose_") || k.starts_with("cheek_"))return FaceDetail;
        if(k.starts_with("teeth_") || k.starts_with("jaw_") || k.starts_with("chin_") ||
           k.starts_with("lip_") || k.starts_with("mouth_"))return LowerFace;
        if(k=="throat" || k=="neck_w")return Neck;
        if(k=="occ")return Nape;
        return Face;
    }
    if(r.act==A_HC)return r.arg/16==2?Pelvis:Face;
    if (r.act==A_FINISH) {
        if(r.arg==finish::Waist)return Waist;
        if(r.arg<=finish::HipR)return Pelvis;
        if(r.arg<=finish::ThighR)return Thigh;
        if(r.arg<=finish::CalfR)return Calf;
        if(r.arg<=finish::ChestR || r.arg==finish::Tier)return Upper;
        if(r.arg==finish::Cellulite)return Thigh;
        return Whole;
    }
    if(r.act==A_CF){
        static constexpr int fit[]={Upper,Waist,Pelvis,Legs,Arms,Upper,Arms,Arms};
        return r.arg>=0 && r.arg<int(std::size(fit))?fit[r.arg]:Whole;
    }
    uint32_t id=0;
    if(r.act==body_lab::Target && r.arg>=0 && r.arg<int(std::size(modmee::shapes::channels))){
        const auto& axis=modmee::shapes::channels[r.arg];
        for(const auto& n:CC_NAMES)if(n.id==axis.more){
            const std::string_view group=n.group;
            if(group=="Arms and shoulders")return Arms;
            if(group=="Neck and head")return Neck;
            if(group=="Belly and waist")return Waist;
            if(group=="Chest")return Upper;
            if(group=="Back")return Rear;
            if(group=="Hips and butt")return std::string_view(axis.name).find("butt")!=std::string_view::npos?Rear:Pelvis;
            break;
        }
        id=axis.more;
    }else if(r.act==A_CTL && r.arg>=0 && r.arg<int(g_cc_ctls.size())) {
        const auto& c=g_cc_ctls[r.arg];
        id=c.id;
        if(c.sure && c.area>=0 && c.area<CC_NAREAS){
            static constexpr int regions[]={Neck,Arms,Arms,Upper,Waist,Pelvis,Legs,Feet};
            return regions[c.area];
        }
    } else if(r.act==A_PAIR && r.arg>=0 && r.arg<int(std::size(CC_PAIRS)))id=CC_PAIRS[r.arg].m;
    switch(id){
    case 0x798aa11fu: case 0x4c92b04au:return Calf;
    case 0x9e37dc2eu: case 0x525a6395u:return Thigh;
    default: break;
    }
    if(g_cc.page>=0 && g_cc.page<int(g_cc_groups.size())){
        const auto& g=g_cc_groups[g_cc.page];
        if(g=="Belly and waist")return Waist;
        if(g=="Hips and butt")return Pelvis;
        if(g=="Neck and head")return Neck;
        if(g=="Arms and shoulders")return Arms;
    }
    return -1;
}
