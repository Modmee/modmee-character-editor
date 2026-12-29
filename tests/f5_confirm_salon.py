"""#176 / #180. Split the buyer's callback from the following script tick."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess

fixture = Path(__file__).with_name("salon_picks.py")
env = {"__file__": str(fixture)}
exec(fixture.read_text().split("with TemporaryDirectory() as folder:")[0], env)
code = env["code"].split("int main(int argc,char**){")[0] + r"""
void reload_profile(){
    FILE* f=fopen("roundtrip.txt","w+");assert(f);
    wd_write(f,g_wear);
    rewind(f);
    g_wear={};g_salon={};++g_load_over_gen;++g_wd_gen;
    char line[4096];
    while(fgets(line,sizeof line,f))assert(wd_read_line(line,g_wear));
    fclose(f);
}
enum Test{Busy,Editor,Actor,Revision,Later,Load,Epoch,Expired,Scene,Swap,Other,Preview,Cancel,
          LatePreview,Unsafe,Clothes,WrongVariant,BeforeRevision,OtherEvent};
void trial(uint32_t lead,bool v2,bool tattoo,Test mode){
    auto w=begin(lead,v2);
    stage=tag(v2,tattoo?"#180 ink":"#176 makeup")+" case "+std::to_string(mode);
    const uintptr_t copy=0x950000;
    const Item product=tattoo?Item{0x9be5ebcd,WD_BASE}:Item{0x4ddc4266,WD_BASE};
    const Item other=tattoo?Item{0xf819595b,WD_BASE}:Item{0xeeee1234,WD_BASE};
    int k=tattoo?38:36;
    g_wear.kinds[k]={other};
    if(tattoo)g_wear.tattoo_off={product};
    else g_wear.kinds[k].push_back(product);
    ++g_wd_gen;
    const auto before=plus(w.worn,g_wear.kinds.at(k));
    auto after=plus(w.worn,{other});
    if(tattoo)after.push_back(product);
    dress(before);preview(copy,before);preview(copy,after);
    auto changed=[&]{return g_wear.has(k)&&holds(g_wear.kinds.at(k),{other})&&
        wd_item_in(g_wear.kinds.at(k),product.h)==tattoo && !wd_item_in(g_wear.tattoo_off,product.h);};
    check("hover never changes picks",!changed());
    int n=touched;
    if(mode==Preview){loading=true;on_tick();loading=false;on_tick();check("no receipt",touched==n);return;}
    if(mode==Cancel)preview(copy,before);
    if(mode==LatePreview){dress(before);g_now+=.1;}
    if(mode==Unsafe)g_game_cut=true;
    if(mode==Clothes)after.erase(after.begin()+w.look.size());
    if(mode==WrongVariant){
        if(tattoo)++after.back().v;
        else after.push_back({product.h,product.v+1});
    }
    if(mode==BeforeRevision)++g_wd_gen;
    if(mode==OtherEvent)++g_story_dresses;
    on_body=game_calls(player,after,shop,true);
    if(mode<=Other)check("matched buyer request before transition",g_salon.bought.any());
    if(mode==Unsafe)g_game_cut=false;
    if(mode==Busy)loading=true;
    else g_cc.open=true;
    if(mode==Scene)g_game_cut=true;
    if(mode==Swap)g_bs_on=true;
    if(mode==Other)g_pe.on=true;
    on_tick();
    check("busy never writes",touched==n&&!changed());
    if(mode==Revision){++g_wd_gen;g_wear.kinds[k].push_back({0xddddaaaa,WD_BASE});}
    if(mode==Actor)++player;
    if(mode==Later)on_body=game_calls(player,before,shop,true);
    if(mode==Load)++g_load_over_gen;
    if(mode==Epoch)++g_outfit_epoch;
    g_now+=mode==Expired?20.:.35;
    g_cc.open=loading=g_game_cut=g_bs_on=g_pe.on=false;
    on_tick();on_tick();
    if(mode==Busy||mode==Editor){
        check("commit once after busy",touched==n+1&&changed());
        reload_profile();
        check("profile round trip",changed());
        const auto live=keeper(on_body);
        check("keeper after reload",holds(live,{other})&&holds(live,{product})==tattoo);
    }else{
        check("stale or unconfirmed never writes",touched==n&&!changed());
        if(mode==Revision)check("later edit wins",wd_item_in(g_wear.kinds.at(k),0xddddaaaa));
    }
    if(mode==Actor)--player;
}
int main(){
    g_wd_kind_slots.resize(WD_N);
    for(auto lead:{PERSCHAR_LUCIA,PERSCHAR_JASON})for(bool v2:{false,true})for(bool tattoo:{false,true})
        for(int i=Busy;i<=OtherEvent;++i)trial(lead,v2,tattoo,Test(i));
    printf("%s #176 #180 both leads and gates, receipt, short busy, reload and invalidation: %d checks, %d failed\n",
           fails?"FAIL":"PASS",checks,fails);
    return fails?1:0;
}
"""
with TemporaryDirectory() as folder:
    exe = Path(folder)/"receipt"
    subprocess.run(["clang++", "-std=c++20", "-I", env["src"], "-x", "c++", "-", "-o", exe],
                   input=code, text=True, check=True)
    raise SystemExit(subprocess.run([exe], cwd=folder).returncode)
