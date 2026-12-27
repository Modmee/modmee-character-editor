"""Live adult evidence. Real tables, gate, NPC pick, part copy and variant read.

The screenshot identifies the model only. All live captures here are fixtures.
The two stock taxi variations use their actual item and state identifiers.
"""
from pathlib import Path
import re
import runpy
import subprocess
import sys
import tempfile

root = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else Path(__file__).resolve().parents[1]
src = root / "source/src"
plugin, editor, variants, modes = ((src / f).read_text() for f in
                                   ("plugin.cpp", "creator.inc", "npc_variants.inc", "copy_modes.inc"))
name64 = runpy.run_path(str(root / "tools/characters/gta6imp/name64.py"))["name64"]
taxi = "sfh_taxi_f_00"
label = "Unnamed sfh-taxi woman 00"
people = (root / "plugins/modmee_people.txt").read_text().splitlines()
assert f"{taxi} = {label}" in people and f'{taxi} = {label}' in (src / "builtin_lists.inc").read_text()
assert name64(taxi) == 0xf8f1e574579fd5c0
assert [s.split(" = ")[0] for s in people if s and not s.startswith("#")
        and name64(s.split(" = ")[0]) == name64(taxi)] == [taxi]
for key, name in re.findall(r"0x([0-9A-F]+)ULL, +// (\w+)", (src / "people_adult.inc").read_text()):
    assert name64(name) == int(key, 16), name


if (src / "stock_heads.inc").exists():
    records = (src / "stock_heads.inc").read_text()
    aliases = re.findall(r"case 0x([0-9a-f]{16})ULL:  // (\w+)", records)
    assert len(aliases) == 141 and len(set(aliases)) == 101
    labels = {s.split(" = ")[0] for s in people if " = " in s}
    for key, model in aliases:
        assert name64(model) == int(key, 16) and model in labels
    assert len(re.findall(r"case 0x[0-9a-f]{8}u:  // head_[fm]r1_[a-z]{3}_[0-9]{3}_[ymo]", records)) == 12


def part(text, start, end):
    i = text.index(start)
    return text[i:text.index(end, i)]


def fn(text, start):
    return part(text, start, "\n}\n") + "\n}\n"


