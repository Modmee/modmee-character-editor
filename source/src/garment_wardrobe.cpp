// SPDX-License-Identifier: GPL-3.0-or-later
// Optional offline authoring tool. Read one current Garment Studio entry and
// write a fresh, manifest-only ViceFramework v1 draft. See GARMENT-STUDIO.md.
#include "garment_studio/gs_pipeline.hpp"
#include "garment_studio/gs_export.hpp"
#include <charconv>

namespace {
using namespace mgs;
const char* usage =
    "garment_wardrobe --entry SAVED_FOLDER --out EXISTING_FOLDER/creator.collection\n"
    "  --item permanent_key --appearance plain|picture --author TEXT --finish TEXT\n"
    "  --price DOLLARS --supplier HEX --rack HEX --anchor HEX [--template HEX] [--name TEXT]\n"
    "  [--layer auto|under_top|top|outerwear|under_bottom|bottom|one_piece|accessory]\n"
    "Use an existing parent folder outside plugins. The new directory must not exist.";

bool device(const std::string& s)
{
    return s == "con" || s == "prn" || s == "aux" || s == "nul" ||
           (s.size() == 4 && (s.starts_with("com") || s.starts_with("lpt")) && s[3] >= '0' && s[3] <= '9');
}
bool token(const std::string& s)
{
    return !s.empty() && s.size() <= 24 && s[0] >= 'a' && s[0] <= 'z' && !device(s) &&
           s.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_") == s.npos;
}
uint32_t catalog(const std::string& s)
{
    uint64_t n = 0;
    require(s.size() == 8 && parse_hex(s, n) && n && n != UINT32_MAX, "Use eight hex digits for each non-reserved catalogue ID.");
    return uint32_t(n);
}
std::string label(const std::string& s, size_t limit)
{
    require(!s.empty() && s.size() <= limit && trim(s) == s, "Check label length in UTF-8 bytes and remove padding.");
    // argv can contain arbitrary bytes on POSIX. Never replace an invalid label silently.
    for (size_t i = 0; i < s.size();) {
        const auto c = uint8_t(s[i++]);
        if (c >= 32 && c < 127) continue;
        require(c >= 0xc2 && c <= 0xf4 && i < s.size(), "Control or invalid UTF-8 in a label.");
        const auto next = uint8_t(s[i]);
        require(!(c == 0xe0 && next < 0xa0) && !(c == 0xed && next >= 0xa0) &&
                !(c == 0xf0 && next < 0x90) && !(c == 0xf4 && next >= 0x90), "Invalid UTF-8 in a label.");
        for (int n = c < 0xe0 ? 1 : c < 0xf0 ? 2 : 3; n; --n)
            require(i < s.size() && (uint8_t(s[i++]) & 0xc0) == 0x80, "Invalid UTF-8 in a label.");
    }
    return exporting::quoted(s);
}

fs::path local(const std::string& path)
{
    auto p = from_u8(path);
    require(!p.empty(), "Choose a local path.");
    for (const auto& part : p) require(part != "..", "Use paths without ..");
    p = fs::absolute(p).lexically_normal();
#ifdef _WIN32
    const auto drive = p.root_name().native();
    require(drive.size() == 2 && drive[1] == L':', "Choose a local drive.");
#endif
    return p.has_filename() ? p : p.parent_path();
}
void ordinary(const fs::path& p)
{
    require(!fs::is_symlink(fs::symlink_status(p)), "Links are not supported.");
#ifdef _WIN32
    const DWORD attr = GetFileAttributesW(p.c_str());
    require(attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_REPARSE_POINT), "Choose an ordinary local file or folder.");
#endif
}
void folders(const fs::path& dir, const fs::path& exclude = {})
{
    fs::path p = dir.root_path();
    for (const auto& part : dir.relative_path()) {
        p /= part;
        ordinary(p);
        require(fs::is_directory(p), "Expected an existing folder.");
        require(exclude.empty() || !fs::equivalent(p, exclude), "Choose a draft folder outside plugins.");
    }
}
std::string text(const fs::path& path, size_t cap = 65536)
{
    ordinary(path);
    auto s = read_text(path, cap);
    require(s.find('\0') == s.npos, "Unexpected NUL in garment metadata.");
    return s;
}
void settings(const fs::path& plugins, bool picture)
{
    const auto path = plugins / "modmee.ini";
    if (fs::symlink_status(path).type() == fs::file_type::not_found) return;
    ordinary(path);
    auto raw = read_text(path, 1 << 20);
    const bool wide = raw.starts_with("\xff\xfe") || raw.starts_with("\xfe\xff");
    require(wide ? raw.size() % 2 == 0 : raw.find('\0') == raw.npos, "Check modmee.ini encoding.");
    modmee::settings_text(raw);
    for (const auto& line : split(raw, '\n')) {
        auto setting = lower(line.substr(0, line.find_first_of("#;")));
        std::erase_if(setting, [](char c) { return c == ' ' || c == '\t' || c == '\r'; });
        if (setting.starts_with("game_wardrobe="))
            require(setting == "game_wardrobe=0" || setting == "game_wardrobe=false" || setting == "game_wardrobe=off",
                    "Conflicting wardrobe owner. Keep game_wardrobe=0 for ViceFramework.");
        if (picture) {
            const auto eq = line.find('=');
            if (eq == line.npos || trim(line.substr(0, eq)) != "garment_picture") continue;
            const auto v = trim(line.substr(eq + 1));
            require(v == "1" || v == "on" || v == "true" || v == "yes", "A picture link needs garment_picture=1.");
        }
    }
}

