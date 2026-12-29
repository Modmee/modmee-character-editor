"""Run the F5 row builder, scrolling, press, slide and Back on the two worn fit pages."""
import tempfile,subprocess as sp,os
from pathlib import Path
test=Path(__file__).resolve().with_name("page_scroll.py")
env={"__file__":str(test)}
exec(test.read_text().split("with TemporaryDirectory() as tmp:")[0],env)
src,cut,inc,creator=(env[k] for k in ['src','cut','inc','creator'])
code=env['code'].split('    for (const float scale : {1.f, 2.f / 3.f, 2.f})')[0]
code=code.replace("int main(int, char** v)", "int fixture(int, char** v)")
code=code.replace('bool open = false, direct = false;','bool open=false,direct=false,local=false,account=false,busy=false,tokenPage=false,choose=false; int slot=-1,selected=-1;')
code=code.replace('f.idx = {0, 1, 2}', 'f.pos[0]={.2f,0,0};f.idx = {0, 1, 2}')
code=code.replace('    double t = 0;',r'''
    int requests=0;
    std::vector<worn::Style> styles(const worn::Choice&)override{return {{912,6,"Open"}};}
    bool change_style(const worn::Choice& x,const worn::Style& y)override{
        assert(x.item==12&&x.fit==4&&y.state==6&&y.arg==912);++requests;return true;
    }
    worn::Mirror m;
    std::vector<worn::Choice> outfit() override{return {{15,7,0,0,0,1,"Shirt"},{12,4,0,0,0,4,"Jacket"}};}
    worn::Mirror* mirror(const worn::Choice&) override{return &m;}
    void cancel_layer(uint64_t) override{m.preview.reset();}
    double t = 0;''')
pos=code.index("int fixture(")
code=code[:pos]+cut(inc,"bool gs_slide(const CcRow& r, bool have_frac",'\n}\n',True)+'''
namespace gstudio::browser{constexpr int rev=1,Back=-1;void stopJob(){abort();}}
'''+cut(inc,"bool gs_models_back(){",'\n}\n',True)+code[pos:]
code+=r"""
    h.m.key.item=12;h.m.key.fit=4;h.m.key.kind=4;h.m.serial=10;
    h.m.axes.push_back({45,"Chest","Torso",.67f,.67f});
    for(float scale:{1.f,2.f/3.f,2.f}){
        g_ccw.s=scale;L={cc_px(250),cc_px(926)};
        gstudio::g_open=false;g_cc.sel=0;++g_cc.top;frame();frame();
        auto go=[&](int act,int arg=0){
            int target=find(act,arg);assert(target>=0);
            for(int i=0;i<100&&g_cc.sel!=target;++i){
                const auto& now=shown;
                const int n=int(now.rows.size());
                const bool dn=target>g_cc.sel;
                @words@
                @move@
                frame();
            }
            assert(g_cc.sel==target&&full(target));
        };
        auto hit=[&](int act,int arg=0){go(act,arg);click(act,arg);};
        auto change=[&](int arg,bool mouse=false){
            go(ui::Slider,arg);auto r=shown.rows[g_cc.sel];
            assert(gs_slide(r,mouse,.85f,1,false));frame();
            assert(shown.rows[find(ui::Slider,arg)].value!=r.value);
        };
        hit(ui::WornList);hit(ui::ChooseWorn,1);hit(ui::FitLayer,1);
        change(300);change(300,true);
        hit(ui::UndoLayer);hit(ui::RedoLayer);
        assert(gs_models_back());frame();assert(!h.m.preview);
        int was=h.requests;hit(ui::NativeStyle,912);assert(h.requests==was+1);
        assert(gs_models_back());frame();
        assert(s.page==ui::Page::Wearing&&find(ui::ChooseWorn,1)==g_cc.sel);
        assert(gs_models_back());frame();
        edit("Near");frame();hit(ui::StartContour);
        assert(s.page==ui::Page::ContourEdit&&full(picture()));
        change(402);assert(full(picture()));change(401);change(402,true);change(11);
        hit(ui::CompareContour);hit(ui::CompareContour);hit(ui::UndoContour);hit(ui::RedoContour);
        go(ui::SaveContour);
        assert(gs_models_back());frame();
        assert(s.page==ui::Page::Adjust&&s.shown==s.fit.pos);
        hit(ui::Back);hit(ui::Close);
        printf("PASS %d lines actual gs_rows, gs_press, gs_slide, gs_models_back, preview in view, step/drag/undo/redo/discard\n",int(1080*scale+.5f));
    }
    return failed;
}
int main(int argc,char** argv){return fixture(argc,argv);}
"""
code=code.replace('@words@',cut(creator,'auto words = [&](int i) { return now.rows[i].kind','};',True)).replace(
    '@move@',cut(creator.split('else if ((up || dn) && n)')[-1],'for (int k = 0; k < n; ++k) {','\n            }',True))
assert "gs_models_back())bk=false" in creator and "if (gs_slide(r, have_frac, frac, step, reset))" in creator
with tempfile.TemporaryDirectory() as t:
    path=Path(t)/'nav.cpp'
    path.write_text(code)
    sp.run([os.environ.get("CXX","clang++"),"-std=c++20","-DMGS_TEST_PINS","-I",src,"-I",src/"garment_studio",path,"-o",path.with_suffix('')],check=True)
    sp.run([path.with_suffix(''),t],check=True)
