// SPDX-License-Identifier: GPL-3.0-or-later
// Synthetic library for garment_wardrobe.py. Use the real fit, picture,
// library and GLB code. The tiny model files are structural fixtures only.
#include "garment_studio/gs_pipeline.hpp"
#include "garment_studio/gs_export.hpp"

using namespace mgs;
static kit::Result make_kit(const Plan& p, const fs::path& job, const std::string& digest, const pool::File* picture)
{
    kit::Result k;
    k.name = picture ? "gp" + sha256_hex(digest + " " + hex64(picture->keys[picture->own])).substr(0,8) : pipe::kit_name(digest);
    k.dir = job / ("additem-" + k.name);
    require(fs::create_directory(k.dir), "expected a new kit folder");
    if (picture) {
        write_file_atomic(k.dir / "picture.ttpf", picture->bytes);
        write_text_atomic(k.dir / "picture.txt", picnote::text(picnote::of(picture->bytes, picture->keys, picture->own)));
    }
    const std::string tag = p.sex == 2 ? "f" : "m";
    const auto& donor = donor_of(p.kind);
    const std::string prefix = std::string(donor.host) + "_" + sex_tag(p.sex) + "_" + donor.suffix[p.sex-1] + "_";
    k.garment = "modmee_imp_" + k.name + "_" + tag;
    std::string plan = "item " + tag + "\nlabel " + p.label + " (import)\nkit " + hex32(joaat(k.garment)) + " " +
                       k.garment + "\ndonor " + donor.kit[p.sex-1] + "\nsex " + std::to_string(p.sex) + "\n";
    std::string index = "{", maps;
    std::vector<std::string> parts{"full"};
    if (p.kind == Kind::Vest) parts = {"c_full","c_alt_00","o_full","o_alt_00"};
    for (auto part : parts) {
        std::string base = k.garment + "_" + part;
        std::vector<uint8_t> data(272);
        put(data, 4, joaat(base));
        if (picture) {
            put(data, 32, material::SHADER);
            memcpy(&data[36], "atem", 4);
            put(data, 48, material::SYSTEM + 104);
            put(data, 64, material::SYSTEM + 80);
            put<uint32_t>(data, 80, 256);
            put(data, 88, material::COLOUR_PICTURE);
            put(data, 104, material::SYSTEM + 112);
            put(data, 160, material::SYSTEM + 208);
            put(data, 216, picture->keys[picture->own]);
        }
        for (auto suffix : {"+hi", "", "+lo"}) {
            const auto stem = base + suffix;
            data.back() = uint8_t(strlen(suffix));
            const auto file = zdd::loose_file(data, 256);
            write_file_atomic(k.dir / (stem + ".zdd"), file);
            plan += "file " + stem + ".zdd 288\n";
            if (index.size() > 1) index += ",";
            index += "\n \"" + stem + "\": {\"sha256\": \"" + sha256_hex(file) +
                     "\", \"bytes\": 288, \"header\": \"52534338b11f00000b01000011000000\", \"joaat_at\": 20}";
        }
        maps += "map " + hex64(name64(prefix + part)) + " " + base + " " + hex64(name64(base)) + "\n";
    }
    index += "\n}\n";
    write_text_atomic(k.dir / "additem.txt", plan + maps + "end\n");
    write_text_atomic(k.dir / "manifest.txt", index);
    k.manifest_sha256 = sha256_hex(index);
    return k;
}

int main(int argc, char** argv)
{
    if (argc != 2 || !fs::create_directory(argv[1])) return 2;
    const fs::path plugins = argv[1];
    std::vector<std::vector<uint8_t>> levels;
    for (int i = 0; i < bc1::LEVELS; ++i) levels.emplace_back(8 * pool::places(i).size(), uint8_t(i));
    const auto picture = pool::write(levels, Job{});
    for (int sex : {1, 2}) {
        const auto job = lib::jobs_dir(plugins) / lib::lead_key(sex);
        fs::create_directories(job);
        Plan plan;
        plan.sex = sex;
        plan.kind = sex == 1 ? Kind::Vest : Kind::Top;
        plan.label = sex == 1 ? "Work vest" : "Cotton top";
        plan.source = "/private/original.glb";
        plan.source_sha256 = sha256_hex("test");
        plan.source_size = 4;
        plan.parts = {0};
        plan.credit = "Example artist and source";
        Fitted f;
        f.kind = plan.kind;
        f.sex = sex;
        f.pos = {{0,0,0}, {1,0,0}, {0,1,0}};
        f.idx = f.weld = {0,1,2};
        f.nrm.resize(3, {0,0,1});
        f.region.resize(3);
        f.uv.resize(3);
        f.joint.resize(3);
        f.weight.resize(3);
        f.colours = f.auto_colours = {{255,255,255}};
        const auto fit = mgf_write(f);
        write_file_atomic(job / "fit.mgf", fit);
        const auto plain = make_kit(plan, job, sha256_hex(fit), nullptr);
        std::optional<kit::Result> shown;
        if (sex == 2) shown = make_kit(plan, job, sha256_hex(fit), &picture);
        const auto e = lib::save(plugins, plan, job, plain, {}, shown);
        require(lib::check(e.dir).ok && lib::list(plugins, sex).size() == 1, "library round trip failed");
        require(exporting::garment(plugins, sex, e.id).credit == plan.credit, "GLB export lost credits");
    }
}
