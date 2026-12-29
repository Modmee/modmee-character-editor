"""Fit-only entries cannot trigger edits, a build, a mode change or an equip."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess

fixture = Path(__file__).with_name('page_scroll.py')
env = {'__file__': str(fixture)}
exec(fixture.read_text().split('with TemporaryDirectory() as tmp:')[0], env)
src = env['src']
host = (src / 'garment_studio.inc').read_text().split('bool equip(const mgs::lib::Entry& e, std::string& why) override')[1]
veto = host[:host.index('if (!e.has_kit())')]
code = env['code'].split('// ---- F5 around it')[0] + r"""
struct Probe : Host {
    int writes=0, person=1;
    int lead() override { return person; }
    int clothing_mode() override { return 0; }
    bool use_layered(std::string&) override { ++writes;return true; }
    bool start(const std::vector<std::string>&,std::string&) override { ++writes;return true; }
    bool equip(const lib::Entry& e,std::string& why) override
""" + veto + r"""
        ++writes;return true;
    }
};
int main(int,char** v){
    using namespace ui;
    for(int lead:{1,2})for(int mode:{0,1}){
        Probe h; h.person=lead;h.plugins_=v[1];Studio s(h);
        h.t+=.25;s.tick();
        lib::Entry e{};e.ok=true;e.sex=lead;e.id="item";e.kind=Kind::Bag;
        e.source_sha256=std::string(64,'a');
        assert(!worn::private_fit(e));
        if(mode)e.kit_name="sb123456789012";
        else e.source_name=e.source_sha256+".fit-only";
        assert(worn::private_fit(e));
        std::string why;
        assert(!h.equip(e,why)&&!why.empty());
        for(auto act:{Wear,LayeredWear,WearNow,Edit,Build}){
            s.saved={e};s.wear_now=e.id;s.note.clear();
            s.press(act,0);
            assert(s.note.find("no approved source")!=std::string::npos);
            assert(s.run==Run::None&&!h.writes);
        }
        e.source_name.clear();e.kit_name.clear();
        s.saved={e};s.wear_now="different";s.press(WearNow,0);
        assert(!h.writes);
        assert(h.equip(e,why)&&h.writes==1);
    }
    puts("PASS both leads, two fit-only markers, five UI actions, stale Wear now and host veto");
}
"""
with TemporaryDirectory() as folder:
    exe = Path(folder)/'preflight'
    subprocess.run(['clang++', '-std=c++20', '-DMGS_TEST_PINS', '-I', src, '-I', src/'garment_studio',
                    '-x', 'c++', '-', '-o', exe], input=code, text=True, check=True)
    subprocess.run([exe, folder], cwd=folder, check=True)
