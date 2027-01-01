/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the recorder (docs/PRD.md 8.4, 2 Dec 2026). REC armed and PLAY: everything played is recorded into the
 * pattern, as it plays, and the take runs on into the next pattern when one ends; PLAY plays it back as it was played.
 * (Part of app.c's unity: included after ui/seq.c.)
 *
 * What is recorded: what the UI asks of the engine, where it asks it (the rc_* calls below stand in for brk_key,
 * brk_pad, brk_ly_hit, brk_ly_want, brk_half, brk_jog, brk_role_hit), the ARP keys'
 * effects held and latched, and every change to the settings that are the sound (a knob turned: the FX chain, the pads,
 * a slice's loop and effect, the gate, the tempo, the break, the split ...: rc_musical), as the bytes that changed. A
 * take's first pattern begins with how the FM-1 was set (its STATE: each of those bytes that isn't the factory's, the
 * loops on, the half latched, the effect keys latched), so a take plays back the same whatever was changed since.
 *
 * When: each event at its tick in its pattern (the 16th's 1/120, RC_TPS: the transport's 16ths, swung as they play),
 * read from the engine's own clock (brk_status steps and phase) where the UI acted. The engine takes a key, a pad, a
 * knob at its next audio block whatever the timing, so an event played back at its tick lands on the block it landed on
 * when it was played. QUANT moves each hit (a key, a pad, a shot down; its release with it) that much of the way to its
 * 16th as it plays: the recording keeps the times.
 *
 * Playing back a take puts the user's own settings aside (rc_shadow) and gives them back at STOP. */

static settings_t rc_shadow PLAT_POOL;   /* recording: the settings as last recorded (the diff's base); playing back:
                                          * the user's own, given back at STOP */
#define RC_WORDS (sizeof(settings_t) / 4u)
_Static_assert(sizeof(settings_t) % 4u == 0u, "the settings are whole words");
static uint8_t rc_fold[RC_WORDS] PLAT_POOL;   /* an overdub: each settings word's four bytes XORed together, as last
                                          * recorded or played (a byte changed always changes its word's; the
                                          * playback's own moves update it, so they aren't yours). A quarter of a copy:
                                          * the RAM went to Bluetooth's central (linking two CHOPPAHs) */
enum { RS_BOTH, RS_PANEL, RS_MIDI, RS_N };            /* REC's SOURCE (set.rec_src) */
enum { RM_NEW, RM_MERGE, RM_REPLACE, RM_N };          /* REC's MODE (set.rec_mode) */
enum { RL_NONE, RL_HITS, RL_PADS, RL_LAYER, RL_MOVES, RL_BASS }; /* the lanes (RL_BASS: the bass) */
#define RL_EVERY 0x3Eu                   /* every lane's bit */
#define RL_ALL 0u                        /* set.rec_lanes: every lane, */
#define RL_FOCUS 1u                      /* SEQ's lane in focus, or RL_FOCUS + RL_HITS .. RL_MOVES: that one */
#define RC_PLACED 0x20u                  /* in a loop's on or off (RC_LOOP's a): put in on SEQ, not a tap recorded. It is
                                          * on from its on to its off and no longer, whatever pattern comes next */
#define RC_FRESH 0x40u                   /* an overdub's event put in ahead of the playback: not played this pass
                                          * (the playback clears it as it passes) */
static struct {
    uint8_t on;                          /* a take is being recorded */
    uint8_t first;                       /* its first pattern */
    uint8_t full;                        /* it ran out of room */
    uint8_t tick2;                       /* (the settings looked at every other frame: 30 a second) */
    uint16_t keys, pads, shots, pfx;     /* recorded down, not yet up (let go at the take's end) */
    uint8_t back;                        /* a take ended: STOP goes back to its first pattern (RC_SELF none) */
    uint8_t dub;                         /* rc.on is an overdub (MERGE, REPLACE) into what plays, not a new take */
    uint8_t lanes;                       /* bit RL_*: the lanes recorded */
    uint8_t count;                       /* the count-in is counting (the take or the overdub begins at rp.t0) */
    uint8_t punch;                       /* a punch armed (SEL + REC on SEQ): pattern punch_p, its ticks [lo, hi) */
    uint8_t punch_p;
    uint16_t punch_lo, punch_hi;
    uint16_t dub_k;                      /* an overdub: where its last event went (a setting's value slots follow) */
    int16_t bass;                        /* the bass note recorded down, not yet up (-1 none) */
    uint8_t dub_bass;                    /* an overdub's pattern had bass notes when it began (the split's stays quiet) */
    uint8_t chrom_shot;                  /* the chromatic notes MIDI holds in the take (bit k: k over the root), their shot */
    uint16_t chrom;
} rc = {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, RC_SELF, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, -1, 0u, 0u, 0u};
static int pat_has_bass(uint32_t p);
static uint16_t rc_chroma_keys;
static uint8_t rc_chroma_shot[16], rc_chroma_note[16];
static struct {
    uint8_t run;                         /* the transport is running (the pattern clock below is valid) */
    uint8_t on;                          /* the pattern playing is a recording, being played back */
    uint8_t aside;                       /* the user's settings are in rc_shadow (back at STOP) */
    uint8_t take;                        /* the take whose STATE is in force (its first pattern), RC_SELF none */
    uint32_t t0;                         /* the pattern's start, in ticks of the transport */
    uint8_t loops, loff, loff_n;         /* bit a loop: on by the playback (RC_PLACED), its off waiting since loff_at, and
                                          * loff_n passes */
    int32_t loff_at;
    int32_t last;                        /* the transport's tick when last looked */
    uint16_t i;                          /* the next event (of the pattern's) */
    uint16_t keys, pads, shots, chromatic; /* held by the playback */
    uint8_t chromatic_shot[16], chromatic_note[16];
    int16_t dq[16 + NPFX + 16 + 1];      /* the QUANT's shift of each key's, pad's, shot's, the bass's last down (its up
                                          * follows) */
    uint8_t bass;                        /* the playback holds a bass note: 1, | 2 an exact one (its off exact too) */
    uint8_t apply, brk;                  /* settings written this pass: apply them; the break or the split changed */
    uint8_t pre;                         /* PLAY put the take's state in place already (rc_play_pressed) */
    uint32_t join;                       /* SONG picked while playing: the bar line its pattern starts on, 0 none */
    uint16_t ka;                         /* an exact pattern (PF_EXACT): its keys before this tick were sent ahead
                                          * (rp_ahead) */
    uint16_t oa;                         /* its notes out before this tick are in the queue (rp_out) */
    uint8_t look;                        /* rp_look_ahead's fold: the break and the split only */
    uint32_t looked;                     /* the start it last looked ahead to */
} rp;
_Static_assert(RC_TPS == BRK_KEY_TPS, "the recorder's ticks are the engine's timed keys'");
static uint16_t rc_dn_t[16] PLAT_POOL;   /* an overdub into an exact pattern: each key's down, at the tick it sounds on
                                          * (its up never before it) */

static int32_t rc_tick(const brk_status_t *st)   /* the transport's tick, -1 stopped */
{
    if (!st->playing || !st->steps)
        return -1;
    return (int32_t)((st->steps - 1u) * RC_TPS) + (int32_t)(st->phase * (float)RC_TPS);
}
static uint32_t rc_break_bars(void)
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    uint32_t n = b && b->bars ? b->bars : 2u;
    return n > RC_BARS_MAX ? RC_BARS_MAX : n;
}
static uint32_t pat_bars(uint32_t p)     /* how long pattern p plays: its recording's, else the break's */
{
    return pats.p[p % NPAT].bars ? pats.p[p % NPAT].bars : rc_break_bars();
}
static uint32_t pat_ticks(uint32_t p) { return pat_bars(p) * 16u * RC_TPS; }

/* the settings that are the sound (the rest is the FM-1's: MIDI, Bluetooth, the clock, the voices, which pattern) */
#define RC_OFF(f) ((uint32_t)offsetof(settings_t, f))
static int rc_musical(uint32_t o)
{
    static const uint16_t X[][2] = {
        {0u, 4u}, {RC_OFF(clk_in), RC_OFF(midi_to) + 1u}, {RC_OFF(pattern), RC_OFF(click)}, {RC_OFF(rsv), RC_OFF(rsv) + 1u},
        {RC_OFF(midi_ch), RC_OFF(split)}, {RC_OFF(ly_lv), RC_OFF(ly_sv) + 1u}, {RC_OFF(rsv_mc2), RC_OFF(rsv_mc2) + 4u},
        {RC_OFF(rec_src), RC_OFF(rec_count) + 1u}, {RC_OFF(link_auto), RC_OFF(clk_x2) + 1u},
        {RC_OFF(play_mode), RC_OFF(play_rsv) + 3u},
        {RC_OFF(bass_engine), RC_OFF(sbass_under) + 1u},
        {RC_OFF(seq_launch), RC_OFF(seq_chain) + 16u}, {RC_OFF(split_look), RC_OFF(split_look) + 1u},
        {RC_OFF(usb_audio_fixed), RC_OFF(usb_audio_rsv) + 3u}, {RC_OFF(cho_rep), (uint16_t)sizeof(settings_t)}};   /* (REC's item: how you record, not the
                                          * sound; the bass: played by hand, not recorded, PRD_BASS 7) */
    uint32_t k;
    for (k = 0; k < sizeof X / sizeof X[0]; k++)
        if (o >= X[k][0] && o < X[k][1])
            return 0;
    if (o >= RC_OFF(tempo_x10) && o < RC_OFF(tempo_x10) + 2u && ext_active())
        return 0;                        /* (an outside clock's tempo isn't played) */
    return 1;
}
static int rc_breakish(uint32_t o)       /* the break or the split: brought in by break_ask */
{
    return o == RC_OFF(brk) || (o >= RC_OFF(split) && o <= RC_OFF(split_bars)) ||
           (o >= RC_OFF(split_mode) && o < RC_OFF(split_rsv));
}

/* --- the events of a pattern: cut out, appended, put in, taken out (the table's first / n follow) --- */
static void rc_cut(uint32_t p)           /* pattern p's events gone (the rest close up) */
{
    pat_t *q = &pats.p[p];
    uint32_t i, a = q->first, n = q->n;
    rc_bin_drop(p);
    if (!n) {
        q->first = (uint16_t)pats.nev;
        return;
    }
    for (i = a; i + n < pats.nev; i++)
        rc_ev[i] = rc_ev[i + n];
    pats.nev -= n;
    for (i = 0; i < NPAT; i++)
        if (pats.p[i].first > a)         /* (an empty one's place means nothing: kept in range) */
            pats.p[i].first = pats.p[i].n ? (uint16_t)(pats.p[i].first - n) : 0u;
    q->n = 0u;
    q->first = (uint16_t)pats.nev;
    rc_dirty = 1u;
}
static int rc_insert(uint32_t p, uint32_t at, rc_ev_t e)   /* event e at index at of pattern p (0 .. n): 0 full */
{
    pat_t *q = &pats.p[p];
    uint32_t i, k;
    if (pats.nev >= RC_SLOTS)
        return 0;
    if (!q->n)                           /* (emptied: the others moved on since; its events go last) */
        q->first = (uint16_t)pats.nev;
    k = q->first + at;
    for (i = pats.nev; i > k; i--)
        rc_ev[i] = rc_ev[i - 1u];
    rc_ev[k] = e;
    pats.nev++;
    for (i = 0; i < NPAT; i++)
        if (i != p && pats.p[i].first >= k && pats.p[i].n)
            pats.p[i].first++;
    q->n++;
    rc_dirty = 1u;
    return 1;
}
static void rc_remove(uint32_t p, uint32_t at, uint32_t n)   /* n events from index at of pattern p */
{
    pat_t *q = &pats.p[p];
    uint32_t i, k = q->first + at;
    for (i = k; i + n < pats.nev; i++)
        rc_ev[i] = rc_ev[i + n];
    pats.nev -= n;
    for (i = 0; i < NPAT; i++)
        if (i != p && pats.p[i].first > k)
            pats.p[i].first = pats.p[i].n ? (uint16_t)(pats.p[i].first - n) : 0u;
    q->n = (uint16_t)(q->n - n);
    rc_dirty = 1u;
}

