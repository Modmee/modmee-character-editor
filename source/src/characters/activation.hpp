// SPDX-License-Identifier: GPL-3.0-or-later
// Studio builds only. A slot number/kit belongs to a position, never to a build.
// Hash the same immutable inputs as pack.py, excluding logs, runtime copies and user fits.
#pragma once
#include "../garment_studio/gs_util.hpp"
#include <fstream>

namespace modmee::activation {
namespace fs=std::filesystem;
using std::string;
struct Profile32 {const char* stem;uint32_t kit;uint64_t mesh[3],keys[5],combined;};
#include "slot_profiles.inc"
inline constexpr char marker[]="studio-v1.txt";
inline bool hex(const string& s){return s.size()==64&&s.find_first_not_of("0123456789abcdef")==string::npos;}
struct Ticket {
    int index=-1,lead=0;
    string source,assembly,id;
    bool valid()const{
        return index>=0&&index<8&&(lead==1||lead==2)&&hex(source)&&hex(assembly)&&hex(id);
    }
    bool operator==(const Ticket&)const=default;
    string header()const{
        return "fr1 "+std::to_string(index)+" "+std::to_string(lead)+" "+
            std::to_string(profiles32[index].kit)+" "+source+" "+assembly;
    }
    string text()const{return valid()?header()+" "+id:string();}
};
inline Ticket parse(const string& text){
    if(text.size()>320)return {};
    auto parts=mgs::split(text,' ');
    if(parts.size()!=7||parts[1].size()!=1||parts[2].size()!=1)return {};
    Ticket t{parts[1][0]-'0',parts[2][0]-'0',parts[4],parts[5],parts[6]};
    return t.valid()&&t.text()==text?t:Ticket{};
}
inline fs::path folder(const fs::path& plugins,int n){return plugins/"modmee_characters"/std::to_string(n);}
inline fs::path module(const fs::path& plugins,int n){return plugins/("modmee_character_"+std::to_string(n)+".asi");}
inline bool missing(const fs::path& path){
    std::error_code ec;
    return fs::symlink_status(path,ec).type()==fs::file_type::not_found;
}
inline bool tagged(const fs::path& dir){
    if(!missing(dir/marker))return true;
    // A torn receipt cannot turn a Studio slot back into a legacy import.
    // pack.py writes studioLead last. Bound the fallback on older libraries.
    const auto meta=dir/"CREDIT.json";
    try{
        if(mgs::is_link(dir)||mgs::is_link(meta)||!fs::is_regular_file(meta))return false;
        std::ifstream in(meta,std::ios::binary|std::ios::ate);
        if(!in)return false;
        const auto size=std::streamoff(in.tellg());
        if(size<1)return false;
        const auto n=std::min<std::streamoff>(size,128);
        string tail(size_t(n),' ');
        return in.seekg(size-n)&&in.read(tail.data(),n)&&tail.find("\"studioLead\":")!=string::npos;
    }catch(...){return false;}
}
inline Ticket read(const fs::path& plugins,int n,bool publishing=false){
    if(n<0||n>=8||!plugins.is_absolute())return {};
    try{
        const auto dir=folder(plugins,n);
        for(const auto& p:{plugins,dir.parent_path(),dir,dir/"kits",dir/"kits/additem-arm3-f",dir/"pack"})
            if(mgs::is_link(p)||!fs::is_directory(p))return {};
        if(!missing(dir/"remove-pending.txt")||(!publishing&&!missing(dir.parent_path()/(".install-"+std::to_string(n))))||
           mgs::is_link(module(plugins,n))||!fs::is_regular_file(module(plugins,n))||!fs::file_size(module(plugins,n)))return {};
        auto t=parse(mgs::read_text(dir/marker,320));
        if(t.index==n)return t;
    }catch(...){}
    return {};
}
struct Seal {
    Ticket ticket;
    struct Stamp {
        fs::path path;
        uintmax_t bytes;
        fs::file_time_type when;
        bool same()const{
            return !mgs::is_link(path)&&fs::is_regular_file(path)&&fs::file_size(path)==bytes&&fs::last_write_time(path)==when;
        }
    };
    std::vector<Stamp> files;
    bool unchanged(const fs::path& plugins,bool publishing=false)const{
        try{
            return ticket.valid()&&ticket==read(plugins,ticket.index,publishing)&&!files.empty()&&
                std::all_of(files.begin(),files.end(),[](const auto& f){return f.same();});
        }catch(...){return false;}
    }
    // Called in the converter and at module entry. No paths from the receipt.
    static Seal verify(const fs::path& plugins,const Ticket& t,bool publishing=false){
        if(!t.valid()||read(plugins,t.index,publishing)!=t)return {};
        try{
            const auto dir=folder(plugins,t.index);
            // The preview reader enumerates kits. Only the sealed directory may supply its high LOD.
            for(const auto& e:fs::directory_iterator(dir/"kits"))
                if(e.path().filename()!="additem-arm3-f")return {};
            const string kit="kits/additem-arm3-f/";
            const string base=kit+profiles32[t.index].stem+"_whole";
            Seal s{t,{}};
            auto stamp=[&](const fs::path& path){
                if(mgs::is_link(path)||!fs::is_regular_file(path))mgs::fail("Invalid slot file.");
                s.files.push_back({path,fs::file_size(path),fs::last_write_time(path)});
            };
            stamp(module(plugins,t.index));
            string record=t.header()+"\n";
            auto add=[&](const string& name,uint64_t limit){
                stamp(dir/name);
                record+=name+" "+mgs::sha256_hex(mgs::read_file(dir/name,limit))+"\n";
            };
            for(auto name:{"asked.txt","custom.txt","CREDIT.txt","CREDIT.json","modmee_people.txt",
                           "pack/verified.txt","kits/additem-arm3-f/additem.txt","kits/additem-arm3-f/manifest.txt"})add(name,4u<<20);
            add("pack/variants.ttpf",16u<<20);
            add("diffuse.png",32u<<20);
            for(auto suffix:{"","+hi","+lo"})add(base+suffix+".zdd",64u<<20);
            if(!missing(dir/kit/"regions.bin"))add(kit+"regions.bin",1u<<20);
            if(mgs::sha256_hex(record)==t.id&&s.unchanged(plugins,publishing))return s;
        }catch(...){}
        return {};
    }
};
// Shared between the F5 core, the slot module and portable tests.
enum State : int {
    Blocked=-6, Changed=-5, Unsupported=-4, Busy=-3, Missing=-2, Unchecked=-1,
    Waiting0=0, Waiting1=1, Waiting2=2, Resident=3, Cold=4, Legacy=5, Armed=6, Bound=7
};
inline bool playable(State s){return s==Cold||s==Resident;}
inline const char* explain(State s){
    switch(s){
    case Missing:return "Waiting for the slot module. Check again or restart normally and reopen Models.";
    case Blocked:return "Slot blocked for this session. Check Imported characters for details before restarting.";
    case Changed:return "Slot changed or incomplete. Reopen the matching build in Models.";
    case Busy:return "Character unavailable. Wait for a safe return to free roam.";
    case Unsupported:return "Check VISE and the installed character module with the game closed.";
    case Waiting0:return "Waiting for meshes (0/3). Check again shortly.";
    case Waiting1:return "Waiting for meshes (1/3). Check again shortly.";
    case Waiting2:return "Waiting for meshes (2/3). Check again shortly.";
    case Cold:return "Module verified. Play as will load and check all three meshes.";
    case Resident:return "Ready. All three meshes and the texture match.";
    case Armed:return "Preparing the character preview...";
    default:return "Check the saved slot before playing.";
    }
}
}
