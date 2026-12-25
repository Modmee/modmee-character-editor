// One person of the world (one_person.inc): the row that saves for them only, and "Changing room" on the Character page.
// Under each "Apply to all" row, when the person was picked beside you and can be told apart. Nobody else changes, so
// one press is enough.
void one_row(CcView& v)
{
    if (g_pe.on && g_npc.one && g_npc.model == g_pe.model)
        cc_row(v, 0, "Save for this person only", A_PE_SAVE_ONE, g_pe.session,
               g_pe.dirty ? (g_pe.skin ? "without the skin tone" : "") : g_pe.one ? "saved" : "", g_pe.dirty);
}
// The card "Changing room" pressed: as The nearest person, and their clothes open once their copy is ready.
void one_room()
{
    cc_who_ask(4);
    g_one_room = g_doll.want && g_npc.ptr && g_doll.model == g_npc.model && g_doll.want_who == g_npc.who;
}