/* --- recording --- */
static void rc_end(void);
static uint32_t rc_slot_for(uint32_t p, uint32_t t);
static uint32_t rc_len(const rc_ev_t *e);
static uint32_t ed_focus_mask(void);     /* (ui/edit.c: the lanes SEQ has in focus, bits RL_*) */
static uint32_t rc_lane_of(uint32_t op)  /* the lane an event records into (an up: its down's) */
{
    switch (op) {
    case RC_KEY_DN: case RC_KEY_UP: case RC_ROLE: return RL_HITS;
    case RC_PAD_DN: case RC_PAD_UP: case RC_PFX: return RL_PADS;
    case RC_SHOT_DN: case RC_SHOT_UP: case RC_CHROM_DN: case RC_CHROM_UP: case RC_LOOP: return RL_LAYER;
    case RC_HALF: case RC_JOG: return RL_MOVES;
    case RC_BASS_DN: case RC_BASS_UP: return RL_BASS;
    default: return op >= RC_SET8 ? RL_MOVES : RL_NONE;
    }
}
static uint32_t rc_lanes_now(void)       /* REC's LANES, as bits RL_* */
{
    uint32_t l = set.rec_lanes;
    if (l == RL_ALL || l > RL_FOCUS + RL_BASS)
        return RL_EVERY;
    if (l == RL_FOCUS)
        return ed_focus_mask();
    if (l == RL_FOCUS + RL_BASS)
        return 1u << RL_BASS;
    if (l >= RL_FOCUS + RL_LAYER)        /* (AUTOMATION kept its number, 4, when SHOTS / LOOPS left it: 5) */
        l = RL_FOCUS + RL_LAYER + RL_FOCUS + RL_MOVES - l;
    return 1u << (l - RL_FOCUS);
}
static int rc_src_ok(void)               /* REC's SOURCE takes what is played now (the panel's, or MIDI's) */
{
    return set.rec_src == RS_BOTH || (set.rec_src == RS_MIDI) == (rc_from_midi != 0u);
}
static int rc_wants(uint32_t op) { return rc.on && rc_src_ok() && (rc.lanes >> rc_lane_of(op) & 1u); }
static void rc_unmark(uint32_t p)        /* an overdub's marks on pattern p, gone (its events play from now on) */
{
    const pat_t *q = &pats.p[p % NPAT];
    uint32_t i;
    for (i = 0; i < q->n; i += rc_len(&rc_ev[q->first + i]))
        if (rc_ev[q->first + i].op < RC_SET8)
            rc_ev[q->first + i].op &= (uint8_t)~RC_FRESH;
}
static void rc_full(void)
{
    if (!rc.full) {
        rc.full = 1u;
        app_warn("RECORDING FULL", rc.dub ? "OVERDUB ENDED" : "TAKE ENDED");
        rc_end();
    }
}
static void rc_dub_at(uint32_t t, uint32_t op, uint32_t a)   /* an overdub: into the pattern playing, in time order
                                          * (ahead of the playback: marked, so it isn't played twice) */
{
    uint32_t p = set.pattern % NPAT, k;
    pat_t *q = &pats.p[p];
    rc_ev_t e;
    if (!q->bars) {                      /* (a pattern without a recording: one, empty, as long as the break) */
        rc_cut(p);
        q->bars = (uint8_t)rc_break_bars();
        q->next = RC_SELF;
        q->flags = q->quant = 0u;
    }
    k = op == RC_CONT ? rc.dub_k : rc_slot_for(p, t);
    e.t = (uint16_t)t;
    e.op = (uint8_t)(op != RC_CONT && op < RC_NOPS && k >= rp.i ? op | RC_FRESH : op);
    e.a = (uint8_t)a;
    if (!rc_insert(p, k, e)) {
        rc_full();
        return;
    }
    if (k < rp.i)
        rp.i++;
    rc.dub_k = (uint16_t)(k + 1u);
}
/* --- the keys at their ticks (PF_EXACT, 20 Dec 2026). A hand's key waits for the SNAP's next point (brk_snap); a
 * pattern's keys are where they sound, each its own hit (brk_key_at_ctx), sent a little ahead (rp_ahead) so that each
 * begins on its sample. The takes before kept the press: rc_exact moves each down to where the SNAP had it sound. */
static int pat_exact(uint32_t p) { return (pats.p[p % NPAT].flags & PF_EXACT) != 0u; }
static uint32_t rc_snap_ticks(void)      /* the keys' SNAP in ticks, 0 OFF */
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    float g = b && b->nslices ? SNAP_SL[snap_index()] * (float)(b->bars * 16u) / (float)b->nslices : 0.0f;
    return g > 0.0f ? (uint32_t)(g * (float)RC_TPS + 0.5f) : 0u;
}
static void ed_sort(uint32_t p);         /* (ui/edit.c) */
static void rp_resync(uint32_t p);
static void rc_exact(uint32_t p)         /* pattern p's downs where they sound (once), its ups never before them */
{
    pat_t *q = &pats.p[p % NPAT];
    uint32_t i, k, g, lim, moved = 0u;
    if (q->flags & PF_EXACT)
        return;
    q->flags |= PF_EXACT;
    rc_dirty = 1u;
    g = rc_snap_ticks();
    if (!g || !q->n || !q->bars)
        return;
    lim = pat_ticks(p) - 1u;
    for (i = 0; i < q->n; i += rc_len(&rc_ev[q->first + i])) {
        rc_ev_t *e = &rc_ev[q->first + i];
        uint32_t t;
        if ((e->op & (uint8_t)~RC_FRESH) != RC_KEY_DN)
            continue;
        t = (e->t / g + 1u) * g;         /* (the next point after the press: the SNAP's, as the engine took it) */
        t = t > lim ? lim : t;
        for (k = i + 1u; k < q->n; k += rc_len(&rc_ev[q->first + k])) {
            rc_ev_t *u = &rc_ev[q->first + k];
            uint32_t op = u->op & (uint8_t)~RC_FRESH;
            if ((op == RC_KEY_UP || op == RC_KEY_DN) && (u->a & 15u) == (e->a & 15u)) {
                if (op == RC_KEY_UP && u->t <= t)
                    u->t = (uint16_t)(t < lim ? t + 1u : lim);
                break;
            }
        }
        if (e->t != t) {
            e->t = (uint16_t)t;
            moved++;
        }
    }
    if (moved) {
        ed_sort(p % NPAT);
        rp_resync(p % NPAT);
    }
}
static void rc_exact_all(void)
{
    uint32_t p;
    for (p = 0; p < NPAT; p++)
        if (pats.p[p].bars)
            rc_exact(p);
}
static uint32_t rc_t_sound(uint32_t t)   /* a key pressed at tick t (playing): the tick it sounds on, the SNAP's */
{
    uint32_t g = rc_snap_ticks(), a = rp.t0 + t;
    if (!g)
        return t;
    a = (a / g + 1u) * g - rp.t0;
    return a >= pat_ticks(set.pattern) ? pat_ticks(set.pattern) - 1u : a;
}
static int rp_key_at(const rc_ev_t *e, uint32_t at)   /* a pattern's key at transport tick at; 0: the queue is full */
{
    uint32_t a = e->a, s = a & 15u;
    int dn = (e->op & (uint8_t)~RC_FRESH) == RC_KEY_DN;
    if (!brk_key_at_ctx(ch_engine, (int)s, dn, dn ? 16u - (a >> 4) : 16u, at))
        return 0;
    rp.keys = (uint16_t)(dn ? rp.keys | 1u << s : rp.keys & ~(1u << s));
    return 1;
}
static void rp_key_flush(void)           /* the keys sent ahead and not yet sounding: dropped (a seek, a stop, a launch) */
{
    (void)brk_key_at_ctx(ch_engine, -1, 0, 0u, 0u);
    rp.ka = rp.oa = 0u;
    if (set.seq_out)
        oq_flush();
}
#define RC_AHEAD_MS 24u                  /* how far ahead a pattern's keys go (a frame drawn, a block) */
#define RC_HURRY_MS 150u                 /* and while a break change is on its way: over its decoding and its listening, which
                                          * hold the main loop (break_poll), so no hit at the bar line waits for them */
static uint32_t rp_ahead_ticks(void)
{
    uint32_t sl = brk_step_len_samples_ctx(ch_engine);
    return sl ? (brk_hurry ? RC_HURRY_MS : RC_AHEAD_MS) * (BRK_SR / 1000u) * RC_TPS / sl : 0u;
}
static int32_t rc_eff(const pat_t *q, const rc_ev_t *e, int fire);
static int rc_replacing(uint32_t p, const rc_ev_t *e);
static void rp_ahead(const pat_t *q, int32_t now)   /* an exact pattern's keys of the next RC_AHEAD_MS, sent now */
{
    uint32_t i, end = pat_ticks(set.pattern);
    int32_t h = now - (int32_t)rp.t0 + (int32_t)rp_ahead_ticks();
    if (h > (int32_t)end)
        h = (int32_t)end;
    if (h <= (int32_t)rp.ka)
        return;
    for (i = rp.i; i < q->n; i += rc_len(&rc_ev[q->first + i])) {
        const rc_ev_t *e = &rc_ev[q->first + i];
        int32_t f;
        if ((int32_t)e->t >= h + (int32_t)RC_TPS / 2)
            break;                       /* (QUANT moves a hit at most half a 16th) */
        if (e->op != RC_KEY_DN && e->op != RC_KEY_UP)
            continue;                    /* (an overdub's own, RC_FRESH: not played) */
        f = rc_eff(q, e, 0);
        if (f < (int32_t)rp.ka || f >= h || rc_replacing(set.pattern % NPAT, e))
            continue;
        (void)rc_eff(q, e, 1);
        if (!rp_key_at(e, rp.t0 + (uint32_t)f)) {
            h = f;                       /* (full: the rest on the next pass) */
            break;
        }
    }
    rp.ka = (uint16_t)h;
}