code = r'''
#include <cassert>
#include <cstdarg>
#include "core/npc_variant.hpp"
#include "zrox_tables.hpp"
''' + part(plugin, "struct Item {", "bool g_pool_ok") + fn(plugin, "template <size_t N>\nbool in(") + r'''
using Row = std::vector<Item>;
namespace vise { struct NativeHandle { uint64_t lo=0,hi=0; bool valid() const {return lo!=0;} }; }
using H=vise::NativeHandle;
constexpr uint64_t TAXI=0xf8f1e574579fd5c0ull, ADULT=0xe51c07d47574e857ull, KID=0x669280337599ef83ull;
constexpr uint64_t DEFAULT_SOURCE_MODEL=50, CC_DOLL_JASON=51;
constexpr Item HEAD{0xdd2c4a8d,0x44e21c90}, CHILD{zt::CHILD_ITEMS[0],1};
// sfh_taxi_f_00, variation 0f964cbb. Eyes, teeth and eye caps
// alone cannot establish age. The second variation 28d3693e has a
// different documented head, already in the main head catalogue.
const Row clothes{{0x0636227e,0x44e21c90},{0x9a20772d,0x44e21c90},{0xadb206b7,0x44e21c90}};
namespace story_body {
constexpr int head=1;
int model_slot(uint32_t h){return h==0xdd2c4a8d || h==99 || in(zt::HEADS,h) ? head : 0;}
}
uint64_t model=TAXI;
H id{7,8};
float frame=1;
uint32_t kit=10;
Row outfit,app;
enum Fault {None, Gone, Reused, Other, Kit, Changed, DifferentHead, Partial, NoAppearance, ShortOutfit, MissingOutfit} fault;
int open=0,reads=0,saved=0;
bool exists(H){return fault!=Gone;}
H entity_guid(uintptr_t p){assert(p==100);return id;}
uint64_t entity_model(H){return model;}
uint32_t equipped_outfit(H){return kit;}
float frame_of(uintptr_t){return frame;}
uint32_t coll_new(){assert(!open);return ++open;}
bool coll_valid(uint32_t c){return c==1;}
void coll_release(uint32_t c){assert(c==1 && open==1);--open;}
bool coll_capture(uint32_t,H){return fault!=MissingOutfit;}
bool appearance=false;
bool coll_capture_appearance(uint32_t,H){
    appearance=true;
    if (++reads==1) {
        if (fault==Reused) ++id.hi;
        if (fault==Other) model=ADULT;
        if (fault==Kit) ++kit;
        if (fault==Changed) ++outfit.back().v;
    } else if (fault==DifferentHead) app[0].h=zt::HEADS[1];
    return fault!=NoAppearance;
}
Row coll_items(uint32_t,bool* ok){
    *ok=appearance ? fault!=Partial : fault!=ShortOutfit;
    const auto v=appearance?app:outfit;
    appearance=false;
    return v;
}
Row capture(H,bool* ok=nullptr){if(ok)*ok=fault!=ShortOutfit;return fault==MissingOutfit?Row{}:outfit;}
std::string logline,g_cc_note;
void logf(const char* f,...){char b[500];va_list a;va_start(a,f);vsnprintf(b,sizeof b,f,a);va_end(a);logline=b;}
''' + part(plugin, "constexpr float SRC_MIN_STATURE", "bool complete_look_legs(") + fn(
    plugin, "float src_stature(uintptr_t p)\n{") + fn(plugin, "bool src_adult(") + r'''
#if __has_include("people_capture.inc")
#include "people_capture.inc"
#endif
''' + part(plugin, "struct PersonRead {", "std::filesystem::path person_file(") + part(
    editor, "struct CcNpc {", "// The pieces that make the body") + r'''
std::vector<std::pair<std::string,std::string>> g_people{{"sfh_taxi_f_00","Unnamed sfh-taxi woman 00"}};
namespace vise::game {uint64_t model_hash64(const char*){return TAXI;}}
std::vector<uintptr_t> g_near_skip;
uint64_t g_near_skip_model=0;
float g_npc_reach=12;
uint32_t npc_who(uint64_t){return 4;}
H real_player_ped(){return {1,1};}
uintptr_t cc_doll_ptr(){return 0;}
bool nearest_person(H,uintptr_t& p,H& h,uint64_t& m,float& d,float=4){
    if(std::find(g_near_skip.begin(),g_near_skip.end(),100)!=g_near_skip.end())return false;
    p=100;h=id;m=model;d=1;return true;
}
std::string group_nearest(uint64_t){return {};}
bool person_known(uint64_t){return false;}
bool person_load(uint64_t,PersonRead&,std::string*){return false;}
void person_save(const PersonRead& r){++saved;std::string why;assert(src_adult(r.items,0,r.model,why,r.stature));}
void fc_checked_forget(uint64_t){}
int fc_person_index(uint64_t){return 0;}
enum {A_NEAREST,A_PERSON};
struct CcRow{int act=A_NEAREST,arg=0;};
''' + fn(editor, "bool npc_pick()\n") + fn(modes, "std::string cpy_donor(") + r'''
bool g_load_now=false,g_load_screen=false,g_pool_ok=true,g_shape_ok=true;
std::vector<uint64_t> g_copy_models;
bool not_offered(uint64_t){return false;}
struct {bool on=false;int skin=0;} g_pe;
struct Edit {uint64_t model;int skin;};
std::vector<Edit> g_npc_edits;
std::vector<std::pair<uint32_t,float>> read_body(uintptr_t){return {};}
bool hc_variant_ids(uintptr_t,Row&){return true;}
bool safe_read(uintptr_t,void*,size_t){return false;}
''' + part(variants, "namespace variants {", "auto supported_controls(") + fn(
    variants, "bool read(vise::NativeHandle") + r'''
}
int tests=0;
void scenario(bool want, uint64_t m, Row w, Row a, float f=1, Fault error=None) {
    for (int route=0;route<3;++route) {
        model=m;outfit=w;app=a;frame=f;fault=error;id={7,8};kit=10;reads=saved=0;appearance=false;
        g_npc={};g_npc.model=42;logline.clear();
        bool ok=false;
        if (route==0) {
            ok=npc_pick();
            if (!ok) assert(g_npc.model==42 && !g_npc.checked);
            else {
                assert(g_npc.model==m && g_npc.checked && g_npc.worn==w);
                if (m==TAXI) assert(g_npc.label=="Unnamed sfh-taxi woman 00");
            }
        } else if (route==1) {
            PersonRead donor;std::string name;
            ok=cpy_donor({},donor,name).empty();
            assert(saved==int(ok));
        } else {
            variants::Look result;result.model=42;
            ok=variants::read(id,100,m,result);
            if (!ok) assert(result.model==42);
            else {
                assert(variants::acceptable(result) && result.model==m && result.appearance==a && result.outfit==w);
                variants::Look restored;
                assert(variants::Look::decode(result.encode(),restored) && restored.outfit==w && variants::acceptable(restored));
            }
        }
        if(ok!=want) fprintf(stderr,"case %d route %d: wanted %d, got %d. %s\n",tests,route,want,ok,logline.c_str());
        assert(ok==want && !open && (route==1 || !saved));
        ++tests;
    }
}
int main(){
    assert(!model_child(TAXI) && !model_adult(TAXI) && model_child(KID) && model_adult(ADULT));
    std::string why;
    assert(!src_adult(clothes,100,TAXI,why));  // the outfit alone, as checked before
    scenario(true,TAXI,clothes,{HEAD}); // missing from outfit, present in this instance's appearance
    scenario(true,ADULT,clothes,{});
    auto full=clothes;full.push_back(HEAD);
    scenario(true,TAXI,full,{HEAD});
    auto other=clothes;other.push_back({0x85a1a2e7,0x44e21c90});
    scenario(true,TAXI,other,{});
    scenario(true,0xd507b1e6ed90a635ull,clothes,{HEAD});
    scenario(false,TAXI,clothes,{{HEAD.h,0}});
    scenario(false,TAXI,clothes,{{HEAD.h,0x44e21c91}});
    scenario(false,TAXI,clothes,{{0x05dd88f6,0x44e21c90}});
    scenario(false,0x123456789ull,clothes,{HEAD});
    scenario(false,TAXI,other,{HEAD});
    assert(stock_heads::valid(TAXI,full) && stock_heads::valid(TAXI,other));
    assert(stock_heads::consistent(TAXI,clothes,full));
    assert(!stock_heads::consistent(TAXI,other,full));
    assert(!stock_heads::consistent(TAXI,{{HEAD.h,1}},full));
    assert(!stock_heads::consistent(TAXI,full,{CHILD}));
    auto mixed=full;mixed.push_back(other.back());
    assert(!stock_heads::valid(TAXI,mixed) && !src_adult(mixed,100,TAXI,why));
    mixed=full;mixed.push_back(CHILD);
    assert(!stock_heads::valid(TAXI,mixed) && !src_adult(mixed,100,TAXI,why));
    assert(!stock_heads::valid(KID,full) && !stock_heads::valid(0,full));
    assert(!stock_heads::valid(TAXI,clothes));
    scenario(false,TAXI,clothes,{});
    scenario(false,0,full,{HEAD});
    scenario(false,KID,full,{HEAD});
    scenario(false,ADULT,full,{CHILD});
    auto contaminated=clothes;contaminated.push_back(CHILD);
    scenario(false,TAXI,contaminated,{HEAD});
    scenario(false,TAXI,clothes,{HEAD,CHILD});
    scenario(false,TAXI,full,{{zt::HEADS[1],1}});
    scenario(false,TAXI,clothes,{HEAD,{99,1}});
    scenario(false,TAXI,clothes,{{99,1}});
    scenario(false,TAXI,{}, {HEAD});
    scenario(false,TAXI,{{1,1},{2,2}}, {HEAD});
    for(float f:{0.f,.85f,NAN,INFINITY})scenario(false,TAXI,clothes,{HEAD},f);
    for(auto err:{Gone,Reused,Other,Kit,Changed,DifferentHead,Partial,NoAppearance,ShortOutfit,MissingOutfit})
        scenario(false,TAXI,clothes,{HEAD},1,err);
    for (auto err : {Partial, NoAppearance, ShortOutfit, MissingOutfit})
        scenario(false,ADULT,clothes,{HEAD},1,err);
    scenario(true,ADULT,clothes,{});  // valid again after a transient read failure
    printf("PASS %d NPC pick, copy and variant checks, no writes on refusal, no open collections\n",tests);
}
'''
# Compile and check the public evidence pairs, including negative controls
# for a wrong state, an unknown model and a known child model.
if (src / "stock_heads.inc").exists():
    cases = []
    for row in records.splitlines():
        head = re.match(r"    case 0x([0-9a-f]{8})u:", row)
        if head:
            item = head[1]
        model = re.match(r"        case 0x([0-9a-f]{16})ULL:", row)
        if model:
            cases.append("{0x" + model[1] + "ULL,0x" + item + "u}")
    assert len(set(cases)) == 141
    verify = """
    struct Pair { uint64_t m; uint32_t h; };
    constexpr Pair pairs[] = {""" + ",".join(cases) + """};
    for (auto [m,h] : pairs) {
        auto items=clothes;
        items.push_back({h,0x44e21c90});
        assert(!model_child(m) && stock_heads::valid(m,items));
        assert(!stock_heads::valid(KID,items));
        assert(!stock_heads::valid(0x123456789ull,items));
        items.back().v^=1;
        assert(!stock_heads::valid(m,items));
    }
    puts("PASS 141 model, item and state matches and rejection controls across 101 stock models");
    """
    code = code.replace("int main(){", "int main(){" + verify)
with tempfile.TemporaryDirectory() as temp:
    exe = Path(temp) / "npc_adult"
    subprocess.run(["clang++", "-std=c++20", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                    "-I", src, "-x", "c++", "-", "-o", exe], input=code, text=True, check=True)
    subprocess.run([exe], cwd=temp, check=True)
    assert list(Path(temp).iterdir()) == [exe]
