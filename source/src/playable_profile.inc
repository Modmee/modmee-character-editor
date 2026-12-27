// One explicit private slot per 64-bit model. Never store arbitrary base
// items or a handle. Load maps catalogue IDs and controls onto the *current*
// verified player. No Save, Undo, Close or Load publishes a world edit.
std::filesystem::path profile()
{
    char name[64];
    snprintf(name,sizeof name,"player_%016llx.txt",(unsigned long long)s.id.model);
    return g_dir / "modmee_playable" / name;
}
std::string encode(const Look& x)
{
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out.precision(9);
    out<<"ModmeePlayer1 "<<s.id.model<<' '<<x.size<<' '<<x.fx.wet;
    for (float v:x.fx.motion) out<<' '<<v;
    out<<' '<<x.body.size()<<' '<<x.clothes.size()<<'\n';
    for (auto [id,val]:x.body) out<<id<<' '<<val<<'\n';
    for (auto [k,h]:x.clothes) out<<k<<' '<<h<<'\n';
    return out.str();
}
bool read(const std::filesystem::path& path,Look& value)
{
    std::ifstream file(path,std::ios::binary);
    char buf[8193];
    file.read(buf,sizeof buf);
    if (!file.eof() || file.bad() || !file.gcount() || file.gcount()>=8193) return false;
    std::string bytes(buf,size_t(file.gcount()));
    std::istringstream in(bytes);
    in.imbue(std::locale::classic());
    std::string magic;
    uint64_t model=0;
    unsigned n=0,m=0;
    Look x;
    if (!(in>>magic>>model>>x.size>>x.fx.wet) || magic!="ModmeePlayer1" || model!=s.id.model) return false;
    for (auto& f:x.fx.motion) if (!(in>>f)) return false;
    if (!(in>>n>>m) || n>std::size(CC_NAMES) || m>WD_N) return false;
    while (n--) {
        uint32_t id; float val;
        if (!(in>>id>>val) || !x.body.emplace(id,val).second) return false;
    }
    while (m--) {
        int k; uint32_t h;
        if (!(in>>k>>h) || !x.clothes.emplace(k,h).second) return false;
    }
    if (!valid(x) || encode(x)!=bytes) return false;
    value=std::move(x);
    return true;
}
bool save()
{
    const auto path=profile();
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(),ec);
    if (ec || !valid(s.current)) return false;
    const auto data=encode(s.current);
    return publish_file(path,true,[&](FILE* f){return fwrite(data.data(),1,data.size(),f)==data.size();},
        [&](const auto& tmp){
            Look check;
            Items live;
            return read(tmp,check) && check==s.current && visible() && verified(live) && live==s.worn;
        });
}
