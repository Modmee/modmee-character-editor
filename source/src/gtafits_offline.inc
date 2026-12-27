// SPDX-License-Identifier: GPL-3.0-or-later
// Included inside gf. Only an outfit's public ID, title (including any creator credit),
// lead, date, item tags and each lead's choices survive. Never pictures, URLs or pages.
namespace offline {
constexpr size_t limit=48, maxBytes=1024*1024;
constexpr View heading="Modmee GTAFits reviews 1\n";
struct Review {
    Outfit outfit;
    uint32_t day=0; // UTC days since 1970
    // Empty: no choices recorded for this lead. Otherwise one resolved catalogue hash
    // per tag, zero for off. Indexes into the game's tables never go into the file.
    std::vector<uint32_t> picks[2];
};
struct Library {
    std::vector<Review> items;
    const Review* find(View id) const {
        for(const auto& r:items)if(r.outfit.id==id)return &r;
        return nullptr;
    }
};
bool same(const Outfit& a,const Outfit& b){
    return a.id==b.id && a.lead==b.lead && std::equal(a.tags.begin(),a.tags.end(),b.tags.begin(),b.tags.end(),
        [](const Tag& x,const Tag& y){return x.hash==y.hash && x.who==y.who && x.label==y.label;});
}
bool valid(const Outfit& o){
    auto text=[](const std::string& s){
        if(s.empty()||s.size()>256||s.find_first_of("<>")!=s.npos||s.find_first_not_of(" |")==s.npos)return false;
        // These are plain labels, never chip options. Preserve spacing and creator
        // separators while checking UTF-8, controls and direction marks.
        auto plain=s;
        for(auto& c:plain)if(c==' '||c=='|')c='_';
        return furrvi::shown(plain,256)==plain;
    };
    if(!digits(o.id)||!text(o.title)||o.lead<1||o.lead>3||o.tags.empty()||o.tags.size()>maxTags)return false;
    bool any=false;
    for(const auto& t:o.tags){
        if(t.who<0||t.who>3||!text(t.label))return false;
        any|=t.hash!=0;
    }
    return any;
}
std::string seal(std::string body){
    uint32_t check=2166136261u;
    for(unsigned char c:body)check=(check^c)*16777619u;
    return body+"end "+std::to_string(check)+"\n";
}
std::string encode(const Library& lib){
    std::string data(heading);
    for(const auto& r:lib.items){
        const auto& o=r.outfit;
        const int mask=(!r.picks[0].empty()?1:0)|(!r.picks[1].empty()?2:0);
        data+=o.id+"\t"+std::to_string(o.lead)+"\t"+std::to_string(r.day)+"\t"+std::to_string(o.tags.size())+"\t"+std::to_string(mask)+"\t"+o.title+"\n";
        for(size_t i=0;i<o.tags.size();++i){
            const auto& t=o.tags[i];
            data+=std::to_string(t.hash)+"\t"+std::to_string(t.who)+"\t";
            for(const auto& p:r.picks)if(!p.empty())data+=std::to_string(p.at(i))+"\t";
            data+=t.label+"\n";
        }
    }
    return seal(std::move(data));
}
bool decode(View data,Library& dest){
    if(data.size()>maxBytes||!data.starts_with(heading))return false;
    const auto original=data;
    data.remove_prefix(heading.size());
    auto take=[&](char sep)->View{
        auto n=data.find(sep);
        if(n==data.npos)return {};
        auto v=data.substr(0,n);data.remove_prefix(n+1);return v;
    };
    auto number=[&](auto& n){
        auto s=take('\t');
        if(s.empty()||s.size()>10)return false;
        const auto end=s.data()+s.size();
        const auto result=std::from_chars(s.data(),end,n);
        return result.ec==std::errc{}&&result.ptr==end;
    };
    Library lib;
    // Last representable display date is 9999-12-31.
    while(!data.starts_with("end ")){
        if(lib.items.size()>=limit)return false;
        Review r;
        auto& o=r.outfit;
        const auto id=take('\t');
        unsigned n=0,mask=0;
        if(!digits(id)||lib.find(id)||!number(o.lead)||o.lead<1||o.lead>3||!number(r.day)||r.day>2932896||
           !number(n)||!n||n>maxTags||!number(mask)||(mask&unsigned(o.lead))!=mask)return false;
        o.id=id;o.title=take('\n');
        for(unsigned i=0;i<n;++i){
            Tag t;
            if(!number(t.hash)||!number(t.who))return false;
            for(int j=0;j<2;++j)if(mask&(1u<<j)){
                uint32_t h=0;
                if(!number(h)||(h&&!t.hash))return false;
                r.picks[j].push_back(h);
            }
            t.label=take('\n');o.tags.push_back(std::move(t));
        }
        if(!valid(o))return false;
        lib.items.push_back(std::move(r));
    }
    // Require the exact canonical form, checksum and footer before publishing any row.
    if(encode(lib)!=original)return false;
    dest=std::move(lib);return true;
}
bool read(const std::filesystem::path& path,std::string& data){
    std::ifstream f(path,std::ios::binary|std::ios::ate);
    if(!f)return false;
    const auto n=f.tellg();
    if(n<0||n>std::streamoff(maxBytes))return false;
    data.resize(size_t(n));f.seekg(0);
    return f.read(data.data(),std::streamsize(n))&&f.peek()==EOF&&!f.bad();
}
bool current(const std::filesystem::path& path,std::string& data){
    std::error_code ec;
    if(!std::filesystem::exists(path,ec))return !ec;
    return read(path,data)&&!data.empty();
}

// The lane runs jobs in order even across Back, F5 close and a quick reopen. Only
// the worker touches Session. F5 takes immutable results after the release store.
struct Session {
    std::filesystem::path path,starPath;
    std::string bytes;
    std::shared_ptr<const Library> last;
};
struct JobResult {
    std::atomic<bool> done{false};
    std::shared_ptr<const Library> result;
    std::string error;
};
struct State {
    std::shared_ptr<Session> session;
    std::vector<std::shared_ptr<JobResult>> jobs;
    std::shared_ptr<const Library> saved;
    std::string error;
} state;
const Review* find(View id){return state.saved?state.saved->find(id):nullptr;}
enum class Op { Read, Visit, Choose, Remove };
struct Edit {
    Op op=Op::Read;
    Review review;
    int who=0;
};
// A star can change while a visit waits in the file lane. Only a full library
// needs this read. Use the worker's own copy, never the panel's cached stars.
size_t oldestUnstarred(const Session& s,JobResult& job){
    Stars pins;
    std::error_code ec;
    const bool exists=std::filesystem::exists(s.starPath,ec);
    if(ec||(exists&&!readStars(s.starPath,pins))){
        job.error="Could not read your starred outfits. modmee_gtafits_stars.txt stays as it is.";
        return limit;
    }
    const auto& items=s.last->items;
    for(size_t i=items.size();i>0;--i)if(!pins.has(starId(items[i-1].outfit.id)))return i-1;
    job.error="Offline outfits are full. Remove a copy first.";
    return limit;
}
void run(Session& s,JobResult& job,Edit& edit){
    constexpr auto damaged="Could not read offline outfits. The file was left untouched.";
    constexpr auto changed="Offline outfits changed on disk. Reopen GTAFits to reload.";
    constexpr auto failed="Could not save offline outfits. The last copy is unchanged.";
    std::string data;
    if(!current(s.path,data)){job.error=damaged;return;}
    if(edit.op==Op::Read){
        auto lib=std::make_shared<Library>();
        if(!data.empty()&&!decode(data,*lib)){job.error=damaged;return;}
        s.bytes=std::move(data);job.result=s.last=std::move(lib);return;
    }
    if(!s.last){job.error=damaged;return;}
    if(data!=s.bytes){job.error=changed;return;}
    auto lib=std::make_shared<Library>(*s.last);
    auto& rows=lib->items;
    size_t victim=limit;
    auto& r=edit.review;
    auto it=std::find_if(rows.begin(),rows.end(),[&](const Review& x){return x.outfit.id==r.outfit.id;});
    if(edit.op==Op::Visit){
        if(it!=rows.end()){
            if(same(it->outfit,r.outfit)){
                for(int j=0;j<2;++j)if(!it->picks[j].empty())r.picks[j]=it->picks[j];
            }
            rows.erase(it);
        }
        if(rows.size()>=limit){
            victim=oldestUnstarred(s,job);
            if(victim==limit)return;
            rows.erase(rows.begin()+victim);
        }
        rows.insert(rows.begin(),std::move(r));
    }else{
        if(it==rows.end()||!same(it->outfit,r.outfit)){job.error=changed;return;}
        if(edit.op==Op::Remove)rows.erase(it);
        else if(edit.who==1||edit.who==2)it->picks[edit.who-1]=std::move(r.picks[edit.who-1]);
        else return;
    }
    data=encode(*lib);
    if(data!=s.bytes&&!publish_file(s.path,true,
        [&](FILE* f){return fwrite(data.data(),1,data.size(),f)==data.size();},
        [&](const auto& tmp){
            Library check;std::string written,before;
            return read(tmp,written)&&written==data&&decode(written,check)&&
                (victim==limit||oldestUnstarred(s,job)==victim)&&current(s.path,before)&&before==s.bytes;
        })){if(job.error.empty())job.error=failed;return;}
    s.bytes=std::move(data);job.result=s.last=std::move(lib);
}
bool submit(Edit edit){
    auto job=std::make_shared<JobResult>();
    auto work=[s=state.session,job,edit=std::move(edit)]() mutable {
        try {run(*s,*job,edit);}catch(...){job->result.reset();}
        job->done.store(true,std::memory_order_release);
    };
#ifdef MODMEE_LOCAL_GARMENTS
    if(state.jobs.size()<16&&g_disk.give(std::move(work))){
        state.jobs.push_back(job);return true;
    }
#endif
    state.error="Offline storage is busy. Try again later.";return false;
}
void begin(){
    if(!state.jobs.empty())return;
    state.session=std::make_shared<Session>();
    state.session->path=g_dir/L"modmee_gtafits_reviews.txt";
    state.session->starPath=starsPath();
    state.saved.reset();state.error.clear();
    submit({});
}
bool poll(){
    bool updated=false;
    while(!state.jobs.empty()&&state.jobs.front()->done.load(std::memory_order_acquire)){
        const auto job=state.jobs.front();
        state.jobs.erase(state.jobs.begin());
        state.error=job->error;
        if(job->result){state.saved=job->result;updated=true;}
        else if(state.error.empty())state.error="Could not update offline outfits.";
    }
    return updated;
}
} // namespace offline

