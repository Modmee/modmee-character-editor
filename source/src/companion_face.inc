// Script thread. Keep the player's profile and backend owner untouched.
// Follow only Lucia's actual story head, never an address from a pool scan alone.
static bool fs_lucia_head(uintptr_t at)
{
    uint8_t header[0x80];
    FmBlob b{};
    return at && fm_read(at, header, sizeof header) && fm_parse(at, header, b) &&
           (b.nrm8 == 0x801281ed23f92389ull || b.nrm8 == 0x801281edbef24a2bull);
}

static bool fs_companion_ready()
{
    return g_fs_mesh_ready && g_lead_scan.ready && !g_fmf.state.load() &&
           g_who_played == PERSCHAR_JASON && g_cc_who == PERSCHAR_JASON &&
           g_cfg.custom_looks && !g_load_screen && !g_load_now && !g_bs_on &&
           !g_subj.on && !g_cc.open && !g_pe.on && !g_hl_transition &&
           !g_story_editor_hide && !g_gt_test && who_fresh() && !bs_game_switching();
}

static void fs_companion_tick()
{
    static double next = 0, next_scan = 0, next_log = 0;
    static CfIdentity previous{};
    static double visit = 0;
    if (g_now < next) return;
    next = g_now + 0.75;
    if (!fs_companion_ready()) { previous = {}; return; }

    auto& head = g_fmh[0];
    const auto* profile = fs_vals_of(PERSCHAR_LUCIA);
    std::vector<float> want;
    bool any = false;
    for (int i = 0; i < FS_N; ++i) {
        if (FS_CTLS[i].mesh < 0) continue;
        want.push_back(std::clamp(profile[i], FS_CTLS[i].lo, FS_CTLS[i].hi));
        any |= want.back() != 0;
    }
    if (!any && !head.mine && !head.display.pending) return;

    const auto mine = real_player_ptr();
    const auto me = real_player_ped();
    if (!mine || !me.valid() || !story_model(PERSCHAR_JASON, mine)) return;
    CfIdentity key{};
    uintptr_t at = 0, model = 0;
    const auto candidate = [&](uint64_t hash) {
        for (const auto& [p, handle] : g_lead_scan.find(hash, me)) {
            if (!p || p == mine || p == cc_doll_ptr() || p == g_doll_leaving || p == g_tw_ptr ||
                bs_same(me, handle) || wself_standin(p, handle) || pg_listed(p) ||
                bs_is_body(handle) || !gt_ped_live(p)) continue;
            const auto it = g_editor_peds.find(p);
            if (it != g_editor_peds.end() && (it->second <= 0 || g_now < it->second)) continue;
            const auto k = cf_key(p, handle, PERSCHAR_LUCIA);
            if (!k.actor || k.model != hash) continue;
            uintptr_t named = 0;
            const auto stream = fm_ped_head(p, &named);
            if (!stream || !named) {
                if (any && g_now >= next_scan && fm_ped_unknown(p)) {
                    next_scan = g_now + 60;
                    fm_find_start(false);
                }
                continue;
            }
            if (!fs_lucia_head(stream)) continue;
            if (at && at != stream) return false;
            if (!at) { at = stream; model = named; key = k; }
        }
        return true;
    };
    if (!candidate(LeadScan::lucia) ||
        (g_lucia_model && g_lucia_model != LeadScan::lucia && !candidate(g_lucia_model)) ||
        !at || at == g_fmh[1].at) {
        previous = {};
        return;
    }
    const auto attached = [&]() {
        uintptr_t named = 0;
        return key.load == g_load_over_gen && cf_current(key) && fs_companion_ready() &&
               mine == real_player_ptr() && story_model(PERSCHAR_JASON, mine) &&
               gt_ped_live(key.actor) && fm_ped_head(mine) != at &&
               fm_ped_head(key.actor, &named) == at && named == model && fs_lucia_head(at);
    };
    if (!attached()) return;
    if (head.at != at || !fm_head_there(head)) {
        // Never restore through an old address. fm_head_route recognises our
        // own positions on re-entry and recovers the saved original.
        head = FmHead{};
        fm_head_route(0, at);
        if (head.at != at || !fm_head_there(head)) return;
    }
    if (!(key == previous) || model != head.model) ++visit;
    previous = key;
    head.model = model;
    const appearance::Owner owner{key.actor, PERSCHAR_LUCIA, key.load, visit, true};
    const auto present = [&]() {
        const bool ok = attached() && fm_present(head, head.mine ? head.cur : head.orig);
        head.display.record(owner, ok);
        return ok;
    };
    if (!fm_holds(head, head.mine ? head.cur : head.orig)) {
        // Only a known game reset may be overwritten. Leave foreign edits alone.
        if (!head.mine || !fm_holds(head, head.orig)) return;
        head.mine = false;
        head.cur.clear();
        head.applied.clear();
        head.display = {};
        g_fm_ours.erase(at);
    }
    if (head.applied == want) {
        if (g_ml_direct >= 0 && head.display.due(owner)) present();
        return;
    }
    uint32_t moved = 0;
    float most = 0;
    std::vector<uint64_t> out;
    if (any) {
        FsLm m;
        if (!fs_landmarks(head, m)) return;
        out = fs_deform(head, want, m, moved, most);
    } else {
        if (!head.mine) return;
        out = head.orig;
    }
    const auto& expected = head.mine ? head.cur : head.orig;
    if (!attached()) return;
    if (out != expected &&
        FaceBackend1021::replace(head, expected, out) != FaceBackend1021::Result::Written) return;
    head.applied = want;
    head.mine = any;
    if (any) {
        head.cur = std::move(out);
        g_fm_ours[at] = FmOurs{head.orig, head.cur};
    } else {
        head.cur.clear();
        g_fm_ours.erase(at);
    }
    const bool sent = present();
    if (g_now >= next_log) {
        next_log = g_now + 3;
        logf("face companion: Lucia while playing Jason - %u of %u vertices moved, max %.1f mm, refresh %s",
             moved, head.n, most * 1000.f, sent ? "submitted" : "pending");
    }
}
