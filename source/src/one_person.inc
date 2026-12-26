// One person of the world instead of everyone of their model. Many people share a model and differ by the head the game
// gave them, so a change saved "for this person only" is kept with that head: modmee_one_<model>_<head>.txt, beside the
// modmee_npc_<model>.txt of "Apply to all" (an older Modmee does not read it, so it never lands on everyone).
// Whoever has the head wears that change, everyone else of the model the change for all, if there is one.
uint64_t one_head(const std::vector<Item>& worn)  // 0: no head to tell them by
{
    std::vector<uint32_t> heads;
    for (const auto& i : worn)
        if (story_body::model_slot(i.h) == story_body::head)
            heads.push_back(i.h), heads.push_back(i.v);
    if (heads.empty())
        return 0;
    uint64_t k = 0xCBF29CE484222325ull;
    for (uint32_t h : heads)
        k = (k ^ h) * 0x100000001B3ull;
    return k ? k : 1;
}
// Someone seen before is told by the head they had then: by now they may wear a look that brings another one.
uint64_t one_of(uintptr_t p, vise::NativeHandle h, const std::vector<Item>& worn)
{
    const auto it = g_pg_seen.find(p);
    return it != g_pg_seen.end() && it->second.lo == h.lo && it->second.hi == h.hi && it->second.one ? it->second.one : one_head(worn);
}
const NpcEdit* one_edit(uint64_t model, uint64_t one)
{
    const NpcEdit* all = nullptr;
    for (const NpcEdit& e : g_npc_edits)
        if (e.model == model) {
            if (e.one && e.one == one)
                return &e;
            if (!e.one)
                all = &e;
        }
    return all;
}
const NpcEdit* one_any(uint64_t model)
{
    for (const NpcEdit& e : g_npc_edits)
        if (e.model == model)
            return &e;
    return nullptr;
}
std::filesystem::path one_file(uint64_t model, uint64_t one)
{
    wchar_t n[80];
    swprintf(n, 80, L"modmee_one_%016llx_%016llx.txt", static_cast<unsigned long long>(model), static_cast<unsigned long long>(one));
    return g_dir / n;
}
// "Changing room": the person beside you goes into the editor, and it opens on their clothes.
bool g_one_room = false;
void one_room_open()  // their copy is ready (pe_begin)
{
    if (!g_one_room)
        return;
    g_one_room = false;
    g_npc_browse = false;
    g_cc.page = P_WD - 3, g_cc.sel = 0, g_cc.top = 0;
    g_cc_note = "Clothes and body of " + g_pe.label + ". Save for this person only keeps it.";
}