static void rc_put_at(uint32_t t, uint32_t op, uint32_t a)   /* into the pattern recorded (a take: always the last
                                          * events; an overdub: rc_dub_at) */
{
    pat_t *q = &pats.p[set.pattern % NPAT];
    if (rc.dub) {
        rc_dub_at(t, op, a);
        return;
    }
    if (pats.nev >= RC_SLOTS) {
        rc_full();
        return;
    }
    rc_ev[pats.nev].t = (uint16_t)t;
    rc_ev[pats.nev].op = (uint8_t)op;
    rc_ev[pats.nev].a = (uint8_t)a;
    pats.nev++;
    q->n++;
    rc_dirty = 1u;
}
static uint32_t rc_t_now(void)           /* the tick in the pattern recorded */
{
    brk_status_t st;
    int32_t t;
    brk_status_ctx(ch_engine, &st);
    t = rc_tick(&st) - (int32_t)rp.t0;
    return t < 0 ? 0u : (uint32_t)t >= pat_ticks(set.pattern) ? pat_ticks(set.pattern) - 1u : (uint32_t)t;
}
static void rc_put(uint32_t op, uint32_t a)
{
    if (rc_wants(op))
        rc_put_at(rc_t_now(), op, a);
}
static void rc_set(uint32_t t, uint32_t o, const uint8_t *now, const uint8_t *was)   /* a 4-byte word at o changed */
{
    uint32_t k, n = 0u, b = 0u;
    for (k = 0; k < 4u && o + k < sizeof(settings_t); k++)
        if (now[o + k] != was[o + k] && rc_musical(o + k)) {
            n++;
            b = k;
        }
    if (!n)
        return;
    if (n == 1u) {                       /* one byte: SET8 and its value */
        rc_put_at(t, RC_SET8 | ((o + b) >> 8 & 15u), (o + b) & 255u);
        rc_put_at(now[o + b], RC_CONT, 0u);
    } else {                             /* the word: SET32 and two halves */
        rc_put_at(t, RC_SET32 | (o >> 8 & 15u), o & 255u);
        rc_put_at((uint32_t)now[o] | (uint32_t)now[o + 1u] << 8, RC_CONT, 0u);
        rc_put_at((uint32_t)now[o + 2u] | (uint32_t)now[o + 3u] << 8, RC_CONT, 0u);
    }
}
static uint8_t rc_fold_of(uint32_t o)    /* the word at byte o, folded */
{
    const uint8_t *z = (const uint8_t *)&set + (o & ~3u);
    return (uint8_t)(z[0] ^ z[1] ^ z[2] ^ z[3]);
}
static void rc_fold_all(void)
{
    uint32_t w;
    for (w = 0; w < RC_WORDS; w++)
        rc_fold[w] = rc_fold_of(w * 4u);
}
static void rc_diff(uint32_t t)          /* every changed word of the sound's settings, into the take (an overdub: each
                                          * word whose fold changed, whole, as SET32) */
{
    const uint8_t *now = (const uint8_t *)&set;
    uint8_t *was = (uint8_t *)&rc_shadow;
    uint32_t o, k;
    if (rc.dub) {
        for (o = 0; o < sizeof(settings_t); o += 4u) {
            uint8_t f = rc_fold_of(o);
            if (f == rc_fold[o / 4u])
                continue;
            rc_fold[o / 4u] = f;
            for (k = 0; k < 4u && !rc_musical(o + k); k++)
                ;
            if (k == 4u)
                continue;
            rc_put_at(t, RC_SET32 | (o >> 8 & 15u), o & 255u);
            rc_put_at((uint32_t)now[o] | (uint32_t)now[o + 1u] << 8, RC_CONT, 0u);
            rc_put_at((uint32_t)now[o + 2u] | (uint32_t)now[o + 3u] << 8, RC_CONT, 0u);
        }
        return;
    }
    for (o = 0; o < sizeof(settings_t); o += 4u) {
        if (now[o] == was[o] && now[o + 1u] == was[o + 1u] && now[o + 2u] == was[o + 2u] && now[o + 3u] == was[o + 3u])
            continue;
        rc_set(t, o, now, was);
        for (k = 0; k < 4u; k++)
            was[o + k] = now[o + k];
    }
}
static void ed_align(void);              /* (ui/edit.c) */
static void ed_align_ahead(int32_t now, uint32_t b);
static void ed_look_ahead(int32_t now, uint32_t b);
static int ed_looping(void);
static void rc_open(uint32_t p)          /* pattern p recorded into from its start: its events cut, at the end */
{
    pat_t *q = &pats.p[p % NPAT];
    ed_align();                          /* (recorded over the break from its bar 1, as it plays back) */
    rc_cut(p % NPAT);
    q->bars = (uint8_t)rc_break_bars();
    q->next = RC_SELF;
    q->flags = 0u;
    q->quant = 0u;
}
static void rc_begin(uint32_t p)         /* a take from pattern p's start (the transport there now) */
{
    uint32_t i;
    brk_ly_status_t ls;
    rc.on = 1u;
    rc.back = RC_SELF;
    rc.first = (uint8_t)p;
    rc.full = 0u;
    rc.dub = 0u;
    rc.lanes = (uint8_t)rc_lanes_now();
    rc.keys = rc.pads = rc.shots = rc.pfx = rc.chrom = 0u;
    rc.bass = -1;
    rp.on = rp.aside = 0u;               /* (what plays now is what the take keeps) */
    rp.take = (uint8_t)p;
    rc_open(p);
    pats.p[p].flags = PF_TAKE;
    /* its STATE: the sound's settings that aren't the factory's (the factory's in set for a moment) */
    rc_shadow = set;
    settings_defaults();
    {
        settings_t mine = rc_shadow;     /* (rc_set compares now (yours) against was (the factory's)) */
        rc_shadow = set;
        set = mine;
    }
    rc_diff(0u);                         /* (rc_shadow becomes yours as it goes) */
    brk_ly_status_ctx(ch_engine, &ls);
    for (i = 0; i < BRK_LY_LOOPS; i++)   /* the loops on, the half latched, the effect keys latched */
        if (ls.on >> i & 1u)
            rc_put_at(0u, RC_LOOP, i | 1u << 2);
    if (brk_get_half_ctx(ch_engine) >= 0)
        rc_put_at(0u, RC_HALF, (uint32_t)(brk_get_half_ctx(ch_engine) + 1));
    for (i = 0; i < NPFX; i++)
        if (pfx_latched >> i & 1u)
            rc_put_at(0u, RC_PFX, i | 1u << 5);
    rc.pfx = 0u;
    ui.redraw |= RG_HEAD;
    app_say("REC", "RECORDING");
}
static void rc_let_go(uint32_t t)        /* what the take holds down, let go (its end) */
{
    uint32_t i;
    for (i = 0; i < 16u; i++) {
        if (rc.keys >> i & 1u)
            rc_put_at(t, RC_KEY_UP, i);
        if (rc_chroma_keys >> i & 1u) { rc_put_at(t, RC_CHROM_UP, (rc_chroma_shot[i] & 15u) | (i << 4)); brk_ly_note_ctx(ch_engine, rc_chroma_shot[i], rc_chroma_note[i], 0); rc_chroma_keys &= (uint16_t)~(1u << i); }
        if (rc.shots >> i & 1u)
            rc_put_at(t, RC_SHOT_UP, i);
        if (rc.chrom >> i & 1u)
            rc_put_at(t, RC_CHROM_UP, (rc.chrom_shot & 15u) | i << 4);
    }
    for (i = 0; i < NPFX; i++) {
        if (rc.pads >> i & 1u)
            rc_put_at(t, RC_PAD_UP, i);
        if (rc.pfx >> i & 1u)
            rc_put_at(t, RC_PFX, i | (uint32_t)(pfx_latched >> i & 1u) << 5);
    }
    rc.keys = rc.pads = rc.shots = rc.pfx = rc.chrom = 0u;
    if (rc.bass >= 0)
        rc_put_at(t, RC_BASS_UP, (uint32_t)rc.bass & 127u);
    rc.bass = -1;
}
static void rc_end(void)                 /* the take ends: it plays round from its first pattern (an overdub: it stops
                                          * recording, the playback plays on) */
{
    if (!rc.on)
        return;
    rc_let_go(rc_t_now());
    rc.on = 0u;
    if (rc.dub) {
        rc.dub = 0u;
        rc_unmark(set.pattern);
        ui.rec = 0u;
        set_dirty = 1u;
        ui.redraw |= RG_ALL;
        app_say("REC", "OVERDUB KEPT");
        return;
    }
    rc.back = rc.first;
    pats.p[set.pattern % NPAT].next = rc.first;
    if (rp.run)                          /* (playing: the take again from its first pattern when this one ends, whatever
                                          * the ROUTE; ORDER walks on from there) */
        pat_next = (int8_t)rc.first;
    rc_exact_all();                      /* (the take's downs where they sounded) */
    ui.rec = 0u;
    set_dirty = 1u;
    ui.redraw |= RG_ALL;
    app_say("REC", "TAKE KEPT");
}

/* an overdub (REC's MODE MERGE or REPLACE, or a punch): what plays is recorded into, from now (docs/PRD_TAKE_EDITOR.md
 * RE-02): the lanes armed only, the take's STATE never changed */
static void rc_dub_begin(int replace)
{
    rc_exact(set.pattern);               /* (what it records goes in where it sounds) */
    rc.on = rc.dub = 1u;
    rc.full = 0u;
    rc.back = RC_SELF;
    rc.lanes = (uint8_t)(rc_lanes_now() | (uint32_t)replace << 7);   /* (bit 7: REPLACE) */
    rc.keys = rc.pads = rc.shots = 0u;
    rc.bass = -1;
    rc.dub_bass = (uint8_t)pat_has_bass(set.pattern);
    rc.pfx = (uint16_t)(pfx_held | pfx_latched);
    rc_fold_all();
    ui.rec = 1u;
    ui.redraw |= RG_HEAD;
    app_say("REC", replace ? "REPLACING" : "OVERDUB");
}
static void rc_start(int at_top)         /* REC armed and the pattern starting (at_top) or playing: its MODE's way */
{
    if (set.rec_mode == RM_NEW) {
        if (at_top)
            rc_begin(set.pattern % NPAT);
        return;
    }
    rc_dub_begin(set.rec_mode == RM_REPLACE);
}
/* REPLACE: an event the playback comes to, in the stretch an overdub records, in its lanes: taken out, not played (a
 * release of what the playback holds stays; the take's STATE stays) */
static int rc_replacing(uint32_t p, const rc_ev_t *e)
{
    uint32_t op = e->op, a = e->a;
    if (!rc.on || !rc.dub || !(rc.lanes >> 7) || !(rc.lanes >> rc_lane_of(op) & 1u))
        return 0;
    if ((pats.p[p].flags & PF_TAKE) && !e->t && (op >= RC_SET8 || op == RC_PFX || op == RC_HALF ||
                                                    (op == RC_LOOP && !(a & RC_PLACED))))
        return 0;
    switch (op) {
    case RC_KEY_UP: return !(rp.keys >> (a & 15u) & 1u);
    case RC_PAD_UP: return a >= NPFX || !(rp.pads >> a & 1u);
    case RC_SHOT_UP: return !(rp.shots >> (a & 15u) & 1u);
    case RC_CHROM_UP: return !(rp.chromatic >> (a >> 4 & 15u) & 1u);
    case RC_BASS_UP: return !rp.bass;
    default: return 1;
    }
}

