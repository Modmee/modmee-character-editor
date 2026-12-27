// The same wardrobe, rows, real parser, file lane, publish, Try and Save as gtafits_page.py.
// jobs only records network requests. Site failure stays an error even with a good local copy.
void drain(){g_disk.wait();build();}
void boot(bool local=true){
    g_disk.wait();gf::close();offline::state={};stars={};starsRead=false;
    gtafits::jobs.clear();page_cc.page=P_WD-3;page_cc.open=true;
    PageRow r;r.act=Open;r.arg=local?2:0;gf::press(r,-1);build();
}
void unavailable(){
    gtafits::Result r;r.error="GTAFits unavailable. Check the connection or retry.";
    receive(std::move(r));build();
}
int offlinePage(){
    using namespace std;
    g_disk.wait();gf::close();
    g_dir/="offline";filesystem::create_directories(g_dir);
    const auto file=g_dir/"modmee_gtafits_reviews.txt";
    const auto pending=g_dir/"modmee_gtafits_reviews.txt.pending";
    const string legacy="Modmee GTAFits stars 1\n77\tOlder\t\nend\n";
    setFile(legacy);
    const auto a=one(0),b=one(0,1),pants=one(10);
    g_wear={};g_wd_seen=body();g_cc_who=g_who_played=g_subj.real_who=PERSCHAR_LUCIA;sex=1;
    // The Windows reader returns this exact error for a challenged list. On a
    // cold start, even an old star is not evidence of a downloaded review.
    boot(false);unavailable();drain();
    CHECK(ui.error=="GTAFits unavailable. Check the connection or retry."&&gtafits::jobs.size()==1);
    CHECK(says("No offline outfits yet. Try My Modmee outfits")&&find(Close,kOwned)<find(A_SEARCH)&&find(Refresh)>0);
    CHECK(click(Close,kOwned)&&page_cc.page==P_OUTFITS&&gtafits::jobs.size()==1);
    boot();drain();
    CHECK(ui.filter==kOffline&&gtafits::jobs.empty()&&says("Open an outfit online first")&&!filesystem::exists(file));
    CHECK(find(Paste)<0&&find(Refresh)<0&&find(Close,kOwned)>0);
    CHECK(click(Filter,kBrowse)&&ui.loading&&gtafits::jobs.size()==1);
    const string html="<section><h2>Latest Community Outfits</h2><ul><li><a href=\"/outfit/701\"><span>Night  | @Example</span></a></li></ul></section>";
    feed(gtafits::listing(html,0));CHECK(cards()==1&&star(Select,0)&&stars.has(701));
    const string keptStar=starFile();
    CHECK(keptStar.find("77\tOlder")!=string::npos&&click(Filter,0,kStarred)&&says("Online only"));
    CHECK(click(Select,0)&&ui.loading&&gtafits::jobs.back().id=="701");
    string detail="<link rel=\"canonical\" href=\"https://gtafits.com/outfit/701\"><h1>Night  | @Example</h1>"
                  "<section><h2>Related Styles &amp; Tags</h2><a href=\"/outfits/lucia\"></a></section>"
                  "4 tagged pieces<section><h2>Shop the Look</h2><tbody>";
    for(auto t:{tag(a),tag(b),tag(pants),gtafits::Tag{"Unavailable",0xdeadbeef}}){
        string name;
        for(char c:t.label)name+=c=='&'?"&amp;":string(1,c);
        detail+="<tr><td><img src=\"https://cdn.gtafits.com/gta6/items/icons-v1/"+hx(t.hash)+
                ".webp\"><a href=\"/items/p\">"+name+"</a></td></tr>";
    }
    detail+="</tbody></section>";
    auto parsed=gtafits::parse(detail,"701");
    CHECK(parsed.tags.size()==4&&parsed.title=="Night  | @Example");
    // A stalled disk must not hold up review, toggles or close. Let it go before checking.
    atomic<bool> release{false};
    CHECK(g_disk.give([&]{while(!release.load())this_thread::yield();}));
    page(parsed.id,parsed.title,parsed.lead,parsed.tags);
    bool worked=count()==1&&ui.picks[0].conflict&&ui.picks[1].conflict&&
        click(Toggle,0)&&click(Toggle,1)&&!ui.picks[0].chosen&&ui.picks[1].chosen&&
        !filesystem::exists(file)&&says("Updating offline outfits");
    gf::close();release.store(true);g_disk.wait();
    CHECK(worked&&filesystem::exists(file)&&starFile()==keptStar);
    const string good=bytes(file);
    CHECK(good.find("Night  | @Example")!=string::npos&&good.find("https")==string::npos&&good.find("<")==string::npos);
    CHECK(!filesystem::exists(pending));
    // Restart with no in-memory rows. A failed feed and a direct offline launch both work.
    boot(false);unavailable();drain();
    CHECK(ui.error=="GTAFits unavailable. Check the connection or retry."&&says(ui.error)&&find(Refresh)>0&&find(Close,kOwned)>0);
    CHECK(!says("No offline outfits yet")&&find(Filter,kOffline)<find(A_SEARCH)&&says("1 / 48"));
    CHECK(gtafits::jobs.size()==1&&click(Filter,kOffline)&&cards()==1);
    CHECK(says("Night  | @Example")&&v.rows[size_t(find(Select))].pic==97&&find(Paste)<0&&v.rows.size()<12);
    page_cc.search="EXAMPLE";build();CHECK(cards()==1&&click(Select,0));
    CHECK(ui.local&&says("Offline copy")&&says("ID unavailable")&&count()==2&&ui.picks[1].chosen&&ui.picks[2].chosen);
    CHECK(find(Refresh)>0&&find(Back,kRemove)>0&&find(Try)>0&&find(Save)>0);
    auto stale=v.rows[size_t(find(Try))];
    sex=2;g_cc_who=PERSCHAR_JASON;build();gf::press(stale,-1);
    CHECK(says("Wrong lead")&&find(Try)<0&&find(Save)<0&&g_wear.kinds.empty());
    sex=1;g_cc_who=PERSCHAR_LUCIA;build();
    CHECK(click(Try)&&contains(shown(),b.h)&&contains(shown(),pants.h)&&!contains(shown(),a.h));
    int own=saved();CHECK(own>0&&row("origin gtafits")&&files()==1);
    CHECK(click(Back,0)&&page_cc.search=="EXAMPLE"&&gtafits::jobs.size()==1);
    CHECK(click(Close,kOwned)&&!ui.open&&page_cc.page==P_OUTFITS);
    boot();drain();CHECK(click(Select)&&gtafits::jobs.empty()&&count()==2);
    CHECK(click(Refresh)&&gtafits::jobs.size()==1&&gtafits::jobs.back().id=="701"&&find(Try)<0);
    unavailable();
    CHECK(!ui.error.empty()&&ui.local&&count()==2&&find(Try)>0&&bytes(file)==good);
    CHECK(click(Refresh));page("701","Changed lead",1,{tag(a)});
    CHECK(!ui.error.empty()&&ui.local&&bytes(file)==good);
    CHECK(click(Refresh));page("701","Broken",2,{{"Missing",0}});
    CHECK(ui.local&&bytes(file)==good);
    CHECK(click(Refresh));page("701","Removed item",2,{{"Gone",0xdeadbeef}});
    CHECK(ui.local&&count()==2&&bytes(file)==good);
    CHECK(click(Refresh));page("701","New @Example",2,parsed.tags);drain();
    CHECK(!ui.local&&ui.error.empty()&&says("New @Example")&&count()==2&&ui.picks[1].chosen);
    const string updated=bytes(file);
    CHECK(updated!=good&&updated.find("New @Example")!=string::npos);
    boot(false);drain();unavailable();CHECK(click(Filter,0,kStarred)&&says("Available offline")&&says("Online only"));
    const auto before=gtafits::jobs.size();
    CHECK(click(Select,0)&&ui.local&&gtafits::jobs.size()==before&&says("New @Example"));
    CHECK(click(Back,0)&&click(Select,1)&&ui.loading);unavailable();
    CHECK(find(Try)<0&&!ui.local&&!ui.error.empty()&&starFile()==keptStar);
    // A stale resolution stays off even when a name matches. Conflicting choices stay off together.
    offline::Library lib;
    CHECK(offline::decode(updated,lib)&&lib.items.size()==1&&offline::encode(lib)==updated);
    lib.items[0].picks[1][1]=a.h;
    ofstream(file,ios::binary)<<offline::encode(lib);
    boot();drain();CHECK(click(Select)&&ui.stale&&!ui.picks[1].chosen&&count()==1);
    lib.items[0].picks[1][1]=b.h;lib.items[0].picks[1][0]=a.h;
    ofstream(file,ios::binary)<<offline::encode(lib);
    boot();drain();CHECK(click(Select)&&ui.stale&&!ui.picks[0].chosen&&!ui.picks[1].chosen&&count()==1);
    // Missing footer, damage even inside a label, overlong input, older/unknown format. No partial replacement.
    offline::Library intact;
    CHECK(offline::decode(updated,intact));
    for(size_t i=0;i<updated.size();++i)CHECK(!offline::decode(string_view(updated).substr(0,i),intact));
    string bodyText=updated.substr(0,updated.rfind("end "));
    for(string bad:{string(),legacy,updated+"x",updated.substr(0,updated.size()-1),string(offline::maxBytes+1,'x'),
                    string(updated).replace(0,1,"!"),string(updated).replace(updated.find("New"),3,"BAD"),
                    offline::seal(bodyText+bodyText.substr(offline::heading.size())),
                    offline::seal(string(bodyText).replace(bodyText.find("New"),3,"<x>")),
                    offline::seal(string(bodyText).replace(bodyText.find("New"),3,"\xc0\x80")),
                    offline::seal(string(bodyText).replace(bodyText.find("701\t2"),5,"701\t4"))}){
        CHECK(!offline::decode(bad,intact)&&offline::encode(intact)==updated);
        ofstream(file,ios::binary)<<bad;
        boot();drain();CHECK(cards()==0&&says("Could not read offline outfits")&&gtafits::jobs.empty());
        CHECK(click(Filter,kBrowse));feed({{"701","Night","",{}}});CHECK(click(Select));
        page("701","Valid",2,parsed.tags);drain();
        CHECK(bytes(file)==bad&&starFile()==keptStar);
    }
    ofstream(file,ios::binary)<<updated;ofstream(pending,ios::binary)<<"partial";
    boot();drain();CHECK(cards()==1&&click(Select)&&ui.picks[1].chosen);
    // External edit, publication failure, then a clean restart.
    ofstream(file,ios::binary)<<good;
    CHECK(click(Toggle,1));drain();CHECK(bytes(file)==good&&says("changed on disk"));
    boot();drain();CHECK(click(Select));
    locked=true;bool toggled=click(Toggle,1);drain();locked=false;
    CHECK(toggled&&says("Could not save offline outfits")&&bytes(file)==good&&!filesystem::exists(pending));
    boot();drain();CHECK(click(Select)&&ui.picks[1].chosen&&click(Back,kRemove)&&says("Confirm removal"));
    const auto confirm=v.rows[size_t(find(Back,kRemove))];CHECK(click(Back,0));gf::press(confirm,-1);drain();
    CHECK(cards()==1&&click(Select)&&click(Back,kRemove)&&click(Back,kRemove));drain();
    CHECK(cards()==0&&gtafits::jobs.empty()&&starFile()==keptStar&&files()==1);
    boot();drain();CHECK(cards()==0&&gtafits::jobs.empty());
    // Both leads see the same couple page. His explicit off must not erase her on.
    const wd::Piece* his=nullptr;
    for(const auto& p:wd::PIECES)if(p.cat<17&&p.name&&p.sex==1){
        auto t=tag({p.h,0},3);
        if(resolve(t,3,2).adapted&&resolve(t,3,1).arg>=0){his=&p;break;}
    }
    CHECK(his&&click(Filter,kBrowse));feed({{"888","Two","",{}}});CHECK(click(Select));
    page("888","Two",3,{tag({his->h,0},3)});drain();
    CHECK(!count()&&click(Toggle,0)&&count()==1);drain();
    sex=2;g_cc_who=g_who_played=g_subj.real_who=PERSCHAR_JASON;build();
    if(!count())CHECK(click(Toggle,0));
    CHECK(click(Toggle,0)&&!count());drain();
    boot();drain();CHECK(click(Select)&&!count()&&find(Try)<0);
    sex=1;g_cc_who=g_who_played=g_subj.real_who=PERSCHAR_LUCIA;build();
    CHECK(count()==1&&ui.picks[0].adapted&&gtafits::jobs.empty());
    // Bounded list, last page, search across pages. The oldest star stays, the oldest
    // unstarred visit goes, and no row can issue a thumbnail request.
    offline::Library many;
    for(size_t i=0;i<offline::limit;++i){
        auto r=intact.items[0];r.outfit.id=to_string(701+offline::limit-1-i);
        r.outfit.title="Look "+r.outfit.id;many.items.push_back(r);
    }
    // A visit can wait on disk while the player goes back and stars an older review.
    const string full=offline::encode(many);
    for(int change=0;change<3;++change){
        ofstream(file,ios::binary)<<full;
        boot(false);drain();
        feed({{"999","New","",{}},{"702","Look","",{}}});CHECK(click(Select,0));
        release.store(false);
        CHECK(g_disk.give([&]{while(!release.load())this_thread::yield();}));
        page("999","New",2,parsed.tags);
        bool back=click(Back,0);
        if(change<2)back=back&&star(Select,1)&&starred(Select,1)==(change==0);
        else setFile("damaged");
        release.store(true);drain();
        CHECK(back&&!filesystem::exists(pending));
        if(change==2)CHECK(says("Could not read your starred outfits")&&bytes(file)==full&&starFile()=="damaged");
        else{
            boot();drain();
            CHECK(offline::find("701")&&offline::find("999")&&bool(offline::find("702"))==(change==0)&&
                  bool(offline::find("703"))==(change==1));
        }
    }
    setFile(keptStar);
    ofstream(file,ios::binary)<<full;
    // A broken star list cannot tell us which review is safe to replace.
    const auto broken=keptStar.substr(0,keptStar.size()-4);
    setFile(broken);boot(false);drain();
    feed({{"999","New","",{}}});CHECK(click(Select));
    page("999","New",2,parsed.tags);drain();
    CHECK(bytes(file)==full&&offline::find("701")&&!offline::find("999"));
    CHECK(starFile()==broken&&says("Could not read your starred outfits")&&find(Try)>0);
    setFile(keptStar);
    boot();drain();CHECK(cards()==6&&says("Page 1 of 8")&&v.rows.size()<16);
    CHECK(click(Page,1)&&cards()==6&&ui.page==1&&gtafits::jobs.empty());
    page_cc.search="look 701";build();
    CHECK(cards()==1&&click(Select)&&ui.detail=="701"&&click(Back,0)&&cards()==1&&gtafits::jobs.empty());
    CHECK(click(Filter,kBrowse));feed({{"999","New","",{}}});CHECK(click(Select));
    page("999","New",2,parsed.tags);drain();
    CHECK(offline::state.saved->items.size()==offline::limit&&offline::find("701")&&!offline::find("702")&&offline::find("999"));
    CHECK(click(Back,0)&&click(Refresh));unavailable();
    CHECK(says("GTAFits unavailable")&&cards()==1&&says("Available offline"));
    const auto requests=gtafits::jobs.size();
    CHECK(click(Select)&&ui.local&&gtafits::jobs.size()==requests);
    CHECK(click(Back,0)&&says("GTAFits unavailable")&&click(Filter,kOffline)&&cards()==6);
    CHECK(starFile()==keptStar&&files()==1);
    puts("PASS offline visit, failed feed and refresh, restart, no requests, try, save, stale picks, corrupt files and removal");
    return 0;
}
