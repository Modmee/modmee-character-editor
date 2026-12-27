// The outfit and appearance are separate game reads. As in the whole-look
// reader, a head may be in the appearance alone. A live read can carry that
// one item into the adult check. Never infer it from a label, slot or file.
#include "stock_heads.inc"
namespace person_capture {
bool current(vise::NativeHandle h, uintptr_t p, uint64_t model)
{
    if (!p || !model || !h.valid() || !exists(h) || entity_model(h) != model)
        return false;
    const auto id = entity_guid(p);
    return id.valid() && id.lo == h.lo && id.hi == h.hi;
}

// Only a verified head can supply missing age evidence. A slot is
// useful only as a veto: another, unclassified head must never be hidden.
bool check(std::vector<Item>& outfit, const std::vector<Item>& appearance, uint64_t model, std::string& why)
{
    if (!model || model_child(model))
        return why = "unknown or child's model", false;
    if (outfit.size() < 3)
        return why = "too few equipped pieces", false;
    stock_heads::Check heads;
    const auto scan = [&](const std::vector<Item>& items) {
        for (auto i : items) {
            if (!i.h || in(zt::CHILD_ITEMS, i.h))
                return why = "unreadable piece or a piece from a child's wardrobe", false;
            const auto slot = story_body::model_slot(i.h);
            if (!heads.read(model, i, slot == story_body::head))
                return why = "conflicting heads, states or model in the outfit or appearance", false;
            if (slot && slot != story_body::head && heads.seen.h == i.h)
                return why = "head slot disagrees with the item record", false;
        }
        return true;
    };
    if (!scan(outfit)) return false;
    const bool equipped = heads.seen.h != 0;
    if (!scan(appearance)) return false;
    if (model_adult(model) || (equipped && heads.verified)) return true;
    const Item head = heads.seen;
    if (!heads.verified) {
        char b[160];
        snprintf(b, sizeof b, "no adult head in outfit (%zu) or appearance (%zu), head slot %08x, no adult model record",
                 outfit.size(), appearance.size(), head.h);
        return why = b, false;
    }
    if (outfit.size() >= 255) return why = "no room for a complete head record", false;
    outfit.push_back(head);
    return true;
}

std::vector<Item> appearance(vise::NativeHandle h, bool& complete)
{
    complete = false;
    const auto c = coll_new();
    if (!coll_valid(c)) return {};
    std::vector<Item> v;
    if (coll_capture_appearance(c, h)) v = coll_items(c, &complete);
    coll_release(c);
    return v;
}
} // namespace person_capture

// Read-only. The caller still runs src_adult (including stature) on the
// returned pieces. Keep the original outfit for exact_pick's later comparison.
std::vector<Item> person_outfit(vise::NativeHandle h, uintptr_t p, uint64_t model, std::string& why, Item* added = nullptr)
{
    if (model_child(model) || !person_capture::current(h, p, model)) {
        why = model_child(model) ? "a child's model" : "person's identity changed or could not be read";
        return {};
    }
    const auto kit = equipped_outfit(h);
    bool complete = false;
    auto worn = capture(h, &complete);
    if (!complete || worn.empty()) {
        why.clear();  // npc_pick distinguishes an unreadable outfit from a refusal
        return {};
    }
    const auto app = person_capture::appearance(h, complete);
    if (!complete) {
        why = "their appearance could not be read completely";
        return {};
    }
    const auto n = worn.size();
    if (!person_capture::check(worn, app, model, why)) return {};
    if (worn.size() != n) {
        const auto again = capture(h, &complete);
        if (!complete || again.size() != n || !std::equal(again.begin(), again.end(), worn.begin()) ||
            person_capture::appearance(h, complete) != app || !complete) {
            why = "outfit or appearance changed during the adult check";
            return {};
        }
        if (added) *added = worn.back();
    }
    if (kit != equipped_outfit(h) || !person_capture::current(h, p, model)) {
        why = "person or outfit changed during the adult check";
        return {};
    }
    return worn;
}

// Editor and world replay require the actual equipped set. Keep an
// appearance-only head out of outfit mirroring and missing-part repairs.
bool checked_outfit(vise::NativeHandle h, uintptr_t p, uint64_t model, std::vector<Item>& worn, std::string& why, Item* proof = nullptr)
{
    Item added{};
    worn = person_outfit(h, p, model, why, &added);
    if (worn.empty() || !src_adult(worn, p, model, why)) return false;
    if (proof) *proof = added;
    if (added.h) worn.pop_back();
    return true;
}
