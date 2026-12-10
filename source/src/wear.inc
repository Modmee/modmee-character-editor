// ------------------------------------------------------------------------------------------------
// The wardrobe of the editor (owner 12-08/09: "full hair, beard, tattoo, makeup, clothes, and jewellery selection";
// "Everything must persist, and if the user goes to a shop and changes it after that must persist too"; "a legit
// character creator with full story use ... no matter what form we take").
//
// Every piece the editor offers is one of the game's own wardrobe pieces (wardrobe.inc: 6311 named pieces in 43 kinds,
// from VISE / Kerosene, MIT). A catalog piece is a piece of the game's outfits itself, worn in its "base" variant
// (read on Jason 12-09: his hair, beard, shirt, trousers and shoes are catalog pieces by their own names), and each
// of the game's pieces takes one place on a body (its slot, read from the game's own list of loaded pieces).
// What was picked is kept per kind (a WearSet): a piece picked replaces what is worn in its place - a person's own
// hair as well as a catalog one - and "None" takes everything in that kind's places off. The set is laid over
// whatever else the body wears (their own look or someone's look): wd_merge. For Lucia and Jason, what they wore in a
// kind before it was first picked is kept too ("<who>'s own" puts it back). Kept in the character's file (Lucia,
// Jason) or the person's file (people of the world):
//   wear <kind> <piece> <piece> ...     the pieces of that kind
//   wear <kind>                         that kind taken off
//   wearwas <kind> <piece:variant> ...  what was worn in that kind before (Lucia and Jason)
// Adults only as everywhere: a person gets a set only through the editor, which only lets adults in.
// ------------------------------------------------------------------------------------------------
#include "wardrobe.inc"
constexpr int WD_N = static_cast<int>(std::size(wd::CATS));
// kinds that hold several pieces at once (each in its own place): makeup, nails, tattoos, necklaces, watches,
// bracelets, rings, piercings & earrings - a click puts a piece on or takes it off again
inline bool wd_stack(int k) { return k == 36 || k == 37 || k == 38 || k == 22 || k == 23 || k == 24 || k == 25 || k == 39; }
// kinds that can be taken off altogether (not hair, its colour, the beard's colour or the eyebrows: a body keeps those)
inline bool wd_can_none(int k) { return k != 31 && k != 32 && k != 34 && k != 35; }
inline bool wd_full_body(int k) { return k == 7 || k == 8 || k == 9 || k == 29; }
inline bool wd_top_bottom(int k) { return (k >= 0 && k <= 6) || (k >= 10 && k <= 14); }
// clothing that comes off with Naked (jewellery, hair, makeup and tattoos stay on)
inline bool wd_cloth(int k) { return k >= 0 && k < WD_N && wd::CATS[k].group == 0 && !(k >= 22 && k <= 25); }
const wd::Piece* wd_find(uint32_t h)
{
    static std::vector<std::pair<uint32_t, uint16_t>> idx;
    if (idx.empty()) {
        idx.reserve(std::size(wd::PIECES));
        for (size_t i = 0; i < std::size(wd::PIECES); ++i)
            idx.emplace_back(wd::PIECES[i].h, static_cast<uint16_t>(i));
        std::sort(idx.begin(), idx.end());
    }
    const auto it = std::lower_bound(idx.begin(), idx.end(), std::make_pair(h, uint16_t(0)));
    return it != idx.end() && it->first == h ? &wd::PIECES[it->second] : nullptr;
}
// the name of each catalog piece, made once (a piece without a name: its kind and its number in that kind)
const std::string& wd_label(const wd::Piece& p)
{
    static std::vector<std::string> names;
    if (names.empty()) {
        names.resize(std::size(wd::PIECES));
        int nr[WD_N] = {};
        for (size_t i = 0; i < std::size(wd::PIECES); ++i) {
            const wd::Piece& q = wd::PIECES[i];
            const int k = q.cat < WD_N ? q.cat : 0;
            ++nr[k];
            const char* n = q.name < std::size(wd::STR) ? wd::STR[q.name] : "";
            const char* v = q.var && q.var < std::size(wd::STR) ? wd::STR[q.var] : "";
            std::string x = n && *n ? n : std::string(wd::CATS[k].name) + " " + std::to_string(nr[k]);
            if (v && *v)
                x += std::string(" - ") + v;
            names[i] = std::move(x);
        }
    }
    const size_t i = static_cast<size_t>(&p - wd::PIECES);
    static const std::string none;
    return i < names.size() ? names[i] : none;
}
// ---- What a catalog piece is in an outfit. A wardrobe piece is a kit: put into an outfit it becomes one or more of the
// game's own pieces (a hair mesh with its colour, a shirt with its parts), and what a body is read to wear are those.
// Each catalog piece is put once into an empty outfit that nobody wears and read back (a few hundred a tick).
constexpr uint32_t WD_BASE = 0x44E21C90u;  // the variant every catalog piece is worn in: "base" (read on Jason 12-09: 33 of his 36 pieces)
struct WdKit {
    std::vector<uint32_t> items;  // the game's pieces it becomes (empty: the game does not know it)
};
std::vector<WdKit> g_wd_kits;                             // per catalog piece
std::unordered_map<uint32_t, uint16_t> g_wd_item_piece;  // a game piece -> the first catalog piece it is part of
size_t g_wd_read = 0;                                     // catalog pieces read so far
bool wd_kits_ready() { return g_wd_read >= std::size(wd::PIECES); }
double wd_ms()
{
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return 1000.0 * static_cast<double>(c.QuadPart) / static_cast<double>(f.QuadPart);
}
void wd_kits_tick(int budget)
{
    if (wd_kits_ready())
        return;
    if (g_wd_kits.empty())
        g_wd_kits.resize(std::size(wd::PIECES));
    const double t0 = wd_ms();
    while (budget-- > 0 && g_wd_read < std::size(wd::PIECES)) {
        const uint32_t c = coll_new();
        if (!coll_valid(c))
            return;  // no free outfit just now: next tick
        const size_t i = g_wd_read++;
        WdKit& k = g_wd_kits[i];
        if (coll_insert(c, wd::PIECES[i].h, WD_BASE) || coll_insert(c, wd::PIECES[i].h, 0))
            for (const auto& it : coll_items(c))
                if (it.h && std::find(k.items.begin(), k.items.end(), it.h) == k.items.end())
                    k.items.push_back(it.h);
        coll_release(c);
        for (uint32_t h : k.items)
            g_wd_item_piece.emplace(h, static_cast<uint16_t>(i));
    }
    static double spent = 0;
    spent += wd_ms() - t0;
    if (wd_kits_ready()) {
        size_t known = 0, single = 0, self = 0, items = 0, in_appear = 0;
        for (size_t i = 0; i < g_wd_kits.size(); ++i) {
            const auto& k = g_wd_kits[i];
            known += !k.items.empty();
            single += k.items.size() == 1;
            self += k.items.size() == 1 && k.items[0] == wd::PIECES[i].h;
            items += k.items.size();
            for (uint32_t h : k.items)
                in_appear += appear_sub(h) >= 0;
        }
        logf("wardrobe: %zu catalog pieces read in %.0f ms - %zu known to the game (%zu are one piece, %zu of them themselves), %zu game pieces in all, %zu of them appearance pieces",
             g_wd_kits.size(), spent, known, single, self, items, in_appear);
    }
}
// ---- The place each of the game's pieces takes on a body (its slot, as the game's own list of loaded pieces keeps it):
// a piece picked replaces what is worn in the same place, and nothing else. Read once, a part each tick, from the
// game's list for the human body (COutfitManager item catalog 0; read only - VISE notes, MIT).
std::unordered_map<uint32_t, uint32_t> g_wd_slot;  // game piece -> its place
uint32_t g_wd_slot_groups = 0, g_wd_slot_at = 0;    // groups in the game's table, groups read
bool g_wd_slots_done = false;
void wd_slots_tick(uint32_t budget)
{
    if (g_wd_slots_done)
        return;
    uintptr_t cats = 0, dense = 0, groups = 0;
    uint32_t cnt = 0, ngroups = 0;
    uint8_t ready = 0;
    if (!rd(g_base + 0x0AB566C0, cats) || !rd(cats + 0x0C, cnt) || !rd(cats + 0x10, dense) || !rd(cats + 0x18, ngroups) || !rd(cats + 0x20, groups) ||
        !rd(cats + 0x28, ready) || ready != 1 || !dense || !groups || !ngroups || ngroups > 200000 || !cnt || cnt > 1000000)
        return;  // not there (yet)
    if (g_wd_slot_groups != ngroups)  // the table grew or moved: from the start
        g_wd_slot_groups = ngroups, g_wd_slot_at = 0;
    uint8_t g[0xD0];
    for (; budget > 0 && g_wd_slot_at < ngroups; --budget, ++g_wd_slot_at) {
        if (!safe_read(groups + size_t(g_wd_slot_at) * 0xD0, g, sizeof g))
            continue;
        for (int k = 0; k < 16; ++k) {
            if (g[k] >= 0x80)
                continue;
            uint32_t h = 0, idx = 0, slot = 0;
            memcpy(&h, g + 0x10 + k * 12, 4);
            memcpy(&idx, g + 0x10 + k * 12 + 4, 4);
            if (h && idx < cnt && rd(dense + size_t(idx) * 0x58 + 0x18, slot))
                g_wd_slot[h] = slot;
        }
    }
    if (g_wd_slot_at >= ngroups) {
        g_wd_slots_done = true;
        size_t cat_known = 0;
        std::unordered_set<uint32_t> places;
        for (const auto& p : wd::PIECES)
            if (const auto it = g_wd_slot.find(p.h); it != g_wd_slot.end())
                ++cat_known, places.insert(it->second);
        logf("wardrobe: the places of %zu of the game's pieces read (%u groups) - %zu of the %zu catalog pieces among them, in %zu places", g_wd_slot.size(), ngroups,
             cat_known, std::size(wd::PIECES), places.size());
    }
}
uint32_t wd_slot(uint32_t h)
{
    const auto it = g_wd_slot.find(h);
    return it == g_wd_slot.end() ? 0 : it->second;
}
// the catalog piece a worn game piece belongs to (nullptr: none, or not read yet)
const wd::Piece* wd_piece_of_item(uint32_t h)
{
    if (const wd::Piece* p = wd_find(h))
        return p;
    const auto it = g_wd_item_piece.find(h);
    return it == g_wd_item_piece.end() ? nullptr : &wd::PIECES[it->second];
}

