"""Synthetic joints and Modmee's real editor tick and frame callback."""
from pathlib import Path
import subprocess, tempfile
test=Path(__file__).with_name("portrait.py")
env={"__file__":str(test)}
exec(test.read_text().split("with tempfile.TemporaryDirectory() as td:")[0],env)
src=env['src']
h=env['harness'].replace('int st_bone_id(const char* n){','''
float sway=0;
int st_bone_id(const char* n){
    if(!strcmp(n,"skel_l_hand"))return 4;
    if(!strcmp(n,"skel_r_hand"))return 5;
    if(!strcmp(n,"skel_l_forearm"))return 6;
    if(!strcmp(n,"skel_r_forearm"))return 7;
''').replace('    return !(missing&(1u<<i));','''
    if(i>=4)w={x+(i%2?.29f:-.29f)+sway,5.f,z+(i>=6?.20f:-.10f)};
    return !(missing&(1u<<i));''')
assert 'if(i>=4)' in h
s=h+env['camera']+env['ui']+env['scenario'].split('int main(){')[0]+r'''
int main(){
    using C=body_camera::CloseUp;
    for(unsigned who:{1u,2u}){
        span=who==1?.60f:.66f;setup(who,false);
        auto& c=g_ccam;auto& lens=c.closeup;
        auto select=[&](C::Aim a,uint64_t n){lens.select(c,g_ccam_behind,g_doll.ptr,a,n,true);tick();};
        auto near=[](float a,float b){assert(std::fabs(a-b)<.002f);};
        auto orig=c.focus.read(c);
        select(C::Left,0);
        near(read().x,x-.29f);near(read().z,z-.046f);
        assert(read().distance<.56f&&c.head>240&&(picture()!=std::array<float,44>{}));
        // Bone noise is damped, but the other arm never inherits that lag.
        sway=.015f;tick();assert(std::abs(read().x-(x-.29f))<.005f);sway=0;
        select(C::Right,1);near(read().x,x+.29f);assert(c.head<120);
        cc_cam_turn(-21,4);cc_cam_zoom(1);
        for(int i=0;i<45;i++)select(C::Right,1);
        near(c.dist,.52f*.88f);near(c.head,87.f);near(c.pitch,16);
        missing=1<<5;tick();assert(!lens.ready&&c.dist==orig.distance);
        missing=0;tick();assert(lens.ready&&c.focus.manual);near(read().x,x+.29f);
        select(C::Front,2);near(c.head,180);near(read().z,z+span-.025f);
        near(read().x,x+.055f*std::cos(c.face));
        select(C::Side,3);near(c.head,102.f);near(c.dist,.81f);
        missing=2;tick();assert(!lens.ready);missing=0;tick();assert(lens.ready);
        cc_cam_choose(3);assert(lens.aim==C::Off);
        for(int i=0;i<80;i++){cc_auto_frame();select(C::Side,3);}
        near(c.dist,2.2f);assert(c.focus.manual&&c.low==1);
        lens.leave(c,g_ccam_behind);tick();
        near(c.dist,orig.distance);near(c.pitch,orig.pitch);near(c.head,orig.yaw);assert(!c.focus.manual);
        cc_cam_turn(32,1);cc_cam_zoom(2);auto manual=c.focus.read(c);
        select(C::Left,4);assert(lens.aim==C::Off);near(c.dist,manual.distance);near(c.head,manual.yaw);
        select(C::Left,5);near(c.dist,.52f);lens.leave(c,g_ccam_behind);tick();
        assert(c.focus.manual);near(c.dist,manual.distance);near(c.head,manual.yaw);
        c.focus.follow();select(C::Front,6);++g_load_over_gen;tick();
        assert(!lens.actor&&c.dist==manual.distance);
        missing=1<<4;select(C::Left,7);assert(!lens.ready);
        cc_cam_turn(14,0);float yaw=c.head;missing=0;select(C::Left,7);
        assert(!lens.ready&&lens.aim==C::Off);near(c.head,yaw);
        cc_cam_close();assert(!c.closeup.actor);
        printf("PASS lead %u real camera tick, wrist centres, noise, mask views, lost joints, manual controls, load, close and return\n",who);
    }
}
'''
with tempfile.TemporaryDirectory() as t:
    binary=Path(t)/'camera'
    subprocess.run(['clang++','-std=c++20','-O1','-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all','-I',src,'-x','c++','-','-o',binary],input=s,text=True,check=True)
    subprocess.run([binary],cwd=t,check=True)
