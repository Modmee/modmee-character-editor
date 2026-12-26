// One frame at a time, including the peaks hidden by a per-minute average.
// Counters cover script-thread calls only. The fixture runs at 60 Hz.
void burst(const char* label, int frames)
{
    game = {}, searches = 0;
    const long before = sent;
    long peak = 0;
    for (int i = 0; i < frames; ++i) {
        const auto last = game.reads;
        run(1./120);  // one 1/60 step
        peak = std::max(peak, game.reads - last);
    }
    printf("  %s: %d frames, %ld reads (peak %ld), %ld player lookups, %ld crowd walks, %ld writes, %ld submits, %d searches\n",
           label, frames, game.reads, peak, game.players, game.crowds, game.writes, sent - before, searches);
    CHECK(!game.faults && !game.queries);
}
void bursts()
{
    auto w = world(WOMAN);
    look = 0;
    start(w);
    const auto on = words(w.head);
    burst("steady", 3600);
    CHECK(game.players < 600 && !game.writes && !game.crowds);
    for (int i = 0; i < 12; ++i) {
        auto pieces = clothes();
        pieces.push_back(model(blob_head()));
        person(pieces, WOMAN);
    }
    burst("cold crowd", 600);
    CHECK(game.reads < 600 && !game.crowds && !game.writes && words(w.head) == on);
    // A mission donor shares the head. Both restrictive modes must still find it.
    person({w.head_model}, WOMAN);
    for (int i = 0; i < 2; ++i) {
        g_cfg.face_shared = i != 0;
        g_pe.on = i != 0;
        burst("sharing refused", 70);
        CHECK(game.crowds && words(w.head) == w.orig && shown == w.orig);
        g_cfg.face_shared = true;
        g_pe.on = false;
        run(1.2);
        CHECK(words(w.head) == on && shown == on);
    }
    peds[0].second = 0;
    look = -1;
    run(1.2);
    CHECK(words(w.head) == w.orig);  // unknown model still refuses
}
void missing()
{
    auto w = world();
    start(w);
    const auto on = words(w.head);
    const auto before = sent;
    poke(w.head_model.inner + 0x368, uint64_t(0));
    g_fs_v[3] *= -.5f;
    burst("missing with pending edit", 90);
    CHECK(game.reads < 7000 && !game.writes && sent == before && words(w.head) == on);
    g_fs_v[3] *= -.5f;  // newest value wins
    poke(w.head_model.inner + 0x368, uint64_t(w.head));
    int frames = 0;
    while (sent == before && frames < 60) run(1./120), ++frames;
    printf("  recovered after %d frames\n", frames);
    CHECK(frames <= 14 && sent == before + 1 && shown != on && shown == words(w.head));
    const auto edited = shown;
    run(2);
    CHECK(shown == edited && sent == before + 1);
    // The game replaces the positions without replacing the stream.
    copy_in(w.head + 0x80, w.orig.data(), w.orig.size() * 8);
    burst("game put originals back", 65);
    CHECK(game.writes == 1 && shown == edited && words(w.head) == edited && sent == before + 2);
}
void handoff()
{
    auto w = world();
    start(w);
    const auto on = words(w.head);
    long before = sent;
    // A replaced model can reference the same CPU stream on the same actor.
    // Its new renderer copy starts with stock positions.
    const auto replacement = model(w.head);
    for (int l = 0; l < 3; ++l) poke(w.me.list + 4 * 0x50 + l * 0x18, replacement.at);
    shown = w.orig;
    burst("model replaced", 125);
    CHECK(sent == before + 1 && !game.writes && shown == on);
    // A cutscene body with the same model, then back to the played one.
    const auto other = person({replacement}, LUCIA);
    for (auto p : {other.ped, w.me.ped}) {
        body = p;
        shown = w.orig;
        before = sent;
        burst("cutscene handoff", 65);
        CHECK(sent == before + 1 && !game.writes && shown == on);
    }
    for (int i = 0; i < 4; ++i) {
        editor = true;
        g_subj = {true, false, other.ped, g_who_played, g_who_played, g_now};
        before = sent;
        run(1.1);
        CHECK(sent == before + 1 && shown == on);
        editor = false;
        g_subj = {};
        run(1.1);
        CHECK(sent == before + 2 && shown == on && !game.writes);
    }
    // A short black screen can start and end between mesh ticks. A model
    // dismissed as clothing must not mask a newly loaded head at that address.
    const auto first = [&] {
        uintptr_t m = 0;
        copy_out(&m, w.me.list, sizeof m);
        return m;
    }();
    uintptr_t inner = 0;
    copy_out(&inner, first + 0xb0, sizeof inner);
    const auto loaded = blob_head();
    const auto loaded_orig = words(loaded);
    poke(inner + 0x368, loaded);
    ++g_load_over_gen;
    run(1.2);
    CHECK(words(w.head) == w.orig && words(loaded) != loaded_orig && shown == words(loaded));
    poke(inner + 0x368, uint64_t(0));
    run(1.2);
    CHECK(words(loaded) == loaded_orig && words(w.head) == on && shown == on);

    switching = true;
    run(.5);
    g_who_played = PERSCHAR_JASON;
    peds[0].second = CC_DOLL_JASON;
    const auto new_head = blob_head();
    const auto orig = words(new_head);
    // Same actor and model addresses reused for the other lead.
    poke(replacement.inner + 0x368, new_head);
    ++g_load_over_gen;
    before = sent;
    run(.5);
    switching = false;
    run(7.8);
    CHECK(sent == before && words(new_head) == orig);
    run(1.3);
    CHECK(sent == before + 1 && words(new_head) != orig && shown == words(new_head));
}
