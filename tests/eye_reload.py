"""#167/#182. Model the first tick after a load, including a retired texture or binding table.

The main loop skips iris ticks during loading. Do not fake a shutdown before the
load. Count what would reach the engine, without ever calling into real game data.
"""
from pathlib import Path
import subprocess
import tempfile

here = Path(__file__).resolve().parent
again = {"__file__": str(here / "eye_again.py")}
exec(compile((here / "eye_again.py").read_text().split("\ndef main():")[0], "eye_again.py", "exec"), again)
src, live = again["src"], again["live"]
game = again["fixture"].split("// A mask from the game's own wheel")[0]
a = game.index("int bind(uint64_t, uintptr_t& b)")
b = game.index("\n}", a)
# Use the real binding_at, bind and unbind. Only the engine endpoints are fake.
game = game[:a].replace("using Binding = uintptr_t;", "") + r"""
int moved, dropped;
constexpr uintptr_t RVA_BINDINGS=0;
uintptr_t bindings=room(128);
bool bind_abi() { return true; }
bool seh_bind(uint64_t, uint16_t& index) { index=3; return true; }
bool seh_unbind(uintptr_t address) { ++moved; return address!=0; }
void unwarm(uintptr_t) { ++dropped; }
""" + again['cut'](live, "uintptr_t binding_at(", "}  // namespace tex").replace(
    "IRIS_AT(RVA_BINDINGS)", "g_base+0x190") + game[b:]
game = game.replace("T read(uint64_t k) { T t;", """uintptr_t replacement;
T read(uint64_t k) { T t; if (replacement && pool::in.count(k)) { t.entry=replacement; return t; }""")
game += r"""
int main(int, char** argv) {
    const std::string mode=argv[1];
    const uint32_t who=uint32_t(atoi(argv[2]));
    put(g_base+0x190,tex::bindings);
    game_starts(who);
    const bool preview=mode.starts_with("preview");
    if (preview) { f5(true); seconds(3); want(copy.set,"preview is also live"); f5(false); }
    const auto key=player.key;
    const bool gone=mode.ends_with("gone"), replaced=mode.ends_with("replaced");
    const bool moved=mode.ends_with("moved"), empty=mode.ends_with("empty");
    const bool stale=gone || replaced;
    const bool same=mode=="fade";
    const int leases=preview?2:1;
    if (!same) build(me,clothes(who,false),own(who));
    g_now+=4;
    ++g_load_over_gen;
    if (gone) pool::in.erase(key);
    if (replaced) tex::replacement=0xeeee;
    if (moved || empty) put(g_base+0x190,empty?uintptr_t(0):room(128));
    const int before=writes;
    one();
    printf("%s %u, release requests %d, unbind requests %d, setters %d\n",
           mode.c_str(),who,tex::dropped,tex::moved,writes-before);
    want(!copy.entry && !player.entry,"old leases gone");
    want(tex::dropped==(stale?0:leases),"release only a current texture reference");
    want(tex::moved==(stale||moved||empty?0:leases),"unbind only a live binding for this texture");
    want(writes-before==(same|| (preview&&!stale)?3:0),"only restore owned material");
    want(saved_rgb(who)==COLOUR[who] && !stores,"saved colour untouched");
    tex::replacement=0;
    pool::in.insert(key);
    put(g_base+0x190,tex::bindings);
    seconds(5);
    want(player.set && shows(me,COLOUR[who]),"saved choice returns");
    const int refs=tex::dropped, bindings=tex::moved;
    shutdown();
    want(tex::dropped==refs+1 && tex::moved==bindings+1 && wears(me,own(who)),"normal release balanced");
    return bad!=0;
}
"""
with tempfile.TemporaryDirectory() as temp:
    t = Path(temp)
    (t / "load.cpp").write_text(game)
    subprocess.run(["clang++", "-std=c++20", "-O1", "-I", str(src), "-fsanitize=address,undefined",
                    "-fno-sanitize-recover=undefined", "-Wno-ignored-attributes", "-Wno-return-type",
                    str(t / "load.cpp"), "-o", str(t / "load"), "-lpthread"], check=True)
    count = failures = 0
    for mode in ("fade", "rebuilt", "gone", "replaced", "moved", "empty", "preview-gone", "preview-replaced", "preview-moved"):
        for who in ("1", "2"):
            failures += subprocess.run([str(t / "load"), mode, who], timeout=20).returncode != 0
            count += 1
    print(f"iris reload: {count-failures}/{count} passed")
    if failures:
        raise SystemExit(1)