/* the stand-ins for the engine's calls: the call, and with a take recording, its event */
static void rc_key(int s, int down) { rc_key_vel(s, down, 16u); }
static void rc_key_vel(int s, int down, uint32_t vel)   /* vel: 1..16, 16 full (a key down's a: the slice, and 16 -
                                          * vel above it: 0 full, so the takes before velocity play as they were) */
{
    uint32_t shot; uint8_t note;
    uint16_t bit = s >= 0 && s < 16 ? (uint16_t)(1u << s) : 0u;
    int chromatic = 0;
    if (!down && bit && (rc_chroma_keys & bit)) {
        shot = rc_chroma_shot[s]; note = rc_chroma_note[s];
        brk_ly_note_ctx(ch_engine, shot, note, 0);
        rc_chroma_keys &= (uint16_t)~bit;
        chromatic = 1;
        rc_put(RC_CHROM_UP, (shot & 15u) | ((uint32_t)s << 4));
    } else if (s >= 0 && s < 16 && arp_chromatic_note((uint32_t)s, &shot, &note)) {
        if (down) {
            brk_ly_note_ctx(ch_engine, shot, note, 1); rc_chroma_shot[s] = (uint8_t)shot; rc_chroma_note[s] = note; rc_chroma_keys |= bit;
            rc_put(RC_CHROM_DN, (shot & 15u) | ((uint32_t)s << 4));
        }
        chromatic = 1;
    } else brk_key_vel_ctx(ch_engine, s, down, vel);
    if (rc.on && s >= 0 && s < 16 && !chromatic && (down ? rc_wants(RC_KEY_DN) != 0 : (rc.keys >> s & 1u) != 0u)) {
        uint32_t t = rc_t_now();
        vel = vel < 1u ? 1u : vel > 16u ? 16u : vel;
        if (rc.dub && pat_exact(set.pattern)) {   /* (into an exact pattern: where it sounds, its up after it) */
            if (down)
                rc_dn_t[s] = (uint16_t)(t = rc_t_sound(t));
            else if (t <= rc_dn_t[s])
                t = rc_dn_t[s] + 1u < pat_ticks(set.pattern) ? rc_dn_t[s] + 1u : rc_dn_t[s];
        }
        rc_put_at(t, down ? RC_KEY_DN : RC_KEY_UP, (uint32_t)s | (down ? (16u - vel) << 4 : 0u));
        rc.keys = (uint16_t)(down ? rc.keys | 1u << s : rc.keys & ~(1u << s));
    }
}
/* CHOKE's shots (PRD PD-003a): the one-shots ARP has at BREAK: CHOKE. A press plays one of them, drawn at random and
 * never the last one again; ALGORITHM hits again while the pad is held (right: another, left: the same one), REPEAT does on
 * the grid. A take keeps the shots that sounded, not the draw, so it plays back as it was */
static uint32_t cho_pool(void)           /* a bit for each of them */
{
    uint32_t i, m = 0u;
    for (i = 0; i < BRK_LY_SHOTS; i++)
        m |= (uint32_t)(lyS[i].d && mq.sset[i].cut) << i;
    return m;
}
static uint32_t cho_draw(uint32_t m)     /* one of m's, which has some */
{
    uint32_t n = 0u, i;
    if (cho.shot >= 0 && m & (m - 1u))
        m &= ~(1u << cho.shot);
    for (i = m; i; i &= i - 1u)
        n++;
    cho.rng = (cho.rng ^ plat_ms()) * 1664525u + 1013904223u;
    for (n = (cho.rng >> 16) % n; n; n--)
        m &= m - 1u;
    for (i = 0; !(m >> i & 1u); i++) {}
    return i;
}
static void cho_heard(uint32_t s)        /* shot s sounds now: for the picture (and the tests) */
{
    cho.key = (int8_t)s;
    cho.hit_ms = plat_ms();
#ifdef PLAT_HOST
    cho.hits++;
    cho.seen |= 1u << s;
#endif
}
static void cho_up(void)
{
    if (cho.key >= 0)
        rc_ly_hit((uint32_t)cho.key, 0);
    cho.key = -1;
}
static void cho_hit(int same, int32_t at)   /* at: the transport's tick it is for, -1 now (by its own QUANT) */
{
    uint32_t m = cho_pool(), s;
    if (!m)
        return;
    s = same && cho.shot >= 0 && m >> cho.shot & 1u ? (uint32_t)cho.shot : cho_draw(m);
    cho.shot = (int8_t)s;
    if (at >= 0) {                       /* (a little ahead: the engine starts it on its sample; cho_poll does the rest then) */
        brk_ly_hit_at_ctx(ch_engine, s, (uint32_t)at);
        cho.due_shot = (uint8_t)s;
        cho.due = at;
        return;
    }
    cho_up();
    rc_ly_hit(s, 1);
    cho_heard(s);
}
static int32_t cho_ticks(uint32_t ms) { return (int32_t)(ms * RC_TPS * set.tempo_x10 / 150000u); }
static int32_t cho_off(void) { return (int32_t)set.cho_shift * (int32_t)RC_TPS / 100; }   /* SHIFT, ticks */
static void cho_press(int down)
{
    brk_status_t st;
    int32_t now;
    cho.held = (uint8_t)down;
    if (!down) {
        if (cho.due)                     /* (a repeat still waiting: not played) */
            brk_ly_hit_at_ctx(ch_engine, BRK_LY_SHOTS, 0u);
        cho.due = 0;
        cho_up();
        return;
    }
    cho_hit(0, -1);
    brk_status_ctx(ch_engine, &st);
    now = rc_tick(&st);
    cho.sent = 0;
    if (now >= 0 && cho.key >= 0) {      /* the step this hit has: one its QUANT waits for, or so near that a repeat there
                                          * would double it */
        uint32_t q = mq.sset[cho.key].quant;
        cho.sent = q == SHQ_BEAT ? (now / (4 * (int32_t)RC_TPS) + 1) * 4 : q == SHQ_16 ? now / (int32_t)RC_TPS + 1
                   : (now + cho_ticks(80u) - cho_off() + (int32_t)RC_TPS) / (int32_t)RC_TPS - 1;
    }
}
static void cho_poll(void)
{
    static const uint8_t STEPS[4] = {0u, 4u, 2u, 1u};
    int32_t n = STEPS[set.cho_rep & 3u], now, next, at;
    brk_status_t st;
    if (!cho.held)
        return;
    brk_status_ctx(ch_engine, &st);
    now = rc_tick(&st);
    if (cho.due && (now < 0 || now >= cho.due || cho.due - now > 32 * (int32_t)RC_TPS)) {   /* it sounds: the last one's key up, into the take at its tick */
        int32_t t = cho.due - (int32_t)rp.t0;
        uint32_t k = cho.due_shot;
        cho.due = 0;
        if (now >= 0) {
            if (cho.key != (int8_t)k)
                cho_up();
            if (rc_wants(RC_SHOT_DN) && t < (int32_t)pat_ticks(set.pattern)) {
                t = t < 0 ? 0 : t;
                if (rc.shots >> k & 1u)
                    rc_put_at((uint32_t)t, RC_SHOT_UP, k);
                rc_put_at((uint32_t)t, RC_SHOT_DN, k);
                rc.shots |= (uint16_t)(1u << k);
            }
            cho_heard(k);
        }
    }
    if (!n || cho.due)
        return;
    if (now < 0) {                       /* stopped: at the tempo */
        if (plat_ms() - cho.hit_ms >= (uint32_t)n * 150000u / set.tempo_x10)
            cho_hit(set.cho_same, -1);
        return;
    }
    next = (now - cho_off() + (int32_t)RC_TPS) / (int32_t)RC_TPS;   /* the first step whose hit is still to come */
    if (cho.sent > next + 4)             /* (the transport went back to its top) */
        cho.sent = 0;
    next = next > cho.sent ? next : cho.sent + 1;
    next = (next + n - 1) / n * n;
    at = next * (int32_t)RC_TPS + cho_off();
    if (at > now && at - now < cho_ticks(70u)) {   /* (over a frame's drawing) */
        cho.sent = next;
        cho_hit(set.cho_same, at);
    }
}
static void rc_pad(int i, int down)
{
    brk_pad_ctx(ch_engine, i, down);
    if (i == PAD_TAPESTOP && (down ? set.pads.stop_mode == STOP_CHOKE : cho.held != 0u))
        cho_press(down);
    if (rc.on && i >= 0 && i < (int)NPFX && (down ? rc_wants(RC_PAD_DN) != 0 : (rc.pads >> i & 1u) != 0u)) {
        rc_put_at(rc_t_now(), down ? RC_PAD_DN : RC_PAD_UP, (uint32_t)i);
        rc.pads = (uint16_t)(down ? rc.pads | 1u << i : rc.pads & ~(1u << i));
    }
}
static void rc_chrom(uint32_t shot, uint32_t k, int down)   /* a chromatic note from MIDI, k semitones over its root, into the
                                          * take (the sound: ly_chrom_note) */
{
    if (down ? rc_wants(RC_CHROM_DN) : rc.on && rc.chrom >> k & 1u)
        rc_put(down ? RC_CHROM_DN : RC_CHROM_UP, (shot & 15u) | k << 4);
    rc.chrom = (uint16_t)(down && rc_wants(RC_CHROM_DN) ? rc.chrom | 1u << k : rc.chrom & ~(1u << k));
    rc.chrom_shot = (uint8_t)shot;
}
static void rc_ly_hit_vel(uint32_t i, int down, uint32_t vel)   /* (a down's a: the shot, and 16 - vel above it, as a key's) */
{
    brk_ly_hit_vel_ctx(ch_engine, i, down, vel);
    if (rc.on && i < 16u && (down ? rc_wants(RC_SHOT_DN) != 0 : (rc.shots >> i & 1u) != 0u)) {
        rc_put_at(rc_t_now(), down ? RC_SHOT_DN : RC_SHOT_UP, i | (down ? (16u - vel) << 4 : 0u));
        rc.shots = (uint16_t)(down ? rc.shots | 1u << i : rc.shots & ~(1u << i));
    }
}
static void rc_ly_hit(uint32_t i, int down) { rc_ly_hit_vel(i, down, 16u); }
static void rc_ly_want(uint32_t i, int on, uint32_t q)
{
    brk_ly_want_ctx(ch_engine, i, on, q);
    rc_put(RC_LOOP, (i & 3u) | (uint32_t)!!on << 2 | (q & 3u) << 3);
}
static void rc_half(int h) { brk_half_ctx(ch_engine, h); rc_put(RC_HALF, (uint32_t)(h + 1)); }
static void rc_jog(int32_t d) { brk_jog_ctx(ch_engine, d); rc_put(RC_JOG, (uint32_t)(uint8_t)(int8_t)clamp(d, -127, 127)); }
static void rc_role(uint32_t r, uint32_t vel) { brk_role_hit_vel_ctx(ch_engine, r, vel); rc_put(RC_ROLE, r | (16u - vel) << 4); }
/* the bass (PRD_BASS 11.2): mono, so a note is its down and the up before the next (marked legato: the playback
 * doesn't let go between them); EDIT's at the press (the playback snaps it again, as a key), the split's at its tick,
 * exact */