// ---- Kinds and places. Each of the game's pieces takes one place (slot) on a body; a catalog piece that is a kit (a
// beard: its beard and stubble parts) takes the places of its parts. Each place belongs to the first catalog kind seen
// in it (T-shirts and shirts can share one: one of them at a time).
std::unordered_map<uint32_t, int> g_wd_slot_kind;  // place -> kind
std::vector<std::vector<uint32_t>> g_wd_kind_slots;  // kind -> its places
// the places a piece takes (none known: empty)
std::vector<uint32_t> wd_places(uint32_t h)
{
    std::vector<uint32_t> v;
    if (const uint32_t sl = wd_slot(h))
        v.push_back(sl);
    if (const wd::Piece* p = wd_find(h)) {
        const size_t i = static_cast<size_t>(p - wd::PIECES);
        if (i < g_wd_kits.size())
            for (uint32_t x : g_wd_kits[i].items)
                if (const uint32_t sl = x != h ? wd_slot(x) : 0; sl && std::find(v.begin(), v.end(), sl) == v.end())
                    v.push_back(sl);
    }
    return v;
}
bool wd_share_place(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b)
{
    for (uint32_t x : a)
        if (std::find(b.begin(), b.end(), x) != b.end())
            return true;
    return false;
}
void wd_places_build()
{
    if (!g_wd_kind_slots.empty() || !g_wd_slots_done || !wd_kits_ready())
        return;
    g_wd_kind_slots.assign(WD_N, {});
    // a place belongs to the kind whose own pieces sit in it (a hair colour's place is Hair Colour's, though a
    // hairstyle kit has a colour part there); a place only kit parts take belongs to the first of those kits' kinds
    for (int pass = 0; pass < 2; ++pass)
        for (const auto& p : wd::PIECES) {
            if (p.cat >= WD_N)
                continue;
            const uint32_t own = wd_slot(p.h);
            for (uint32_t sl : wd_places(p.h)) {
                if ((pass == 0) != (sl == own))
                    continue;
                g_wd_slot_kind.emplace(sl, p.cat);
                auto& v = g_wd_kind_slots[p.cat];
                if (std::find(v.begin(), v.end(), sl) == v.end())
                    v.push_back(sl);
            }
        }
    std::string l;
    for (int k = 0; k < WD_N; ++k) {
        if (k == 38) {  // tattoos: one place each
            l += " Tattoos: " + std::to_string(g_wd_kind_slots[k].size()) + " places,";
            continue;
        }
        l += std::string(" ") + wd::CATS[k].name + ":";
        for (uint32_t sl : g_wd_kind_slots[k]) {
            char b[12];
            snprintf(b, sizeof b, "%08x,", sl);
            l += b;
        }
    }
    logf("wardrobe: places of each kind -%s", l.c_str());
}
// the kind of a worn piece: a catalog piece by its own kind; another (a person's own hair, a look's beard) by its
// place, else by its appearance page; -1: none of the wardrobe's kinds
int wd_kind_of(uint32_t h)
{
    if (const wd::Piece* p = wd_find(h))
        return p->cat;
    if (const uint32_t sl = wd_slot(h)) {
        const auto it = g_wd_slot_kind.find(sl);
        if (it != g_wd_slot_kind.end())
            return it->second;
    }
    switch (appear_sub(h)) {
    case 0: return 31;                                            // hair styles
    case 1: return 32;                                            // hair colour
    case 3: case 5: return 33;                                    // beards, moustaches
    case 4: case 6: case 8: return 34;                            // their colours, the eyebrows' colour
    case 7: return 35;                                            // eyebrows
    case 11: case 12: case 13: case 14: case 15: case 16: case 17: return 36;  // makeup
    case 18: case 19: return 37;                                  // nails
    case 20: case 21: case 22: case 23: return 38;                // tattoos
    case 26: return 41;                                           // chest hair
    case 45: return 40;                                           // grills
    default: return -1;
    }
}
// is a worn piece in kind k (its own kind, or in one of k's places)
bool wd_in_kind(int k, uint32_t h)
{
    if (wd_kind_of(h) == k)
        return true;
    if (k < 0 || k >= static_cast<int>(g_wd_kind_slots.size()))
        return false;
    return wd_share_place(wd_places(h), g_wd_kind_slots[k]);
}
// a catalog piece the game takes (read once; before that, every piece)
bool wd_usable(const wd::Piece& p)
{
    const size_t i = static_cast<size_t>(&p - wd::PIECES);
    return !wd_kits_ready() || (i < g_wd_kits.size() && !g_wd_kits[i].items.empty());
}
// fits the body: sex 1 a woman's body, 2 a man's (cc_sex), 0 not known; the catalog's 1 men, 2 women, 0 anyone
bool wd_fits(const wd::Piece& p, int sex) { return p.sex == 0 || sex == 0 || (sex == 2 && p.sex == 1) || (sex == 1 && p.sex == 2); }