constexpr int kOffline=4, kBrowse=5;
constexpr int kOwned=1, kRemove=1; // Close to Outfits, Back after removal
void offlineCards(){
    ui.cards.clear();
    if(offline::state.saved)for(const auto& r:offline::state.saved->items)
        ui.cards.push_back({r.outfit.id,r.outfit.title,{},{}});
    ui.hits=matches(ui.cards,ui.query);
    ui.page=std::min(ui.page,ui.hits.empty()?0:int((ui.hits.size()-1)/pageSize));
    ++revision;
}
void matchReview(){
    match();ui.stale=false;
    const auto r=offline::find(ui.detail);
    if(!ui.lead||!r||!offline::same(r->outfit,ui.outfit))return;
    const auto& hashes=r->picks[ui.lead-1];
    if(hashes.empty()||hashes.size()!=ui.picks.size())return;
    // Resolve from scratch. A new cut or a name-only replacement never inherits
    // the previous selection. If formerly separate slots clash now, leave both off.
    for(size_t i=0;i<hashes.size();++i){
        auto& p=ui.picks[i];
        p.chosen=hashes[i]&&p.arg>=0&&!p.failed&&wd::PIECES[p.arg].h==hashes[i];
        if(hashes[i]&&!p.chosen)ui.stale=true;
    }
    for(size_t i=0;i<hashes.size();++i)if(hashes[i])
        for(size_t j=0;j<i;++j)if(hashes[j]&&clash(ui.picks[i].arg,ui.picks[j].arg)){
            ui.picks[i].chosen=ui.picks[j].chosen=false;
            ui.stale=true;
        }
}
void openCopy(const offline::Review& r){
    gtafits::cancel();ui.photoDue=0;ui.loading=false;
    ui.local=true;ui.confirm=false;ui.detail=r.outfit.id;ui.outfit=r.outfit;
    matchReview();
}
bool canReview(){
    return ui.lead&&ui.lead==lead()&&(ui.outfit.lead&ui.lead)&&indexed()&&ui.picks.size()==ui.outfit.tags.size();
}
void remember(offline::Op op){
    if(!offline::state.session)return;
    if(!offline::valid(ui.outfit)){
        offline::state.error="No complete item list for offline use.";return;
    }
    offline::Edit edit;
    edit.op=op;
    auto& r=edit.review;
    r.outfit=ui.outfit;
    if(op==offline::Op::Visit){
        r.day=uint32_t(std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now()).time_since_epoch().count());
    }
    if(canReview()){
        edit.who=ui.lead;
        for(const auto& p:ui.picks)r.picks[edit.who-1].push_back(p.chosen?wd::PIECES[p.arg].h:0);
    }else if(op==offline::Op::Choose)return;
    offline::submit(std::move(edit));
}
std::string lastSeen(const offline::Review& r){
    using namespace std::chrono;
    const year_month_day date{sys_days{days{int(r.day)}}};
    char stamp[24];
    std::snprintf(stamp,sizeof stamp,"%04d-%02u-%02u",int(date.year()),unsigned(date.month()),unsigned(date.day()));
    return std::string(r.outfit.lead==1?"Jason":r.outfit.lead==2?"Lucia":"Both leads")+"   /   "+stamp;
}