static void rc_bass_at(uint32_t t, int32_t note, uint32_t exact)
{
    if (!rc_wants(RC_BASS_DN) && rc.bass < 0)
        return;
    if (rc.bass >= 0)
        rc_put_at(t, RC_BASS_UP, ((uint32_t)rc.bass & 127u) | (note >= 0 ? RC_BASS_EXACT : 0u));
    rc.bass = -1;
    if (note >= 0 && rc_wants(RC_BASS_DN)) {
        rc_put_at(t, RC_BASS_DN, ((uint32_t)note & 127u) | (exact ? RC_BASS_EXACT : 0u));
        rc.bass = (int16_t)(note & 127);
    }
}
static void rc_bass(int32_t note, uint32_t exact)
{
    if (rc.on)
        rc_bass_at(rc_t_now(), note, exact);
}
static int pat_has_bass(uint32_t p)       /* pattern p plays bass notes of its own */
{
    const pat_t *q = &pats.p[p % NPAT];
    uint32_t i;
    for (i = 0; i < q->n; i += rc_len(&rc_ev[q->first + i]))
        if ((rc_ev[q->first + i].op & (uint8_t)~RC_FRESH) == RC_BASS_DN)
            return 1;
    return 0;
}

/* --- playing back --- */
/* the loops put in on SEQ (RC_PLACED): an off waits a few ticks, then three passes (the pattern turns on one, its first
 * events play on the next), so that the same loop on again right after it (its next
 * block, the pattern's next round) runs on without a gap */
static void rp_loop_off(uint32_t m)
{
    rp.loops &= (uint8_t)~m;
    rp.loff |= (uint8_t)m;
    rp.loff_at = rp.last;
    rp.loff_n = 0u;
}
static void rp_loops_go(void) { if (rp.loops) rp_loop_off(rp.loops); }
#ifdef PLAT_HOST
static int rp_offs;                      /* (how many there were: expect ly_offs, a loop's seam has none) */
#endif
static void rp_loops_off(void)           /* the offs waiting, done */
{
    uint32_t i;
    for (i = 0; i < BRK_LY_LOOPS; i++)
        if (rp.loff >> i & 1u) {
            brk_ly_want_ctx(ch_engine, i, 0, LYQ_NOW);
#ifdef PLAT_HOST
            rp_offs++;
#endif
        }
    rp.loff = 0u;
}
/* what a pattern plays, out as notes (M-015): the slices 48-63 at their velocity, the black keys 64-74 and the drum notes on
 * the MIDI channel, the bass on its own, the pack's loops, shots and chromatic notes on the layer's (either OFF: not sent) */
#define OUT_HELD 24u
static struct { uint8_t ch, note; } out_h[OUT_HELD];   /* on, as the far end has them */
static uint8_t out_hn;
static void out_note(uint32_t ch, uint32_t note, uint32_t vel, uint32_t due)
{
    uint32_t i;
    if (!ch || note > 127u)
        return;
    for (i = 0; i < out_hn; i++)
        if (out_h[i].ch == ch && out_h[i].note == note)
            break;
    if (i < out_hn) {                    /* (held: its off, before the same again too) */
        oq_put(ch, note, 0u, due);
        out_h[i] = out_h[--out_hn];
    }
    if (!vel || out_hn == OUT_HELD)
        return;
    oq_put(ch, note, vel, due);
    out_h[out_hn].ch = (uint8_t)ch;
    out_h[out_hn++].note = (uint8_t)note;
}
static void out_release(void)            /* no note left on: STOP, a seek, another take, OUT off */
{
    oq_flush();
    while (out_hn)
        out_note(out_h[0].ch, out_h[0].note, 0u, plat_ms());
}
static void out_ev(const rc_ev_t *e, uint32_t due)
{
    static const uint8_t DRUM[4] = {36u, 38u, 42u, 39u};   /* (by role: kick, snare, hat, perc) */
    uint32_t op = e->op, a = e->a, ch = set.midi_ch ? set.midi_ch : 1u, v = (16u - (a >> 4)) * 127u / 16u, i;
    switch (op) {
    case RC_KEY_DN: case RC_KEY_UP: out_note(ch, MIDI_SLICE0 + (a & 15u), op == RC_KEY_DN ? v : 0u, due); break;
    case RC_PAD_DN: case RC_PAD_UP: out_note(ch, MIDI_PAD0 + a, op == RC_PAD_DN ? 100u : 0u, due); break;
    case RC_ROLE: out_note(ch, DRUM[a & 3u], v, due); out_note(ch, DRUM[a & 3u], 0u, due + 30u); break;
    case RC_SHOT_DN: case RC_SHOT_UP: out_note(set.ly_ch, LY_SHOT0 + (a & 15u), op == RC_SHOT_DN ? v : 0u, due); break;
    case RC_LOOP: out_note(set.ly_ch, LY_LOOP0 + (a & 3u), a & 4u ? 100u : 0u, due); break;
    case RC_CHROM_DN: case RC_CHROM_UP:
        i = (uint32_t)ly_shex[a & 15u].root + (a >> 4);
        if (i >= LY_CHROM0)
            out_note(set.ly_ch, i, op == RC_CHROM_DN ? 100u : 0u, due);
        break;
    case RC_BASS_DN: case RC_BASS_UP:    /* mono: the new one on, then the old one off (a glide at the far end too) */
        if (op == RC_BASS_UP && a & RC_BASS_EXACT)
            break;                       /* (legato: the next takes over) */
        {
            uint32_t was = 128u;
            for (i = 0; i < out_hn; i++)
                if (out_h[i].ch == set.bass_ch)
                    was = out_h[i].note;
            if (op == RC_BASS_DN)
                out_note(set.bass_ch, a & 127u, 110u, due);
            if (was < 128u && (op == RC_BASS_UP || was != (a & 127u)))
                out_note(set.bass_ch, was, 0u, due);
        }
        break;
    default: break;
    }
}
static int rc_hit_slot(uint32_t op, uint32_t a);
static int16_t out_dq[16 + NPFX + 16 + 1] PLAT_POOL;   /* the QUANT's shift of each one's last down sent */
static int rc_out_dn(uint32_t op) { return op == RC_KEY_DN || op == RC_PAD_DN || op == RC_SHOT_DN || op == RC_CHROM_DN || op == RC_BASS_DN; }
static void rp_out(const pat_t *q, int32_t now)   /* the notes of the next RC_AHEAD_MS, into the tick's queue */
{
    uint32_t i, sl = brk_step_len_samples_ctx(ch_engine), t0 = plat_ms();
    uint8_t later[16 + NPFX + 16 + 1] = {0};   /* (a down past the window: its up with it) */
    int32_t at = now - (int32_t)rp.t0, h = at + (int32_t)(sl ? RC_AHEAD_MS * (BRK_SR / 1000u) * RC_TPS / sl : 0u),
            end = (int32_t)pat_ticks(set.pattern);
    if (h > end)
        h = end;
    if (h <= (int32_t)rp.oa)
        return;
    for (i = 0; i < q->n; i += rc_len(&rc_ev[q->first + i])) {
        const rc_ev_t *e = &rc_ev[q->first + i];
        int32_t f;
        int k;
        if ((int32_t)e->t >= h + (int32_t)RC_TPS / 2)
            break;
        if (e->op >= RC_NOPS)
            continue;                    /* (a setting; an overdub's own, sent as it was played) */
        k = rc_hit_slot(e->op, e->a);
        f = k >= 0 && !rc_out_dn(e->op) && q->quant ? (int32_t)e->t + out_dq[k] : rc_eff(q, e, 0);
        if (k >= 0 && (f >= h || later[k])) {
            later[k] = (uint8_t)(later[k] || rc_out_dn(e->op));
            continue;
        }
        if (f < (int32_t)rp.oa || f >= h || rc_replacing(set.pattern % NPAT, e))
            continue;
        if (k >= 0 && rc_out_dn(e->op))
            out_dq[k] = (int16_t)(f - (int32_t)e->t);   /* (its up follows its shift) */
        out_ev(e, t0 + (f > at ? (uint32_t)(f - at) * sl / RC_TPS * 10u / 441u : 0u));
    }
    rp.oa = (uint16_t)h;
}
static void rp_release(void)             /* what the playback holds, let go */
{
    uint32_t i;
    rp_key_flush();
    for (i = 0; i < 16u; i++) {
        if (rp.keys >> i & 1u)
            brk_key_ctx(ch_engine, (int)i, 0);
        if (rp.shots >> i & 1u)
            brk_ly_hit_ctx(ch_engine, i, 0);
        if (rp.chromatic >> i & 1u)
            brk_ly_note_ctx(ch_engine, rp.chromatic_shot[i], rp.chromatic_note[i], 0);
    }
    for (i = 0; i < NPFX; i++)
        if (rp.pads >> i & 1u)
            brk_pad_ctx(ch_engine, (int)i, 0);
    rp.keys = rp.pads = rp.shots = rp.chromatic = 0u;
    out_release();
    if (rp.bass)
        bass_command_note(0u, 0u);
    rp.bass = 0u;
    rp_loops_go();
}
static int rc_hit_slot(uint32_t op, uint32_t a)   /* the QUANT's slot of a hit (down or up), -1 not a hit */
{
    if (op == RC_KEY_DN || op == RC_KEY_UP)
        return (int)(a & 15u);
    if (op == RC_CHROM_DN || op == RC_CHROM_UP)
        return (int)(a >> 4 & 15u);
    if (op == RC_PAD_DN || op == RC_PAD_UP)
        return a < NPFX ? 16 + (int)a : -1;
    if (op == RC_SHOT_DN || op == RC_SHOT_UP)
        return 16 + (int)NPFX + (int)(a & 15u);
    if (op == RC_BASS_DN || op == RC_BASS_UP)
        return 16 + (int)NPFX + 16;
    return -1;
}
static int32_t rc_eff(const pat_t *q, const rc_ev_t *e, int fire)   /* when e plays (the QUANT's shift on it) */
{
    int k = e->op < RC_NOPS ? rc_hit_slot(e->op, e->a) : -1;
    int32_t t = e->t;
    if (k < 0 || !q->quant)
        return t;
    if (e->op == RC_KEY_DN || e->op == RC_PAD_DN || e->op == RC_SHOT_DN) {
        int32_t g = (t + (int32_t)RC_TPS / 2) / (int32_t)RC_TPS * (int32_t)RC_TPS, d = (g - t) * q->quant / 100;
        if (fire)
            rp.dq[k] = (int16_t)d;
        return t + d;
    }
    return t + rp.dq[k];
}
static uint32_t rc_len(const rc_ev_t *e) /* the slots event e takes */
{
    return e->op >= RC_SET32 ? 3u : e->op >= RC_SET8 ? 2u : 1u;
}

/* A removed built-in break changes bank slot numbers. Migrate SET8 and SET32 moves in stored takes alongside the
 * saved settings, so playback of a legacy session keeps its intended break (THE WORM resolves to THINK). */