// Check the actual files behind the Modmee link. Only open names derived from
// the saved fit, donor and appearance. Never follow paths from plan.txt.
void model(const fs::path& dir, const std::string& stem, const json::Value& meta, uint64_t picture, std::string& files)
{
    const auto path = dir / (stem + ".zdd");
    ordinary(path);
    require(u8(path).size() <= 250, "Model path exceeds 250 UTF-8 bytes.");
    const auto data = read_file(path, 64 << 20, "garment level");
    require(data.size() >= 160 && meta.is_obj() && meta.size() == 4 && meta["bytes"].index() == int64_t(data.size()) &&
            meta["sha256"].str() == sha256_hex(data), "Missing or changed garment level.");
    const size_t system = Bytes(data).u32(8) & ~15u, gpu = Bytes(data).u32(12) & ~15u;
    const auto header = zdd::rsc8_header(system, gpu);
    std::string hex;
    for (auto b : header) hex += hex32(b).substr(6);
    require(system >= 128 && gpu && system + gpu + 16 == data.size() && std::equal(header.begin(), header.end(), data.begin()) &&
            meta["header"].str() == hex, "Expected a loose B1 garment.");
    const auto at = zdd::base_offset(data, stem);
    const auto key = joaat(stem.substr(0, stem.find('+')));
    require(key && key != UINT32_MAX && at >= 16 && at == meta["joaat_at"].index(), "Wrong or ambiguous embedded model name.");
    if (picture)
        require(material::picture_of({data.begin() + 16, data.begin() + 16 + system}, system) == picture,
                "Model material names a different picture.");
    files += "file " + stem + ".zdd " + std::to_string(data.size()) + "\n";
}