struct WearSet {
    std::map<int, std::vector<Item>> kinds;  // kind -> its pieces (empty: that kind taken off)
    std::map<int, std::vector<Item>> was;        // Lucia, Jason: what they wore in a kind before it was first picked
    std::map<int, std::vector<Item>> base;       // Lucia, Jason: what the game showed in a kind (and the kinds sharing its places)
                                                 // when it was last picked - a piece of the game's beyond those is its own new
                                                 // choice (a shop's, the wardrobe's, a cutscene's) and wins there (dressgate.inc)
    bool empty() const { return kinds.empty() && was.empty(); }
    bool has(int k) const { return kinds.count(k) != 0; }
    bool any_on(bool (*f)(int)) const
    {
        for (const auto& [k, v] : kinds)
            if (f(k) && !v.empty())
                return true;
        return false;
    }
};
bool wd_item_in(const std::vector<Item>& v, uint32_t h) { return std::any_of(v.begin(), v.end(), [&](const Item& x) { return x.h == h; }); }
// What a body wears with the set laid over what it wears now. bare: Naked is on - no clothing goes on.
//  - a piece of the set stays; a worn piece in the place of a piece of the set comes off
//  - a kind taken off ("None"): everything in its places comes off
//  - a kind of one piece (hair, a shirt): the other pieces of that kind come off
//  - a one-piece and a top or bottom, a hat and a helmet: one or the other
//  - a kind given back ("<who>'s own"): what they wore in it before goes on again, the catalog's pieces come off
std::vector<Item> wd_merge(const std::vector<Item>& cur, const WearSet& w, bool bare)
{
    if (w.empty())
        return cur;
    std::vector<Item> picked;
    std::vector<uint32_t> filled;  // the places the set's pieces take
    for (const auto& [k, v] : w.kinds) {
        if (bare && wd_cloth(k))
            continue;
        for (const auto& x : v) {
            picked.push_back(x);
            for (uint32_t sl : wd_places(x.h))
                filled.push_back(sl);
        }
    }
    const bool full_on = !bare && w.any_on(wd_full_body), tb_on = !bare && w.any_on(wd_top_bottom);
    const bool hat_on = !bare && w.has(17) && !w.kinds.at(17).empty(), helmet_on = !bare && w.has(18) && !w.kinds.at(18).empty();
    std::vector<Item> out;
    out.reserve(cur.size() + picked.size() + 4);
    for (const auto& i : cur) {
        if (wd_item_in(picked, i.h)) {
            out.push_back(i);
            continue;
        }
        const int k = wd_kind_of(i.h);
        bool off = wd_share_place(wd_places(i.h), filled);
        for (auto it = w.kinds.begin(); !off && it != w.kinds.end(); ++it)
            if (it->second.empty() && !(bare && wd_cloth(it->first)) && wd_in_kind(it->first, i.h))
                off = true;  // that kind taken off
        if (!off && k >= 0 && !wd_stack(k) && w.has(k) && !w.kinds.at(k).empty() && !(bare && wd_cloth(k)))
            off = true;  // one piece of that kind: the set's
        if (!off && k >= 0 && ((full_on && wd_top_bottom(k)) || (tb_on && wd_full_body(k)) || (hat_on && k == 18) || (helmet_on && k == 17)))
            off = true;
        if (!off && k >= 0 && wd_find(i.h) && !w.has(k) && w.was.count(k) && !(bare && wd_cloth(k))) {  // given back: of the catalog's
            const auto& was = w.was.at(k);                                                              // pieces, only what was worn before
            off = std::none_of(was.begin(), was.end(), [&](const Item& x) { return x.h == i.h; });
        }
        if (!off)
            out.push_back(i);
    }
    // after everything else: where two pieces want the same place, the game keeps the later one. Never a child's piece
    // (fail-closed like the adult check everywhere: the catalog has none, this only makes sure).
    auto child = [](uint32_t h) { return std::binary_search(std::begin(zt::CHILD_ITEMS), std::end(zt::CHILD_ITEMS), h); };
    for (const auto& x : picked)
        if (!contains(out, x.h) && !child(x.h))
            out.push_back(x);
    for (const auto& [k, v] : w.was)
        if (!w.has(k) && !(bare && wd_cloth(k)))
            for (const auto& x : v)
                if (!contains(out, x.h) && !child(x.h))
                    out.push_back(x);
    return out;
}
// the same pieces, in any order
bool wd_same(const std::vector<Item>& a, const std::vector<Item>& b)
{
    if (a.size() != b.size())
        return false;
    for (const auto& i : a)
        if (!contains(b, i.h))
            return false;
    return true;
}
// the body wears what the set asks for
bool wd_satisfied(const std::vector<Item>& cur, const WearSet& w, bool bare) { return w.empty() || wd_same(wd_merge(cur, w, bare), cur); }
// what a body wears in kind k now
std::vector<Item> wd_worn_in(const std::vector<Item>& cur, int k)
{
    std::vector<Item> v;
    for (const auto& i : cur)
        if (wd_in_kind(k, i.h))
            v.push_back(i);
    return v;
}
void wd_write(FILE* f, const WearSet& w, const char* pre = "")
{
    for (const auto& [k, v] : w.kinds) {
        fprintf(f, "%swear %d", pre, k);
        for (const auto& x : v)
            fprintf(f, " %08x:%08x", x.h, x.v);
        fprintf(f, "\n");
    }
    for (const auto& [k, v] : w.was) {
        fprintf(f, "%swearwas %d", pre, k);
        for (const auto& x : v)
            fprintf(f, " %08x:%08x", x.h, x.v);
        fprintf(f, "\n");
    }
    for (const auto& [k, v] : w.base) {
        fprintf(f, "%swearbase %d", pre, k);
        for (const auto& x : v)
            fprintf(f, " %08x:%08x", x.h, x.v);
        fprintf(f, "\n");
    }
}
// one line of a file: true if it was a wardrobe line. Picks are the catalog's pieces of that kind, or what the one
// wore in it (a stacking kind keeps what was on); "was" lists any pieces. "piece" alone means the base variant.
bool wd_read_line(const char* line, WearSet& w)
{
    const bool was = !strncmp(line, "wearwas ", 8), base = !strncmp(line, "wearbase ", 9);
    if (!was && !base && strncmp(line, "wear ", 5))
        return false;
    const char* p = line + (was ? 8 : base ? 9 : 5);
    char* e = nullptr;
    const long k = strtol(p, &e, 10);
    if (e == p || k < 0 || k >= WD_N)
        return true;
    std::vector<Item> v;
    for (p = e; *p && v.size() < (base ? 128u : 64u);) {
        while (*p == ' ' || *p == '\t')
            ++p;
        if (!*p || *p == '\r' || *p == '\n')
            break;
        const unsigned long h = strtoul(p, &e, 16);
        if (e == p)
            break;
        p = e;
        unsigned long vv = WD_BASE;
        if (*p == ':') {
            vv = strtoul(p + 1, &e, 16);
            if (e == p + 1)
                break;
            p = e;
        }
        if (h && !wd_item_in(v, static_cast<uint32_t>(h)))
            v.push_back(Item{static_cast<uint32_t>(h), static_cast<uint32_t>(vv)});
    }
    if (was)
        w.was[static_cast<int>(k)] = std::move(v);
    else if (base)
        w.base[static_cast<int>(k)] = std::move(v);
    else
        w.kinds[static_cast<int>(k)] = std::move(v);
    return true;
}
WearSet g_wear;  // the edited main character's (g_cc_who): kept in their character file with the sliders
// A look of the other sex (Jason as a woman, Lucia as a man) has a wardrobe of its own: a man's shirt or beard never
// goes onto a woman's body, and a pick made for the one body is not lost to the other. g_wear is always the set for the
// body the character shows now (wd_sex_sync, wear_ui.inc); the other one waits here. In the character file the lines of
// the other sex's set start with "x" (xwear, xwearwas, xwearbase).
WearSet g_wear_alt;
bool g_wear_cross = false;  // g_wear is the set for the other sex's body now
void wd_write_both(FILE* f)
{
    wd_write(f, g_wear_cross ? g_wear_alt : g_wear);
    wd_write(f, g_wear_cross ? g_wear : g_wear_alt, "x");
}