static void rc_break_schema_migrate(void)
{
    uint32_t p, i;
    int changed = 0;
    for (p = 0; p < NPAT; p++) {
        const pat_t *q = &pats.p[p];
        for (i = 0; i < q->n;) {
            rc_ev_t *e = &rc_ev[q->first + i];
            uint32_t len = rc_len(e);
            if (e->op >= RC_SET8) {
                uint32_t off = ((uint32_t)(e->op & 15u) << 8) | e->a;
                if (e->op >= RC_SET32) {
                    uint32_t value = (uint32_t)rc_ev[q->first + i + 1u].t |
                                     (uint32_t)rc_ev[q->first + i + 2u].t << 16;
                    uint32_t j;
                    for (j = 0; j < 4u; j++) {
                        uint32_t field = off + j;
                        uint8_t before = (uint8_t)(value >> (j * 8u));
                        uint8_t after = before;
                        if (field == offsetof(settings_t, brk))
                            after = (uint8_t)break_schema_index(before);
                        else if (field == offsetof(settings_t, split_b) && before)
                            after = (uint8_t)(break_schema_index((uint32_t)before - 1u) + 1u);
                        if (after != before) {
                            value = (value & ~(0xFFu << (j * 8u))) | (uint32_t)after << (j * 8u);
                            changed = 1;
                        }
                    }
                    rc_ev[q->first + i + 1u].t = (uint16_t)value;
                    rc_ev[q->first + i + 2u].t = (uint16_t)(value >> 16);
                } else if (off == offsetof(settings_t, brk) ||
                           off == offsetof(settings_t, split_b)) {
                    uint8_t before = (uint8_t)rc_ev[q->first + i + 1u].t;
                    uint8_t after = off == offsetof(settings_t, brk) ?
                                    (uint8_t)break_schema_index(before) :
                                    before ? (uint8_t)(break_schema_index((uint32_t)before - 1u) + 1u) : 0u;
                    if (after != before) {
                        rc_ev[q->first + i + 1u].t = after;
                        changed = 1;
                    }
                }
            }
            i += len;
        }
    }
    if (changed)
        rc_dirty = 1u;
}
static void rp_set(const rc_ev_t *e)     /* a setting's change, into the settings (applied at the pass's end) */
{
    uint8_t *z = (uint8_t *)&set;
    uint32_t o = (uint32_t)(e->op & 15u) << 8 | e->a, n = e->op >= RC_SET32 ? 4u : 1u, k;
    uint8_t v[4];
    if (n == 1u)
        v[0] = (uint8_t)e[1].t;
    else {
        v[0] = (uint8_t)e[1].t;
        v[1] = (uint8_t)(e[1].t >> 8);
        v[2] = (uint8_t)e[2].t;
        v[3] = (uint8_t)(e[2].t >> 8);
    }
    for (k = 0; k < n; k++)
        if (o + k < sizeof(settings_t) && rc_musical(o + k) && z[o + k] != v[k] && (!rp.look || rc_breakish(o + k))) {
            z[o + k] = v[k];
            if (rc.dub)                  /* (an overdub: the playback's moves aren't yours) */
                rc_fold[(o + k) / 4u] = rc_fold_of(o + k);
            rp.apply |= !rp.look;
            if (rc_breakish(o + k))
                rp.brk = 1u;
        }
}
static int gm_shut(uint32_t p, const rc_ev_t *e);   /* (ui/chopper.c: a gate nobody rode through) */
static void rp_fire(const rc_ev_t *e)
{
    uint32_t a = e->a, b = 1u << (a & 15u);
    switch (e->op) {
    case RC_KEY_DN:
    case RC_KEY_UP:
        if (pat_exact(set.pattern) && rp_key_at(e, (uint32_t)rp.last))
            break;                       /* (now: at its tick, not the SNAP's) */
        if (e->op == RC_KEY_DN)
            brk_key_vel_ctx(ch_engine, (int)(a & 15u), 1, 16u - (a >> 4));
        else
            brk_key_ctx(ch_engine, (int)(a & 15u), 0);
        rp.keys = (uint16_t)(e->op == RC_KEY_DN ? rp.keys | b : rp.keys & ~b);
        break;
    case RC_PAD_DN: if (a < NPFX && !gm_shut(set.pattern % NPAT, e)) { brk_pad_ctx(ch_engine, (int)a, 1); rp.pads |= (uint16_t)b; } break;
    case RC_PAD_UP: if (a < NPFX) { brk_pad_ctx(ch_engine, (int)a, 0); rp.pads &= (uint16_t)~b; } break;
    case RC_SHOT_DN: brk_ly_hit_vel_ctx(ch_engine, a & 15u, 1, 16u - (a >> 4)); rp.shots |= (uint16_t)b; break;
    case RC_SHOT_UP: brk_ly_hit_ctx(ch_engine, a & 15u, 0); rp.shots &= (uint16_t)~b; break;
    case RC_CHROM_DN: { uint32_t sh = a & 15u, k = a >> 4 & 15u; uint8_t note = (uint8_t)((ly_shex[sh].root + k) & 127u); brk_ly_note_ctx(ch_engine, sh, note, 1); rp.chromatic_shot[k] = (uint8_t)sh; rp.chromatic_note[k] = note; rp.chromatic |= (uint16_t)(1u << k); break; }
    case RC_CHROM_UP: { uint32_t k = a >> 4 & 15u; if (rp.chromatic & (uint16_t)(1u << k)) brk_ly_note_ctx(ch_engine, rp.chromatic_shot[k], rp.chromatic_note[k], 0); rp.chromatic &= (uint16_t)~(1u << k); break; }
    case RC_LOOP:
        b = 1u << (a & 3u);
        if (a & RC_PLACED && !(a & 4u)) {
            rp_loop_off(b);
            break;
        }
        if (a & RC_PLACED)
            rp.loops |= (uint8_t)b;
        if (a & 4u)
            rp.loff &= (uint8_t)~b;
        brk_ly_want_ctx(ch_engine, a & 3u, (int)(a >> 2 & 1u), a >> 3 & 3u);
        break;
    case RC_HALF: brk_half_ctx(ch_engine, (int)a - 1); break;
    case RC_JOG: brk_jog_ctx(ch_engine, (int8_t)a); break;
    case RC_MC1: case RC_MC2: break;     /* (MATHCORE's launches until 6 Dec 2026: old takes play on without them) */
    case RC_ROLE: brk_role_hit_vel_ctx(ch_engine, a & 15u, 16u - (a >> 4)); break;
    case RC_BASS_DN:
        bass_command_note_snap((uint8_t)(a & 127u), 110u, (uint8_t)!(a & RC_BASS_EXACT));
        rp.bass = (uint8_t)(1u | (a & RC_BASS_EXACT ? 2u : 0u));
        break;
    case RC_BASS_UP:                     /* (legato: the next note takes over, no off) */
        if (!(a & RC_BASS_EXACT) && rp.bass)
            bass_command_note_snap(0u, 0u, (uint8_t)!(rp.bass & 2u));
        rp.bass = 0u;
        break;
    case RC_PFX:
        if ((a & 15u) < NPFX) {
            uint16_t m = (uint16_t)(1u << (a & 15u));
            pfx_held = (uint16_t)(a >> 4 & 1u ? pfx_held | m : pfx_held & ~m);
            pfx_latched = (uint16_t)(a >> 5 & 1u ? pfx_latched | m : pfx_latched & ~m);
        }
        break;
    default:
        if (e->op >= RC_SET8)
            rp_set(e);
    }
}
static void rp_settle(void)              /* the settings written this pass, to the engine */
{
    if (rp.apply)
        settings_apply();
    if (rp.brk)
        break_ask(set.brk);
    if (rp.apply || rp.brk)
        foot_dirty = 1u;
    rp.apply = rp.brk = 0u;
}
static uint32_t rc_take_of(uint32_t p)   /* the take pattern p is in: its first pattern (PF_TAKE), RC_SELF none */
{
    uint32_t i, k;
    for (i = 0; i < NPAT; i++) {         /* (from each take's first pattern along its chain, at most 16 steps) */
        if (!(pats.p[i].flags & PF_TAKE) || !pats.p[i].bars)
            continue;
        for (k = i, p %= NPAT; ; ) {
            if (k == p)
                return i;
            if (pats.p[k].next >= NPAT || pats.p[k].next == i || !pats.p[pats.p[k].next].bars ||
                (pats.p[pats.p[k].next].flags & PF_TAKE))
                break;
            k = pats.p[k].next;
        }
    }
    return RC_SELF;
}
/* the take's patterns from its first, s, up to p: their settings (and s's STATE), p's own at tick 0 only */
static void rp_fold(uint32_t s, uint32_t p)
{
    uint32_t k, i;
    for (k = s; ; k = pats.p[k].next) {
        const pat_t *q = &pats.p[k];
        for (i = 0; i < q->n; i += rc_len(&rc_ev[q->first + i])) {
            const rc_ev_t *e = &rc_ev[q->first + i];
            if (k == p && e->t > 0u)
                break;                   /* (what it plays later comes at its own tick) */
            if (e->op >= RC_SET8 || (!rp.look && k == s && e->t == 0u && (e->op == RC_PFX || e->op == RC_HALF)))
                rp_fire(e);
        }
        if (k == p || pats.p[k].next >= NPAT)
            break;
    }
}
static void rp_aside(void)               /* yours aside, for STOP */
{
    if (!rp.aside) {
        rc_shadow = set;
        rp.aside = 1u;
    }
}
/* the break and the split as they were against as they are now: asked for only if they differ (the take's own break
 * loaded over again would be a change, with all a change costs, every time its first pattern comes round) */
static int rp_break_differs(const uint8_t *was)
{
    const uint8_t *z = (const uint8_t *)&set;
    uint32_t i;
    for (i = RC_OFF(brk); i < RC_OFF(split_rsv); i++)
        if (rc_breakish(i) && z[i] != was[i])
            return 1;
    return 0;
}
static void rp_state(uint32_t p)         /* as the FM-1 was when pattern p's take played p: its STATE, and every
                                          * setting the patterns before p in it changed */
{
    uint32_t s = rc_take_of(p), i;
    settings_t mine;
    if (s == RC_SELF)
        return;
    rp_aside();
    {                                    /* the factory's sound, the FM-1's own settings kept */
        uint8_t *z = (uint8_t *)&set, brk = rp.brk;
        const uint8_t *m = (const uint8_t *)&mine;
        mine = set;
        settings_defaults();
        for (i = 0; i < sizeof(settings_t); i++)
            if (!rc_musical(i))
                z[i] = m[i];
        rp.apply = 1u;
        pfx_latched = 0u;
        rp_fold(s, p);
        rp.brk = (uint8_t)(brk || rp_break_differs(m));
    }
    rp.take = (uint8_t)s;
    rp_settle();
}
static int rp_restates(uint32_t p, int fresh)   /* pattern p begun: its take's state put in place (fresh: not straight on
                                          * from the pattern before it; a take's first pattern: its STATE again, every
                                          * round: the take's changes don't carry into its next round) */
{
    const pat_t *q = &pats.p[p % NPAT];
    return q->bars && q->n && (fresh || (q->flags & PF_TAKE) || rc_take_of(p) != rp.take);
}
/* the bar before pattern p's take begins at tick b: its break (and split) asked for now, so it comes in on that bar line
 * with it, not a bar into it */
