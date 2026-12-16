/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the undo and the A/B compare of an FX slot, MIDI's slice and drum notes, the pattern picker. (SEQ's page is
 * the session editor, ui/edit.c, since 16 Dec 2026; its HITS and its KICK, SNARE and HAT lanes were here.)
 * (Part of app.c's unity: included there in order.) */

#define EDIT_SNAP 136u                   /* an edit snapshot's bytes: the largest target (an FX slot) */
typedef struct {
    brk_fxslot_t slot;
    union {                              /* a DUB slot's snapshot (dub), else its MB COMP detail */
        brk_mbc_t mbc;
        struct { dub_q_t q; uint8_t preset; } dub;
    } u;
    brk_fxx_t fxx;
} undo_fx_t;
typedef struct {
    uint8_t valid, kind, index, side, swapped, dub;
    uint16_t size;
    uint32_t when, what;
    uint8_t bytes[EDIT_SNAP];
} edit_snapshot_t;
_Static_assert(sizeof(undo_fx_t) <= EDIT_SNAP, "one edit snapshot holds an FX slot");
/* Bounded snapshots: one target at a time, never sample buffers or the whole settings bank. */
static edit_snapshot_t undo_edit, ab_edit;
static uint32_t n_slices(void)
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    return b && b->nslices < 16u ? b->nslices : 16u;
}
static pat_t *pat_now(void) { return &pats.p[set.pattern % NPAT]; }
static int ab_matches(uint8_t kind, uint8_t index)
{
    if (!ab_edit.valid)
        return 0;
    return ab_edit.kind == kind && ab_edit.index == index;
}
static void fx_snap_read(uint32_t k, undo_fx_t *x, uint8_t dub)
{
    x->slot = (*chs(k));
    if (dub) {
        x->u.dub.q = set.dub_snap[k];
        x->u.dub.preset = set.dub_preset[k];
    } else
        x->u.mbc = (*chm(k));
    x->fxx = (*chx(k));
}
static void fx_snap_write(uint32_t k, const undo_fx_t *x, uint8_t dub)
{
    (*chs(k)) = x->slot;
    if (dub) {
        set.dub_snap[k] = x->u.dub.q;
        set.dub_preset[k] = x->u.dub.preset;
        dub_mirror_legacy(k);
    } else
        (*chm(k)) = x->u.mbc;
    (*chx(k)) = x->fxx;
}
static void undo_mark_fx(uint32_t what, uint32_t slot)
{
    undo_fx_t x;
    uint8_t *p = (uint8_t *)&x;
    uint32_t i, now = plat_ms();
    if (!undo_edit.valid || undo_edit.kind != SNAP_FX || undo_edit.index != (slot % BRK_FX_SLOTS) ||
        undo_edit.what != what || !undo_edit.when || now - undo_edit.when > 1500u) {
        undo_edit.dub = (uint8_t)(chs(slot % BRK_FX_SLOTS)->type == FXT_DELAY);
        fx_snap_read(slot % BRK_FX_SLOTS, &x, undo_edit.dub);
        for (i = 0; i < sizeof x; i++)
            undo_edit.bytes[i] = p[i];
        undo_edit.valid = 1u;
        undo_edit.kind = SNAP_FX;
        undo_edit.index = (uint8_t)(slot % BRK_FX_SLOTS);
        undo_edit.size = (uint16_t)sizeof x;
        undo_edit.what = what;
    }
    undo_edit.when = plat_ms();
    if (ab_matches(SNAP_FX, (uint8_t)(slot % BRK_FX_SLOTS)) && !ab_edit.swapped)
        ab_edit.side = 1u;
}
static void undo_swap(void)
{
    undo_fx_t x;
    uint32_t i;
    char detail[24] = "FX SLOT ";
    if (!undo_edit.valid) {
        app_warn("UNDO", "NOTHING YET");
        return;
    }
    fx_snap_read(undo_edit.index, &x, undo_edit.dub);
    for (i = 0; i < sizeof x; i++) {
        uint8_t t = ((uint8_t *)&x)[i];
        ((uint8_t *)&x)[i] = undo_edit.bytes[i];
        undo_edit.bytes[i] = t;
    }
    fx_snap_write(undo_edit.index, &x, undo_edit.dub);
    settings_apply();
    int_text((int32_t)undo_edit.index + 1, detail + 8);
    undo_edit.when = 0u;
    ab_invalidate();                     /* the compare snapshot may no longer describe the restored edit state */
    set_dirty = 1u;
    app_say("UNDO", detail);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void ab_invalidate(void)
{
    ab_edit.valid = 0u;
}
static int ab_swap_fx(uint32_t slot)
{
    undo_fx_t x;
    uint8_t *p = (uint8_t *)&x;
    uint32_t i, k = slot % BRK_FX_SLOTS;
    if (!ab_edit.valid || ab_edit.kind != SNAP_FX || ab_edit.index != k || ab_edit.size != sizeof x) {
        ab_edit.dub = (uint8_t)(chs(k)->type == FXT_DELAY);
        fx_snap_read(k, &x, ab_edit.dub);
        for (i = 0; i < sizeof x; i++)
            ab_edit.bytes[i] = p[i];
        ab_edit.valid = 1u;
        ab_edit.kind = SNAP_FX;
        ab_edit.index = (uint8_t)k;
        ab_edit.side = 0u;
        ab_edit.swapped = 0u;
        ab_edit.size = (uint16_t)sizeof x;
        undo_edit.when = 0u;
        return 0;
    }
    fx_snap_read(k, &x, ab_edit.dub);
    for (i = 0; i < sizeof x; i++) {
        uint8_t t = p[i];
        p[i] = ab_edit.bytes[i];
        ab_edit.bytes[i] = t;
    }
    fx_snap_write(k, &x, ab_edit.dub);
    settings_apply();
    ab_edit.swapped = 1u;
    ab_edit.side ^= 1u;
    undo_edit.when = 0u;
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    return ab_edit.side ? 2 : 1;
}
static int playing_now(void)
{
    brk_status_t st;
    brk_status_ctx(ch_engine, &st);
    return st.playing;
}
static void midi_slice(int s, int on, uint32_t vel)   /* a note 48..63: as the white key, at its velocity (REC: recorded
                                          * as played) */
{
    rc_key_vel(s, on, vel);
}
static void midi_drum(uint32_t r)        /* a drum note: its role's slice now (REC: recorded as played) */
{
    rc_role(r);
}
static void pattern_go(int32_t want)      /* pattern want (playing: at the loop's end); a program change out */
{
    int wait = playing_now() && set.play_mode != PM_PLAY;   /* (PLAY mode: picked at once, for SONG) */
    midi_send3(0xC0u, (uint32_t)want, 0u, MO_PC);
    if (wait)
        pat_next = (int8_t)want;         /* (rc_poll turns to it at the end of the one playing) */
    else {
        set.pattern = (uint8_t)want;
        pat_apply();
        set_dirty = 1u;
    }
    say_int(wait ? "NEXT PATTERN" : "PATTERN", want + 1, "");
    ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
}
static void pattern_pick(int32_t d)      /* PRESETS: the next or previous pattern */
{
    int32_t cur = pat_next >= 0 ? pat_next : set.pattern;
    pattern_go((cur + (d > 0 ? 1 : (int32_t)NPAT - 1)) % (int32_t)NPAT);
}
