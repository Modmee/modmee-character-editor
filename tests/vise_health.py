"""Exercise the production native counters and negative-only library probe delay.
Set VISE_SDK to compile with an extracted SDK instead of the minimal test double.
"""
from pathlib import Path
import os
import subprocess
import tempfile

src = Path(__file__).resolve().parents[1] / "source/src"
with tempfile.TemporaryDirectory() as d:
    tmp = Path(d)
    sdk = Path(os.environ.get("VISE_SDK", d))
    if sdk == tmp:
        (tmp / "vise.hpp").write_text("""
#define VISE_ABI_MAJOR 1
#define VISE_ABI_MINOR 10
enum vise_status_t { VISE_OK, VISE_ERR_INVALID_ARG, VISE_ERR_NOT_SUPPORTED, VISE_ERR_NOT_FOUND, VISE_ERR_UNAVAILABLE, VISE_ERR_INTERNAL };
struct vise_host_api_v1 {uint32_t size; uint16_t abi_major,abi_minor;};
""")
    code = r"""
#include "vise_health.hpp"
#include <cassert>
#include <sstream>
#include <iostream>
using namespace modmee::compat;
int main() {
    InventoryHooks gate;
    int probes=0;
    bool offered=false;
    auto probe=[&]{++probes;return offered;};
    for(int i=0;i<600;++i) assert(!gate.ready(3+i/60.,probe));
    assert(probes==10);
    offered=true;
    assert(gate.ready(13,probe));
    offered=false;
    assert(!gate.ready(13.01,probe) && probes==12);
    std::cout<<"PASS 600 eligible frames, 10 negative probes, immediate recheck after success\n";
    NativeHealth h;
    for(auto s:{VISE_OK,VISE_ERR_NOT_SUPPORTED,VISE_ERR_NOT_FOUND,VISE_ERR_UNAVAILABLE,VISE_ERR_INVALID_ARG})
        assert(h.observe(0xbad,s)==s);
    assert(h.observe(0x1234,VISE_ERR_INTERNAL)==VISE_ERR_INTERNAL);
    assert(h.observe(0x5678,VISE_ERR_INTERNAL)==VISE_ERR_INTERNAL);
    vise_host_api_v1 host{};host.size=88;host.abi_major=1;host.abi_minor=1;
    std::ostringstream out;
    h.report(out,&host);
    assert(out.str().find("host ABI 1.1 (88 bytes)")!=std::string::npos);
    assert(out.str().find("missing/unsupported 2, unavailable 1, internal 2, other errors 1, first internal native 0x1234\n")!=std::string::npos);
    host.size=4;
    std::ostringstream empty;
    NativeHealth{}.report(empty,&host);
    NativeHealth{}.report(empty,nullptr);
    assert(empty.str().find("host ABI")==std::string::npos && empty.str().find("0x")==std::string::npos);
    std::cout<<"PASS status passthrough, counts, first internal native, short and absent hosts\n";
}
"""
    exe = tmp / "check"
    subprocess.run(["clang++", "-std=c++20", "-fsanitize=address,undefined", "-I", sdk, "-I", src,
                    "-x", "c++", "-", "-o", exe], input=code, text=True, check=True)
    subprocess.run([exe], check=True)
