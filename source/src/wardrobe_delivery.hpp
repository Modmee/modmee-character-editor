#pragma once
#include "core/delivery.hpp"

// One request replaces the *whole* outfit. Per-slot tickets would allow an old
// outfit to overwrite an unrelated edit. A ticket never owns a game resource.
namespace wardrobe {
struct Target {
    uintptr_t actor;
    uint32_t character, owner, load;
    bool npc, cross;
    uintptr_t player = 0;
    uint32_t epoch = 0;
    double birth = 0;
    bool operator==(const Target&) const = default;
    bool same_session(const Target& other) const {
        return character == other.character && owner == other.owner && load == other.load &&
               npc == other.npc && cross == other.cross && player == other.player && epoch == other.epoch;
    }
};
struct Ticket {
    Target target{};
    uint32_t revision{};
    uint64_t sequence{};
    bool operator==(const Ticket&) const = default;
};

class Delivery {
public:
    using Phase=modmee::Phase;

    Ticket begin(Target target, uint32_t revision,const std::vector<Item>& draft={},
                 const std::vector<Item>& before={}) {
        source = before;
        request.begin({target, revision, ++serial}, draft);
        return request.key();
    }
    const std::vector<Item>& expected() const { return request.expected(); }
    const std::vector<Item>& original() const { return source; }
    void reset() {
        source.clear();
        request.reset();
    }
    bool belongs_to(Target target) const { return state() != Phase::Idle && target == request.key().target; }
    bool current(Ticket id, Target target, uint32_t revision) const {
        return request.loading() && id == request.key() && belongs_to(target) && id.revision == revision;
    }
    bool complete(Ticket id, bool accepted) {
        return request.accept(id,accepted);
    }
    void observe(bool matches) {
        request.observe(request.key(),modmee::readback(matches,true));
    }
    bool awaiting() const { return request.awaiting(); }
    Phase state() const { return request.state(); }
private:
    std::vector<Item> source;
    uint64_t serial = 0; // never reset when a copy leaves
    modmee::Delivery<Ticket,std::vector<Item>> request;
};
}