uint32_t kit_id(const lib::Entry& e, bool picture)
{
    const auto& key = picture ? e.picture_kit : e.kit_name;
    require(!key.empty(), "Requested kit missing. Build and save it in Custom clothing.");
    const auto dir = e.dir / ("additem-" + key);
    ordinary(dir);
    uint64_t texture = 0;
    if (picture) {
        const auto note = picnote::parse(text(dir / picnote::NOTE_NAME, 4096));
        ordinary(dir / picnote::PICTURE_NAME);
        const auto bytes = read_file(dir / picnote::PICTURE_NAME, picnote::MOST, "picture");
        require(picnote::wrong(note, bytes).empty() && pool::head(bytes).own == note.own, "Picture and note disagree.");
        (void)pool::read(bytes);
        texture = note.key();
        require(key == "gp" + sha256_hex(e.fit_sha256 + " " + hex64(texture)).substr(0, 8), "Wrong picture kit for this fit.");
    } else {
        require(key == pipe::kit_name(e.fit_sha256), "Wrong plain kit for this fit.");
    }
    const auto manifest = text(dir / "manifest.txt", 1 << 20);
    require(sha256_hex(manifest) == (picture ? e.picture_manifest_sha256 : e.kit_manifest_sha256), "Kit manifest changed.");
    const auto index = json::parse(manifest);
    const auto& donor = donor_of(e.kind);
    const int slot = e.sex - 1;
    const std::string tag = e.sex == 2 ? "f" : "m";
    const std::string name = "modmee_imp_" + key + "_" + tag;
    const auto hash = joaat(name);
    require(hash && hash != UINT32_MAX, "Reserved kit ID.");
    const auto base = std::string(donor.host) + "_" + sex_tag(e.sex) + "_" + donor.suffix[slot];
    std::vector<std::string> parts{"full"};
    if (donor.parts == 4) parts = {"c_full", "c_alt_00", "o_full", "o_alt_00"};
    require(index.is_obj() && index.size() == 3 * parts.size(), "Incomplete garment level set.");
    std::string files, maps;
    for (const auto& part : parts) {
        const auto stem = name + "_" + part;
        for (auto suffix : ref::LODS) model(dir, stem + suffix, index[stem + suffix], texture, files);
        maps += "map " + hex64(name64(base + "_" + part)) + " " + stem + " " + hex64(name64(stem)) + "\n";
    }
    // Accept only the plan produced by this version of Garment Studio.
    const auto expected = "item " + tag + "\nlabel " + label_text(e.label, 35) + " (import)\nkit " + hex32(hash) +
                          " " + name + "\ndonor " + donor.kit[slot] + "\nsex " + std::to_string(e.sex) + "\n" + files + maps + "end\n";
    require(text(dir / "additem.txt", 1 << 20) == expected, "Unexpected kit, donor, actor, file list or maps.");
    return hash;
}

lib::Entry saved(const fs::path& dir)
{
    const auto entry = text(dir / "entry.txt");
    auto e = lib::parse_entry(entry);
    e.dir = dir;
    require(entry == lib::entry_text(e) && !device(e.id) && e.id == u8(dir.filename()) &&
            u8(dir.parent_path().filename()) == lib::lead_key(e.sex), "Check the entry format, saved ID and lead folder.");
    const auto plan = text(dir / "plan.txt");
    require(sha256_hex(plan) == e.plan_sha256, "Saved plan changed.");
    const auto p = parse_plan(plan);
    require(p.sex == e.sex && p.kind == e.kind && p.credit == e.credit && p.source_sha256 == e.source_sha256 &&
            e.id == slug(e.label) + "-" + p.shape_key().substr(0, 8), "Plan and entry disagree.");
    if (!e.credit.empty())
        require(text(dir / "CREDIT.txt", 4096) == e.credit + "\nAdapted in Modmee (mesh selection, fitting and colours).\n", "Credits changed.");
    ordinary(dir / "fit.mgf");
    const auto data = read_file(dir / "fit.mgf", 64 << 20, "fit");
    require(sha256_hex(data) == e.fit_sha256, "Saved fit changed.");
    const auto f = mgf_read(data);
    require(f.sex == e.sex && f.kind == e.kind && !f.idx.empty() && f.real_body == e.real_body &&
            int(f.colours.size()) == e.regions, "Fit and entry disagree.");
    return e;
}