static void rp_look_ahead(uint32_t p, int fresh, int32_t now, uint32_t b)
{
    uint32_t s = rc_take_of(p), i;
    uint8_t *z = (uint8_t *)&set, was[RC_OFF(split_rsv)];
    if (now >= (int32_t)b || now + 16 * (int32_t)RC_TPS < (int32_t)b || (rp.looked == b && !rp.brk) ||
        !rp_restates(p, fresh) || s == RC_SELF)
        return;
    rp.looked = b;
    rp_aside();
    rp.look = 1u;                        /* (rp_set: the break and the split, nothing else) */
    for (i = RC_OFF(brk); i < RC_OFF(split_rsv); i++) {
        was[i] = z[i];
        if (rc_breakish(i))
            z[i] = 0u;                   /* (settings_defaults') */
    }
    rp_fold(s, p % NPAT);
    rp.look = 0u;
    rp.brk = 0u;
    if (rp_break_differs(was))
        break_ask(set.brk);
}
static void rp_begin(uint32_t p, int fresh)   /* pattern p from its start; fresh: not straight on from its take's
                                          * pattern before it (the state to put in place first) */
{
    const pat_t *q = &pats.p[p % NPAT];
    rp.i = 0u;
    ed_align();                          /* (the break from its bar 1 with the pattern) */
    rp_key_flush();
    rp.on = (uint8_t)(q->bars && q->n);
    if (!rp.on)
        return;
    if (rp_restates(p, fresh)) {
        rp_release();
        rp_state(p);
    }
}
/* the pattern begun from tick t on, not its top (SEQ's nudges): the knob moves and the loops put in
 * before it as they would be there, the hits before it passed over */
static void rp_seek(uint32_t p, uint32_t t)
{
    const pat_t *q = &pats.p[p % NPAT];
    if (!rp.on)
        return;
    while (rp.i < q->n && rc_ev[q->first + rp.i].t < t) {
        const rc_ev_t *e = &rc_ev[q->first + rp.i];
        if (e->op >= RC_SET8 || (e->op == RC_LOOP && e->a & RC_PLACED))
            rp_fire(e);
        rp.i = (uint16_t)(rp.i + rc_len(e));
    }
    rp.oa = (uint16_t)t;
    rp.ka = (uint16_t)t;                 /* (an exact pattern's keys from here, sent ahead again) */
    rp_settle();
}
static void rp_resync(uint32_t p)        /* pattern p's events moved while it plays: the next one is the first after now */
{
    brk_status_t st;
    int32_t t;
    if (!rp.run || !rp.on || set.pattern % NPAT != p % NPAT)
        return;
    brk_status_ctx(ch_engine, &st);
    t = rc_tick(&st) - (int32_t)rp.t0;
    rp_key_flush();
    rp.i = (uint16_t)rc_slot_for(p % NPAT, t < 0 ? 0u : (uint32_t)t);
    rp.ka = rp.oa = (uint16_t)(t < 0 ? 0 : t + 1);
}
/* PLAY pressed (stopped): the pattern's take's state in place before the transport runs, so the break it was played
 * on is loaded at once (stopped, a break comes in at once; playing, at the bar's end) */
static void rc_play_pressed(void)
{
    if (ui.rec || pat_next >= 0 || set.play_mode == PM_PLAY)
        return;
    if (pats.p[set.pattern % NPAT].bars && pats.p[set.pattern % NPAT].n) {
        rp_release();
        rp_state(set.pattern % NPAT);
        rp.pre = 1u;
    }
}
static void play_start(void)             /* PLAY from stopped: the take's break in first, then the transport (break_done) */
{
    rc_play_pressed();
    if (brk_next >= 0)
        play_wait = 1u;
    else
        transport(1, 0);
}
static void rp_give_back(void)           /* STOP after a playback: your settings again */
{
    rp_release();
    if (rp.aside) {
        uint8_t *z = (uint8_t *)&set;
        const uint8_t *m = (const uint8_t *)&rc_shadow;
        uint32_t i;
        int brk = 0;
        for (i = 0; i < sizeof(settings_t); i++)
            if (rc_musical(i) && z[i] != m[i]) {
                if (rc_breakish(i))
                    brk = 1;
                z[i] = m[i];
            }
        settings_apply();
        if (brk)
            break_ask(set.brk);
        rp.aside = 0u;
    }
    rp.on = 0u;
    rp.take = RC_SELF;
}

static void rc_leave(void)               /* the patterns stop (STOP, or PLAY mode picked): a take kept, your settings back */
{
    rp.run = 0u;
    rc_end();
    rc_unmark(set.pattern);
    rp_give_back();
    rp_loops_off();
    if (rc.back < NPAT) {                /* (a take just recorded: PLAY plays it from its start) */
        set.pattern = rc.back;
        pat_next = -1;
        pat_apply();
        ui.redraw |= RG_ALL;
    }
    rc.back = RC_SELF;
    ed_session_stopped();
}
/* SEL + PLAY: SONG (the patterns, the session and the recorder, as ever) or PLAY (the break and what your hands do:
 * no pattern turns, no recording sounds, nothing is recorded; docs/PRD.md R-10). Playing, PLAY is there at once and
 * SONG's pattern starts on the next bar line; the transport never stops. Not while REC is on: a take is never cut */
static void play_mode_turn(void)
{
    brk_status_t st;
    int32_t now;
    if (ui.rec || rc.on || rc.count) {
        app_warn("MODE", "END REC FIRST");
        return;
    }
    brk_status_ctx(ch_engine, &st);
    now = rc_tick(&st);
    set.play_mode = set.play_mode == PM_PLAY ? PM_SONG : PM_PLAY;
    rc.punch = 0u;
    rp.join = 0u;
    if (set.play_mode == PM_PLAY) {
        if (rp.run)
            rc_leave();
        if (pat_next >= 0)               /* (a pattern waiting for the loop's end: picked, for SONG) */
            set.pattern = (uint8_t)pat_next;
        pat_next = -1;
        app_say("PLAY MODE", "NO PATTERNS");
    } else {
        if (now >= 0)
            rp.join = ((uint32_t)now / (16u * RC_TPS) + 1u) * 16u * RC_TPS;
        app_say("SONG MODE", now >= 0 ? "AT THE NEXT BAR" : "PATTERNS");
    }
    if (!rp.join)
        pat_apply();
    set_dirty = 1u;
    ui.redraw |= RG_ALL;
    foot_dirty = 1u;
}

/* main loop, every pass (app_loop): the pattern's clock, the takes, the events due */
#ifdef PLAT_HOST
static struct { int16_t t[48]; int8_t s[48]; uint8_t n; int8_t last; } heard = {{0}, {0}, 0u, -1};   /* the slices
                                          * begun while a pattern plays, at its tick (expect_heard) */