// ---- The editor's wardrobe pages
struct WdPage {
    const char* tab;   // its name among the pages
    const char* what;  // "hair, beard ..." for the help line
    std::vector<int> kinds;
};
const WdPage WD_PAGES[] = {
    {"Hair and beard", "hair, beard, eyebrows and chest hair", {31, 32, 33, 34, 35, 41}},
    {"Makeup and nails", "makeup and nails", {36, 37}},
    {"Tattoos", "tattoos", {38}},
    {"Clothes", "clothes", {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 29, 10, 11, 12, 13, 14, 15, 16, 26, 27, 28, 30}},
    {"Jewellery and accessories", "jewellery, hats, glasses and accessories", {17, 18, 19, 20, 21, 22, 23, 24, 25, 39, 40, 42}},
};
constexpr int WD_NPAGES = static_cast<int>(std::size(WD_PAGES));
const char* const WD_SHORT[] = {"Tops", "Shirts", "Sweatshirts", "Hoodies", "Jackets", "Vests", "Bras", "Bodysuits", "Dresses", "Coveralls",
                                "Pants", "Shorts", "Skirts", "Bikini", "Leggings", "Shoes", "Socks", "Hats", "Helmets", "Masks",
                                "Glasses", "Headphones", "Necklaces", "Watches", "Bracelets", "Rings", "Gloves", "Bags", "Armor", "Outfits",
                                "Other", "Hairstyle", "Hair colour", "Beard", "Beard colour", "Eyebrows", "Makeup", "Nails", "Tattoos", "Piercings",
                                "Grills", "Chest hair", "Other"};
static_assert(std::size(WD_SHORT) == std::size(wd::CATS), "a short name for every kind");