void draft(const std::vector<std::string>& args)
{
    std::map<std::string, std::string> opts;
    const std::set<std::string> keys{"--entry", "--out", "--item", "--appearance", "--author", "--finish", "--name",
                                     "--price", "--supplier", "--rack", "--anchor", "--template", "--layer"};
    for (size_t i = 0; i < args.size(); i += 2)
        require(i + 1 < args.size() && keys.count(args[i]) && opts.emplace(args[i], args[i+1]).second, usage);
    for (const auto& k : keys)
        if (k != "--layer" && k != "--template" && k != "--name") require(opts.count(k), usage);
    const auto dir = local(opts.at("--entry")), out = local(opts.at("--out"));
    const auto library = dir.parent_path().parent_path(), plugins = library.parent_path().parent_path();
    require(library.filename() == "library" && library.parent_path().filename() == "modmee_garments",
            "Select the saved folder under modmee_garments/library/lucia or jason.");
    folders(dir);
    folders(out.parent_path(), plugins);
    const auto ns = u8(out.filename()), item = opts.at("--item"), appearance = opts.at("--appearance");
    const auto names = split(ns, '.');
    require(names.size() == 2 && token(names[0]) && token(names[1]) && token(item), "Invalid creator.collection or item key.");
    require(appearance == "plain" || appearance == "picture", "Choose plain or picture.");
    const bool picture = appearance == "picture";
    settings(plugins, picture);
    const auto e = saved(dir);
    const auto author = label(opts.at("--author"), 80), finish = label(opts.at("--finish"), 64);
    const auto name = label(opts.count("--name") ? opts.at("--name") : e.label, 64);
    require(name != finish, "Name and finish must differ.");
    const auto& amount = opts.at("--price");
    unsigned price = 0;
    auto [end, err] = std::from_chars(amount.data(), amount.data() + amount.size(), price);
    require(err == std::errc{} && end == amount.data() + amount.size() && price >= 1 && price <= 10000000, "Use a whole price from 1 to 10000000.");
    const auto supplier = catalog(opts.at("--supplier")), rack = catalog(opts.at("--rack")), anchor = catalog(opts.at("--anchor"));
    const auto base = opts.count("--template") ? catalog(opts.at("--template")) : anchor;
    const auto layer = opts.count("--layer") ? opts.at("--layer") : "auto";
    const std::set<std::string> roles{"auto","under_top","top","outerwear","under_bottom","bottom","one_piece","accessory"};
    require(roles.count(layer) != 0, "Unknown wardrobe layer.");
    // The two documented shop presets have fixed actors and layers.
    for (auto id : {base,anchor}) {
        if (id == 0x56d431cbu) require(e.sex == 2 && (layer == "auto" || layer == "top"), "Use a Lucia top with this preset.");
        if (id == 0x058c8f69u) require(e.sex == 1 && (layer == "auto" || layer == "outerwear"), "Use Jason outerwear with this preset.");
    }
    const auto explicitLayer = layer == "auto" ? std::string{} : ", \"layer\": \"" + layer + "\"";
    const auto sku = joaat("vf." + ns + "." + item);
    const auto donor = catalog(donor_of(e.kind).kit[e.sex - 1]);
    require(sku && sku != UINT32_MAX && sku != 0xcd85e7ccu && sku != base && sku != anchor && sku != donor,
            "Reserved product ID or stock collision.");
    const auto plain = kit_id(e, false);
    const auto kit = picture ? kit_id(e, true) : plain;
    require((!picture || kit != plain) && sku != kit && sku != plain && kit != donor && plain != donor && kit != base && kit != anchor &&
            plain != base && plain != anchor, "Product, kit or stock ID collision.");

    const auto json = "{\n  \"version\": 1,\n  \"namespace\": \"" + ns + "\",\n  \"author\": " + author +
        ",\n  \"items\": [{\n    \"id\": \"" + item + "\", \"actor\": \"" + lib::lead_key(e.sex) +
        "\",\n    \"name\": " + name + ", \"finish\": " + finish + ",\n    \"template\": \"" + hex32(base) + "\"" + explicitLayer +
        ", \"price\": " + std::to_string(price) + ",\n    \"shop\": {\"supplier\": \"" + hex32(supplier) +
        "\", \"rack\": \"" + hex32(rack) + "\", \"anchor\": \"" + hex32(anchor) +
        "\"},\n    \"source\": {\"type\": \"modmee\", \"entry\": \"" + e.id + "\", \"appearance\": \"" + appearance + "\"}\n  }]\n}\n";
    require(fs::create_directory(out), "Choose a new namespace folder. Existing drafts are never replaced.");
    write_text_atomic(out / "wardrobe.json", json);
    printf("Draft only: product %s, %s %s kit %s. Check the shop and kit residency in game.\n",
           hex32(sku).c_str(), lib::lead_key(e.sex), appearance.c_str(), hex32(kit).c_str());
    if (!picture && e.has_picture()) puts("F5 may load the picture kit first. A plain link needs the plain kit resident.");
}
} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t** argv)
#else
int main(int argc, char** argv)
#endif
{
    try {
        std::vector<std::string> args;
        for (int i = 1; i < argc; ++i) args.push_back(mgs::u8(std::filesystem::path(argv[i])));
        if (args.size() == 1 && args[0] == "--help") {
            puts(usage);
            return 0;
        }
        draft(args);
        return 0;
    } catch (const std::exception& ex) {
        fprintf(stderr, "No draft: %s\n", ex.what());
        return 1;
    }
}
