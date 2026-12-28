#pragma once
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>

// One definition of the slider ranges for story characters, NPCs and files.
struct JgCtl {
    const char *key, *label;
    float lo, hi, def;
};
constexpr JgCtl JG_CTLS[] = {
    {"breast", "Breast bounce", 0.f, 2.f, 0.f},
    {"butt", "Butt bounce", 0.f, 2.f, 0.f},
    {"soft", "Bounce softness", 0.f, 1.f, 0.5f},
    {"settle", "Bounce settling", 0.f, 1.f, 0.5f},
    {"rear_height", "Butt height", -25.f, 25.f, 0.f},
};
constexpr int JG_HEIGHT = 4;
constexpr int JG_N = static_cast<int>(std::size(JG_CTLS));

struct NpcEffects {
    int wet = 0;
    std::array<float,JG_N> motion{};
    NpcEffects() {
        for (int i=0; i<JG_N; ++i) motion[i]=JG_CTLS[i].def;
    }
    bool operator==(const NpcEffects&) const = default;
    bool any() const { return *this!=NpcEffects{}; }
    bool active(int group) const { return motion[group]>0 || (group==1 && motion[JG_HEIGHT]!=0); }
    bool valid() const {
        for (int i=0;i<JG_N;++i)
            if (!std::isfinite(motion[i]) || motion[i]<JG_CTLS[i].lo || motion[i]>JG_CTLS[i].hi) return false;
        return wet>=0 && wet<=100;
    }
    static bool field(std::string_view row) {
        const auto key=row.substr(0,row.find(' '));
        return key=="wet" || key=="jiggle";
    }
    bool read(std::string_view row, unsigned& seen) {
        const auto parse=[&](int i,auto& value) {
            if (row.empty() || (seen & (1u<<i))) return false;
            seen|=1u<<i;
            const auto last=row.data()+row.size();
            const auto r=std::from_chars(row.data(),last,value);
            return r.ec==std::errc{} && r.ptr==last && valid();
        };
        if (row.starts_with("wet ")) {
            row.remove_prefix(4);
            return parse(JG_N,wet);
        }
        if (!row.starts_with("jiggle ")) return false;
        row.remove_prefix(7);
        const auto pos=row.find(' ');
        if (pos==row.npos) return false;
        const auto name=row.substr(0,pos);
        row.remove_prefix(pos+1);
        for (int i=0;i<JG_N;++i)
            if (name==JG_CTLS[i].key) return parse(i,motion[i]);
        return false;
    }
    std::string encode() const {
        std::string rows;
        if (wet) rows="wet "+std::to_string(wet)+"\n";
        for (int i=0;i<JG_N;++i) {
            if (motion[i]==JG_CTLS[i].def) continue;
            char b[80];
            const auto end=std::to_chars(b,b+sizeof b,motion[i],std::chars_format::fixed);
            rows+="jiggle ";
            rows+=JG_CTLS[i].key;
            rows+=" "+std::string(b,end.ptr)+"\n";
        }
        return rows;
    }
};

// The story undo stack holds the entire player profile. NPC effect history
// belongs to a single preview and coalesces repeated drag or key events.
struct NpcEffectHistory {
    std::vector<NpcEffects> past;
    int last=-1;
    double at=0;
    bool change(NpcEffects& current,const NpcEffects& next,double now,int key=-1) {
        if (!next.valid() || current==next) return false;
        if (key<0 || key!=last || past.empty() || now<at || now-at>.4) {
            if (past.size()==32) past.erase(past.begin());
            past.push_back(current);
        }
        last=key;
        at=now;
        current=next;
        return true;
    }
    bool undo(NpcEffects& current) {
        if (past.empty()) return false;
        current=past.back();
        past.pop_back();
        last=-1;
        return true;
    }
};
