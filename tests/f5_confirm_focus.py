"""Drive the real worn-item UI with independent desired and observed states."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess

fixture = Path(__file__).with_name("page_scroll.py")
env = {"__file__": str(fixture)}
exec(fixture.read_text().split("with TemporaryDirectory() as tmp:")[0], env)
code = env["code"].split("// ---- F5 around it")[0] + r"""
struct Played : Host {
    std::vector<worn::Choice> items{{12,4,0,0,0,4,"Jacket"},{15,7,0,0,0,1,"Shirt"}};
    bool ready=true;
    uint32_t revision=9;
    uint64_t visit=1;
    uintptr_t copy=77;
    int requests=0,person=1;
    int lead()override{return person;}
    uint64_t identity()override{return visit;}
    std::vector<worn::Choice> outfit()override{return items;}
    bool outfit_ready(){return ready;}
    uint32_t outfit_revision(){return revision;}
    uintptr_t outfit_actor(){return copy;}
    std::vector<worn::Style> styles(const worn::Choice& x)override{
        if(x.item!=12)return {};
        if(x.fit==4)return {{912,6,"Open"}};
        return {{913,4,"Close jacket"}};
    }
    bool change_style(const worn::Choice& x,const worn::Style& y)override{
        assert(x.item==12&&x.fit==4&&y.state==6);++revision;++requests;ready=false;return true;
    }
};
int main(int,char** v){
    using namespace ui;
    for(int lead:{1,2})for(int mode=0;mode<9;++mode){
        Played h;h.person=lead;h.plugins_=v[1];Studio s(h);
        auto frames=[&](int n){while(n--){h.t+=.25;s.tick();}};
        auto has=[&](std::string text){
            bool ok=false;s.rows([&](const Row& r){if(r.text.find(text)!=std::string::npos)ok=true;});return ok;
        };
        auto expect=[&](bool ok,const char* what){
            if(!ok){++failed;printf("FAIL lead %d mode %d %s\n",lead,mode,what);}
        };
        frames(2);s.press(WornList,0);frames(3);s.press(ChooseWorn,0);
        assert(has("Open"));s.press(NativeStyle,912);
        expect(has("Pending")&&!has("Close jacket"),"request stays pending");
        s.press(NativeStyle,912);frames(3);
        expect(h.requests==1&&has("Pending"),"frozen controls while pending");
        if(mode==1||mode==2)s.press(Back,0);
        if(mode==3)++h.revision;
        if(mode==4)++h.copy;
        if(mode==5)++h.visit;
        if(mode==6)frames(60);
        h.ready=true;h.items[0].fit=6;
        if(mode==7)h.items[0]={99,4,0,0,0,4,"Other coat"};
        if(mode==8)h.items.push_back(h.items[0]);
        if(mode==2)s.press(ChooseWorn,1);
        std::swap(h.items[0],h.items[1]);
        frames(4);
        expect(!has("Pending"),"pending clears");
        if(mode==0){
            expect(has("Close jacket")&&has("00000006"),"confirmed readback refreshes same detail after reorder");
            h.items[1].fit=4;frames(3);
            expect(has("Open")&&has("00000004")&&!has("Close jacket"),"outside style refreshes without a click");
            h.items.pop_back();frames(3);
            expect(!has("Open")&&has("Shirt"),"removal returns to latest list");
        }else if(mode==1){
            expect(s.page==Page::Wearing&&has("Jacket")&&!has("Close jacket"),"Back stays on the updated list");
        }else if(mode==2){
            expect(has("00000007")&&!has("Close jacket"),"new focus wins");
        }else{
            expect(!has("Close jacket")&&!has("Style confirmed"),"stale or ambiguous request cannot regain focus");
            if(mode==7)expect(has("Other coat"),"new item wins");
        }
        expect(h.requests==1,"no automatic reapply");
    }
    printf("%s worn detail, Back, newer focus, replacement, reorder, revision, actor, visit, timeout and duplicate, %d failures\n",
        failed?"FAIL":"PASS",failed);return !!failed;
}
"""
with TemporaryDirectory() as folder:
    exe = Path(folder)/"focus"
    src = env["src"]
    subprocess.run(["clang++", "-std=c++20", "-DMGS_TEST_PINS", "-I", src, "-I", src/"garment_studio",
                    "-x", "c++", "-", "-o", exe], input=code, text=True, check=True)
    raise SystemExit(subprocess.run([exe, folder], cwd=folder).returncode)