#endif
static void rc_poll(void)
{
    static uint32_t seg_at;              /* the pattern's tick at the pass before */
    brk_status_t st;
    int32_t now;
    pat_t *q;
    brk_status_ctx(ch_engine, &st);
    bars_count(&st);                     /* (SONG or PLAY: every bar that sounds) */
    now = rc_tick(&st);
#ifdef PLAT_HOST
    if (now < 0 || !rp.run || !rp.on)
        heard.last = -2;                 /* (the first slice once it plays counts as begun) */
    else if (st.slice != heard.last) {
        if (heard.n < 48u) {
            heard.t[heard.n] = (int16_t)(now - (int32_t)rp.t0);
            heard.s[heard.n++] = (int8_t)st.slice;
        }
        heard.last = (int8_t)st.slice;
    }
#endif
    if (now < 0 || set.play_mode == PM_PLAY || !rc.on)
        sb_rec_r = sb_rec_w;             /* (the split's notes: only a take keeps them) */
    sb_mute = (uint8_t)(now >= 0 && (rc.on && rc.dub ? rc.dub_bass : rp.on && pat_has_bass(set.pattern)));
    if (now < 0) {                       /* stopped (or not begun) */
        count_click = 0u;
        rc.count = 0u;
        if (rp.join) {                   /* (stopped before SONG's bar line: PLAY starts it) */
            rp.join = 0u;
            pat_apply();
        }
        if (rp.run)
            rc_leave();
        return;
    }
    if (set.play_mode == PM_PLAY)        /* PLAY: the break and your hands; the patterns stay where they are */
        return;
    if (rp.join && now < (int32_t)rp.join && now + 16 * (int32_t)RC_TPS >= (int32_t)rp.join)
        return;                          /* (SONG picked while playing: from the next bar line; a reset, from its top) */
    if (!rp.run || now < rp.last - 2 * (int32_t)RC_TPS) {   /* PLAY, or HOME + PLAY's reset: the pattern from its top */
        int fresh = !rp.run;
        uint32_t base = rp.join && now >= (int32_t)rp.join ? rp.join : 0u;
        rp.run = 1u;
        rp.looked = 0u;
        rp.t0 = base;
        rp.last = now;
        if (rc.on)
            rc_end();
        if (pat_next >= 0 && fresh) {    /* (picked while stopped: it is the one) */
            set.pattern = (uint8_t)pat_next;
            pat_next = -1;
            pat_apply();
        }
        if (ui.rec && set.rec_count) {   /* the count-in: its bars of clicks first, the pattern after them */
            rp.t0 = base + (uint32_t)set.rec_count * 16u * RC_TPS;
            rc.count = 1u;
        } else if (ui.rec && set.rec_mode == RM_NEW)
            rc_begin(set.pattern % NPAT);
        else {
            uint32_t from = ed_loop_begin(base);   /* (a key held on SEQ: its part) */
            rp_begin(set.pattern % NPAT, !(fresh && rp.pre));
            rp_seek(set.pattern, from);
            if (ui.rec)
                rc_start(1);
        }
        rp.pre = 0u;
        if (rp.join) {
            rp.join = 0u;
            pat_apply();
            ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
        }
    }
    rp.last = now;
    if (rc.count) {                      /* counting in: the clicks, then the take (or the overdub) */
        if (now < (int32_t)rp.t0) {
            count_click = 60u;
            return;
        }
        count_click = 0u;
        rc.count = 0u;
        if (set.rec_mode == RM_NEW)
            rc_begin(set.pattern % NPAT);
        else {
            rp_begin(set.pattern % NPAT, 1);
            rc_start(1);
        }
    }
    while (sb_rec_r != sb_rec_w) {       /* the split's notes, into the take at their ticks */
        uint8_t r = sb_rec_r;
        int32_t t = sb_rec[r % SB_REC].t - (int32_t)rp.t0;
        t = t < 0 ? 0 : t >= (int32_t)pat_ticks(set.pattern) ? (int32_t)pat_ticks(set.pattern) - 1 : t;
        rc_bass_at((uint32_t)t, sb_rec[r % SB_REC].note == 0xFFu ? -1 : (int32_t)sb_rec[r % SB_REC].note, 1u);
        sb_rec_r = (uint8_t)(r + 1u);
    }
    q = &pats.p[set.pattern % NPAT];
    if (rc.punch && rc.punch_p == set.pattern % NPAT) {   /* a punch: in at its start, out at its end */
        uint32_t t = (uint32_t)(now - (int32_t)rp.t0);
        if (!rc.on && t >= rc.punch_lo && t < rc.punch_hi)
            rc_dub_begin(set.rec_mode != RM_MERGE);
        else if (rc.on && rc.dub && t >= rc.punch_hi) {
            rc_end();
            rc.punch = 0u;
        }
    }
    if (rp.run) {
        ed_loop_poll(now);
        gm_poll(now - (int32_t)rp.t0);
    }
    q = &pats.p[set.pattern % NPAT];
    if (rp.on && (!rc.on || rc.dub))     /* the events due (an overdub: what it records is marked, not played again;
                                          * REPLACE: what it records over taken out) */
        while (rp.i < q->n) {
            rc_ev_t *e = &rc_ev[q->first + rp.i];
            if ((int32_t)rp.t0 + rc_eff(q, e, 0) > now || e->t >= pat_ticks(set.pattern))
                break;                   /* (past the bars it plays: kept, not played) */
            if (e->op < RC_SET8 && (e->op & RC_FRESH)) {
                e->op &= (uint8_t)~RC_FRESH;
                rp.i++;
                continue;
            }
            if (rc_replacing(set.pattern % NPAT, e)) {
                rc_remove(set.pattern % NPAT, rp.i, rc_len(e));
                continue;
            }
            if ((e->op == RC_KEY_DN || e->op == RC_KEY_UP) && pat_exact(set.pattern)) {
                int32_t f = rc_eff(q, e, 0);
                if (f >= (int32_t)rp.ka) {   /* (else: sent ahead already) */
                    (void)rc_eff(q, e, 1);
                    if (!rp_key_at(e, rp.t0 + (uint32_t)f))
                        break;           /* (the engine's queue full: the next pass) */
                }
                rp.i++;
                continue;
            }
            (void)rc_eff(q, e, 1);
            rp_fire(e);
            rp.i = (uint16_t)(rp.i + rc_len(e));
        }
    if (rp.on && (!rc.on || rc.dub) && pat_exact(set.pattern))
        rp_ahead(q, now);
    if (set.seq_out && rp.on && (!rc.on || rc.dub))
        rp_out(q, now);
    rp_settle();
    if (rp.loff && (uint32_t)(now - rp.loff_at) > 3u && ++rp.loff_n > 3u)
        rp_loops_off();
    if (now - (int32_t)rp.t0 >= (int32_t)pat_ticks(set.pattern)) {   /* SEQ's ORDER, in the blank bars after it */
        if (rc.on || ui.rec) {           /* recording: round into the pattern, in step */
            uint32_t t = (uint32_t)(now - (int32_t)rp.t0);
            if (t >= 2u * pat_ticks(set.pattern) || seg_at >= pat_ticks(set.pattern)) {
                rp.t0 += t / pat_ticks(set.pattern) * pat_ticks(set.pattern);
                rp_release();
                rp_begin(set.pattern % NPAT, 0);
                rp_seek(set.pattern, t % pat_ticks(set.pattern));
            }
        } else if (rp.on && ed_session_ticks(set.pattern) > pat_ticks(set.pattern)) {
            rp_release();                /* (what it holds let go; the break alone) */
            rp.on = 0u;
        }
    }
    {
        uint32_t launch;
        if (ed_session_launch_due((uint32_t)now, &launch)) {
            uint32_t cur = set.pattern % NPAT;
            rc_unmark(cur);
            rp_release();
            pat_next = -1;
            set.pattern = (uint8_t)launch;
            pat_apply();
            rp.t0 = (uint32_t)now;
            rp_begin(launch, 1);
            ed_session_launched(launch);
            midi_send3(0xC0u, launch, 0u, MO_PC);
            ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
            return;
        }
    }
    {
        uint32_t own = pat_ticks(set.pattern), segment = pat_next >= 0 ? own : ed_session_ticks(set.pattern);
        if (seg_at >= segment)           /* (in the blank bars, and no longer to play them out: its next round's end) */
            segment = (seg_at / own + 1u) * own;
        seg_at = (uint32_t)(now - (int32_t)rp.t0);
        ed_look_ahead(now, rp.t0 + segment);    /* (and its take's break, on its way in the bar before) */
        ed_align_ahead(now, rp.t0 + segment);   /* (the next pattern's first steps from its bar 1: ui/edit.c) */
        if (seg_at >= segment && !ed_looping()) {   /* its end: the next pattern or loop segment */
            uint32_t cur = set.pattern % NPAT, nx;
            int chained;
            rp_loops_go();               /* (one whose off lies past the bars played) */
            rp.t0 += segment;
            seg_at = (uint32_t)(now - (int32_t)rp.t0);
            rc_unmark(cur);
            if (rc.on && rc.dub) {       /* an overdub: its held let go at the end; a punch out there */
                rc_let_go(pat_ticks(cur) - 1u);
                if (rc.punch) {
                    rc_end();
                    rc.punch = 0u;
                }
            }
            if (rc.on && !rc.dub) {      /* a take runs on into the next pattern, if there is one */
                rc_let_go(pat_ticks(cur) - 1u);
                if (cur + 1u >= NPAT) {
                    app_warn("REC", "LAST PATTERN: TAKE ENDED");
                    rc_end();
                    nx = cur;
                } else {
                    q->next = (uint8_t)(cur + 1u);
                    nx = cur + 1u;
                    set.pattern = (uint8_t)nx;
                    rc_open(nx);
                    pat_apply();
                    ui.redraw |= RG_ALL;
                    return;
                }
            }
            if (pat_next >= 0)
                nx = (uint32_t)pat_next;
            else if (!ed_session_next(cur, &nx))
                nx = q->bars && q->next < NPAT ? q->next : cur;
            chained = pat_next < 0;
            pat_next = -1;
            if (ui.rec && !rc.on && set.rec_mode == RM_NEW && !rc.punch) {   /* REC armed while playing: the take from
                                          * the pattern coming */
                set.pattern = (uint8_t)nx;
                pat_apply();
                rp_release();
                rc_begin(nx);
                ui.redraw |= RG_ALL;
                return;
            }
            if (nx != cur)
                midi_send3(0xC0u, nx, 0u, MO_PC);
            set.pattern = (uint8_t)nx;
            pat_apply();
            rp_begin(nx, !chained && nx != cur);
            if (seg_at > RC_TPS / 4u)    /* (a nudge let go near its end: into the next one, in step) */
                rp_seek(nx, seg_at);
            if (rc.dub) {                /* (an overdub on into it: its moves from the settings it plays with) */
                rc_fold_all();
                rc.dub_k = 0u;
            }
            ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
        }
    }
}

/* every frame (app_frame): a take keeps the settings changed and the ARP keys' effects */
static void rc_absorb(void)              /* the settings as they are now: the moves' base (nothing recorded) */
{
    if (rc.dub)
        rc_fold_all();
    else
        rc_shadow = set;
}
static void rc_frame(void)
{
    uint32_t i, t;
    uint16_t on;
    if (!rc.on || (rc.tick2 ^= 1u))
        return;
    t = rc_t_now();
    if (rc_wants(RC_HALF))               /* (the panel's moves, if MOVES records: RC_HALF stands for the lane) */
        rc_diff(t);
    else
        rc_absorb();
    on = (uint16_t)(pfx_held | pfx_latched);
    for (i = 0; i < NPFX; i++) {         /* an ARP key's effect on or off, held or latched */
        uint32_t m = 1u << i, h = pfx_held & m ? 1u : 0u, l = pfx_latched & m ? 1u : 0u;
        if ((((rc.pfx ^ on) & m) || (h && !(rc.pfx & m))) && rc_wants(RC_PFX))
            rc_put_at(t, RC_PFX, i | h << 4 | l << 5);
    }
    rc.pfx = on;
}
/* around a MIDI CC, Program Change or break note (app_loop): its change recorded, or not, as REC's SOURCE says; what
 * the panel changed before it, the same */
static void rc_midi_moves(int after)
{
    uint8_t m = rc_from_midi;
    if (!rc.on)
        return;
    rc_from_midi = (uint8_t)after;       /* (before: the panel's changes so far; after: MIDI's) */
    if (rc_wants(RC_HALF))
        rc_diff(rc_t_now());
    else
        rc_absorb();
    rc_from_midi = m;
}

/* REC: armed (stopped: PLAY starts the take; playing: the next pattern does), or the take ended */
static void rc_rec_button(void)
{
    if (set.play_mode == PM_PLAY) {
        app_warn("REC", "SONG MODE ONLY");
        return;
    }
    if (rc.on || rc.count) {
        rc.punch = 0u;
        if (rc.count) {
            rc.count = 0u;
            count_click = 0u;
            ui.rec = 0u;
            app_say("REC", "OFF");
        }
        rc_end();
        return;
    }
    if (set.rec_mode != RM_NEW && playing_now()) {   /* an overdub: from now */
        rc_start(0);
        return;
    }
    ui.rec ^= 1u;
    rc.punch = 0u;
    app_say("REC", ui.rec ? (!playing_now() ? (set.rec_count ? "PRESS PLAY: COUNT-IN" : "PRESS PLAY")
                                            : "AT THE NEXT PATTERN") : "OFF");
    ui.redraw |= RG_HEAD;
}
/* SEL + REC on SEQ: a punch on what is framed (a pattern, a bar), or off; playing back, it records there only, in at
 * its start, out at its end (REC's MODE: MERGE adds, else it replaces) */
static void rc_punch(uint32_t p, uint32_t lo, uint32_t hi)
{
    if (set.play_mode == PM_PLAY) {
        app_warn("PUNCH", "SONG MODE ONLY");
        return;
    }
    if (rc.on)
        rc_end();
    if (rc.punch && rc.punch_p == p && rc.punch_lo == lo) {
        rc.punch = 0u;
        app_say("PUNCH", "OFF");
    } else {
        rc.punch = 1u;
        rc.punch_p = (uint8_t)p;
        rc.punch_lo = (uint16_t)lo;
        rc.punch_hi = (uint16_t)hi;
        app_say("PUNCH", playing_now() ? "ARMED" : "ARMED: PRESS PLAY");
    }
    ui.redraw |= RG_HEAD | RG_BLOCKS;
}

/* while a take plays back, your own settings are aside: swapped in for SAVE (1), and out again (0) */
static void rc_yours(int in)
{
    uint8_t *z = (uint8_t *)&set, *m = (uint8_t *)&rc_shadow;
    uint32_t i;
    (void)in;
    if (!rp.aside)
        return;
    for (i = 0; i < sizeof(settings_t); i++)
        if (rc_musical(i)) {
            uint8_t t = z[i];
            z[i] = m[i];
            m[i] = t;
        }
}

/* SAVE: the events, then the table that goes with them (0: done) */
static int rc_store(void)
{
    if (rc_save())
        return -1;
    return plat_store_save(OBJ_PAT, &pats, sizeof pats);
}

static uint32_t rc_slot_for(uint32_t p, uint32_t t)   /* where an event at tick t goes in pattern p (after its equals) */
{
    const pat_t *q = &pats.p[p % NPAT];
    uint32_t i;
    for (i = 0; i < q->n; i += rc_len(&rc_ev[q->first + i]))
        if (rc_ev[q->first + i].t > t && rc_ev[q->first + i].op != RC_CONT)
            break;
    return i;
}
static void pat_clear(void)              /* SEL + REC anywhere but on SEQ: the whole pattern, its recording */
{
    uint32_t p = set.pattern % NPAT;
    if (rc.on)
        rc_end();
    rc_cut(p);
    pat_blank(&pats.p[p]);
    rp.on = 0u;
    pat_apply();
    set_dirty = 1u;
    app_say("CLEARED", "PATTERN");
    redraw_bf();
}
