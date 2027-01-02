/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the GLOBAL page, an accordion: CONNECT (MIDI's ports and clock, the channel), PLAY (pitch, snap,
 * the layer's voices), SYSTEM (RESET ALL); and HOME's second part, the split. (Part of app.c's unity: included there in order.) */

static void reset_all(void);             /* (below, with the break's change) */
static uint32_t pitch_range_limit(void);
static void pitch_range_text(char *t);
static void pct_int(uint32_t v, char *t);   /* (ui/mixer.c) */
static int ly_chrom(void);               /* (ui/arp.c) */
/* the GLOBAL page's parts (ui.gpage; their numbers kept from before the accordion: GROOVE's place is SYSTEM's) and
 * its sections (the accordion, below with draw_global) */
#define GPARTS 7u
#define GSECS 4u                         /* CONNECT (MIDI, CHANNEL, MIDI IN), PLAY (PITCH, VOICES), SYSTEM, PACK */
static const char *const MO_NAME[3] = {"NOTES", "CC", "PC"};
/* the GLOBAL page's knobs: clock in, clock out, Bluetooth, where MIDI goes */
static const char *const MIDI_TO_NAME[3] = {"USB+BT", "USB", "BT"};
static void text_cpy(char *d, const char *s, uint32_t n)   /* at most n - 1 characters, ended */
{
    uint32_t i;
    for (i = 0; i + 1u < n && s[i]; i++)
        d[i] = s[i];
    d[i] = 0;
}
static int midi_host(void) { return !!(ui.btn & 1u << B_SEL); }   /* MIDI's SEL + K3: USB HOST (K3: BLUETOOTH) */
static int sys_usb(void) { return !!(ui.btn & 1u << B_SEL); }   /* SYSTEM's SEL + K3: USB AUDIO (K3: SPLIT VIEW) */
static int chan_in(void) { return !!(ui.btn & 1u << B_SEL); }   /* CHANNEL's SEL: SEQ OUT, what comes in; MIDI IN's: TAKEOVER */
static const char *const MI_NAME[4] = {"SEQ OUT", "NOTES IN", "CC IN", "PC IN"};
static const char *const KN_CHAN[4] = {"BREAK CH", "BASS CH", "PACK CH", "SEND"};
static uint8_t *ch_lane(uint32_t i) { return i == 1u ? &set.bass_ch : i == 2u ? &set.ly_ch : &set.midi_ch; }
static uint32_t ch_lost(uint32_t i)      /* who has lane i's channel, so that it is silent: 0 nobody, 1 the bass, 2 the pack */
{
    uint32_t c = *ch_lane(i);
    return !c || i == 1u ? 0u : c == set.bass_ch ? 1u : !i && c == set.ly_ch ? 2u : 0u;
}
/* CONNECT > MIDI IN (PRD M-018): the last four different things that came in, the newest first, what each does, and K1 to
 * change it: a note's channel plays the BREAK, the BASS or the PACK, a knob's CC does any of the MIDI map's jobs. Three
 * seconds after a turn the page keeps to what it shows: what comes in meanwhile doesn't take its place */
#define MI_N 4u
typedef struct { uint8_t st, a, v; } mi_t;
static mi_t mi[MI_N];
static uint8_t mi_n, mi_at, mi_kept, mi_was[3];   /* (mi_was: the three channels before K1 was turned, while mi_kept) */
static uint32_t mi_t0;                   /* the last turn (ms; 0 none) */
static const char *cc_name(uint32_t c, char *t);   /* (ui/mixer.c) what the map's CC c does, 0 nothing */
static int32_t cc_now(uint32_t c);
static int cc_waits(uint32_t c);
#define CW_N (CC_FX4 + 8u - CC_FX0)
static uint8_t cw_was[CW_N], cw_put[CW_N];   /* (TAKEOVER) 1 + a job's last CC value, and what it left */
static int mi_on(void) { return ui.page == PG_GLOBAL && ui.gpage == GP_MAP; }
static uint32_t mi_kind(void) { return mi_n ? mi[mi_at].st >> 4 : 0u; }
static void midi_seen(uint32_t st, uint32_t a, uint32_t v)
{
    uint32_t k = st >> 4, i;
    int held = mi_on() && mi_t0 && plat_ms() - mi_t0 < 3000u;
    if (k == 9u ? !v : k != 0xBu || !a || a >= CC_SOUND_OFF)   /* (notes as they start, and CCs: not the bank's, 0) */
        return;
    for (i = 0; i < mi_n && (mi[i].st != st || mi[i].a != a); i++)
        ;
    if (held && i != mi_at)
        return;
    if (!held) {
        if (i | mi_at)
            mi_kept = 0u;
        if (i == mi_n && mi_n < MI_N)
            mi_n++;
        for (i = i < MI_N ? i : MI_N - 1u; i; i--)
            mi[i] = mi[i - 1u];
        mi_at = 0u;
    }
    mi[i].st = (uint8_t)st;
    mi[i].a = (uint8_t)a;
    mi[i].v = (uint8_t)v;
    if (mi_on())
        ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static uint32_t mi_lane(const mi_t *m)   /* who plays the notes on its channel: 0 nobody, 1 BREAK, 2 BASS, 3 PACK */
{
    uint32_t c = (m->st & 15u) + 1u;
    return c == set.bass_ch ? 2u : c == set.ly_ch ? 3u : !set.midi_ch || c == set.midi_ch;
}
static const char *const MI_LANE[4] = {"NOTHING", "BREAK", "BASS", "PACK"};
static int learn_at(uint32_t c)          /* the place CC c has among the eight, -1 none (0: a free one) */
{
    int i;
    for (i = 0; i < (int)LEARNS; i++)
        if (c ? set.learn[i].from == c && set.learn[i].to : !set.learn[i].from || !set.learn[i].to)
            return i;
    return -1;
}
static uint32_t cc_own(uint32_t c)       /* what CC c does by itself: a CC of the map, CC_NONE nothing */
{
    char t[16];
    return c == CC_WHEEL ? CC_MIX + 6u : cc_name(c, t) ? c : CC_NONE;
}
static uint32_t cc_job(uint32_t c)
{
    int i = learn_at(c);
    return i < 0 ? cc_own(c) : set.learn[i].to;
}
static int32_t learn_end(int i, int hi)  /* an end of a learnt knob's range, 0..127 */
{
    return (i < 0 ? hi * 100 : hi ? 100 - set.learn_r[i].cut : set.learn_r[i].lo) * 127 / 100;
}
static int learn_cc(uint32_t c, uint32_t v)
{
    static uint8_t was[LEARNS];
    int i = learn_at(c);
    uint32_t to;
    int32_t a, b, n;
    if (!c || i < 0)
        return 0;
    to = set.learn[i].to;
    a = learn_end(i, 0);
    b = learn_end(i, 1);
    n = (b - a) * (int32_t)v;
    v = (uint32_t)(a + (n + (n < 0 ? -63 : 63)) / 127);
    rc_midi_moves(0);                    /* (into a take as moves, as the map's own) */
    if (to == CC_X2)
        clock_x2(v);
    else if ((to != CC_BRK_STEP && to != CC_PAT_STEP) || (v >= 64u && was[i] < 64u))   /* (a button: the press alone) */
        cc_go(to, v, set.cc_catch != CATCH_OFF, a, b);
    was[i] = (uint8_t)v;
    rc_midi_moves(1);
    return 1;
}
static uint32_t job_turn(uint32_t c, int32_t d)   /* the next job: NOTHING first, then the mixer, K1-K4, PLAY and the like, pads, FX */
{
    static const uint8_t SEG[6][2] = {{CC_MIX, CC_MIX_N}, {CC_K1, 4u}, {CC_BRK, 6u}, {CC_PAD0, 11u}, {CC_FX0, 16u}, {CC_FX4, 8u}};
    int32_t at = 0, n = 0, i;
    for (i = 0; i < 6; n += SEG[i++][1])
        if (c - SEG[i][0] < SEG[i][1])
            at = n + (int32_t)c - SEG[i][0] + 1;
    at = clamp(at + d, 0, n);
    for (i = 0; at > SEG[i][1]; i++)
        at -= SEG[i][1];
    return at ? (uint32_t)(SEG[i][0] + at - 1) : CC_NONE;
}
static int mi_turn(int i, int32_t d)     /* (0: nothing turned) */
{
    const mi_t *m = &mi[mi_at];
    uint32_t c = m->a, k = mi_kind();
    if (i == 3 && chan_in())
        set.cc_catch = (uint8_t)clamp((int32_t)set.cc_catch + (d > 0 ? 1 : -1), 0, CATCH_N - 1);
    else if (i == 3) {
        mi_at = (uint8_t)clamp((int32_t)mi_at + (d > 0 ? 1 : -1), 0, mi_n ? mi_n - 1 : 0);
        mi_kept = 0u;
    } else if (k == 9u && !i) {          /* who plays this channel; the other channels as they were before the first turn */
        uint32_t ch = (m->st & 15u) + 1u, l = mi_lane(m), j;
        for (j = 0; j < 3u; j++) {
            if (!mi_kept)
                mi_was[j] = *ch_lane(j);
            *ch_lane(j) = j && mi_was[j] == ch ? 0u : mi_was[j];
        }
        mi_kept = 1u;
        l = (uint32_t)clamp((int32_t)l + (d > 0 ? 1 : -1), mi_lane(m) ? 1 : 0, 3);
        if (l > 1u || (l && set.midi_ch))
            *ch_lane(l - 1u) = (uint8_t)ch;
        midi_all_off();
        out_release();
    } else if (k == 0xBu) {
        int p = learn_at(c);
        if (p < 0) {
            p = learn_at(0u);
            if (p < 0) {
                app_warn("8 KNOBS SET", "FREE ONE FIRST");
                return 0;
            }
            set.learn[p].from = (uint8_t)c;
            set.learn[p].to = (uint8_t)cc_own(c);
            set.learn_r[p].lo = set.learn_r[p].cut = 0u;
        }
        if (!i)
            set.learn[p].to = (uint8_t)job_turn(set.learn[p].to, d);
        else {
            uint8_t *r = i == 1 ? &set.learn_r[p].lo : &set.learn_r[p].cut;
            *r = (uint8_t)clamp((int32_t)*r + (i == 1 ? d : -d) * 5, 0, 100);
        }
        c = set.learn[p].to;
        if (cc_now(c) >= 0)              /* (another knob's job now: it waits) */
            cw_was[c - CC_FX0] = cw_put[c - CC_FX0] = 0u;
        if (c == cc_own(m->a) && !(set.learn_r[p].lo | set.learn_r[p].cut))
            set.learn[p].from = 0u;      /* as the map has it: its place is free */
    } else
        return 0;
    mi_t0 = plat_ms() | 1u;
    return 1;
}
static const char *map_knob(int i)
{
    static const char *const K[4] = {"DOES", "FROM", "TO", "BACK"};
    uint32_t k = mi_kind();
    return i == 3 ? (chan_in() ? "TAKEOVER" : "BACK") : k == 0xBu ? K[i & 3] : k == 9u && !i ? "PLAYS" : "";
}
static void map_value(int i, char *t)
{
    static const char *const C[CATCH_N] = {"LEARNT", "ALL", "OFF"};
    uint32_t k = mi_kind();
    if (i == 3 && chan_in())
        text_cat(t, C[set.cc_catch % CATCH_N]);
    else if (i == 3)
        int_text(mi_at, t);
    else if (k == 9u && !i)
        text_cat(t, MI_LANE[mi_lane(&mi[mi_at])]);
    else if (k == 0xBu && i) {
        int p = learn_at(mi[mi_at].a);
        pct_int((uint32_t)(p < 0 ? (i - 1) * 100 : i == 1 ? set.learn_r[p].lo : 100 - set.learn_r[p].cut), t);
    } else if (k == 0xBu && !cc_name(cc_job(mi[mi_at].a), t))
        text_cat(t, MI_LANE[0]);
}
static void global_value(int i, char *t)
{
    t[0] = 0;
    if (ui.gpage == GP_MAP) {
        map_value(i, t);
        return;
    }
    if (ui.gpage == GP_PACK) {
        arp_pack_knob_value((uint32_t)i, t);
        return;
    }
    if (ui.gpage == GP_SYS) {            /* SYSTEM: PITCH RANGE, DEBUG, SPLIT VIEW (SEL: USB AUDIO), RESET ALL */
        if (i == 0)
            pitch_range_text(t);
        else if (i == 1)
            text_cat(t, set.play_rsv[0] ? "ON" : "OFF");
        else if (i == 2 && sys_usb())
            text_cat(t, set.usb_audio_fixed == 1u ? "FIXED" : "MASTER");   /* (the foot holds 60 px: the body says FOLLOW) */
        else if (i == 2 && sv_choice())
            text_cat(t, sv_look() == SV_ROADS ? "INTERCHG" : SV_NAME[sv_look()]);   /* (its column's room) */
        else if (i == 3)
            text_cat(t, ui.reset_t && plat_ms() - ui.reset_t < 3000u ? "AGAIN!" : "TURN 2X");
        return;
    }
    if (ui.gpage == GP_VOICES) {         /* VOICES (docs/PRD_LAYER.md LY-053): the voices the layer may use, the hold */
        if (i == 0)
            int_text(set.ly_lv ? set.ly_lv : 1, t);
        else if (i == 1)
            int_text(set.ly_sv ? set.ly_sv : 3, t);
        else if (i == 2) {
            int_text((set.ly_hold ? set.ly_hold : 25) * 10, t);
            text_cat(t, " MS");
        }
        return;
    }
    if (ui.gpage == GP_CHAN) {           /* CHANNEL: each lane's, what goes out; SEL: SEQ OUT, what comes in */
        static const char *const SEND[8] = {"OFF", "NOTES", "CC", "NOTES+CC", "PC", "NOTES+PC", "CC+PC", "ALL"};
        if (chan_in())
            text_cat(t, (i ? ~(uint32_t)set.midi_in_off >> (i - 1) : set.seq_out) & 1u ? "ON" : "OFF");
        else if (i == 3)
            text_cat(t, SEND[set.midi_out & 7u]);
        else if (*ch_lane((uint32_t)i))
            int_text(*ch_lane((uint32_t)i), t);
        else
            text_cat(t, i ? "OFF" : "OMNI");
        return;
    }
    if (ui.gpage == GP_PITCH) {          /* the pitch: speed, keep length or resample, the grains, the snap */
        if (i == 0)
            text_cat(t, pitch_mode_short());
        else if (i == 2)
            text_cat(t, SNAP_SHORT[snap_index()]);
        return;
    }
    text_cat(t, i == 0 ? (!set.clk_in ? "OFF" : set.clk_x2 ? "FOLLOW X2" : "FOLLOW") : i == 1 ? (set.clk_out ? "ON" : "OFF")
                : i == 2 && midi_host() ? (plat_usb_host_state() != USBH_OFF ? "ON" : "OFF")
                : i == 2 ? (set.ble_off ? "OFF" : "ON") : MIDI_TO_NAME[set.midi_to % 3u]);
}

static void global_turn(int i, int32_t d)
{
    static const char *const NAME[4] = {"CLOCK IN", "CLOCK OUT", "BLUETOOTH", "MIDI TO"};
    char t[16];
    if (ui.gpage == GP_PACK) {
        arp_pack_knob_turn((uint32_t)i, d);
        return;
    }
    if (ui.gpage == GP_SYS) {
        if (i == 0) {                    /* K1 cycles +/-12, 24, 36, 48 semitones */
            set.pitch_range = (uint8_t)clamp((int32_t)(set.pitch_range < 4u ? set.pitch_range : 0u) + (d > 0 ? 1 : -1), 0, 3);
            set.pitch = (int8_t)clamp((int32_t)set.pitch, -(int32_t)pitch_range_limit(), (int32_t)pitch_range_limit());
            pitch_range_text(t);
            app_say("PITCH RANGE", t);
            ui.redraw |= RG_BLOCKS;
            changed();
            return;
        }
        if (i == 1) {                    /* K2 toggles the lightweight live header telemetry */
            set.play_rsv[0] = (uint8_t)!set.play_rsv[0];
            app_say("DEBUG MODE", set.play_rsv[0] ? "ON" : "OFF");
            ui.redraw |= RG_HEAD | RG_BLOCKS;
            changed();
            return;
        }
        if (i == 2 && sys_usb()) {       /* SEL + K3: the USB recording before or after MASTER */
            set.usb_audio_fixed = (uint8_t)(d > 0);
            app_say("USB AUDIO", set.usb_audio_fixed ? "FIXED" : "FOLLOW MASTER");
            ui.redraw |= RG_BLOCKS;
            changed();
            return;
        }
        if (i == 2 && sv_choice()) {     /* K3, once INTERCHANGE is unlocked: CLASSIC, SPLIT, INTERCHANGE */
            set.split_look = (uint8_t)clamp((int32_t)sv_look() - (d > 0 ? 1 : -1), 0, SV_N - 1);
            app_say("SPLIT VIEW", SV_NAME[sv_look()]);
            changed();
            return;
        }
        /* K4: a turn asks, a second within 3 s clears. */
        if (i != 3)
            return;
        if (ui.reset_t && plat_ms() - ui.reset_t < 3000u) {
            ui.reset_t = 0u;
            reset_all();
        } else {
            ui.reset_t = plat_ms() | 1u;
            app_warn("RESET ALL?", "TURN K4 AGAIN");
        }
        ui.redraw |= RG_BLOCKS;
        foot_dirty = 1u;
        return;
    }
    if (ui.gpage == GP_VOICES) {         /* K1 loop voices 1..2, K2 shot voices 1..4, K3 a loop key's hold */
        if (i == 0)
            set.ly_lv = (uint8_t)clamp((int32_t)(set.ly_lv ? set.ly_lv : 1u) + (d > 0 ? 1 : -1), 1, BRK_LY_LV);
        else if (i == 1)
            set.ly_sv = (uint8_t)clamp((int32_t)(set.ly_sv ? set.ly_sv : 3u) + (d > 0 ? 1 : -1), 1, BRK_LY_SV);
        else if (i == 2)
            set.ly_hold = (uint8_t)clamp((int32_t)(set.ly_hold ? set.ly_hold : 25u) + d * 5, 10, 60);
        else
            return;
        brk_ly_voices_ctx(ch_engine, set.ly_lv, set.ly_sv);
        global_value(i, t);
        app_say(i == 0 ? "LOOP VOICES" : i == 1 ? "SHOT VOICES" : "HOLD", t);
        ui.redraw |= RG_BLOCKS;
        changed();
        return;
    }
    if (ui.gpage == GP_MAP || ui.gpage == GP_CHAN) {
        int in = ui.gpage == GP_MAP;
        if (in) {
            if (!mi_turn(i, d))
                return;
        } else if (chan_in() && i)
            midi_in_set(1u << (i - 1), d > 0);
        else {                           /* (what the old channel held is let go) */
            if (chan_in())
                set.seq_out = (uint8_t)(d > 0);
            else if (i == 3)
                set.midi_out = (uint8_t)clamp((int32_t)(set.midi_out & 7u) + (d > 0 ? 1 : -1), 0, 7);
            else {
                *ch_lane((uint32_t)i) = (uint8_t)clamp((int32_t)*ch_lane((uint32_t)i) + d, 0, 16);
                midi_all_off();
            }
            out_release();
        }
        global_value(i, t);
        app_say(in ? map_knob(i) : chan_in() ? MI_NAME[i] : KN_CHAN[i], t);
        ui.redraw |= RG_BLOCKS;
        changed();
        return;
    }
    if (ui.gpage == GP_PITCH) {
        if (i == 0)                          /* SPEED -> KEEP LENGTH -> RESAMPLE -> SPEED */
            set.pitch_keep = d > 0 ? (set.pitch_keep == 1u ? 3u : set.pitch_keep == 3u ? 2u : 1u)
                                   : (set.pitch_keep == 1u ? 2u : set.pitch_keep == 2u ? 3u : 1u);
        else if (i == 2)
            set.snap = (uint8_t)(clamp((int32_t)snap_index() + (d > 0 ? 1 : -1), 0, SNAPS - 1) + 1);
        else
            return;
        global_value(i, t);
        app_say(i == 0 ? "PITCH" : "SNAP", i == 2 ? SNAP_NAME[snap_index()] : pitch_mode_name());
        ui.redraw |= RG_BLOCKS;
        changed();
        return;
    }
    if (i == 0) {                        /* OFF, FOLLOW, FOLLOW X2 (PRD M-008: x2 on the next tempo learnt) */
        x2_ask = 0u;
        int32_t at = clamp((set.clk_in ? 1 + (int32_t)set.clk_x2 : 0) + (d > 0 ? 1 : -1), 0, 2);
        if (at)
            set.clk_x2 = at == 2;
        set.clk_in = at > 0;
        if (!set.clk_in) {               /* the tempo is the knob's again */
            ext.i = ext.n = 0u;
            ext.run = 0u;
            ext.bpm = 0.0f;
        }
    } else if (i == 1)
        set.clk_out = d > 0;
    else if (i == 2 && midi_host()) {    /* the USB port as a host, for another device on it (a powered USB-C host adapter:
                                          * the FM-1 gives no power); not kept: a restart is a plain USB device again */
        if ((plat_usb_host_state() != USBH_OFF) != (d > 0)) {
            plat_usb_host(d > 0);
            app_say("USB HOST", d > 0 ? "ON" : "OFF");
            ui.redraw |= RG_BLOCKS;
            foot_dirty = 1u;
        }
        return;
    } else if (i == 2) {
        uint8_t off = d < 0;
        if (off != set.ble_off) {
            set.ble_off = off;
            plat_ble_enable(!off);       /* off ends the link and stops advertising */
        }
    } else
        set.midi_to = (uint8_t)clamp((int32_t)set.midi_to + (d > 0 ? 1 : -1), 0, 2);
    global_value(i, t);
    app_say(NAME[i], t);
    ui.redraw |= RG_BLOCKS;
    changed();
}

/* CC 45: FOLLOW X2 or FOLLOW, no menu. A running clock's: on its next bar; else at once. X2 turns CLOCK IN on too */
static void clock_x2(uint32_t v)
{
    uint8_t x2 = v >= 64u;
    if (!set.clk_in) {
        if (!x2)
            return;
        set.clk_in = 1u;
    } else if (x2 == set.clk_x2) {
        x2_ask = 0u;                     /* (one that waited is taken back) */
        return;
    }
    if (x2_ask == 1u + x2)
        return;
    x2_ask = (uint8_t)(1u + x2);
    if (!ext.run || plat_ms() - ext.last > 250u)
        x2_go();
    app_say("CLOCK IN", x2 ? "FOLLOW X2" : "FOLLOW");
    ui.redraw |= RG_BLOCKS;
    foot_dirty = 1u;
}
static void midi_time_text(uint32_t ms, char *out)
{
    uint32_t sec = ms / 1000u, min = ms / 60000u;
    char part[12];
    sec %= 60u;
    out[0] = 0;
    int_text((int32_t)min, part);
    text_cat(out, part);
    text_cat(out, ":");
    if (sec < 10u) text_cat(out, "0");
    int_text((int32_t)sec, part);
    text_cat(out, part);
}

/* --------------------------------------------------- the GLOBAL page's accordion --- */
/* (7 Dec 2026) GLOBAL is an accordion, as FX and the LFO MIXER: CONNECT, PLAY, SYSTEM are sections one under another
 * in the content area (44..191, no waveform), the one SELECT is in open, the others a line each with what they hold at
 * a glance. PACK takes that content area for the pack accordion.
 *   CONNECT  MIDI (the ports, the clock in and out), CHANNEL (the channel, what goes out, the map)
 *   PLAY     PITCH (speed or keep length, the grain, the snap), VOICES (the layer's voices, a loop key's hold)
 *   SYSTEM   RESET ALL, the version, this FM-1's name, the bars it has played
 *   PACK     the pack pages and settings (full-screen accordion)
 * SELECT walks the parts in that order (stopping at the ends); GLO again opens the next section. The open part's
 * body is a live picture of it (ports lit as MIDI passes, the clock's beat); the foot carries the settings,
 * so the body doesn't say them again. (GROOVE left: its swing is the LFO MIXER's GROOVE.) */
/* Tabs (23 Dec 2026, H-009a). The sections are the row under the header
 * (glo_tabs, from draw_tabs), the open one's parts a line of their own (glo_parts), the body all the rest: 131 rows, or
 * SYSTEM's 148. */
#define GP_H 17                          /* the parts' line */
#define GS_H 15                          /* a section's line */
#define GS_BODY 103                      /* the open section's body: 148 - three lines */
static void version_text(char *t);      /* (ui/screen.c) */
static const char *const GPART[GPARTS] = {"MIDI", "PITCH", "CHANNEL", "VOICES", "SYSTEM", "MIDI IN", "PACK"};
static const char *const GSEC_NAME[GSECS] = {"CONNECT", "PLAY", "SYSTEM", "PACK"};
static const uint8_t G_ORDER[GPARTS] = {GP_MIDI, GP_CHAN, GP_MAP, GP_PITCH, GP_VOICES, GP_SYS, GP_PACK};
static const uint8_t G_SEC_AT[GSECS + 1u] = {0u, 3u, 5u, 6u, 7u}; /* each section's first place in G_ORDER */
static uint32_t g_pos(uint32_t g)        /* part g's place in SELECT's order */
{
    uint32_t i;
    for (i = 0; i < GPARTS; i++)
        if (G_ORDER[i] == g)
            return i;
    return 0u;
}
static uint32_t g_sec(uint32_t g)        /* the section part g is in */
{
    uint32_t p = g_pos(g), s = 0;
    while (s + 1u < GSECS && p >= G_SEC_AT[s + 1u])
        s++;
    return s;
}
static int port_busy(uint32_t p, int out) { return plat_midi_ago((int)p, out) < 300u; }
static int port_to(uint32_t p)           /* MIDI TO sends there */
{
    return p == PORT_USB ? set.midi_to != 2u : p == PORT_BLE ? set.midi_to != 1u && !set.ble_off : 0;
}
static void glo_dot(int32_t x, int32_t y, int on) { cv_rect(x, y, 5, 5, on ? C_HI : C_LINE); }
/* the four beats of the bar, the one sounding lit (the clock's pulse: playing, or following one) */
static void glo_beats(int32_t x, int32_t y, const brk_status_t *st, int live)
{
    uint32_t i, b = (st->step >> 2) & 3u;
    for (i = 0; i < 4u; i++)
        cv_rect(x + (int32_t)i * 9, y, 6, 6, live && st->playing && i == b ? C_HI : live ? C_GRAY : C_LINE);
}
static void glo_mid(int32_t x, int32_t w, int32_t y, const char *s, uint16_t c)   /* s in the middle of w */
{
    cv_text(x + (w - text_w(&FONT_T, s)) / 2, y, &FONT_T, s, c);
}
static void glo_right(int32_t y, const char *s, uint16_t c) { cv_text(234 - text_w(&FONT_T, s), y, &FONT_T, s, c); }
static void glo_tabs(int32_t x)          /* the four sections, x to the right edge */
{
    int32_t w = (238 - x) / (int32_t)GSECS;
    uint32_t s, open = g_sec(ui.gpage);
    for (s = 0; s < GSECS; s++, x += w) {
        cv_rect(x, 0, w - 2, 13, s == open ? C_HI : C_BLOCK);
        glo_mid(x, w - 2, 1, GSEC_NAME[s], s == open ? C_BLACK : C_GRAY);
    }
}
static int glo_parts(uint32_t s)         /* the open section's parts, the one shown underlined (none: it has only one) */
{
    uint32_t i, n = (uint32_t)G_SEC_AT[s + 1u] - G_SEC_AT[s];
    int32_t w = 240 / (int32_t)n;
    if (n < 2u)
        return 0;
    cv_rect(0, GP_H - 2, 240, 1, C_LINE);
    for (i = 0; i < n; i++) {
        uint32_t g = G_ORDER[G_SEC_AT[s] + i];
        glo_mid((int32_t)i * w, w, 1, GPART[g], g == ui.gpage ? C_WHITE : C_GRAY);
        if (g == ui.gpage)
            cv_rect((int32_t)i * w, GP_H - 3, w, 2, C_HI);
    }
    return 1;
}

/* CONNECT > MIDI: a tile a port (an amber edge: MIDI TO sends there; its IN and OUT lit as MIDI passes), the clock
 * in and out with the bar's beats, the pack's MIDI arrangement when it has one */
static void glo_midi(const brk_status_t *st, int32_t y)
{
    static const char *const PORT_NAME[NPORTS] = {"USB", "BT", "TRS"};
    int bs = plat_ble_state(), uh = plat_usb_host_state();
    char t[40], v[16];
    uint32_t p;
    for (p = 0; p < NPORTS; p++) {
        int32_t x = 6 + (int32_t)p * 78, yt = y + 8;
        int off = p == PORT_BLE && set.ble_off;
        const char *say = "";
        cv_rect(x, yt, 72, 44, C_BLOCK);
        if (port_to(p))
            cv_rect(x, yt, 72, 2, C_HI);
        cv_text(x + 5, yt + 4, &FONT_T, PORT_NAME[p], off ? C_DIM : C_WHITE);
        if (p == PORT_BLE)
            say = set.ble_off ? "OFF" : bs == BLE_STARTING ? "STARTING" : bs == BLE_FAILED ? "FAILED"
                  : plat_ble_connected() ? "COMPUTER" : plat_ble_linked() ? "PAIRING" : "READY";
        else if (p == PORT_USB && uh != USBH_OFF)
            say = uh == USBH_CONNECTED ? "HOST" : "LOOKING";
        cv_text(x + 67 - text_w(&FONT_T, say), yt + 4, &FONT_T, say,
                (p == PORT_BLE && plat_ble_connected()) || (p == PORT_USB && uh == USBH_CONNECTED) ? C_HI : C_GRAY);
        cv_text(x + 5, yt + 26, &FONT_T, "IN", C_GRAY);
        glo_dot(x + 19, yt + 30, port_busy(p, 0));
        if (p != PORT_TRS) {
            cv_text(x + 34, yt + 26, &FONT_T, "OUT", C_GRAY);
            glo_dot(x + 56, yt + 30, port_busy(p, 1));
        }
    }
    /* the clock: IN what it follows, OUT where it goes; the bar's beats beside each, while live */
    cv_text(6, y + 63, &FONT_T, "CLOCK IN", C_GRAY);
    t[0] = 0;
    if (!set.clk_in)
        text_cat(t, "OFF");
    else if (!ext_active())
        text_cat(t, "WAITING");
    else {                               /* (TAP shows EXT while an outside clock leads) */
        text_cat(t, "FROM ");
        text_cat(t, ext.port % NPORTS == PORT_BLE ? "BT" : ext.port % NPORTS == PORT_TRS ? "TRS" : "USB");
        text_cat(t, set.clk_x2 ? " X2" : "");
    }
    cv_text(68, y + 63, &FONT_T, t, ext_active() ? C_HI : set.clk_in ? C_WHITE : C_DIM);
    glo_beats(202, y + 67, st, ext_active());
    cv_text(6, y + 82, &FONT_T, "CLOCK OUT", C_GRAY);
    t[0] = 0;
    if (!set.clk_out)
        text_cat(t, "OFF");
    else {                               /* (following a clock: not back to where it comes from) */
        uint32_t d = clock_dest();
        text_cat(t, (d & TO_USB) && (d & TO_BLE) ? "USB + BT" : d & TO_USB ? "USB" : d & TO_BLE ? "BT" : "NONE");
        if (!st->playing)
            text_cat(t, "  ON PLAY");
    }
    cv_text(68, y + 82, &FONT_T, t, set.clk_out && st->playing ? C_HI : set.clk_out ? C_WHITE : C_DIM);
    glo_beats(202, y + 86, st, set.clk_out);
    if (pk_midi || pk_midi_invalid) {    /* the pack's MIDI arrangement: its state, how far */
        uint32_t count = pk_midi && pk_midi_len >= 16u ? rd32le(pk_midi + 4u) : 0u;
        uint32_t duration = pk_midi && pk_midi_len >= 16u ? rd32le(pk_midi + 8u) : 0u;
        uint32_t shown = midi_run ? plat_ms() - midi_start : midi_done ? duration : 0u;
        int looping = pk_midi && (rd16le(pk_midi + 2u) & 1u);
        char tm[12];
        if (looping && duration)
            shown %= duration;
        if (shown > duration)
            shown = duration;
        cv_rect(6, y + 103, 228, 1, C_LINE);
        cv_text(6, y + 108, &FONT_T, "PACK MIDI", C_GRAY);
        cv_text(68, y + 108, &FONT_T, pk_midi_invalid ? "CAN'T BE READ" : midi_done ? "DONE" : midi_run
                ? (looping ? "LOOP" : "PLAYING") : "READY", midi_run ? C_HI : C_WHITE);
        if (pk_midi) {
            t[0] = 0;
            int_text((int32_t)midi_ev, v);
            text_cat(t, v);
            text_cat(t, "/");
            int_text((int32_t)count, v);
            text_cat(t, v);
            text_cat(t, "  ");
            midi_time_text(shown, tm);
            text_cat(t, tm);
            text_cat(t, "/");
            midi_time_text(duration, tm);
            text_cat(t, tm);
            cv_text(234 - text_w(&FONT_T, t), y + 108, &FONT_T, t, C_GRAY);
        }
        if (pk_midi && duration) {       /* how far (in 32 bits: the device has no 64-bit division) */
            uint32_t pct = shown >= duration ? 100u : duration > 40000000u ? shown / (duration / 100u)
                           : shown * 100u / duration;
            cv_rect(6, y + 125, (int32_t)(228u * pct / 100u), 2, C_HI);
        }
    }
}

/* CONNECT > CHANNEL: who has which channel. Three lanes of the sixteen, a lane without one to itself in the warning's
 * colour, saying who has it */
static void glo_chan(int32_t y)
{
    static const char *const WHAT[3] = {"SLICES, PADS, DRUMS", "EVERY NOTE", "32 LOOPS  36 SHOTS  52 CHROMA"};
    uint32_t i, k;
    for (i = 0; i < 3u; i++, y += 35) {
        uint32_t c = *ch_lane(i), lost = ch_lost(i);
        cv_text(6, y + 2, &FONT_T, MI_LANE[i + 1u], c || !i ? C_WHITE : C_GRAY);
        glo_right(y + 2, lost == 1u ? "SILENT: THE BASS HAS IT" : lost ? "SILENT: THE PACK HAS IT" : WHAT[i], lost ? th_warn : C_GRAY);
        for (k = 1; k <= 16u; k++) {
            int32_t x = (int32_t)k * 14 - 3;
            int on = c ? c == k : !i && k != set.bass_ch && k != set.ly_ch;
            char t[4];
            cv_rect(x - 5, y + 17, 13, 13, on ? (lost ? th_warn : c ? C_HI : C_GRAY) : C_BLOCK);
            int_text((int32_t)k, t);
            cv_text(x + 2 - text_w(&FONT_XS, t) / 2, y + 17, &FONT_XS, t, on ? C_BLACK : C_GRAY);
        }
    }
    cv_text(6, y + 7, &FONT_T, "SEL: SEQ OUT, WHAT COMES IN", C_GRAY);
}

/* CONNECT > MIDI IN: what came in, big, what it does, why it does nothing; the last four under it */
static void mi_text(const mi_t *m, char *t)
{
    t[0] = 0;
    if (m->st < 0xB0u)
        note_text(m->a, t);
    else
        int_cat(t, "CC ", m->a);
}
/* what m does into t; a line about it: why it does nothing (warn), that it waits for its knob, or none */
static const char *mi_does(const mi_t *m, char *t, int *warn)
{
    uint32_t cc = m->st >= 0xB0u, a = m->a, l = mi_lane(m), job = cc ? cc_job(a) : 0u;
    if (!cc || !cc_name(job, t)) {
        t[0] = 0;
        text_cat(t, MI_LANE[cc ? 0u : l]);
    }
    *warn = 1;
    if (set.midi_in_off >> cc & 1u)
        return "IGNORED: SEL ON CHANNEL";
    if (cc ? set.midi_ch && set.midi_ch != (m->st & 15u) + 1u : !l)
        return "NOTHING ON THIS CHANNEL";
    if (cc ? job == CC_NONE
        : l == 3u ? !pack_on() || a < LY_LOOP0 || (a < LY_SHOT0 ? !lyL[a - LY_LOOP0].d : a < LY_CHROM0 ? !lyS[a - LY_SHOT0].d : ly_chrom() < 0)
        : l == 1u && (a < MIDI_BRK0 || a >= MIDI_PAD0 + 11u || a == 47u))
        return cc ? "TURN K1 TO GIVE IT A JOB" : pack_on() || l == 1u ? "NO SOUND ON THIS NOTE" : "NO PACK ON";
    *warn = 0;
    return cc && cc_waits(job) && set.cc_catch != CATCH_OFF && (learn_at(a) >= 0 || set.cc_catch == CATCH_ALL)
           ? "WAITS UNTIL YOUR KNOB REACHES IT" : "";
}
static void glo_in(int32_t y)
{
    const mi_t *m = &mi[mi_at];
    char t[20];
    uint32_t i;
    int warn, p = learn_at(m->a);
    int32_t a = 0, b = 127, now = -1;
    const char *why;
    if (!mi_n) {
        glo_mid(0, 240, y + 52, "PLAY A KEY OR TURN A KNOB ON YOUR GEAR", C_WHITE);
        return;
    }
    t[0] = 0;
    int_cat(t, "CHANNEL ", (m->st & 15) + 1);
    cv_text(6, y + 2, &FONT_T, t, C_GRAY);
    glo_right(y + 2, map_knob(0), C_GRAY);
    mi_text(m, t);
    cv_text(6, y + 14, &FONT_B, t, C_WHITE);
    why = mi_does(m, t, &warn);
    cv_text(234 - text_w(&FONT_B, t), y + 14, &FONT_B, t, warn ? th_warn : C_HI);
    if (m->st >= 0xB0u) {                /* where the value is (white), where the knob is, in its range */
        a = learn_end(p, 0);
        b = learn_end(p, 1);
        now = cc_now(cc_job(m->a));
    }
    cv_rect(6, y + 40, 228, 6, C_BLOCK);
    if (now >= 0)
        cv_rect(6 + now * 7 / 4, y + 37, 3, 12, C_WHITE);
    cv_rect(6 + (a + (b - a) * m->v / 127) * 7 / 4, y + 37, 3, 12, C_HI);
    cv_text(6, y + 54, &FONT_T, why, warn ? th_warn : C_GRAY);
    cv_rect(6, y + 72, 228, 1, C_LINE);
    for (i = 0; i < mi_n; i++) {
        uint16_t c = i == mi_at ? C_WHITE : C_GRAY;
        m = &mi[i];
        y += 13;
        t[0] = 0;
        int_cat(t, "CH ", (m->st & 15) + 1);
        cv_text(6, y + 63, &FONT_T, t, c);
        mi_text(m, t);
        cv_text(52, y + 63, &FONT_T, t, c);
        mi_does(m, t, &warn);
        cv_text(120, y + 63, &FONT_T, t, warn ? th_warn : c);
    }
}

/* PLAY > PITCH: the pitch now, a slice as it plays against as it was (SPEED: shorter or longer; KEEP LENGTH and
 * RESAMPLE: as long, in grains), where a key lands over four slices (the snap) */
static void glo_pitch(int32_t y)
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    float sps = key_sps(b), ratio = pitch_keeps() ? 1.0f : brk_exp2f((float)set.pitch * (-1.0f / 12.0f));
    float slice_ms = 150000.0f * sps / (float)(set.tempo_x10 ? set.tempo_x10 : APP_DEFAULT_TEMPO_X10);
    int32_t w = (int32_t)(120.0f * ratio + 0.5f), x, g;
    uint32_t sn = snap_index(), k;
    char t[24], v[12];
    t[0] = 0;
    if (set.pitch > 0)
        text_cat(t, "+");
    int_text(set.pitch, v);
    text_cat(t, v);
    x = cv_text2(6, y + 10, &FONT_B, t, set.pitch ? C_HI : C_WHITE);
    cv_text(x + 4, y + 26, &FONT_T, "ST", C_GRAY);
    cv_text(6, y + 46, &FONT_T, "OCT- / OCT+", C_DIM);
    w = w < 6 ? 6 : w > 138 ? 138 : w;
    cv_frame(96, y + 14, 120, 9, C_LINE);  /* the slice as it was */
    cv_rect(96, y + 28, w, 9, C_HI);       /* as it plays */
    if (pitch_keeps()) {                 /* its grains */
        g = (int32_t)(120.0f * (float)(set.grain_ms ? set.grain_ms : 30u) / (slice_ms > 1.0f ? slice_ms : 1.0f));
        if (g >= 3)
            for (x = 96 + g; x < 96 + w; x += g)
                cv_rect(x, y + 28, 1, 9, C_BLACK);
    }
    cv_text(96, y + 46, &FONT_T, pitch_resamples() ? "SAME PITCH AT ANY BPM" : pitch_keeps() ? "SAME LENGTH, IN GRAINS"
            : ratio < 1.0f ? "SHORTER" : ratio > 1.0f ? "LONGER" : "AS IT WAS", C_DIM);
    cv_rect(6, y + 70, 228, 1, C_LINE);
    cv_text(6, y + 80, &FONT_T, "SNAP", C_GRAY);
    for (k = 0; k <= 4u; k++)            /* four slices, and where a key lands in them */
        cv_rect(60 + (int32_t)k * 43, y + 82, 1, 16, C_GRAY);
    cv_rect(60, y + 98, 173, 1, C_LINE);
    if (sn) {
        float step = SNAP_SL[sn] * 43.0f, at;
        for (at = 0.0f; at < 172.5f; at += step)
            cv_rect(60 + (int32_t)(at + 0.5f), y + 88, 2, 6, C_HI);
        t[0] = 0;
        text_cat(t, "ON ");
        sixteenths_text(SNAP_SL[sn] * sps, v);
        text_cat(t, v);
    } else {
        t[0] = 0;
        text_cat(t, "WHERE YOU PLAY IT");
    }
    cv_text(60, y + 106, &FONT_T, t, sn ? C_WHITE : C_DIM);
}

/* PLAY > VOICES: the layer's voices (lit: those it may use), a loop key's hold, and the audio's load they cost */
static void glo_bar(int32_t y, const char *name, uint32_t of, uint32_t max, const char *val, uint16_t c)
{
    int32_t w = (int32_t)(140u * (of > max ? max : of) / (max ? max : 1u));
    cv_text(6, y, &FONT_T, name, C_GRAY);
    cv_rect(60, y + 4, 140, 5, C_BLOCK);
    cv_rect(60, y + 4, w, 5, c);
    cv_text(234 - text_w(&FONT_T, val), y, &FONT_T, val, C_WHITE);
}
static void glo_voices(int32_t y)
{
    uint32_t i, lv = set.ly_lv ? set.ly_lv : 1u, sv = set.ly_sv ? set.ly_sv : 3u, cpu = plat_cpu_pct();
    char t[12];
    cv_text(6, y + 12, &FONT_T, "LOOPS", C_GRAY);
    for (i = 0; i < BRK_LY_LV; i++)
        if (i < lv)
            cv_rect(60 + (int32_t)i * 40, y + 12, 36, 13, C_HI);
        else
            cv_frame(60 + (int32_t)i * 40, y + 12, 36, 13, C_LINE);
    cv_text(6, y + 36, &FONT_T, "SHOTS", C_GRAY);
    for (i = 0; i < BRK_LY_SV; i++)
        if (i < sv)
            cv_rect(60 + (int32_t)i * 40, y + 36, 36, 13, C_HI);
        else
            cv_frame(60 + (int32_t)i * 40, y + 36, 36, 13, C_LINE);
    global_value(2, t);
    glo_bar(y + 62, "HOLD", (set.ly_hold ? set.ly_hold : 25u) - 10u, 50u, t, C_HI);
    cv_rect(6, y + 86, 228, 1, C_LINE);
    int_text((int32_t)cpu, t);
    text_cat(t, "%");
    glo_bar(y + 98, "LOAD", cpu, 100u, t, cpu >= 85u ? C_WHITE : C_GRAY);
}

/* SYSTEM's global pitch limit: the stored index is append-only and older saves default to +/-12. */
static uint32_t pitch_range_limit(void)
{
    static const uint8_t LIMIT[4] = {12u, 24u, 36u, 48u};
    return LIMIT[set.pitch_range < 4u ? set.pitch_range : 0u];
}
static void pitch_range_text(char *t)
{
    int_text((int32_t)pitch_range_limit(), t);
    text_cat(t, " ST");
}
/* SYSTEM: version, device identity, the bars it has played (R-11: counting as you watch), global pitch range and RESET
 * ALL (lit while it waits for K4 again). */
static uint8_t sys_cpu_peak;            /* audio-render peak since boot; separate from the hub's resettable sample */

#define SYS_SEGS 24                      /* AUDIO LOAD's segments */
/* what this FM-1 has played, large; the break's waveform filling up on the way to the next unlock, the slice that sounds
 * white; then the audio's load. RESET ALL is the foot's until K4 asks: then the question takes the page. */
static void glo_reset_ask(uint32_t left)   /* left: of the 3 s, in ms */
{
    cv_rect(6, 8, 228, 132, C_BLOCK);
    cv_frame(6, 8, 228, 132, th_warn);
    cv_text2(120 - text2_w(&FONT_B, "RESET ALL?") / 2, 18, &FONT_B, "RESET ALL?", th_warn);
    glo_mid(0, 240, 56, "SETTINGS AND ALL 16 PATTERNS GO", C_WHITE);
    glo_mid(0, 240, 72, "YOUR PACK AND YOUR BARS STAY", C_GRAY);
    cv_rect(66, 98, 108, 17, th_warn);
    glo_mid(66, 108, 100, "TURN K4 AGAIN", C_BLACK);
    cv_rect(7, 136, (int32_t)(226u * left / 3000u), 3, th_warn);
}
static void glo_system(const brk_status_t *st)
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    uint32_t i, cpu = plat_cpu_pct(), xruns = plat_xruns(), ago = plat_ms() - ui.reset_t, a = 0u, z = 0u, to = 240u;
    int battery = plat_battery();
    char t[24];
    int32_t x;
    if (cpu > sys_cpu_peak)
        sys_cpu_peak = (uint8_t)(cpu > 255u ? 255u : cpu);
    if (ui.reset_t && ago < 3000u) {
        glo_reset_ask(3000u - ago);
        return;
    }
    cv_text(6, 4, &FONT_T, "BARS PLAYED", C_GRAY);
    int_text((int32_t)bars.n, t);
    cv_text2(6, 15, &FONT_B, t, C_WHITE);
    version_text(t);
    glo_right(4, t, C_GRAY);
    if (battery == 4)
        glo_right(24, "USB POWER", C_GRAY);
    else if (battery >= 0) {             /* the battery's four states, a cell each */
        cv_frame(201, 25, 31, 13, C_GRAY);
        cv_rect(232, 29, 2, 5, C_GRAY);
        for (i = 0; i <= (uint32_t)battery && i < 4u; i++)
            cv_rect(203 + (int32_t)i * 7, 27, 6, 9, battery ? C_HI : th_warn);
    }
    i = ul_next();
    if (i < UL_N) {
        uint32_t from = i ? UL[i - 1u].bars : 0u;
        to = (bars.n - from) * 240u / (UL[i].bars + 1u - from);
        x = cv_text(6, 80, &FONT_T, "NEXT UNLOCK", C_GRAY);
        cv_text(x + 6, 80, &FONT_T, UL[i].name, C_HI);
        int_text((int32_t)(UL[i].bars + 1u - bars.n), t);
        text_cat(t, bars.n == UL[i].bars ? " BAR" : " BARS");
        glo_right(80, t, C_WHITE);
    } else
        cv_text(6, 80, &FONT_T, "ALL UNLOCKED", C_HI);
    if (st->playing && b && b->len && st->slice >= 0 && (uint32_t)st->slice < b->nslices) {
        a = b->slice[st->slice] * 240u / b->len;
        z = b->slice[st->slice + 1] * 240u / b->len;
    }
    for (i = 0; i < 240u; i++) {
        int32_t p = (int32_t)wave_px[i] * 14 / 24;
        if (i >= a && i < z)
            cv_rect((int32_t)i, 61 - p, 1, 2 * p + 1, C_WHITE);
        else
            wave_draw_col((int32_t)i, 61, 14, wave_px[i], wave_lo[i], wave_mid[i], wave_hi[i], 24u,
                          i < to ? WV_LIT : WV_GRAY);
    }
    cv_rect(6, 98, 228, 1, C_LINE);
    cv_text(6, 103, &FONT_T, "LOAD", C_GRAY);
    for (i = 0; i < SYS_SEGS; i++) {     /* now, lit; the highest since power-on, white */
        uint32_t on = cpu * SYS_SEGS > i * 100u, pk = sys_cpu_peak && i == (sys_cpu_peak > 99u ? 99u : sys_cpu_peak) * SYS_SEGS / 100u;
        cv_rect(38 + (int32_t)i * 7, 106, 5, 8, pk ? C_WHITE : on ? (cpu >= 90u ? th_warn : C_HI) : C_BLOCK);
    }
    int_text((int32_t)cpu, t);
    text_cat(t, "%");
    glo_right(103, t, cpu >= 90u ? th_warn : C_WHITE);
    x = cv_text(38, 117, &FONT_T, "PEAK", C_GRAY) + 5;
    int_text((int32_t)sys_cpu_peak, t);
    text_cat(t, "%");
    cv_text(x, 117, &FONT_T, t, sys_cpu_peak >= 90u ? th_warn : C_WHITE);
    x = cv_text(110, 117, &FONT_T, "XRUNS", C_GRAY) + 5;
    int_text((int32_t)xruns, t);
    cv_text(x, 117, &FONT_T, t, xruns ? th_warn : C_WHITE);
    x = cv_text(6, 133, &FONT_T, "USB AUDIO", C_GRAY);   /* (before or after the MASTER knob) */
    cv_text(x + 6, 133, &FONT_T, set.usb_audio_fixed == 1u ? "FIXED" : "FOLLOW MASTER", C_WHITE);
    glo_right(133, "SEL + K3", C_DIM);
}
static void glo_view(const brk_status_t *st)
{
    int32_t y = glo_parts(g_sec(ui.gpage)) ? GP_H : 0;
    switch (ui.gpage) {
    case GP_MIDI: glo_midi(st, y); break;
    case GP_CHAN: glo_chan(y); break;
    case GP_MAP: glo_in(y); break;
    case GP_PITCH: glo_pitch(y); break;
    case GP_VOICES: glo_voices(y); break;
    default: glo_system(st); break;
    }
}
static void draw_global(const brk_status_t *st)   /* the content area (44..191) in three strips of 60, 60, 28 */
{
    uint32_t band;
    if (ui.gpage == GP_PACK) {
        arp_pack_draw();
        return;
    }
    for (band = 0; band < 3u; band++) {
        uint32_t top = band * 60u;
        cv_strip(band < 2u ? 60u : 28u);
        cv_oy = -(int32_t)top;
        glo_view(st);
        cv_oy = 0;
        cv_blit(0, 44u + top);
    }
}

/* HOME's second part (1.9; the third before), the SPLIT (PRD S-030, S-035..S-040): K1 the MODE (OFF, BAR as 1.5,
 * BEAT, ROLES, PHRASE, ROULETTE), K2 break B, K3 A's bar, K4 B's bar; SEL + K1 the mode's option, SEL + K2 B's
 * TEMPO, SEL + K3 its PITCH, SEL + K4 its LEVEL. The panel shows both breaks, B's settings and how the mode plays */
static const char *const SPM_NAME[SPM_N] = {"BAR", "BEAT", "ROLES", "PHRASE", "ROULETTE"};
static const char *const SPT_NAME[SPT_N] = {"FIT", "KEEP PITCH", "MIDDLE", "B LEADS"};
static const char *split_opt_name(uint32_t m, uint32_t o)
{
    static const char *const BEAT[3] = {"1/4", "1/2", "1/8"};
    static const char *const ROLE[4] = {"SNARES", "KICKS", "HATS", "KICKS + SNARES"};
    static const char *const PHR[4] = {"A A A B", "A A B B", "A B A A", "7 + 1"};
    static const char *const EVERY[3] = {"8 BARS", "4 BARS", "16 BARS"};
    return m == SPM_BEAT ? BEAT[o % 3u] : m == SPM_ROLES ? ROLE[o % 4u] : m == SPM_PHRASE ? PHR[o % 4u]
         : m == SPM_ROULETTE ? EVERY[o % 3u] : "";
}
static uint8_t sp_part;                  /* SPLIT's part on HOME's accordion: 0 MAIN, 1 B (B's own: as SEL + the knobs),
                                          * 2 BASS */
#define SP_PARTS 3u
static int sp_b(void) { return (ui.btn & 1u << B_SEL) || sp_part == 1u; }
/* SPLIT's BASS (docs/PRD_BASS.md 10): K1 FOLLOW, K2 PLAYS, K3 NOTE, K4 UNDER; the bass's sound is EDIT's */
static int sp_bass(void) { return sp_part == 2u && !(ui.btn & 1u << B_SEL); }
static const char *const SB_KNOB[4] = {"FOLLOW", "PLAYS", "NOTE", "UNDER"};
static const char *const SB_FOLLOW[SBF_N] = {"OFF", "BREAK B", "BREAK A"};
static const char *const SB_PLAYS[SBP_N] = {"KICKS", "HITS", "HOLD", "LINE"};
static const char *const SB_UNDER[SBU_N] = {"FULL", "DUCK", "OUT"};
static uint32_t sb_root(void) { return 24u + 12u * (set.bass_oct > 3u ? 3u : set.bass_oct) + set.sbass_note % 12u; }
static void sbass_value(int i, char *t)
{
    t[0] = 0;
    if (i == 0)
        text_cat(t, SB_FOLLOW[set.sbass_follow % SBF_N]);
    else if (i == 1)
        text_cat(t, SB_PLAYS[set.sbass_plays % SBP_N]);
    else if (i == 2)
        note_text((int32_t)sb_root(), t);
    else
        text_cat(t, SB_UNDER[set.sbass_under % SBU_N]);
}
static void sbass_turn(int i, int32_t d)
{
    char t[16];
    int32_t s = d > 0 ? 1 : -1;
    if (i == 0)
        set.sbass_follow = (uint8_t)clamp((int32_t)(set.sbass_follow % SBF_N) + s, 0, SBF_N - 1);
    else if (i == 1)
        set.sbass_plays = (uint8_t)clamp((int32_t)(set.sbass_plays % SBP_N) + s, 0, SBP_N - 1);
    else if (i == 2)
        set.sbass_note = (uint8_t)(((int32_t)(set.sbass_note % 12u) + d % 12 + 12) % 12);
    else
        set.sbass_under = (uint8_t)clamp((int32_t)(set.sbass_under % SBU_N) + s, 0, SBU_N - 1);
    sbass_value(i, t);
    app_say(SB_KNOB[i], t);
    redraw_bf();
    changed();
}
static void split_value(int i, char *t)
{
    t[0] = 0;
    if (sp_part == 2u) {
        sbass_value(i, t);
        return;
    }
    if (i == 0)
        text_cat(t, set.split ? SPM_NAME[split_mode_now()] : "OFF");
    else if (i == 1)
        text_cat(t, break_name(split_b_of(set.brk)));
    else
        text_cat(t, set.split_bars >> (i - 2) & 1u ? "BAR 2" : "BAR 1");
}
/* SEL + K1..K4's values: the mode's option, B's tempo, pitch and level */
static void split_sel_value(int i, char *t)
{
    t[0] = 0;
    if (i == 0)
        text_cat(t, set.split && split_mode_now() != SPM_BAR ? split_opt_name(split_mode_now(), split_opt_now())
                    : "NONE");
    else if (i == 1)
        text_cat(t, SPT_NAME[set.split_tempo < SPT_N ? set.split_tempo : 0u]);
    else {
        int32_t v = i == 2 ? set.split_pitch : set.split_gain;
        if (i == 3 && v == SPG_AUTO) {
            text_cat(t, "AUTO");
            return;
        }
        if (v > 0)
            text_cat(t, "+");
        int_text(v, t + (v > 0));
        text_cat(t, i == 2 ? " ST" : " DB");
    }
}

static void split_turn(int i, int32_t d)
{
    char t[24];
    static const char *const SN[4] = {"SPLIT", "BREAK B", "BAR OF A", "BAR OF B"};
    static const char *const SS[4] = {"OPTION", "B TEMPO", "B PITCH", "B LEVEL"};
    uint32_t was = set.split | (uint32_t)set.split_b << 8 | (uint32_t)set.split_bars << 16 |
                   (uint32_t)set.split_mode << 24, was2 = set.split_opt | (uint32_t)set.split_tempo << 8 |
                   (uint32_t)(uint8_t)set.split_pitch << 16 | (uint32_t)(uint8_t)set.split_gain << 24;
    int32_t s = d > 0 ? 1 : -1;
    int sel = sp_b();
    if (sp_bass()) {
        sbass_turn(i, d);
        return;
    }
    if (sel) {                           /* B (or SEL + a knob): B's own settings, the mode's option */
        if (i == 0) {
            uint32_t n = SPM_OPTS[split_mode_now()];
            set.split_opt = (uint8_t)clamp((int32_t)split_opt_now() + s, 0, (int32_t)n - 1);
        } else if (i == 1)
            set.split_tempo = (uint8_t)clamp((int32_t)(set.split_tempo < SPT_N ? set.split_tempo : 0u) + s, 0,
                                             SPT_N - 1);
        else if (i == 2)
            set.split_pitch = (int8_t)clamp((int32_t)set.split_pitch + d, -12, 12);
        else                             /* AUTO below -12 dB */
            set.split_gain = (int8_t)(set.split_gain == SPG_AUTO ? (s > 0 ? -12 : SPG_AUTO)
                                      : set.split_gain <= -12 && s < 0 ? SPG_AUTO
                                      : clamp((int32_t)set.split_gain + d, -12, 6));
    } else if (i == 0) {                 /* OFF, then the modes */
        int32_t v = clamp((set.split ? 1 + (int32_t)split_mode_now() : 0) + s, 0, SPM_N);
        set.split = v > 0;
        if (v > 0 && (uint32_t)(v - 1) != set.split_mode) {
            set.split_mode = (uint8_t)(v - 1);
            set.split_opt = 0u;
        }
    } else if (i == 1)
        set.split_b = split_b_step(d);
    else if (d > 0)
        set.split_bars |= (uint8_t)(1u << (i - 2));
    else
        set.split_bars &= (uint8_t)~(1u << (i - 2));
    if (was != (set.split | (uint32_t)set.split_b << 8 | (uint32_t)set.split_bars << 16 |
                (uint32_t)set.split_mode << 24) ||
        was2 != (set.split_opt | (uint32_t)set.split_tempo << 8 | (uint32_t)(uint8_t)set.split_pitch << 16 |
                 (uint32_t)(uint8_t)set.split_gain << 24)) {
        if (!set.split)
            brk_half_ctx(ch_engine, -1);
        split_phrase_apply();            /* (PHRASE's bars at once) */
        if ((set.split || i == 0) && !(sel && i == 0 && split_mode_now() >= SPM_PHRASE))
            break_ask(set.brk);          /* the break again, at the next bar (break_poll); PHRASE's and ROULETTE's
                                          * options need none */
    }
    if (sel) {                           /* (said after the break's own words: the knob's are the news) */
        split_sel_value(i, t);
        app_say(SS[i], t);
    } else {
        split_value(i, t);
        app_say(SN[i], t);
    }
    ui.redraw |= RG_BLOCKS;
    changed();
}

/* ROULETTE (S-039): while playing, a new break B every n bars (not A, not the one playing), asked in the n-th bar
 * so it comes in on the bar line after it */
static void split_roulette(void)
{
    static int8_t was = -1;
    static uint32_t bars;
    brk_status_t st;
    if (!set.split || split_mode_now() != SPM_ROULETTE || n_breaks < 3u) {
        bars = 0u;
        return;
    }
    brk_status_ctx(ch_engine, &st);
    if (!st.playing) {
        bars = 0u;
        was = -1;
        return;
    }
    if (st.bar16 == 0 && was != 0 && ++bars % SP_EVERY[split_opt_now()] == 0u && brk_next < 0) {
        uint32_t now = split_b_of(set.brk), b = now, k;
        for (k = 0; k < 8u && (b == now || b == set.brk); k++)
            b = fx_hash(plat_ms() + k * 7919u + bars) % n_breaks;
        if (b != now && b != set.brk) {
            set.split_b = (uint8_t)(b + 1u);
            break_ask(set.brk);
            app_say("ROULETTE", break_name(b));
        }
    }
    was = st.bar16;
}

/* SPLIT open on HOME's accordion, its rows from y: A and B, each its bar; MAIN: the mode (and whether it is in);
 * B: what B plays (its TEMPO, PITCH, LEVEL) */
static void split_pair_cards(int32_t y, int on)
{
    if (on) {
        cv_rect(8, y, 103, 22, C_HI);
        cv_text(8 + (103 - text_w(&FONT_B, "A")) / 2, y + 1, &FONT_B, "A", C_BLACK);
        cv_text(115, y + 5, &FONT_B, "+", C_WHITE);
        cv_rect(129, y, 103, 22, C_AMB);
        cv_text(129 + (103 - text_w(&FONT_B, "B")) / 2, y + 1, &FONT_B, "B", C_BLACK);
        return;
    }
    cv_rect(8, y, 103, 22, C_BLOCK);
    cv_rect(8, y, 3, 22, C_AMB);
    cv_text(16, y + 1, &FONT_XS, "BREAK A", C_HI);
    cv_text(16, y + 10, &FONT_T, break_name(set.brk), C_HI);
    cv_text(115, y + 5, &FONT_B, "+", C_WHITE);
    cv_rect(129, y, 103, 22, C_BLOCK);
    cv_rect(129, y, 3, 22, C_HI);
    cv_text(137, y + 1, &FONT_XS, "BREAK B", C_HI);
    cv_text(137, y + 10, &FONT_T, break_name(split_b_of(set.brk)), C_HI);
}
/* SPLIT's BASS open: what it follows and how it plays, then the two bars as their slices (A's audio amber, B's orange,
 * the followed ones lit, dimmed for DUCK, hollow for OUT), the bass's notes under them in ice (where KICKS, HITS,
 * HOLD or LINE put them), the playhead and the slice sounding */
static void sbass_body(int32_t y)
{
    static const uint8_t LINE_H[4] = {0u, 0u, 12u, 7u};
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    brk_status_t st;
    char t[40], v[12];
    uint32_t k, n = b ? b->nslices : 0u, from, len, step = 0u, follow = set.sbass_follow % SBF_N, ready;
    int32_t x0 = 8, ww = 224, prev_in = 0;
    uint16_t ice = RGB(150, 220, 255);
    brk_status_ctx(ch_engine, &st);
    ready = set.split && b && b->split && n;
    from = ready ? sb_from(b) : 0u;
    len = ready ? b->len : 1u;
    t[0] = 0;                            /* the first row: BASS, what it does, its state */
    cv_text(8, y, &FONT_T, "BASS", C_GRAY);
    if (follow == SBF_OFF)
        text_cat(t, "OFF");
    else {
        text_cat(t, SB_PLAYS[set.sbass_plays % SBP_N]);
        text_cat(t, " UNDER ");
        text_cat(t, follow == SBF_B ? "B" : "A");
    }
    cv_text(48, y, &FONT_T, t, follow == SBF_OFF ? C_DIM : C_WHITE);
    {
        const char *state = !set.split ? "SPLIT OFF" : follow == SBF_OFF ? "K1 TO FOLLOW" : !st.playing ? "PLAY TO HEAR"
                          : sb_note >= 0 && sb_in ? "PLAYING" : "WAITING";
        cv_text(236 - text_w(&FONT_XS, state), y + 1, &FONT_XS, state,
                sb_note >= 0 && sb_in && st.playing ? ice : !set.split ? C_AMB : C_DIM);
    }
    y += 15;
    t[0] = 0;                            /* the sound: EDIT's engine, the root, UNDER */
    text_cat(t, BASS_ENGINE_NAME[set.bass_engine % BASS_ENGINE_COUNT]);
    text_cat(t, "  ");
    note_text((int32_t)sb_root(), v);
    text_cat(t, v);
    text_cat(t, "  BREAK ");
    text_cat(t, SB_UNDER[set.sbass_under % SBU_N]);
    cv_text(8, y, &FONT_XS, t, C_GRAY);
    y += 15;
    for (k = 0; k < n && ready; k++) {   /* the slices, the bass under them */
        int32_t xa = x0 + (int32_t)((float)b->slice[k] / (float)len * (float)ww),
                xb = x0 + (int32_t)((float)(k + 1u < n ? b->slice[k + 1u] : b->len) / (float)len * (float)ww) - 1;
        uint32_t isb = from >> k & 1u;
        int in = follow != SBF_OFF && (follow == SBF_B ? isb : !isb);
        uint16_t col = isb ? C_AMB : C_HI;
        int hit;
        if (xb <= xa)
            xb = xa + 1;
        if (!in)                         /* (not followed: its own colour, dimmed) */
            cv_rect(xa, y, xb - xa, 14, rgb_mix(col, C_BLACK, 175u));
        else if (set.sbass_under == SBU_OUT) {   /* OUT: hollow */
            cv_rect(xa, y, xb - xa, 14, C_BLOCK);
            cv_rect(xa, y, xb - xa, 2, col);
            cv_rect(xa, y + 12, xb - xa, 2, col);
        } else {                         /* FULL: lit; DUCK: lit, its middle dark */
            cv_rect(xa, y, xb - xa, 14, col);
            if (set.sbass_under == SBU_DUCK)
                cv_rect(xa, y + 4, xb - xa, 6, rgb_mix(col, C_BLACK, 140u));
        }
        if ((int32_t)k == st.slice && st.playing)
            cv_rect(xa, y + 15, xb - xa, 2, C_WHITE);
        hit = in && (set.sbass_plays == SBP_KICKS ? (roles_now[k] >> ROLE_KICK & 1u) != 0u
                     : set.sbass_plays == SBP_HOLD ? !prev_in : 1);
        if (in) {                        /* the bass lane: its notes (HOLD: one long one through) */
            int32_t h = set.sbass_plays == SBP_LINE ? (int32_t)LINE_H[step & 3u] : 0, ny = y + 34 - h / 2 - 3;
            if (hit && !prev_in)
                step = 0u;
            if (hit && set.sbass_plays == SBP_LINE)
                h = (int32_t)LINE_H[step++ & 3u], ny = y + 34 - h / 2 - 3;
            if (set.sbass_plays == SBP_HOLD || set.sbass_plays == SBP_KICKS)
                cv_rect(xa, y + 31, xb - xa + 1, 3, rgb_mix(ice, C_BLACK, 150u));   /* (held on) */
            if (hit && set.sbass_plays != SBP_HOLD)
                cv_rect(xa, ny, xb - xa > 2 ? xb - xa - 1 : 2, 6, ice);
            else if (hit)
                cv_rect(xa, y + 29, 3, 7, ice);
        }
        prev_in = in;
    }
    if (!ready) {
        cv_rect(8, y, 224, 14, C_BLOCK);
        cv_text(16, y + 1, &FONT_T, set.split ? "WAITING FOR THE SPLIT" : "SPLIT OFF: TURN K1 ON MAIN", C_GRAY);
    } else if (st.playing && st.pos >= 0.0f) {   /* the playhead over both */
        int32_t px = x0 + (int32_t)(st.pos / (float)len * (float)ww);
        cv_rect(px, y - 2, 1, 42, C_WHITE);
    }
    cv_rect(8, y + 41, 224, 14, C_BLOCK);
    cv_rect(8, y + 41, 3, 14, ice);
    cv_text(16, y + 42, &FONT_XS, "K1 FOLLOW / K2 PLAYS / K3 NOTE / K4 UNDER", C_WHITE);
}
static void split_body(int32_t y)
{
    char t[40], v[16];
    if (sp_part == 2u) {
        sbass_body(y);
        return;
    }
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    brk_status_t st;
    uint32_t k, m = split_mode_now();
    int on = set.split != 0u;
    brk_status_ctx(ch_engine, &st);
    if (!set.split) {
        cv_rect(8, y, 224, 15, C_BLOCK);
        cv_rect(8, y, 3, 15, C_AMB);
        cv_text(16, y + 1, &FONT_T, "SPLIT OFF", C_WHITE);
        {
            const char *nav = sp_part ? "SELECT: MAIN" : "K1 / MODE";
            cv_text(232 - text_w(&FONT_XS, nav), y + 3, &FONT_XS, nav, C_AMB);
        }
        split_pair_cards(y + 18, 0);
        cv_text(8, y + 44, &FONT_T, "TWO BREAKS / ONE PATTERN", C_WHITE);
        cv_rect(8, y + 59, 224, 14, C_HI);
        cv_text(16, y + 60, &FONT_T, sp_part ? "SELECT TO MAIN / K1 TO BAR" : "TURN K1 TO BAR", C_BLACK);
        cv_text(8, y + 78, &FONT_XS, "SEL + ENV: PAGE GUIDE", C_AMB);
        return;
    }
    for (k = 0; k < 2u; k++) {
        int32_t yy = y + (int32_t)k * 13;
        const char *state = !b || !b->split ? "WAIT" :
                            st.half == (int32_t)k ? "SOLO" : st.half >= 0 ? "MUTED" : "LIVE";
        uint16_t color = !b || !b->split || (st.half >= 0 && st.half != (int32_t)k) ? C_DIM :
                         st.half == (int32_t)k ? C_HI : C_GRAY;
        cv_text(8, yy, &FONT_T, k ? "B" : "A", C_GRAY);
        cv_text(24, yy, &FONT_T, break_name(k ? split_b_of(set.brk) : set.brk), C_HI);
        cv_text(132, yy + 1, &FONT_XS, state, color);
        cv_text(186, yy + 1, &FONT_XS, set.split_bars >> k & 1u ? "ITS BAR 2" : "ITS BAR 1", C_DIM);
    }
    y += 26;
    t[0] = 0;
    if (sp_part) {                       /* B's TEMPO, PITCH, LEVEL */
        for (k = 1; k < 4u; k++) {
            split_sel_value((int)k, v);
            if (k > 1u)
                text_cat(t, "  ");
            text_cat(t, v);
        }
        cv_text(8, y, &FONT_T, "B PLAYS", C_GRAY);
    } else {
        text_cat(t, SPM_NAME[m]);
        if (m != SPM_BAR) {
            text_cat(t, " ");
            text_cat(t, split_opt_name(m, split_opt_now()));
        }
        cv_text(8, y, &FONT_T, "MODE", C_GRAY);
        if (on) {
            const char *state = brk_next >= 0 ? "NEXT BAR" : b && b->split ? "LIVE" : "WAITING";
            cv_text(236 - text_w(&FONT_XS, state), y + 1, &FONT_XS, state,
                    brk_next >= 0 ? C_AMB : b && b->split ? C_HI : C_DIM);
        }
    }
    cv_text(64, y, &FONT_T, t, C_WHITE);
    split_pair_cards(y + 20, 1);
    {
        static const char *const H[SPM_N] = {"BAR 1 A / BAR 2 B", "A AND B TRADE BEATS", "SWAP ROLES: GROOVE + HITS",
                                             "PLAY A AND B IN A PHRASE", "B CHANGES FROM THE BANK"};
        cv_rect(8, y + 45, 224, 14, C_BLOCK);
        cv_rect(8, y + 45, 3, 14, C_HI);
        cv_text(16, y + 46, &FONT_XS, sp_part ? "K1 OPT / K2 TEMPO / K3 PITCH / K4 LEVEL" : H[m],
                C_WHITE);
        cv_text(8, y + 64, &FONT_XS, "SEL + ENV: PAGE GUIDE", C_AMB);
    }
}

/* HOME's fourth part, LOOP (1.7, PRD_PACKS PS-003): a pack break's own loop, as its pack set it and as you change it
 * here (saved with SAVE, per pack): K1 LENGTH, the window (2 bars .. 1/4 bar), K2 its first step, K3 pitch, K4 gain. SEL + a
 * knob: back to the pack's. The break follows at the next bar. Built-in breaks: as they are */
static const char *const LOOP_LEN[4] = {"2 BARS", "1 BAR", "1/2 BAR", "1/4 BAR"};
static uint32_t loop_len_i(uint32_t steps) { return steps >= 32u ? 0u : steps >= 16u ? 1u : steps >= 8u ? 2u : 3u; }
static void loop_value(int i, char *t)
{
    const bank_sset_t *ss = sset_of(set.brk);
    t[0] = 0;
    if (!ss) {
        text_cat(t, i ? "" : "BUILT IN");
        return;
    }
    if (i == 0)
        text_cat(t, LOOP_LEN[loop_len_i(ss->loop_steps)]);
    else if (i == 1) {
        text_cat(t, "STEP ");
        int_text((int32_t)ss->loop_start + 1, t + 5);
    } else {
        int32_t v = i == 2 ? ss->pitch : ss->gain_db;
        if (v > 0)
            text_cat(t, "+");
        int_text(v, t + (v > 0));
        if (i == 3)
            text_cat(t, " DB");
    }
}
static void loop_turn(int i, int32_t d)
{
    char t[16];
    static const char *const LN[4] = {"LENGTH", "FROM", "PITCH", "GAIN"};
    bank_sset_t *ss = set.brk < n_user && set.brk < BANK_SLOTS ? &mq.ss[set.brk] : 0;
    if (!ss) {
        app_say("LOOP", "PACK BREAKS ONLY");
        return;
    }
    if (ui.btn & 1u << B_SEL) {          /* SEL + a knob: the pack's own again */
        ss_from_pack(set.brk);
        app_say("LOOP", "AS THE PACK HAS IT");
    } else {
        if (i == 0)
            ss->loop_steps = (uint8_t)(32u >> clamp((int32_t)loop_len_i(ss->loop_steps) + (d > 0 ? 1 : -1), 0, 3));
        else if (i == 1)
            ss->loop_start = (uint8_t)clamp((int32_t)ss->loop_start + d, 0, 32 - (int32_t)ss->loop_steps);
        else if (i == 2)
            ss->pitch = (int8_t)clamp((int32_t)ss->pitch + d, -24, 24);
        else
            ss->gain_db = (int8_t)clamp((int32_t)ss->gain_db + d, -24, 12);
        if (ss->loop_start + ss->loop_steps > 32u)
            ss->loop_start = (uint8_t)(32u - ss->loop_steps);
        loop_value(i, t);
        app_say(LN[i], t);
    }
    break_ask(set.brk);                  /* the break again, at the next bar */
    redraw_bf();
}
/* LOOP open on HOME's accordion, its rows from y: the break, its two bars' 16ths with the window lit */
static void loop_body(int32_t y)
{
    const bank_sset_t *ss = sset_of(set.brk);
    uint32_t k;
    cv_text(8, y, &FONT_T, break_name(set.brk), C_HI);
    for (k = 0; k < 32u; k++) {
        int in = ss && k >= ss->loop_start && k < (uint32_t)ss->loop_start + ss->loop_steps;
        cv_rect(8 + (int32_t)k * 7, y + 16, 6, 14, !ss || in ? C_BLOCK_HI : C_BLOCK);
        if (!(k & 3u))
            cv_rect(8 + (int32_t)k * 7, y + 32, 1, 4, k & 15u ? C_LINE : C_GRAY);
    }
    cv_text(8, y + 40, &FONT_XS, ss ? "SEL + A KNOB: AS THE PACK HAS IT" : "A PACK BREAK'S OWN LOOP: LOAD A PACK", C_DIM);
}

static void global_part(uint32_t g)      /* GLOBAL open on part g */
{
    ui.gpage = (uint8_t)g;
    ui.page = PG_GLOBAL;
    ui.reset_t = 0u;                     /* (RESET ALL asks again) */
    redraw_bf();
    page_say();
}
static void global_walk(int32_t d)       /* SELECT on GLOBAL: d parts along the accordion, stopping at its ends */
{
    if (ui.gpage == GP_PACK) {
        arp_pack_select(d);
        return;
    }
    int32_t p = (int32_t)g_pos(ui.gpage) + d;
    int32_t last = (int32_t)G_SEC_AT[GSECS - 1u] - 1; /* PACK opens with GLO; SYSTEM remains SELECT's last part */
    global_part(G_ORDER[clamp(p, 0, last)]);
}
static void global_button(void)          /* GLO: GLOBAL (CONNECT's MIDI); again, the next section */
{
    global_part(ui.page == PG_GLOBAL ? G_ORDER[G_SEC_AT[(g_sec(ui.gpage) + 1u) % GSECS]] : GP_MIDI);
}
