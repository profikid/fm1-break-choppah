/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: SEQ, the 128-bar session overview and zoomed session editor (docs/PRD_TAKE_EDITOR.md). SESSION lays out
 * sixteen fixed eight-bar pattern slots across compact SLICES, FX PADS and AUTOMATION rows; closer levels open tracks.
 * SELECT navigates the overview, then edits events at timeline zoom; SEL + SELECT opens a track (the accordion),
 * SEQ zooms in, SEL + SEQ out,
 * the white keys are the window's sixteen parts, whatever the zoom (ed_key: 128 bars, a pattern each; a bar, its 16ths),
 * K1-K4 edit what is framed (SEL + K4: the clear/copy tools), SEL + LFO twice clears the view (ed_ask, ed_wipe).
 * It edits the recorder's own events (ui/rec.c: rc_ev, pats), in place, then puts them back in time order (ed_sort).
 * (Part of app.c's unity: included after ui/rec.c.) */

enum { ED_SESSION, ED_PATTERN, ED_BAR, ED_EVENT, ED_NLVL };
enum { EF_ALL, EF_PADS, EF_SLICES, EF_LAYER, EF_AUTO,
#if CH_BASS_SESSION
       EF_BASS,                          /* the bass's notes (PRD_BASS 11.3) */
#endif
       EF_N };
enum { ED_LAUNCH_NOW, ED_LAUNCH_BEAT, ED_LAUNCH_BAR, ED_LAUNCH_N };
enum { ED_ROUTE_ORDER, ED_ROUTE_LINKS, ED_ROUTE_CUSTOM, ED_ROUTE_N };
enum { ED_LOOP_ONE, ED_LOOP_TWO, ED_LOOP_FOUR, ED_LOOP_PATTERN, ED_LOOP_N };
static const char *const ED_LVL[ED_NLVL] = {"SESSION", "PATTERN", "BAR", "EVENT"};
static const char *const ED_LANE[EF_N] = {"ALL", "FX PADS", "SLICES", "SHOTS / LOOPS", "AUTOMATION",
#if CH_BASS_SESSION
                                          "BASS",
#endif
};
static struct {
    uint8_t lvl, pat, bar, step;         /* the level, and what is framed at each */
    uint8_t sub;                         /* the place's ticks into its 16th (bar, step, sub: ed_place) */
    uint8_t placed;                      /* a white key picked the place: zooming in stays on it, empty or not */
    uint8_t session_bar;                 /* SESSION's absolute bar, 0..127 (16 slots of 8 bars) */
    uint8_t focus;                       /* the lane in focus (EF_*) */
    uint8_t tool;                        /* K4 TOOLS' pick */
    uint8_t hold;                        /* SELECT walked: the view stays there while playing (the next PLAY lets go) */
    uint8_t ran;                         /* (the transport ran when last looked) */
    uint8_t slice, sound;                /* what a new hit gets: the slice, the pack's sound (ed_snd) used last */
    uint8_t bnote;                       /* what a new bass note gets: the note used last (MIDI) */
    int16_t ev;                          /* EVENT: the event's index in its pattern, -1 an empty 16th */
    uint8_t recit;                       /* SESSION: the REC item framed (its first item, before P1) */
    uint8_t perf_ready, route_active, fx_amount, fx_applied, zoom;   /* (LAUNCH, ROUTE, HOLD and the CHAIN: the
                                          * settings' seq_*, kept; the route is on from power-on) */
    int8_t queued, loop_pat, press_pat;
    int8_t press_key;                    /* the white key held (-1 none), not yet or in a nudge: the part of pattern */
    uint8_t press_tap;                   /* press_pat under it, press_lo on for press_len ticks; tap: let go soon, it edits */
    uint8_t loop_in, loop_src, loop_shift;   /* the nudge is going round (0: comes in at loop_at); the break's step at its
                                          * start; let go, how many steps the break is on from the transport */
    uint16_t press_lo, press_len, loop_lo, loop_len;   /* the nudge: in ticks of its pattern loop_pat */
    int16_t loop_ph;                     /* where the pattern's bar lines were on the transport before it */
    uint32_t loop_at;
    uint8_t press_long;
    uint8_t start_bar;                   /* PLAY on SEQ: the bar picked (SELECT, a key) it starts from, in its pattern */
    uint8_t road, road_zoom;             /* 1 HIGHWAY, the page left of SESSION, is open (ui/highway.c), 2 CHOPPERS, left of that; its bars: 128 >> (8, 9: a half, a quarter) */
    uint32_t queue_at, press_at, zoom_at;   /* (zoom_at: ALGORITHM last turned) */
    ed_ask_t ask;                        /* a clear asked (kind 0: none), */
    uint8_t ask_by, ask_hold, done;      /* by LFO (0) or K3, K4 (1, 2); the hold before it; done: cleared (1) or back
                                          * (2), shown until SEL is let go */
    uint32_t ask_at;                     /* when last asked */
} ed = {.lvl = ED_SESSION, .focus = EF_SLICES, .bnote = 36u, .tool = 1u, .ev = -1, .queued = -1, .loop_pat = -1, .press_pat = -1, .press_key = -1, .road_zoom = 5u, .route_active = 1u};
_Static_assert(sizeof set.seq_chain == NPAT, "the CHAIN's patterns");
static int ed_superzoom(void);
static int ed_overview(void);
static int ed_follows(uint32_t p);
static uint32_t ed_view(uint32_t *span);
static void hw_enter(void);              /* (ui/highway.c) */
static void ed_cell(uint32_t t, uint32_t *a, uint32_t *b);
static void ed_key_cell(uint32_t i, uint32_t *a, uint32_t *b);
/* Keep SELECT on overview items until one pattern's timeline is opened past its full-pattern view. */
static int ed_event_edit(void)
{
    return ed.lvl == ED_EVENT || (ed.lvl == ED_SESSION ? ed.zoom > 4u : ed.zoom > 0u);
}
static uint32_t ed_focus_mask(void)    /* REC's FOCUS follows the visible track; sound automation is global */
{
    /* Generator and split controls live outside SEQ's event lanes. Their setting changes still belong to the
     * take's AUTOMATION lane, whichever performance lane is the focused one. */
#if CH_BASS_SESSION
    if (ed.focus == EF_BASS)
        return (1u << RL_BASS) | (1u << RL_MOVES);
#endif
    return ed.focus == EF_ALL ? RL_EVERY : ed.focus == EF_SLICES ? (1u << RL_HITS) | (1u << RL_MOVES) :
           ed.focus == EF_PADS ? (1u << RL_PADS) | (1u << RL_MOVES) :
           ed.focus == EF_LAYER ? (1u << RL_LAYER) | (1u << RL_MOVES) : 1u << RL_MOVES;
}
static uint32_t ed_vel(const rc_ev_t *e) { return (e->op & (uint8_t)~RC_FRESH) == RC_KEY_DN ? 16u - (e->a >> 4) : 16u; }

#define ED_BAR_T (16u * RC_TPS)          /* a bar's ticks */
static rc_ev_t *ed_at(uint32_t p, uint32_t i) { return &rc_ev[pats.p[p].first + i]; }
/* the place framed, in ticks of its pattern */
static uint32_t ed_place(void) { return ((uint32_t)ed.bar * 16u + ed.step) * RC_TPS + ed.sub; }
static void ed_goto(uint32_t t)
{
    ed.bar = (uint8_t)(t / ED_BAR_T);
    ed.step = (uint8_t)(t / RC_TPS % 16u);
    ed.sub = (uint8_t)(t % RC_TPS);
    ed.session_bar = (uint8_t)(ed.pat * RC_BARS_MAX + ed.bar);
}
static void ed_on(int32_t i)             /* event i framed (-1 none: the place stays) */
{
    ed.ev = (int16_t)i;
    if (i >= 0)
        ed_goto(ed_at(ed.pat, (uint32_t)i)->t);
}
/* events in and out while their pattern plays: the playback's next event stays the one it was */
static int ed_live(uint32_t p) { return rp.run && rp.on && set.pattern % NPAT == p; }
static int32_t ed_play_at(void);
static int ed_ins(uint32_t p, uint32_t at, rc_ev_t e)
{
    if (!rc_insert(p, at, e))
        return 0;
    if (ed_live(p) && at < rp.i)
        rp.i++;
    else if (ed_live(p) && (e.op == RC_KEY_DN || e.op == RC_KEY_UP) && pat_exact(p) && e.t < rp.ka &&
             (int32_t)e.t >= ed_play_at())
        (void)rp_key_at(&e, rp.t0 + e.t);   /* (in what was sent ahead already: sent now) */
    return 1;
}
static void ed_rem(uint32_t p, uint32_t at, uint32_t n)
{
    rc_remove(p, at, n);
    if (ed_live(p) && at < rp.i)
        rp.i = (uint16_t)(rp.i - n);
}

/* the lane an event shows in (its down: an up belongs to its down, a value to its setting), 0 none */
static uint32_t ed_lane(const rc_ev_t *e)
{
    switch (e->op & (uint8_t)~RC_FRESH) {
    case RC_PAD_DN: case RC_PAD_UP: case RC_PFX: return EF_PADS;
    case RC_KEY_DN: case RC_KEY_UP: return EF_SLICES;
    case RC_SHOT_DN: case RC_SHOT_UP: case RC_CHROM_DN: case RC_CHROM_UP: case RC_LOOP: return EF_LAYER;
    case RC_HALF: case RC_JOG: case RC_ROLE: return EF_AUTO;
#if CH_BASS_SESSION
    case RC_BASS_DN: case RC_BASS_UP: return EF_BASS;
#endif
    default: return e->op >= RC_SET8 ? EF_AUTO : 0u;
    }
}
static int ed_state(uint32_t p, const rc_ev_t *e)   /* part of a take's STATE (how the FM-1 was set): not shown */
{
    return (pats.p[p].flags & PF_TAKE) && !e->t && (e->op >= RC_SET8 || e->op == RC_PFX || e->op == RC_HALF ||
                                                   (e->op == RC_LOOP && !(e->a & RC_PLACED)));
}
static int ed_is_loop(const rc_ev_t *e) { return (e->op & (uint8_t)~RC_FRESH) == RC_LOOP; }   /* (a: the loop, | 4 on) */
static int ed_shown(uint32_t p, const rc_ev_t *e)   /* in the lane in focus, and not the STATE */
{
    uint32_t l = ed_lane(e);
    return l && (ed.focus == EF_ALL || ed.focus == l) && !ed_state(p, e);
}
static int ed_is_up(const rc_ev_t *e)
{
    uint32_t op = e->op & (uint8_t)~RC_FRESH;
    return op == RC_KEY_UP || op == RC_PAD_UP || op == RC_SHOT_UP || op == RC_CHROM_UP || op == RC_BASS_UP ||
           (op == RC_LOOP && !(e->a & 4u));
}
static int ed_tail(uint32_t p, const rc_ev_t *e)   /* the end of an action shown as its start: an up, a loop's off after
                                          * its on (an off alone is an action) */
{
    const rc_ev_t *o = e;
    if (!ed_is_up(e) || !ed_is_loop(e))
        return ed_is_up(e);
    while (o > ed_at(p, 0u))
        if (ed_is_loop(--o) && !((o->a ^ e->a) & 3u))
            return (o->a & 4u) && !ed_state(p, o);
    return 0;
}
static int ed_selectable(uint32_t p, const rc_ev_t *e) /* one editable action, never the release half of a held action */
{
    return ed_shown(p, e) && !ed_tail(p, e);
}
static int ed_held(uint32_t op)
{
    op &= (uint32_t)~RC_FRESH;
    return op == RC_KEY_DN || op == RC_PAD_DN || op == RC_SHOT_DN || op == RC_CHROM_DN || op == RC_BASS_DN;
}
static uint32_t ed_k(const rc_ev_t *e)   /* what pairs a down with its up: the key, the pad, the shot, the note */
{
    uint32_t op = e->op & (uint8_t)~RC_FRESH;
    if (op == RC_BASS_DN || op == RC_BASS_UP)
        return 0u;                       /* (the bass is mono: a down goes with the next up) */
    return op == RC_CHROM_DN || op == RC_CHROM_UP ? e->a >> 4 & 15u : op == RC_PAD_DN || op == RC_PAD_UP ? e->a :
           op == RC_LOOP ? e->a & 3u : e->a & 15u;
}
static int ed_up(uint32_t p, uint32_t i) /* the up that goes with the down at i, -1 none */
{
    const rc_ev_t *d = ed_at(p, i);
    uint32_t k, n = pats.p[p].n;
    if (!ed_held(d->op) && !(ed_is_loop(d) && d->a & 4u))
        return -1;
    for (k = i + 1u; k < n; k += rc_len(ed_at(p, k))) {
        const rc_ev_t *e = ed_at(p, k);
        uint32_t op = e->op & (uint8_t)~RC_FRESH;
        uint32_t dop = d->op & (uint8_t)~RC_FRESH;
        if ((dop == RC_LOOP ? op == dop && !(e->a & 4u) : op == dop + 1u) && ed_k(e) == ed_k(d))
            return (int)k;
        if (op == dop && ed_k(e) == ed_k(d))
            break;
    }
    return -1;
}

/* the pattern's events back in time order (stable; a setting's value slots stay behind it): an insertion sort that
 * moves each event, its slots together, back past the later ones before it */
static void ed_sort(uint32_t p)
{
    uint32_t n = pats.p[p].n, i = 0u, len, a, k;
    rc_ev_t tmp[3];
    while (i < n) {
        len = rc_len(ed_at(p, i));
        for (a = i; a > 0u;) {           /* the event before (its first slot: back over its value slots) */
            uint32_t b = a - 1u;
            while (b > 0u && ed_at(p, b)->op == RC_CONT)
                b--;
            if (ed_at(p, b)->t <= ed_at(p, a)->t)
                break;
            for (k = 0; k < len; k++)    /* ours before it: [b .. a) moves up by len */
                tmp[k] = *ed_at(p, a + k);
            for (k = a; k-- > b;)
                *ed_at(p, k + len) = *ed_at(p, k);
            for (k = 0; k < len; k++)
                *ed_at(p, b + k) = tmp[k];
            a = b;
        }
        i += len;
    }
    rc_dirty = 1u;
}
static int ed_find(uint32_t p, const rc_ev_t *e)   /* an event's index by what it is (after a sort), -1 gone */
{
    uint32_t i;
    for (i = 0; i < pats.p[p].n; i += rc_len(ed_at(p, i)))
        if (ed_at(p, i)->t == e->t && ed_at(p, i)->op == e->op && ed_at(p, i)->a == e->a)
            return (int)i;
    return -1;
}
static int32_t ed_lim(uint32_t p) { return (int32_t)pat_ticks(p) - 1; }
/* event i: dt ticks later (its up with it); its up len ticks after it (len < 0: as it was). -> its new index */
static int ed_shift(uint32_t p, uint32_t i, int32_t dt, int32_t len)
{
    rc_ev_t *d = ed_at(p, i), key;
    int u = ed_up(p, i);
    int32_t t = clamp((int32_t)d->t + dt, 0, ed_lim(p));
    if (u >= 0) {
        rc_ev_t *e = ed_at(p, (uint32_t)u);
        int32_t l = len >= 0 ? len : (int32_t)e->t - (int32_t)d->t;
        e->t = (uint16_t)clamp(t + l, t, ed_lim(p));
    }
    d->t = (uint16_t)t;
    key = *d;
    ed_sort(p);
    return ed_find(p, &key);
}
static void ed_drop(uint32_t p, uint32_t i)   /* event i (and its up) away */
{
    int u = ed_up(p, i);
    if (u >= 0) {
        if (ed_live(p) && i < rp.i && (uint32_t)u >= rp.i)
            rp_fire(ed_at(p, (uint32_t)u));   /* (sounding now: let go, its up won't come) */
        ed_rem(p, (uint32_t)u, 1u);
    }
    ed_rem(p, i, rc_len(ed_at(p, i)));
}
/* event i again, dt ticks later (its up too): 0 no room */
static int ed_copy(uint32_t p, uint32_t i, int32_t dt)
{
    rc_ev_t s[3], up;
    uint32_t n = rc_len(ed_at(p, i)), k, j;
    int u = ed_up(p, i);
    int32_t t = (int32_t)ed_at(p, i)->t + dt;
    if (t > ed_lim(p) || pats.nev + n + (u >= 0) > RC_SLOTS)
        return 0;
    for (k = 0; k < n; k++)
        s[k] = *ed_at(p, i + k);
    if (u >= 0)
        up = *ed_at(p, (uint32_t)u);
    s[0].t = (uint16_t)t;
    j = rc_slot_for(p, (uint32_t)t);
    for (k = 0; k < n; k++)
        (void)ed_ins(p, j + k, s[k]);
    if (u >= 0) {
        up.t = (uint16_t)clamp((int32_t)up.t + dt, t, ed_lim(p));
        (void)ed_ins(p, rc_slot_for(p, up.t), up);
    }
    return 1;
}
/* a new event (a hit, a pad, a shot) at tick t, held len ticks but for a 12th of them (let go before the next may start),
 * a loop all but the last; one of the same still held there ends at t */
static int ed_add(uint32_t p, uint32_t op, uint32_t a, uint32_t t, uint32_t len)
{
    rc_ev_t d, u;
    pat_t *q = &pats.p[p];
    uint32_t i;
    if (pats.nev + 2u > RC_SLOTS)
        return -1;
    if (!q->bars) {                      /* a pattern without a recording gets one, empty */
        rc_cut(p);
        q->bars = (uint8_t)rc_break_bars();
    }
    rc_exact(p);                         /* (its keys where they are put: PF_EXACT) */
    d.t = (uint16_t)t;
    d.op = (uint8_t)op;
    d.a = (uint8_t)a;
    u = d;
    if (op == RC_LOOP)
        u.a &= (uint8_t)~4u;
    else
        u.op = (uint8_t)(op + 1u);
    for (i = 0; i < q->n && ed_at(p, i)->t < t; i += rc_len(ed_at(p, i))) {
        int k = (ed_at(p, i)->op & (uint8_t)~RC_FRESH) == op && ed_k(ed_at(p, i)) == ed_k(&d) ? ed_up(p, i) : -1;
        if (k >= 0 && ed_at(p, (uint32_t)k)->t > t) {
            rc_ev_t e = *ed_at(p, (uint32_t)k);
            if (ed_live(p) && i < rp.i && (uint32_t)k >= rp.i && rc_slot_for(p, t) < rp.i)
                rp_fire(&e);
            ed_rem(p, (uint32_t)k, 1u);
            e.t = (uint16_t)t;
            (void)ed_ins(p, rc_slot_for(p, t), e);
            break;
        }
    }
    u.t = (uint16_t)clamp((int32_t)(t + len - (len < 12u || op == RC_LOOP ? 1u : len / 12u)), (int32_t)t, ed_lim(p));
    (void)ed_ins(p, rc_slot_for(p, d.t), d);
    (void)ed_ins(p, rc_slot_for(p, u.t), u);
    return ed_find(p, &d);
}

/* --- what is framed --- */
static uint32_t ed_count(uint32_t p, int32_t from, int32_t to, uint32_t *by)   /* the events shown in [from, to) */
{
    uint32_t i, n = 0u;
    for (i = 0; i < pats.p[p].n; i += rc_len(ed_at(p, i))) {
        const rc_ev_t *e = ed_at(p, i);
        if ((int32_t)e->t >= from && (int32_t)e->t < to && ed_shown(p, e)) {
            n++;
            if (by)
                by[ed_lane(e)]++;
        }
    }
    return n;
}
static int ed_walk_ev(uint32_t p, int32_t from, int dir)   /* the next event shown in the bar after (dir > 0) or
                                          * before index from, -1 none */
{
    int32_t i, last = -1, b0 = (int32_t)ed.bar * (int32_t)ED_BAR_T;
    for (i = 0; i < (int32_t)pats.p[p].n; i += (int32_t)rc_len(ed_at(p, (uint32_t)i))) {
        const rc_ev_t *e = ed_at(p, (uint32_t)i);
        if ((int32_t)e->t < b0 || (int32_t)e->t >= b0 + (int32_t)ED_BAR_T || !ed_selectable(p, e))
            continue;
        if (dir > 0 && i > from)
            return i;
        if (dir < 0 && i >= from)
            return last;
        last = i;
    }
    return dir < 0 ? last : -1;
}
static int ed_walk_pattern_ev(uint32_t p, int32_t from, int dir)
{
    int32_t i, last = -1;
    for (i = 0; i < (int32_t)pats.p[p].n; i += (int32_t)rc_len(ed_at(p, (uint32_t)i))) {
        if (!ed_selectable(p, ed_at(p, (uint32_t)i)))
            continue;
        if (dir > 0 && i > from)
            return i;
        if (dir < 0 && i >= from)
            return last;
        last = i;
    }
    return dir < 0 ? last : -1;
}
static int ed_first_in(uint32_t p, uint32_t lo, uint32_t hi)   /* the first event shown that starts in [lo, hi), -1 none */
{
    uint32_t i;
    for (i = 0; i < pats.p[p].n && ed_at(p, i)->t < hi; i += rc_len(ed_at(p, i)))
        if (ed_at(p, i)->t >= lo && ed_selectable(p, ed_at(p, i)))
            return (int)i;
    return -1;
}
static int ed_step_ev(int32_t from, int dir)   /* from index from to the next event (EVENT, BAR: in the bar) */
{
    return ed.lvl >= ED_BAR ? ed_walk_ev(ed.pat, from, dir) : ed_walk_pattern_ev(ed.pat, from, dir);
}
static int32_t ed_slot(void)             /* the index of the first event at the place or after it */
{
    uint32_t i, t = ed_place();
    for (i = 0; i < pats.p[ed.pat].n && ed_at(ed.pat, i)->t < t; i += rc_len(ed_at(ed.pat, i)))
        ;
    return (int32_t)i;
}
static void ed_pick(void)                /* into event edit, or to another track: the event at the place; none there:
                                          * the place itself if a key picked it, else the next event, else the first */
{
    uint32_t a, b;
    int32_t i;
    ed_cell(ed_place(), &a, &b);
    i = ed_first_in(ed.pat, a, b);
    if (i < 0 && !ed.placed) {
        i = ed_step_ev(ed_slot() - 1, 1);
        if (i < 0)
            i = ed_step_ev(-1, 1);
    }
    ed_on(i);
}
static int ed_ev_ok(void)                /* EVENT on an event that is there */
{
    return ed_event_edit() && ed.ev >= 0 && (uint32_t)ed.ev < pats.p[ed.pat].n &&
           ed_selectable(ed.pat, ed_at(ed.pat, (uint32_t)ed.ev));
}
static uint32_t ed_setting_off(const rc_ev_t *e)
{
    return ((uint32_t)(e->op & 15u) << 8) | e->a;
}
static uint32_t ed_setting_value(uint32_t p, uint32_t i)
{
    uint32_t v = ed_at(p, i + 1u)->t;
    if (rc_len(ed_at(p, i)) == 3u)
        v |= (uint32_t)ed_at(p, i + 2u)->t << 16;
    return v;
}
enum { EA_BREAK, EA_TEMPO, EA_FX, EA_PADS, EA_SLICES, EA_FILTER, EA_GEN, EA_LAYER, EA_OTHER, EA_N };
/* the settings a take's automation changes: their bytes, the name an event has, the row it is drawn on (the first that
 * holds the byte; a table, not a chain of comparisons: the flash) */
enum { ES_PARAM, ES_BREAK, ES_TEMPO, ES_FILTER, ES_GEN, ES_FX, ES_PADS, ES_SLICES, ES_SPLIT, ES_ROUTE, ES_LAYER };
static const char *const ED_SET_NAME[] = {"PARAM", "BREAK", "TEMPO", "FILTER", "GENERATOR", "FX", "FX PADS", "SLICES", "SPLIT",
                                          "ROUTE", "LAYER"};
#define ED_SET(f, name, row) {(uint16_t)offsetof(settings_t, f), (uint16_t)sizeof set.f, name, row}
#define ED_SETS(f, g, name, row) {(uint16_t)offsetof(settings_t, f), \
                                  (uint16_t)(offsetof(settings_t, g) + sizeof set.g - offsetof(settings_t, f)), name, row}
static const struct { uint16_t at, n; uint8_t name, row; } ED_SETTING[] = {
    {(uint16_t)offsetof(settings_t, brk), 1u, ES_BREAK, EA_BREAK},
    ED_SET(tempo_x10, ES_TEMPO, EA_TEMPO),
    {(uint16_t)offsetof(settings_t, gate), 1u, ES_FILTER, EA_FILTER},
    ED_SET(gen, ES_GEN, EA_GEN),
    {(uint16_t)(offsetof(settings_t, fx) + offsetof(brk_fx_t, dj)), 1u, ES_FILTER, EA_FILTER},
    ED_SET(fx, ES_FX, EA_FX),
    ED_SET(pads, ES_PADS, EA_PADS),
    ED_SET(pfx, ES_PADS, EA_PADS),
    ED_SET(pfxx, ES_PADS, EA_PADS),
    ED_SET(keys, ES_SLICES, EA_SLICES),
    ED_SET(slx, ES_SLICES, EA_SLICES),
    ED_SET(split_rsv, ES_SPLIT, EA_OTHER),
    ED_SETS(split, split_rsv, ES_SPLIT, EA_BREAK),
    ED_SETS(rt_at, rsv_fill_level, ES_ROUTE, EA_OTHER),
    ED_SET(fxb, ES_ROUTE, EA_OTHER),
    ED_SETS(ly_lv, ly_hold, ES_LAYER, EA_LAYER),
    ED_SET(fx_ext, ES_PARAM, EA_FX),
    ED_SET(mbc, ES_PARAM, EA_FX),
    ED_SET(mbc_ext, ES_PARAM, EA_FX),
    ED_SET(fxx, ES_PARAM, EA_FX),
    ED_SET(fxx_ext, ES_PARAM, EA_FX),
    {0u, 0xFFFFu, ES_PARAM, EA_OTHER},
};
static uint32_t ed_setting(uint32_t o)   /* the table's entry for byte o */
{
    uint32_t i = 0u;
    while (o - ED_SETTING[i].at >= ED_SETTING[i].n)
        i++;
    return i;
}
/* the pack's sounds, as SHOTS / LOOPS has them: its loops L1-L4 (0..3), then its shots S1-S16 */
#define ED_SNDS (BRK_LY_LOOPS + BRK_LY_SHOTS)
static uint32_t ed_snd(const rc_ev_t *e) { return ed_is_loop(e) ? e->a & 3u : BRK_LY_LOOPS + (e->a & 15u); }
static const char *ed_snd_label(uint32_t s) { return s < BRK_LY_LOOPS ? lyL[s].name : lyS[s - BRK_LY_LOOPS].name; }
static int ed_snd_has(uint32_t s) { return s < BRK_LY_LOOPS ? lyL[s].d != 0 : s < ED_SNDS && lyS[s - BRK_LY_LOOPS].d != 0; }
static void ed_snd_name(uint32_t s, char *t)   /* "L1 BASS", "S3 BOMBACLO" */
{
    uint32_t n = text_len(t);
    t[n] = s < BRK_LY_LOOPS ? 'L' : 'S';
    int_text((int32_t)(s < BRK_LY_LOOPS ? s : s - BRK_LY_LOOPS) + 1, t + n + 1u);
    text_cat(t, " ");
    text_cat(t, ed_snd_label(s));
}
static uint32_t ed_snd_step(uint32_t s, int32_t d)   /* d sounds on from s, those the pack has, stopping at the ends */
{
    int32_t dir = d < 0 ? -1 : 1, k = (int32_t)s;
    while (d && k + dir >= 0 && k + dir < (int32_t)ED_SNDS) {
        k += dir;
        if (ed_snd_has((uint32_t)k)) {
            s = (uint32_t)k;
            d -= dir;
        }
    }
    return s;
}
static int ed_snd_ok(void)               /* ed.sound one the pack has (else its first); 0: it has none */
{
    if (!ed_snd_has(ed.sound))
        ed.sound = (uint8_t)ed_snd_step(0u, ed_snd_has(0u) ? 0 : 1);
    return ed_snd_has(ed.sound);
}
static int ed_layer_on(void)             /* SHOTS / LOOPS the track in focus, with something in the pack to play there */
{
    return ui.page == PG_SEQ && ed.focus == EF_LAYER && ed.road == 0u && (ly_nl || ly_ns);
}
static void ed_key_sound(uint32_t k, uint32_t x)   /* a black key pressed there: the sound the white keys put in next */
{
    if (ed_layer_on() && (k == BKK_LOOP || k == BKK_SHOT))
        ed.sound = (uint8_t)(k == BKK_LOOP ? x : BRK_LY_LOOPS + x);
}
#if CH_SEQ_MAP
static int ed_ghost(uint32_t slice)      /* a slice too quiet for the Slice Map: no role of its own (GHOST: this page's
                                          * word for it, nothing plays by it) */
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    return b && slice < b->nslices && !(roles_now[slice] & ((1u << N_ROLES) - 1u));
}
#endif
static void ed_slice_name(uint32_t slice, char *t)   /* "5 HAT", "1 K+H": a slice's number, what it was heard as (added to t) */
{
    int_text((int32_t)slice + 1, t + text_len(t));
#if CH_SEQ_MAP
    {
        static const char *const NAME[N_ROLES] = {"KICK", "SNARE", "HAT", "PERC"};
        uint32_t r, roles = roles_now[slice] & ((1u << N_ROLES) - 1u), one = !(roles & (roles - 1u)), n = 0u;
        for (r = 0; r < N_ROLES; r++)
            if (roles >> r & 1u) {
                char tag[2] = {NAME[r][0], 0};
                text_cat(t, n++ ? "+" : " ");
                text_cat(t, one ? NAME[r] : tag);
            }
        if (ed_ghost(slice))
            text_cat(t, " GHOST");
    }
#endif
}
static void ed_name(uint32_t p, char *t, const rc_ev_t *e)   /* an event in words: "HIT 5 HAT", "PAD R8", "BREAK AMEN" */
{
    uint32_t op = e->op & (uint8_t)~RC_FRESH;
    t[0] = 0;
    switch (op) {
    case RC_KEY_DN: text_cat(t, "HIT "); ed_slice_name(e->a & 15u, t); break;
    case RC_PAD_DN: text_cat(t, "PAD "); text_cat(t, e->a < BRK_NPADS ? PAD_NAME[e->a] : "?"); break;
    case RC_PFX: text_cat(t, "KEY FX "); int_text((int32_t)(e->a & 15u) + 1, t + 7); break;
    case RC_SHOT_DN: ed_snd_name(ed_snd(e), t); break;
    case RC_CHROM_DN: text_cat(t, "NOTE S"); int_text((int32_t)(e->a & 15u) + 1, t + 6); break;
    case RC_LOOP:
        ed_snd_name(ed_snd(e), t);
        if (!(e->a & 4u))
            text_cat(t, " OFF");
        break;
    case RC_HALF: text_cat(t, "HALF "); int_text((int32_t)e->a, t + 5); break;
    case RC_JOG: text_cat(t, "SCRATCH"); break;
#if CH_BASS_SESSION
    case RC_BASS_DN: {
        char n[8];
        note_text((int32_t)(e->a & 127u), n);
        text_cat(t, "BASS ");
        text_cat(t, n);
        break;
    }
#endif
    case RC_ROLE: text_cat(t, "ROLE "); int_text(e->a, t + 5); break;
    default:
        if (op >= RC_SET8) {
            uint32_t o = ed_setting_off(e), v = ed_setting_value(p, (uint32_t)(e - ed_at(p, 0u)));
            text_cat(t, ED_SET_NAME[ED_SETTING[ed_setting(o)].name]);
            if (o == offsetof(settings_t, brk)) {
                text_cat(t, " ");
                text_cat(t, break_name(v & 255u));
            } else if (o >= offsetof(settings_t, tempo_x10) && o < offsetof(settings_t, tempo_x10) + 2u) {
                char bpm[12];
                tenths_text((uint16_t)v, bpm);
                text_cat(t, " ");
                text_cat(t, bpm);
            } else {
                text_cat(t, " CHANGE");
            }
        } else
            text_cat(t, "EVENT");
        break;
    }
}

/* --- the controls --- */
static void ed_open(void)                /* SEQ from another page: SESSION, the pattern playing framed */
{
    if (!ed.perf_ready) {
        ed.queued = ed.loop_pat = ed.press_pat = ed.press_key = -1;
        ed.perf_ready = 1u;
    }
    ed.fx_amount = (uint8_t)clamp((int32_t)(set.fx.wet * 100.0f + 0.5f), 0, 100);
    ed.lvl = ED_SESSION;
    ed.zoom = 0u;
    ed.road = 0u;                        /* (SESSION first; HIGHWAY is to its left) */
    ed.recit = 0u;
    ed.pat = (uint8_t)(set.pattern % NPAT);
    ed_goto(0u);
    ed.placed = 0u;
    ed.ev = -1;
    ed.hold = 0u;
    ed.tool = 1u;                        /* CLEAR TRACK is ready on K4 when SEQ opens */
    rc_exact_all();                      /* (what it shows is where it sounds: the older takes' downs moved there once) */
    ui.page = PG_SEQ;
}
static void ed_say(void)                 /* where you are, said */
{
    char t[48];
    t[0] = 0;
    if (ed.lvl == ED_SESSION && ed.recit)
        text_cat(t, "REC");
    else if (ed_event_edit() && ed_ev_ok())
        ed_name(ed.pat, t, ed_at(ed.pat, (uint32_t)ed.ev));
    else if (ed_event_edit())
        text_cat(t, "EMPTY");
    else if (ed.lvl == ED_SESSION && ed.zoom < 4u) {
        text_cat(t, "BAR ");
        int_text((int32_t)ed.session_bar + 1, t + 4);
        text_cat(t, " / 128");
    } else if (ed.lvl == ED_SESSION) {
        t[0] = 'P';
        int_text((int32_t)ed.pat + 1, t + 1);
    } else if (ed.lvl == ED_PATTERN) {
        text_cat(t, "BAR ");
        int_text((int32_t)ed.bar + 1, t + 4);
    } else if (ed.lvl == ED_BAR) {
        text_cat(t, "16TH ");
        int_text((int32_t)ed.step + 1, t + 5);
    } else if (ed_ev_ok())
        ed_name(ed.pat, t, ed_at(ed.pat, (uint32_t)ed.ev));
    else
        text_cat(t, "EMPTY 16TH");
    app_say(ED_LVL[ed.lvl], t);
    redraw_bf();
    foot_dirty = 1u;
}
static void ed_rec_setup(void)             /* REC held: open SEQ directly on its recording setup card */
{
    ed_open();
    ed.recit = 1u;
    ed_say();
}
static const char *ed_road_name(void) { return ed.road > 1u ? "CHOPPERS" : "HIGHWAY"; }
static void ed_road(int32_t to)          /* left of SESSION's 128 bars: 1 HIGHWAY, 2 CHOPPERS; 0 back */
{
    to = clamp(to, 0, 2);
    if (to == ed.road)
        return;
    ed.road = (uint8_t)to;
    ed.hold = 0u;
    if (to > 1)
        ed.road_zoom = 6u;
    if (to)
        hw_enter();
    app_say("SEQ", to ? ed_road_name() : "SESSION");
    ui.msg_until = 0u;                   /* (said, not shown: HIGHWAY has nothing over its picture) */
    ui.redraw |= RG_ALL;
}
static void ed_into_event(void)          /* BAR > EVENT: the 16th's first event, or the empty 16th */
{
    uint32_t t = ((uint32_t)ed.bar * 16u + ed.step) * RC_TPS;
    ed.ev = (int16_t)ed_first_in(ed.pat, t, t + RC_TPS);
}
static void ed_zoom(int out)             /* SEQ: in (from EVENT round to SESSION); SEL + SEQ: out */
{
    uint8_t was = ed.lvl;
    int was_event_edit = ed_event_edit();
    if (ed.road || (out && ed.lvl == ED_SESSION && !ed.zoom && !ed.recit)) {   /* one further out: HIGHWAY; SEQ: back */
        ed_road(ed.road + (out ? 1 : -1));
        return;
    }
    if (out)
        ed.lvl = ed.lvl ? (uint8_t)(ed.lvl - 1u) : 0u;
    else if (ed.lvl == ED_SESSION && ed.recit)
        ;                                /* (the REC item: nothing to zoom into) */
    else if (ed.lvl == ED_EVENT)
        ed.lvl = ED_SESSION;
    else {
        ed.lvl++;
        if (ed.focus == EF_ALL)          /* (a timeline opens one track) */
            ed.focus = EF_SLICES;
        if (ed.lvl == ED_PATTERN && ed.bar >= pat_bars(ed.pat))
            ed_goto(0u);
        if (ed.lvl == ED_EVENT)
            ed_into_event();
    }
    if (ed.lvl != was) {
        ed.zoom = 0u;
        if (was == ED_PATTERN && ed.lvl == ED_SESSION)
            ed.session_bar = (uint8_t)(ed.pat * RC_BARS_MAX + ed.bar);
        if (was_event_edit && !ed_event_edit()) {
            ed.ev = -1;
            ed.hold = 0u;
        }
    }
    ed_say();
}
static void ed_walk(int32_t d)           /* SELECT: session bar, pattern, bar or event (stopping at the ends) */
{
    ed.hold = 1u;
    ed.placed = 0u;
    if (ed_event_edit()) {               /* (from an empty place: the events either side of it) */
        int32_t from = ed_ev_ok() ? ed.ev : ed_slot() - (d > 0), i = ed_step_ev(from, d);
        if (i >= 0)
            ed_on(i);
    }
    else if (ed.lvl == ED_SESSION && ed.zoom < 4u) { /* REC, then bars 1..128 */
        if (ed.recit) {
            if (d > 0) {
                ed.recit = 0u;
                ed.session_bar = (uint8_t)clamp(d - 1, 0, 127);
            }
        } else if (d < 0 && (int32_t)ed.session_bar + d < 0 && !ed.road)
            ed.recit = 1u;
        else
            ed.session_bar = (uint8_t)clamp((int32_t)ed.session_bar + d, 0, 127);
        ed.ev = -1;
        ed.pat = (uint8_t)(ed.session_bar / RC_BARS_MAX);
        ed_goto(ed.session_bar % RC_BARS_MAX * ED_BAR_T);
    } else if (ed.lvl == ED_SESSION) { /* at pattern zoom, retain direct P1..P16 selection */
        int32_t k = clamp((int32_t)ed.pat + d, 0, (int32_t)NPAT - 1);
        ed.recit = 0u;
        ed.ev = -1;
        ed.pat = (uint8_t)k;
        ed_goto(0u);
    }
    else if (ed.lvl == ED_PATTERN)
        ed_goto((uint32_t)clamp((int32_t)ed.bar + d, 0, (int32_t)pat_bars(ed.pat) - 1) * ED_BAR_T);
    else
        ed_goto(((uint32_t)ed.bar * 16u + (uint32_t)clamp((int32_t)ed.step + d, 0, 15)) * RC_TPS);
    ed_say();
}
static int ed_ordered(void);
static void ed_play_selected(void)       /* PLAY from SEQ starts the pattern SELECT is on, not the last one played, at the
                                          * bar picked (20 Dec 2026: bar 40 is bar 40, not 33) */
{
    ed.start_bar = 0u;
    if (ui.page != PG_SEQ || ed.recit || ed.pat >= NPAT)
        return;
    if (ed.hold && !ui.rec && !rc.punch && ed.bar < (ed_ordered() ? RC_BARS_MAX : pat_bars(ed.pat)))
        ed.start_bar = ed.bar;           /* (ORDER: a slot's blank bars too; recording or a punch: from the top, its
                                          * pre-roll) */
    if (set.pattern % NPAT == ed.pat)
        return;
    set.pattern = ed.pat;
    pat_apply();
    set_dirty = 1u;
    ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
}
static int ed_loop_nudge(int32_t d);
static int gm_lives(int32_t d);          /* (ui/chopper.c) */
static void ed_lane_turn(int32_t d)      /* SEL + SELECT: the accordion track in focus (HIGHWAY: SELECT, its zoom) */
{
    if (ed.road > 1u && gm_lives(d))
        return;
    if (ed.road) {                       /* HIGHWAY: how much of the road you see */
        ed.road_zoom = (uint8_t)clamp((int32_t)ed.road_zoom + d, ed.road > 1u ? 5 : 0, 9);
        if (ed.road_zoom > 7u)
            app_say("ZOOM", ed.road_zoom == 8u ? "1/2 BAR" : "1/4 BAR");
        else
            say_int("ZOOM", (int32_t)(128u >> ed.road_zoom), ed.road_zoom == 7u ? " BAR" : " BARS");
        return;
    }
    if (ed_overview())                   /* (the overview shows every track: ALL is one more) */
        ed.focus = (uint8_t)((ed.focus + (d > 0 ? 1u : EF_N - 1u)) % EF_N);
    else
        ed.focus = (uint8_t)(((ed.focus - 1u + (d > 0 ? 1u : EF_N - 2u)) % (EF_N - 1u)) + 1u);
    if (ed_event_edit())
        ed_pick();
    app_say("TRACK", ED_LANE[ed.focus]);
    redraw_bf();
}

/* SELECT on SEQ (20 Dec 2026, Laurens's call: as on every page, SELECT walks): the session's bars, a pattern's bars,
 * the events; with a key held, the nudge's part before or after; SEL + SELECT the track in focus. HIGHWAY and CHOPPERS
 * keep theirs: SELECT zooms (or the lives), SEL + SELECT moves by bars. */
static int gm_on(void);                  /* (ui/chopper.c) */
static void ed_select(int32_t d, int sel)
{
    if (ed.road) {                       /* HIGHWAY, CHOPPERS: SELECT zooms (the lives), SEL + SELECT moves by bars */
        if (sel && !gm_on())
            ed_walk(d);
        else if (!ed_loop_nudge(d))
            ed_lane_turn(d);
    } else if (sel)
        ed_lane_turn(d);
    else if (!ed_loop_nudge(d))
        ed_walk(d);
}

static uint8_t ed_cycle(uint8_t value, uint32_t n, int32_t d)
{
    int32_t next = ((int32_t)value + d) % (int32_t)n;
    return (uint8_t)(next < 0 ? next + (int32_t)n : next);
}

static void ed_chain_toggle(uint32_t pattern)
{
    uint32_t i;
    for (i = 0; i < set.seq_chain_len && set.seq_chain[i] != pattern; i++)
        ;
    if (i < set.seq_chain_len) {
        for (; i + 1u < set.seq_chain_len; i++)
            set.seq_chain[i] = set.seq_chain[i + 1u];
        set.seq_chain_len--;
    } else if (set.seq_chain_len < NPAT)
        set.seq_chain[set.seq_chain_len++] = (uint8_t)pattern;
    set.seq_route = ED_ROUTE_CUSTOM;
    set_dirty = 1u;                      /* (the CHAIN: kept) */
    app_say("CHAIN", set.seq_chain_len ? "PATTERN ADDED" : "EMPTY");
    redraw_bf();
}
static void ed_queue_pattern(uint32_t pattern)
{
    brk_status_t st;
    int32_t now;
    if (ed.queued == (int8_t)pattern) {
        ed.queued = -1;
        if (ed.loop_pat == (int8_t)pattern && pattern != set.pattern % NPAT)
            ed.loop_pat = -1;            /* (its loop with it) */
        app_say("LAUNCH", "CANCELLED");
    } else {
        brk_status_ctx(ch_engine, &st);
        now = rc_tick(&st);
        ed.queued = (int8_t)pattern;
        if (now < 0 || set.seq_launch == ED_LAUNCH_NOW)
            ed.queue_at = now < 0 ? 0u : (uint32_t)now;
        else {
            uint32_t quantum = set.seq_launch == ED_LAUNCH_BEAT ? 4u * RC_TPS : ED_BAR_T;
            ed.queue_at = ((uint32_t)now / quantum + 1u) * quantum;
        }
        say_int("NEXT P", (int32_t)pattern + 1, set.seq_launch == ED_LAUNCH_NOW ? " NOW" :
                set.seq_launch == ED_LAUNCH_BEAT ? " BEAT" : " BAR");
    }
    redraw_bf();
}

/* --- the nudge: while a white key is held, the part of the session under it goes round, break and recording (128 bars:
 * the pattern, K3's LOOP of it; 64, 32, 16: 4, 2, 1 bars; in a pattern its half bar, beat .. 16th); let go, it plays on.
 * SELECT turned while it is held takes the part before or after --- */
static int ed_ordered(void)              /* the session goes through its 128 bars in order */
{
    return ed.route_active && !rc.on && !ui.rec &&
           (set.seq_route == ED_ROUTE_ORDER || (set.seq_route == ED_ROUTE_CUSTOM && !set.seq_chain_len));
}
static int ed_overview(void) { return ed.lvl == ED_SESSION && ed.zoom < 4u; }
static uint32_t ed_slot_bars(uint32_t p) /* how many bars pattern p plays there: ORDER, its whole slot, the blank bars too
                                          * (the break alone), unless it is linked to the next one (a take runs on
                                          * from pattern to pattern without a gap); LINKS, CHAIN: its own */
{
    const pat_t *q = &pats.p[p %= NPAT];
    if (!ed_ordered() || (q->bars && q->next == p + 1u && p + 1u < NPAT && pats.p[p + 1u].bars))
        return pat_bars(p);
    return RC_BARS_MAX;
}
static uint32_t ed_session_ticks(uint32_t p) { return ed_slot_bars(p) * ED_BAR_T; }
static int32_t ed_play_at(void)          /* the playhead in its pattern, in ticks; -1 stopped */
{
    brk_status_t st;
    brk_status_ctx(ch_engine, &st);
    return rp.run ? rc_tick(&st) - (int32_t)rp.t0 : -1;
}
static uint32_t ed_mod(int32_t v, uint32_t n) { v %= (int32_t)n; return (uint32_t)(v < 0 ? v + (int32_t)n : v); }
static uint32_t ed_step_of(int32_t t, uint32_t n)   /* tick t of the transport: its 16th, round the break's n */
{
    return ed_mod(t + (int32_t)RC_TPS / 2, n * RC_TPS) / RC_TPS;
}
static int32_t ed_loop_start(void)       /* the nudge's start on the transport */
{
    return !rp.run ? 0 : ed.loop_in ? (int32_t)rp.t0 + (int32_t)ed.loop_lo : (int32_t)ed.loop_at;
}
/* what the break plays on its step k (pat_apply): itself, but in a nudge its part of the break round and round, and after
 * one the break straight on from there (until STOP; with the GENERATOR's COMPLEXITY up the break is its own) */
static void ed_brk_step(uint32_t k, brk_step_t *s)
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    uint32_t n = b ? b->bars * 16u : 0u, src, len = ed.loop_len / RC_TPS, first = 0u, sl;
    if (set.play_mode == PM_PLAY || !n || !b->nslices || n > PAT_STEPS)
        return;
    k %= n;
    src = (k + ed.loop_shift) % n;
    if (ed.loop_pat >= 0 && len && (!(n % len) || !(len % n)) && !rc.on && !ui.rec) {   /* (a nudge: not recording) */
        uint32_t x = (k + n - ed_step_of(ed_loop_start(), n)) % n;
        int32_t wait = 0;
        if (!ed.loop_in && rp.run) {
            brk_status_t st;
            brk_status_ctx(ch_engine, &st);
            wait = clamp((int32_t)ed.loop_at - rc_tick(&st), 0, (int32_t)ED_BAR_T);
        }
        if (x + ((uint32_t)wait + RC_TPS - 1u) / RC_TPS < n) {
            first = !(x % len);          /* (not in yet: the steps before it still the break's) */
            src = (ed.loop_src + x % len) % n;
        } else if (!ed.loop_shift)
            return;
    } else if (!ed.loop_shift || set.gen.complexity > 0.0f)
        return;
    sl = src * b->nslices / n;
    if (first || !src || (src - 1u) * b->nslices / n != sl)
        s->slice = (int8_t)sl;
    else
        s->on = 0u;                      /* (inside a slice: it sounds on) */
}
/* a pattern begins at rp.t0 (PLAY, its turn, a launch, a take into it): the break from its own bar 1 there, whatever
 * bar of the transport that is (20 Dec 2026, Laurens's call): a 1-bar pattern on the break's bar 1 every round, a pattern
 * launched on an odd bar or NOW as it was recorded. ed_brk_step plays it by the break's steps, shifted */
static void ed_align(void)
{
    uint8_t s = (uint8_t)((PAT_STEPS - ed_step_of((int32_t)rp.t0, PAT_STEPS)) % PAT_STEPS);
    if (s != ed.loop_shift) {
        ed.loop_shift = s;
        pat_apply();
    }
}
/* the next pattern's start b on the transport, under a 16th away: its first two steps already from its bar 1, so its
 * downbeat isn't the step before's mapping (the turn itself comes a pass after the engine played it) */
static void ed_align_ahead(int32_t now, uint32_t b)
{
    static uint32_t done = 0xFFFFFFFFu;
    uint32_t kb, k;
    uint8_t s, was = ed.loop_shift;
    if (ed.queued >= 0 && (int32_t)(ed.queue_at - b) < 0)
        b = ed.queue_at;                 /* (a launch comes first) */
    if (b == done || now >= (int32_t)b || now + (int32_t)RC_TPS < (int32_t)b || set.play_mode == PM_PLAY ||
        ed_looping())
        return;
    done = b;
    kb = ed_step_of((int32_t)b, PAT_STEPS);
    s = (uint8_t)((PAT_STEPS - kb) % PAT_STEPS);
    if (s == was)
        return;
    ed.loop_shift = s;
    for (k = kb; k < kb + 2u; k++)
        pat_step(k % PAT_STEPS);
    ed.loop_shift = was;
}
static void ed_nudge_say(void)
{
    char t[24] = "P";
    uint32_t lo = ed.loop_lo / ED_BAR_T, n = ed.loop_len / ED_BAR_T;
    if (n) {
        int_text((int32_t)ed.loop_pat + 1, t + 1);
        text_cat(t, n > 1u ? " BARS " : " BAR ");
    } else {
        t[0] = 0;
        text_cat(t, "BAR ");
    }
    int_text((int32_t)lo + 1, t + text_len(t));
    if (n > 1u) {
        text_cat(t, "-");
        int_text((int32_t)(lo + n), t + text_len(t));
    } else if (!n) {
        text_cat(t, " 16TH ");
        int_text((int32_t)(ed.loop_lo / RC_TPS % 16u) + 1, t + text_len(t));
    }
    app_say("NUDGE", t);
    redraw_bf();
    foot_dirty = 1u;
}
static void ed_loop_seek(uint32_t t)     /* the playback of the pattern playing, from tick t on */
{
    const pat_t *q = &pats.p[set.pattern % NPAT];
    rp_release();
    rp.i = 0u;
    rp.on = (uint8_t)(q->bars && q->n);
    rp_seek(set.pattern, t);
}
static void ed_loop_on(void)             /* the key held: a nudge, its part goes round while it is held */
{
    uint32_t p = (uint32_t)ed.press_pat;
    int32_t at = ed_play_at();
    ed.press_long = 1u;
    if (set.play_mode == PM_PLAY) {      /* (it goes round the session: not in PLAY) */
        app_warn("NUDGE", "SONG MODE ONLY");
        return;
    }
    if (ed.press_lo >= ed_slot_bars(p) * ED_BAR_T) {
        app_warn("NUDGE", "NOT ON: NO BARS THERE");
        return;
    }
    ed.loop_lo = ed.press_lo;
    ed.loop_len = ed.press_len;
    if (ed.loop_lo + ed.loop_len > ed_slot_bars(p) * ED_BAR_T)
        ed.loop_len = (uint16_t)(ed_slot_bars(p) * ED_BAR_T - ed.loop_lo);
    ed.loop_src = (uint8_t)(ed.loop_lo / RC_TPS % PAT_STEPS);
    ed.loop_pat = (int8_t)p;
    ed.queued = -1;
    ed.loop_ph = 0;
    if (at < 0) {                        /* stopped: PLAY starts on it */
        ed.loop_in = 1u;
        set.pattern = (uint8_t)p;
        set_dirty = 1u;
    } else {
        ed.loop_ph = (int16_t)ed_mod((int32_t)rp.t0, ED_BAR_T);
        ed.loop_in = p == set.pattern % NPAT && at >= (int32_t)ed.loop_lo && at < (int32_t)(ed.loop_lo + ed.loop_len);
        if (ed.loop_in)                  /* (in it already: it goes round from here) */
            ed.loop_src = (uint8_t)((ed_step_of((int32_t)rp.t0 + (int32_t)ed.loop_lo, PAT_STEPS) + ed.loop_shift) % PAT_STEPS);
        else {                           /* at LAUNCH's point, or sooner: a short one on the grid of its own length */
            uint32_t q = set.seq_launch == ED_LAUNCH_NOW ? RC_TPS : set.seq_launch == ED_LAUNCH_BEAT ? 4u * RC_TPS : ED_BAR_T;
            if (q > ed.loop_len)
                q = ed.loop_len;
            ed.loop_at = ((uint32_t)(at + (int32_t)rp.t0) / q + 1u) * q;
        }
    }
    pat_apply();
    ed_nudge_say();
}
static int ed_looping(void) { return ed.loop_pat >= 0 && ed.loop_in && !rc.on && !ui.rec; }
static void ed_loop_poll(int32_t now)    /* rc_poll, before the events due: a nudge comes in, goes round */
{
    int32_t t;
    if (ed.loop_pat < 0 || rc.on || ui.rec)
        return;
    if (!ed.loop_in) {
        uint32_t p = (uint32_t)ed.loop_pat, cur = set.pattern % NPAT;
        if (now < (int32_t)ed.loop_at)
            return;
        rc_unmark(cur);
        rp_release();
        if (p != cur) {
            pat_next = -1;
            set.pattern = (uint8_t)p;
            midi_send3(0xC0u, p, 0u, MO_PC);
        }
        rp.t0 = ed.loop_at - ed.loop_lo;
        ed.loop_in = 1u;
        rp_begin(p, p != cur);
        ed_loop_seek(ed.loop_lo);
        pat_apply();
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
        return;
    }
    t = now - (int32_t)rp.t0 - (int32_t)ed.loop_lo;
    if (t >= (int32_t)ed.loop_len) {
        rc_unmark(set.pattern % NPAT);
        rp.t0 += (uint32_t)t / ed.loop_len * ed.loop_len;
        ed_loop_seek(ed.loop_lo);
    }
}
static uint32_t ed_loop_begin(uint32_t base)   /* PLAY (its reset; SONG from bar line base): rp.t0, and the first tick: a
                                          * key held's part or the top */
{
    uint32_t lo = ed.start_bar * ED_BAR_T;   /* (the bar picked on SEQ; a key held wins) */
    ed.loop_shift = 0u;
    ed.start_bar = 0u;
    if (ed.loop_pat >= 0 && !ui.rec) {
        ed.loop_in = ed.loop_pat == (int8_t)(set.pattern % NPAT);
        ed.loop_src = (uint8_t)(ed.loop_lo / RC_TPS % PAT_STEPS);
        ed.loop_at = base + ED_BAR_T;
        ed.loop_ph = 0;
        lo = ed.loop_in ? ed.loop_lo : 0u;
    }
    rp.t0 = base - lo;
    if (ed.loop_pat >= 0)
        pat_apply();
    return lo;
}
/* the key let go: the session plays on from where it is, in order. Its bar lines come back onto the transport's (a part
 * shorter than a bar leaves them between beats): on to the next place in the pattern that is in time, under a bar away */
static void ed_press_end(void)
{
    int nudged = ed.press_long && ed.loop_pat >= 0;
    ed.press_key = -1;
    ed.press_long = 0u;
    if (!nudged)
        return;
    if (rp.run && !ed.loop_in) {         /* (before it came in: nothing moves; 128 bars: launched, as by a tap) */
        if (ed_overview() && !ed.zoom && ed.loop_pat != (int8_t)(set.pattern % NPAT)) {
            ed.queued = ed.loop_pat;
            ed.queue_at = ed.loop_at;
        }
    } else if (rp.run) {
        brk_status_t st;
        uint32_t on;
        brk_status_ctx(ch_engine, &st);
        ed_loop_poll(rc_tick(&st));
        on = ed_mod((int32_t)rp.t0 - ed.loop_ph, ED_BAR_T);
        rp.t0 -= on;
        ed.loop_shift = (uint8_t)((ed.loop_src + PAT_STEPS - ed_step_of((int32_t)rp.t0 + (int32_t)ed.loop_lo, PAT_STEPS)) % PAT_STEPS);
        if (on)
            ed_loop_seek((uint32_t)(rc_tick(&st) - (int32_t)rp.t0));
    }
    ed.loop_pat = -1;
    if (!ed_event_edit())
        ed.hold = 0u;                    /* (the view with the playhead again) */
    pat_apply();
    redraw_bf();
    foot_dirty = 1u;
}
static int ed_loop_nudge(int32_t d)      /* SELECT with a key held: the part before, after; 0 no key held */
{
    int32_t lo, room;
    if (ui.page != PG_SEQ || ed.press_key < 0 || !(ui.keys & 1u << WK[(uint32_t)ed.press_key]))
        return 0;
    if (!ed.press_long)
        ed_loop_on();                    /* (turned before the hold's time: on at once) */
    if (ed.loop_pat < 0)
        return 1;                        /* (no bars there: said) */
    room = (int32_t)(ed_slot_bars((uint32_t)ed.loop_pat) * ED_BAR_T) - (int32_t)ed.loop_len;
    lo = clamp((int32_t)ed.loop_lo + d * (int32_t)ed.loop_len, 0, room > 0 ? room : 0);
    d = lo - (int32_t)ed.loop_lo;
    ed.loop_lo = (uint16_t)lo;
    ed.loop_src = (uint8_t)ed_mod((int32_t)ed.loop_src + d / (int32_t)RC_TPS, PAT_STEPS);
    if (rp.run && ed.loop_in && d) {     /* (in step: the same place in the part) */
        rp.t0 -= (uint32_t)d;
        ed_loop_seek((uint32_t)ed_play_at());
    }
    pat_apply();
    ed_nudge_say();
    return 1;
}

static void ed_overview_window(uint32_t *first, uint32_t *count)
{
    uint32_t anchor = ed.session_bar;
    *count = 128u >> ed.zoom;           /* 128, 64, 32, then eight 16-bar pages */
    *first = (anchor / *count) * *count; /* page-aligned: all eight 16-bar windows are reachable */
}
static void ed_hear(const rc_ev_t *e)    /* stopped: the hit picked or put in sounds (never recorded) */
{
    uint32_t op = e->op & (uint8_t)~RC_FRESH;
    if (op == RC_SHOT_DN && !playing_now()) {
        brk_ly_hit_ctx(ch_engine, e->a & 15u, 1);
        brk_ly_hit_ctx(ch_engine, e->a & 15u, 0);
    }
#if CH_BASS_SESSION
    if (op == RC_BASS_DN && !playing_now()) {   /* (a short note: its release rings) */
        bass_command_note((uint8_t)(e->a & 127u), 110u);
        bass_command_note(0u, 0u);
        return;
    }
#endif
    if (op != RC_KEY_DN || playing_now())
        return;
    brk_key_vel_ctx(ch_engine, (int)(e->a & 15u), 1, ed_vel(e));
    brk_key_ctx(ch_engine, (int)(e->a & 15u), 0);
}
static int ed_snd_put(uint32_t p, uint32_t t, uint32_t len)   /* ed.sound at tick t: a shot len ticks, a loop its bars, to
                                          * the pattern's end or the next of it at the most */
{
    uint32_t i, s = ed.sound;
    if (s >= BRK_LY_LOOPS)
        return ed_add(p, RC_SHOT_DN, s - BRK_LY_LOOPS, t, len);
    len = (mq.lset[s].wbars ? mq.lset[s].wbars : lyL[s].bars) * ED_BAR_T;
    for (i = 0; i < pats.p[p].n; i++)
        if (ed_is_loop(ed_at(p, i)) && (ed_at(p, i)->a & 7u) == (s | 4u) && ed_at(p, i)->t > t && ed_at(p, i)->t - t < len)
            len = ed_at(p, i)->t - t;
    return ed_add(p, RC_LOOP, s | 4u | RC_PLACED, t, len);
}
static int ed_hit_add(void)              /* the slice (SHOTS / LOOPS: the sound) used last into the place's part of the
                                          * view: 0 no room */
{
    uint32_t a, b;
    int r;
    ed_cell(ed_place(), &a, &b);
    b = b - a < RC_TPS ? b - a : RC_TPS;
    if (ed.focus == EF_LAYER && !ed_snd_ok()) {
        app_warn("NOT ADDED", "PACK HAS NO SOUNDS");
        return 0;
    }
#if CH_BASS_SESSION
    if (ed.focus == EF_BASS)             /* (the note used last, a 16th long, on the grid: as EDIT's keys) */
        r = ed_add(ed.pat, RC_BASS_DN, ed.bnote & 127u, a, b);
    else
#endif
    r = ed.focus == EF_LAYER ? ed_snd_put(ed.pat, a, b) : ed_add(ed.pat, RC_KEY_DN, ed.slice, a, b);
    if (r < 0) {
        app_warn("SEQ", "RECORDING FULL");
        return 0;
    }
    ed_on(r);
    ed_hear(ed_at(ed.pat, (uint32_t)r));
    set_dirty = 1u;
    return 1;
}
/* A white key is a 16th of what the view shows, its column on the screen: 128 bars, the sixteen patterns (stopped: picked;
 * playing: launched); 64, 32, 16 bars, 4, 2, 1 bars each; in a pattern, its beats, 16ths and finer. Held, it nudges
 * (ed_loop_on): so in SEL EDIT a key edits when it is let go.
 * SEL NAV: it picks the place. SEL EDIT: an empty place gets a slice (the one used last), a filled one is picked,
 * pressed again its slice goes; SEL + the key only picks. */
static void ed_key_place(uint32_t i, int sel);
static void ed_press(uint32_t i, uint32_t lo, uint32_t len, int tap)
{
    ed.press_key = (int8_t)i;
    ed.press_pat = (int8_t)ed.pat;
    ed.press_lo = (uint16_t)lo;
    ed.press_len = (uint16_t)len;
    ed.press_at = plat_ms();
    ed.press_long = 0u;
    ed.press_tap = (uint8_t)tap;
}
static void ed_key(uint32_t i, int down, int sel)
{
    uint32_t a, b;
    if (!down) {
        if (ed.press_key == (int8_t)i) {
            int tap = ed.press_tap && !ed.press_long;
            ed_press_end();
            if (tap)
                ed_key_place(i, 0);
        }
        return;
    }
    if (ed.press_key >= 0)
        ed_press_end();                  /* (another key: its part now) */
    if (ed_overview()) {
        ed_overview_window(&a, &b);
        a += i * b / 16u;
        ed.recit = 0u;
        if (sel) {
            ed_chain_toggle(a / RC_BARS_MAX);
            return;
        }
        ed.pat = (uint8_t)(a / RC_BARS_MAX);
        ed_goto(a % RC_BARS_MAX * ED_BAR_T);
        ed.hold = 1u;
        ed.ev = -1;
        ed.placed = ed.zoom != 0u;
        {
            static const uint8_t BARS[ED_LOOP_N] = {1u, 2u, 4u, RC_BARS_MAX};
            uint32_t n = ed.zoom ? b / 16u : BARS[set.seq_hold % ED_LOOP_N];
            if (!ed.zoom && pats.p[i].bars && n > pat_bars(i))
                n = pat_bars(i);         /* (the pattern: what is recorded, not the blank after it) */
            ed_press(i, ed.bar * ED_BAR_T, n * ED_BAR_T, 0);
        }
        if (ed.zoom) {
            ed_say();
            return;
        }
        if (!rp.run) {
            ed.queued = -1;
            set.pattern = (uint8_t)i;
            pat_apply();
            set_dirty = 1u;
            midi_send3(0xC0u, i, 0u, MO_PC);
            app_say("PATTERN", "SELECTED");
        } else if (i != set.pattern % NPAT)
            ed_queue_pattern(i);
        redraw_bf();
        return;
    }
    if (!sel) {                          /* (a nudge is whole 16ths, one at the least) */
        ed_key_cell(i, &a, &b);
        ed_press(i, a / RC_TPS * RC_TPS, b - a < RC_TPS ? RC_TPS : (b - a) / RC_TPS * RC_TPS, ed_event_edit());
        if (ed.press_tap)
            return;
    }
    ed_key_place(i, sel);
}
static void ed_key_place(uint32_t i, int sel)   /* a key's place in a pattern: picked, a slice put in or taken out */
{
    uint32_t a, b;
    int was;
    char t[24], n[32];
    ed_key_cell(i, &a, &b);
    was = ed_ev_ok() && ed_at(ed.pat, (uint32_t)ed.ev)->t >= a && ed_at(ed.pat, (uint32_t)ed.ev)->t < b;
    n[0] = 0;
    if (was)
        ed_name(ed.pat, n, ed_at(ed.pat, (uint32_t)ed.ev));
    ed.hold = ed.placed = 1u;
    ed_goto(a);
    redraw_bf();
    foot_dirty = 1u;
    if (was && !sel) {                   /* the one picked, again: away (the same key puts its slice back) */
        ed_drop(ed.pat, (uint32_t)ed.ev);
        ed.ev = -1;
        set_dirty = 1u;
        app_say(n, "DELETED");
        return;
    }
    if (!was)
        ed.ev = (int16_t)ed_first_in(ed.pat, a, b);
    if (ed.ev < 0 && !sel && ed_event_edit() && (ed.focus == EF_SLICES || ed.focus == EF_LAYER
#if CH_BASS_SESSION
                                                 || ed.focus == EF_BASS
#endif
                                                 )) {
        if (ed_hit_add()) {
            ed_name(ed.pat, n, ed_at(ed.pat, (uint32_t)ed.ev));
            app_say(n, "ADDED");
        }
        return;
    }
    if (ed.ev >= 0) {
        const rc_ev_t *e = ed_at(ed.pat, (uint32_t)ed.ev);
        ed_name(ed.pat, n, e);
        if ((e->op & (uint8_t)~RC_FRESH) == RC_KEY_DN)
            ed.slice = (uint8_t)(e->a & 15u);
        if (ed_lane(e) == EF_LAYER)
            ed.sound = (uint8_t)ed_snd(e);
#if CH_BASS_SESSION
        if ((e->op & (uint8_t)~RC_FRESH) == RC_BASS_DN)
            ed.bnote = (uint8_t)(e->a & 127u);
#endif
        ed_hear(e);
    } else
        text_cat(n, "EMPTY");
    t[0] = 0;
    text_cat(t, "BAR ");
    int_text((int32_t)ed.bar + 1, t + 4);
    text_cat(t, " 16TH ");
    int_text((int32_t)ed.step + 1, t + text_len(t));
    app_say(n, t);
}

/* --- the knobs --- */
static const char *const ED_TOOL_S[4] = {"COPY", "CLR TRACK", "CLR PAT", "CLR SESSION"};
static const char *const ED_TOOL_P[5] = {"DOUBLE", "CLR TRACK", "CLR PAT", "BAKE QUANT", "COPY"};
/* the REC item (docs/PRD_TAKE_EDITOR.md 5.1): K1 SOURCE, K2 MODE, K3 LANES, K4 COUNT-IN */
static const char *const ED_REC_K[4] = {"SOURCE", "MODE", "LANES", "COUNT-IN"};
static const char *const ED_SRC[RS_N] = {"BOTH", "PANEL", "MIDI"}, *const ED_MODE[RM_N] = {"NEW", "MERGE", "REPLACE"};
static const char *const ED_COUNT[3] = {"OFF", "1 BAR", "2 BARS"};
static void ed_rec_value(int i, char *t)
{
    if (i == 0)
        text_cat(t, ED_SRC[set.rec_src % RS_N]);
    else if (i == 1)
        text_cat(t, ED_MODE[set.rec_mode % RM_N]);
    else if (i == 2) {
        if (set.rec_lanes == RL_ALL)
            text_cat(t, "ALL");
        else if (set.rec_lanes == RL_FOCUS)
            text_cat(t, "FOCUS");
        else if (set.rec_lanes == RL_FOCUS + RL_HITS)
            text_cat(t, "SLICES");
        else if (set.rec_lanes == RL_FOCUS + RL_PADS)
            text_cat(t, "FX PADS");
#if CH_BASS_SESSION
        else if (set.rec_lanes == RL_FOCUS + RL_BASS)
            text_cat(t, "BASS");
#endif
        else
            text_cat(t, set.rec_lanes == RL_FOCUS + RL_LAYER ? "AUTOMATION" : "SHOT/LOOP");
    }
    else
        text_cat(t, ED_COUNT[set.rec_count % 3u]);
}
static void ed_rec_turn(int i, int32_t d)
{
    char t[48];
    if (i == 0)
        set.rec_src = (uint8_t)clamp((int32_t)set.rec_src + d, 0, RS_N - 1);
    else if (i == 1)
        set.rec_mode = (uint8_t)clamp((int32_t)set.rec_mode + d, 0, RM_N - 1);
    else if (i == 2)                     /* ALL, FOCUS, SLICES, FX PADS, AUTOMATION, SHOT/LOOP (, BASS) */
#if CH_BASS_SESSION
        set.rec_lanes = (uint8_t)clamp((int32_t)set.rec_lanes + d, 0, (int32_t)(RL_FOCUS + RL_BASS));
#else
        set.rec_lanes = (uint8_t)clamp((int32_t)set.rec_lanes + d, 0, (int32_t)(RL_FOCUS + RL_MOVES));
#endif
    else
        set.rec_count = (uint8_t)clamp((int32_t)set.rec_count + d, 0, 2);
    set_dirty = 1u;
    t[0] = 0;
    ed_rec_value(i, t);
    app_say(ED_REC_K[i & 3], t);
    redraw_bf();
}
static const char *ed_knob(uint32_t i)   /* the knob's name */
{
    int sel = !!(ui.btn & 1u << B_SEL);
    if (ed.road > 1u)                    /* CHOPPERS: K1, K2 player 1, K3, K4 player 2 */
        return (const char *const[]) {"P1 STEER", "P1 GAS", "P2 STEER", "P2 GAS"}[i & 3u];
    if (ed.lvl == ED_SESSION && ed.recit)
        return ED_REC_K[i & 3u];
    if (ed_event_edit()) {
        if (!ed_ev_ok()) {
#if CH_BASS_SESSION
            if (ed.focus == EF_BASS)
                return i ? "" : "NOTE";
#endif
            return i ? "" : ed.focus == EF_LAYER ? "SOUND" : "ADD HIT";
        }
        {
            const rc_ev_t *e = ed_at(ed.pat, (uint32_t)ed.ev);
            uint32_t l = ed_lane(e);
            uint32_t op = e->op & (uint8_t)~RC_FRESH;
            static const char *const KE[EF_N][4] = { {"", "", "", ""}, {"PAD", "NUDGE", "LENGTH", ""},
                                                     {"SLICE", "NUDGE", "LENGTH", ""},
                                                     {"SOUND", "NUDGE", "LENGTH", ""},
                                                     {"PARAM", "NUDGE", "LENGTH", ""},
#if CH_BASS_SESSION
                                                     {"NOTE", "NUDGE", "LENGTH", ""},
#endif
            };
            if (i == 2u && !ed_held(op) && ed_up(ed.pat, (uint32_t)ed.ev) < 0)
                return "";
            if (!i && op == RC_CHROM_DN)
                return "NOTE";
            if (i == 3u) {
                if (sel)
                    return "DEL/COPY";
                if (l == EF_SLICES && op == RC_KEY_DN)
                    return "VELOCITY";
                if (l == EF_AUTO && op >= RC_SET8 && op < RC_SET32)
                    return "VALUE";
                if (l == EF_LAYER
#if CH_BASS_SESSION
                    || l == EF_BASS
#endif
                    )
                    return "DEL/COPY";
                return "";
            }
            return KE[l][i & 3u];
        }
    }
    if (ed.lvl == ED_SESSION)
        return sel ? (i == 2u ? "TOOLS" : i == 3u ? "RUN" : "") :
               (const char *const[]) {"LAUNCH", "ROUTE", "HOLD", "FX"}[i & 3u];   /* (HOLD: what a held pattern key
                                          * loops, 20 Dec 2026; it was LOOP) */
    if (ed.lvl == ED_PATTERN)
        return (const char *const[]) {"BARS", "NEXT", "QUANT", "TOOLS"}[i & 3u];
    return i == 0u ? "SHIFT" : i == 2u ? "CLEAR/COPY" : "";   /* (BAR: an event is above) */
}
static void ed_value(int i, char *t)     /* the knob's value */
{
    const pat_t *q = &pats.p[ed.pat];
    t[0] = 0;
    if (ed.road > 1u)                    /* (CHOPPERS: they steer) */
        return;
    if (ed.lvl == ED_SESSION && ed.recit) {
        ed_rec_value(i, t);
        return;
    }
    if (ed.lvl == ED_SESSION && !ed_event_edit()) {
        static const char *const LAUNCH[ED_LAUNCH_N] = {"NOW", "BEAT", "BAR"};
        static const char *const ROUTE[ED_ROUTE_N] = {"ORDER", "LINKS", "CHAIN"};
        static const char *const LOOP[ED_LOOP_N] = {"1 BAR", "2 BARS", "4 BARS", "PATTERN"};
        if (ui.btn & 1u << B_SEL) {
            if (i >= 2)
                text_cat(t, ED_TOOL_S[ed.tool % 4u]);
        } else if (i == 0u)
            text_cat(t, LAUNCH[set.seq_launch % ED_LAUNCH_N]);
        else if (i == 1u)
            text_cat(t, ROUTE[set.seq_route % ED_ROUTE_N]);
        else if (i == 2u)
            text_cat(t, LOOP[set.seq_hold % ED_LOOP_N]);
        else if (i == 3u) {
            int_text(ed.fx_amount, t);
            text_cat(t, "%");
        }
        return;
    }
    if (ed.lvl == ED_PATTERN && !ed_event_edit()) {
        if (i == 0) {
            if (!q->bars)
                text_cat(t, "NONE");
            else {
                int_text(q->bars, t);
                text_cat(t, q->bars == 1u ? " BAR" : " BARS");
            }
        } else if (i == 1) {
            if (q->next >= NPAT)
                text_cat(t, "ITSELF");
            else {
                t[0] = 'P';
                int_text((int32_t)q->next + 1, t + 1);
            }
        } else if (i == 2) {
            int_text(q->quant, t);
            text_cat(t, "%");
        } else
            text_cat(t, ED_TOOL_P[ed.tool % 5u]);
        return;
    }
    if (ed.lvl == ED_BAR && !ed_event_edit()) {   /* (what a detent does, not "L R") */
        if (i == 0)
            text_cat(t, "1/12 16TH");
        else if (i == 2)
            text_cat(t, ui.btn & 1u << B_SEL ? "DEL / COPY" : "WITH SEL");
        return;
    }
    if (!ed_ev_ok()) {
        if (i)
            return;
        if (ed.focus == EF_LAYER)
            text_cat(t, ed_snd_ok() ? ed_snd_label(ed.sound) : "NONE");
#if CH_BASS_SESSION
        else if (ed.focus == EF_BASS)
            note_text(ed.bnote, t);
#endif
        else {
#if !CH_SEQ_MAP
            text_cat(t, "SLICE ");       /* (with its role there is no room, and K1 says ADD HIT) */
#endif
            ed_slice_name(ed.slice, t);
        }
        return;
    }
    {
        const rc_ev_t *e = ed_at(ed.pat, (uint32_t)ed.ev);
        uint32_t op = e->op & (uint8_t)~RC_FRESH;
        int u = ed_up(ed.pat, (uint32_t)ed.ev);
        if (i == 0) {
            if (op == RC_PAD_DN)
                text_cat(t, e->a < BRK_NPADS ? PAD_NAME[e->a] : "?");
            else if (op == RC_KEY_DN)
                ed_slice_name(e->a & 15u, t);
            else if (op == RC_PFX) {
                t[0] = 'K';
                int_text((int32_t)(e->a & 15u) + 1, t + 1);
            } else if (op == RC_CHROM_DN)
                int_text((int32_t)(e->a >> 4) + 1, t);
#if CH_BASS_SESSION
            else if (op == RC_BASS_DN)
                note_text((int32_t)(e->a & 127u), t);
#endif
            else if (ed_lane(e) == EF_LAYER)
                text_cat(t, ed_snd_label(ed_snd(e)));
            else
                ed_name(ed.pat, t, e);
        } else if (i == 1) {             /* how far off its 16th (a 16th is 100 %) */
            int32_t x = ((int32_t)e->t - (int32_t)((e->t + RC_TPS / 2u) / RC_TPS * RC_TPS)) * 100 / (int32_t)RC_TPS;
            if (x > 0)
                text_cat(t, "+");
            int_text(x, t + text_len(t));
            text_cat(t, "%");
        } else if (i == 2 && u >= 0 && op == RC_LOOP) {   /* (a loop: in beats) */
            int_text(((int32_t)ed_at(ed.pat, (uint32_t)u)->t - (int32_t)e->t + 2 * (int32_t)RC_TPS) / (4 * (int32_t)RC_TPS), t);
            text_cat(t, " BEATS");
        } else if (i == 2 && u >= 0) {   /* held: in 16ths */
            tenths_text(((int32_t)ed_at(ed.pat, (uint32_t)u)->t - (int32_t)e->t) * 10 / (int32_t)RC_TPS, t);
            text_cat(t, " 16TH");
        } else if (i == 3 && op == RC_KEY_DN) {   /* VELOCITY: 1..16 (SEL: away, copied) */
            int_text((int32_t)ed_vel(e), t);
            text_cat(t, "/16");
        } else if (i == 3 && ed_lane(e) == EF_AUTO) {
            ed_name(ed.pat, t, e);
        } else if (i == 3)
            text_cat(t, "SEL: L R");
    }
}
/* --- clearing (TE-15): asked first, in red, the part and the count on the screen; the same control again does it, SEL
 * let go keeps everything. SEL + LFO: the view, the track in focus; SEL + K4's CLR tools and BAR's SEL + K3: theirs --- */
enum { EQ_NONE, EQ_VIEW, EQ_TRACK, EQ_PAT, EQ_ALL };
#define ED_SLOT_T (RC_BARS_MAX * ED_BAR_T)   /* a pattern's eight bars of the session's 128 */
#define ED_TAB (sizeof(pat_t) / sizeof(rc_ev_t))   /* a pattern's entry in the table, in slots */
#define ED_AGAIN_MS 250u                 /* sooner than this it is the same press (or a knob's spin), not a yes */
static const char *const ED_AGAIN[3] = {"LFO AGAIN", "K3 AGAIN", "K4 AGAIN"};
static int ed_recording(void)            /* a recording is on: nothing is edited, and it says so */
{
    if (rc.on)
        app_warn("SEQ", "RECORDING: EDIT AFTER");
    return rc.on;
}
static int ed_asked(uint32_t p, const rc_ev_t *e)   /* goes with the clear asked (an up of the view: with its down) */
{
    uint32_t t = p * ED_SLOT_T + e->t;
    if (t < ed.ask.lo || t >= ed.ask.hi)
        return 0;
    return ed.ask.kind >= EQ_PAT || (ed_shown(p, e) && (ed.ask.kind == EQ_TRACK || (!ed_tail(p, e) && e->t < pat_ticks(p))));
}
static void rc_flip(uint32_t a, uint32_t b)   /* the slots [a, b) the other way round */
{
    while (a + 1u < b) {
        rc_ev_t e = rc_ev[a];
        rc_ev[a++] = rc_ev[--b];
        rc_ev[b] = e;
    }
}
static void rc_turn(uint32_t a, uint32_t b, uint32_t c)   /* [a, b) and [b, c) change places */
{
    rc_flip(a, b);
    rc_flip(b, c);
    rc_flip(a, c);
}
static uint32_t ed_part(uint32_t a, uint32_t n)   /* of the n slots from a on, those marked (RC_FRESH, a bit no op uses) to
                                          * the end, both kinds in their order, without a copy -> how many */
{
    uint32_t h = n / 2u, l, r;
    if (n < 2u)
        return n && rc_ev[a].op & RC_FRESH;
    l = ed_part(a, h);
    a += h;
    r = ed_part(a, n - h);
    rc_turn(a - l, a, a + n - h - r);
    return l + r;
}
static int ed_asking(void) { return ed.ask.kind || ed.done; }   /* a clear on the screen, asked or done */
static void ed_freeze(void)              /* the view stays what it is while it is asked about, the playhead or not */
{
    uint32_t span;
    if (ed_asking())
        return;
    if (!ed_overview() && ed_follows(ed.pat))
        ed_goto(ed_view(&span));
    ed.ask_hold = ed.hold;
    ed.hold = 1u;
}
static void ed_ask_off(void)
{
    if (ed.ask.kind)
        app_say("CLEAR", "KEPT");
    ed.hold = ed.ask_hold;
    ed.ask.kind = ed.done = 0u;
    ui.redraw |= RG_ALL;
}
static uint32_t ed_ask_tab(void)         /* the patterns whose length, links and drums go too (CLR PAT, CLR SESSION) */
{
    return ed.ask.kind >= EQ_PAT ? (ed.ask.hi - ed.ask.lo) / ED_SLOT_T : 0u;
}
static int ed_undoable(void) { return pats.nev + ed_ask_tab() * ED_TAB <= RC_SLOTS; }   /* (their entries need room too) */
static uint32_t ed_bin_crc(void)         /* of what SEL + SAVE needs unchanged: the slots waiting (to redo: the events) */
{
    uint32_t redo = rc_bin.on == 2u;
    return crc32_of((const uint8_t *)&rc_ev[redo ? 0u : RC_SLOTS - rc_bin.total], (redo ? pats.nev : rc_bin.total) * 4u);
}
static void ed_done(uint32_t how)        /* cleared (1), back (2): on the screen until SEL is let go */
{
    if (rc_bin.on)
        rc_bin.on = (uint8_t)how;
    rc_bin.crc = ed_bin_crc();
    ed.ask.kind = 0u;
    ed.done = (uint8_t)how;
    ed.ev = -1;
    rc_dirty = set_dirty = 1u;
    pat_apply();
    say_int(how == 1u ? "CLEARED" : "BACK", rc_bin.a.n, "");
    ui.redraw |= RG_ALL;
}
static void ed_wipe(void)                /* the clear asked, done: its events into rc_bin */
{
    uint32_t p, i, k, w, nev = pats.nev, total = 0u;
    uint32_t p0 = ed.ask.lo / ED_SLOT_T, tab = ed_ask_tab();
    rc_bin.on = (uint8_t)ed_undoable();
    if (rp.on && set.pattern % NPAT - p0 < tab)
        rp_give_back();
    for (p = 0; p < NPAT; p++) {
        pat_t *q = &pats.p[p];
        uint32_t h = ed_live(p) ? rp.i : 0u;
        rc_unmark(p);                    /* (an overdub's marks: what goes is marked now) */
        for (i = 0; i < q->n; i += k) {
            rc_ev_t *e = ed_at(p, i);
            int u;
            k = rc_len(e);
            if (!ed_asked(p, e))
                continue;
            u = ed_up(p, i);
            if (u >= 0) {
                if ((uint32_t)u >= h && i < h)
                    rp_fire(ed_at(p, (uint32_t)u));   /* (sounding now: let go, its up won't come) */
                ed_at(p, (uint32_t)u)->op |= RC_FRESH;
            }
            for (w = 0; w < k; w++)
                e[w].op |= RC_FRESH;
        }
        k = ed_part(q->first, h);        /* (the playback's next event stays the one it was) */
        w = q->first + h;
        i = ed_part(w, q->n - h);
        if (h)
            rp.i = (uint16_t)(h - k);
        rc_turn(w - k, w, w + q->n - h - i);
        k += i;
        rc_bin.n[p] = (uint16_t)k;
        if (!k)
            continue;
        w = q->first + q->n - k;         /* to the end of them all, after the earlier patterns' */
        rc_turn(w, w + k, nev);
        for (i = 0; i < NPAT; i++)
            if (i != p && pats.p[i].first > w)
                pats.p[i].first = pats.p[i].n ? (uint16_t)(pats.p[i].first - k) : 0u;
        q->n = (uint16_t)(q->n - k);
        if (!q->n)
            q->first = 0u;
        total += k;
    }
    pats.nev -= total;
    rc_bin.a = ed.ask;
    rc_bin.total = (uint16_t)(total + tab * ED_TAB);
    rc_bin.tab0 = (uint8_t)p0;
    rc_bin.tab = (uint8_t)tab;
    w = RC_SLOTS - rc_bin.total;
    if (rc_bin.on)
        for (i = total; i-- > 0u;) {
            rc_ev[w + i] = rc_ev[pats.nev + i];
            rc_ev[w + i].op &= (uint8_t)~RC_FRESH;
        }
    for (i = 0; i < tab; i++) {          /* CLR PAT, CLR SESSION: the lengths, links and drums too */
        pat_t *q = &pats.p[p0 + i];
        if (rc_bin.on)
            *((pat_t *)&rc_ev[w + total] + i) = *q;
        pat_blank(q);
    }
    ed_done(1u);
}
static int ed_undo(void)                 /* SEL + SAVE on SEQ: what was cleared back, again: away; 0 nothing of SEQ's */
{
    uint32_t p, i, k, w = RC_SLOTS - rc_bin.total;
    if (!rc_bin.on)
        return 0;
    if (ed_recording())
        return 1;
    if ((rc_bin.on == 1u && pats.nev > w) || ed_bin_crc() != rc_bin.crc) {
        rc_bin.on = 0u;
        app_warn("UNDO", "EDITED SINCE");
        return 1;
    }
    ed_freeze();
    if (rc_bin.on == 2u) {
        uint8_t focus = ed.focus;
        ed.ask = rc_bin.a;
        ed.focus = rc_bin.a.track;
        ed_wipe();
        ed.focus = focus;
        return 1;
    }
    for (i = 0; i < rc_bin.tab; i++) {   /* (the entries, but where their events are) */
        pat_t *q = &pats.p[rc_bin.tab0 + i], x = *((pat_t *)&rc_ev[RC_SLOTS - rc_bin.tab * ED_TAB] + i);
        x.first = q->first;
        x.n = q->n;
        *q = x;
    }
    for (p = 0; p < NPAT; p++) {
        uint32_t end = w + rc_bin.n[p];
        for (i = 0u; w < end;) {
            rc_ev_t e = rc_ev[w];
            int late;
            while (i < pats.p[p].n && ed_at(p, i)->t < e.t + !ed_is_up(&e))   /* (after what is on its tick; an up before) */
                i += rc_len(ed_at(p, i));
            late = ed_live(p) && i == rp.i && (int32_t)e.t < ed_play_at();   /* (its time is past: not played now) */
            for (k = rc_len(&e); k--; w++)
                (void)ed_ins(p, i++, rc_ev[w]);
            if (late)
                rp.i = (uint16_t)i;
        }
    }
    ed_done(2u);
    return 1;
}
static void ed_ask(uint32_t kind, uint32_t lo, uint32_t hi, uint32_t by)   /* a clear: asked, or (the same again) done */
{
    uint32_t p, i, was = ed.ask_at;
    char t[24];
    if (ed_recording())
        return;
    ed.ask_at = plat_ms();
    if (ed.ask.kind == kind && ed.ask_by == by && ed.ask.lo == lo && ed.ask.hi == hi) {
        if (ed.ask_at - was >= ED_AGAIN_MS)
            ed_wipe();
        return;
    }
    ed_freeze();
    ed.done = 0u;
    ed.ask_by = (uint8_t)by;
    ed.ask = (ed_ask_t){lo, hi, 0u, (uint8_t)kind, ed.focus};
    for (p = 0; p < NPAT; p++)
        for (i = 0; i < pats.p[p].n; i += rc_len(ed_at(p, i)))
            ed.ask.n += ed_asked(p, ed_at(p, i)) && !ed_tail(p, ed_at(p, i)) && !ed_state(p, ed_at(p, i));
    if (!ed.ask.n && kind < EQ_PAT) {
        ed_ask_off();
        app_say("CLEAR", "NOTHING HERE");
        return;
    }
    t[0] = 0;
    text_cat(t, "CLEAR ");
    int_text(ed.ask.n, t + 6);
    text_cat(t, "?");
    app_warn(t, ED_AGAIN[by]);
    ui.redraw |= RG_ALL;
}
static void ed_clear_view(void)          /* SEL + LFO: everything the view shows of the track in focus */
{
    uint32_t lo, n;
    if (ed.road || (ed.lvl == ED_SESSION && ed.recit)) {
        app_warn("CLEAR", "IN THE SESSION VIEW");
        return;
    }
    if (ed_overview()) {
        ed_overview_window(&lo, &n);
        lo *= ED_BAR_T;
        n *= ED_BAR_T;
    } else
        lo = ed.pat * ED_SLOT_T + ed_view(&n);
    ed_ask(EQ_VIEW, lo, lo + n, 0u);
}
static void ed_ask_num(char *t, const char *what, uint32_t unit, uint32_t of)   /* "P1-16", " BAR 3-4", " 16TH 5" */
{
    uint32_t a = ed.ask.lo % of / unit, b = (ed.ask.hi - 1u) % of / unit;
    if (ed.ask.hi - ed.ask.lo >= of)
        return;
    text_cat(t, what);
    int_text((int32_t)a + 1, t + text_len(t));
    if (b > a) {
        text_cat(t, "-");
        int_text((int32_t)b + 1, t + text_len(t));
    }
}
static void ed_draw_ask(void)            /* the foot while a clear is asked, and what it did */
{
    char t[48];
    int super = ed_superzoom(), ask = ed.ask.kind;
    uint32_t n = ed.ask.n;
    uint16_t ink = ask ? C_BLACK : C_HI;
    cv_begin(240, super ? 28u : 48u, ask ? th_warn : C_BLOCK);
    t[0] = 0;
    if (ask)
        text_cat(t, "CLEAR ");
    if (!ask)
        n = rc_bin.a.n;
    int_text((int32_t)n, t + text_len(t));
    text_cat(t, n == 1u ? " EVENT" : " EVENTS");
    text_cat(t, ask ? "?" : ed.done > 1u ? " BACK" : " CLEARED");
    cv_text(6, super ? 0 : 1, super ? &FONT_T : &FONT_B, t, ink);
    if (ask && !super) {
        t[0] = 0;
        ed_ask_num(t, "P", ED_SLOT_T, ~0u);
        ed_ask_num(t, " BAR ", ED_BAR_T, ED_SLOT_T);
        ed_ask_num(t, " 16TH ", RC_TPS, ED_BAR_T);
        text_cat(t, " / ");
        text_cat(t, ask >= EQ_PAT ? "EVERYTHING" : ED_LANE[ed.focus]);
        if (!ed_undoable())
            text_cat(t, " / NO UNDO");
        cv_text(6, 20, &FONT_T, t, ink);
    }
    t[0] = 0;
    if (ask)
        text_cat(t, ED_AGAIN[ed.ask_by]);
    text_cat(t, ask ? ": CLEAR   LET GO: KEEP" : !rc_bin.on ? "NO UNDO" : ed.done > 1u ? "SAVE AGAIN: REDO" : "SAVE: UNDO");
    cv_text(6, super ? 14 : 34, &FONT_XS, t, ink);
    cv_blit(0, super ? 212u : 192u);
}
static void ed_red(int32_t x, int32_t x1, int32_t lo, int32_t hi, int32_t y, int32_t h)   /* a clear's part of the
                                          * picture, what of x .. x1 is in lo .. hi */
{
    x = clamp(x, lo, hi);
    x1 = clamp(x1, lo, hi);
    cv_rect(x, y, x1 - x, h, rgb_mix(th_warn, C_BLACK, 176u));
    cv_frame(x, y, x1 - x, h, th_warn);
}
static void ed_tool(void)                /* SEL + K4 on SESSION or PATTERN: the tool picked, done */
{
    uint32_t p = ed.pat, i, k, n;
    pat_t *q = &pats.p[p];
    const char *tl = ed.lvl == ED_SESSION ? ED_TOOL_S[ed.tool % 4u] : ED_TOOL_P[ed.tool % 5u];
    if (tl[0] == 'C' && tl[1] == 'L') {  /* CLR TRACK, PAT, SESSION (1..3 on both levels): asked first, in red */
        int all = ed.tool == 3u;
        i = all ? 0u : p * ED_SLOT_T;
        ed_ask(EQ_VIEW + ed.tool, i, all ? NPAT * ED_SLOT_T : i + ED_SLOT_T, 2u);
        return;
    } else if (tl[0] == 'C') {           /* COPY: into the next empty pattern, chained after this one */
        uint32_t e = NPAT;
        for (k = 1u; k < NPAT && e >= NPAT; k++)
            if (!pats.p[(p + k) % NPAT].bars && !pats.p[(p + k) % NPAT].n)
                e = (p + k) % NPAT;
        if (!q->bars || e >= NPAT || pats.nev + q->n > RC_SLOTS) {
            app_warn("COPY", !q->bars ? "NOTHING RECORDED" : e >= NPAT ? "NO EMPTY PATTERN" : "RECORDING FULL");
            return;
        }
        rc_bin_drop(e);
        pats.p[e] = *q;                  /* (its table entry, then its events appended) */
        pats.p[e].first = (uint16_t)pats.nev;
        pats.p[e].next = q->next >= NPAT ? (uint8_t)p : q->next;
        n = q->n;
        for (i = 0; i < n; i++)
            rc_ev[pats.nev + i] = rc_ev[q->first + i];
        pats.nev += n;
        q->next = (uint8_t)e;
        rc_dirty = 1u;
        say_int("COPIED TO P", (int32_t)e + 1, "");
        redraw_bf();
        set_dirty = 1u;
        return;
    } else if (tl[0] == 'D') {           /* DOUBLE: the bars again after themselves */
        uint32_t span = pat_ticks(p), n0 = q->n;
        if (!q->bars || q->bars * 2u > RC_BARS_MAX || pats.nev + n0 > RC_SLOTS) {
            app_warn("DOUBLE", !q->bars ? "NOTHING RECORDED" : q->bars * 2u > RC_BARS_MAX ? "8 BARS AT MOST"
                                                                                           : "RECORDING FULL");
            return;
        }
        q->bars = (uint8_t)(q->bars * 2u);
        for (i = 0; i < n0; i += k) {    /* each event (an up too, a setting with its slots), span later, at the end */
            rc_ev_t s[3];
            k = rc_len(ed_at(p, i));
            if (ed_state(p, ed_at(p, i)))
                continue;
            for (n = 0; n < k; n++)
                s[n] = *ed_at(p, i + n);
            s[0].t = (uint16_t)(s[0].t + span);
            for (n = 0; n < k; n++)
                (void)ed_ins(p, q->n, s[n]);
        }
    } else {                             /* BAKE QUANT: the QUANT's times written in, QUANT back to 0 */
        int16_t dq[16 + NPFX + 16];
        for (i = 0; i < sizeof dq / sizeof dq[0]; i++)
            dq[i] = 0;
        for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
            rc_ev_t *e = ed_at(p, i);
            int s = e->op < RC_NOPS ? rc_hit_slot(e->op, e->a) : -1;
            if (s < 0)
                continue;
            if (ed_held(e->op)) {
                int32_t g = ((int32_t)e->t + (int32_t)RC_TPS / 2) / (int32_t)RC_TPS * (int32_t)RC_TPS;
                dq[s] = (int16_t)((g - (int32_t)e->t) * q->quant / 100);
            }
            e->t = (uint16_t)clamp((int32_t)e->t + dq[s], 0, ed_lim(p));
        }
        q->quant = 0u;
        ed_sort(p);
    }
    rc_dirty = 1u;
    set_dirty = 1u;
    app_say(tl, "DONE");
    redraw_bf();
}
static void ed_bar_tool(int32_t d)       /* SEL + K3 on BAR: left clears the bar (the lane in focus; asked first), right
                                          * copies it to the next */
{
    uint32_t p = ed.pat, i, b0 = (uint32_t)ed.bar * ED_BAR_T;
    if (d < 0) {
        i = p * ED_SLOT_T + b0;
        ed_ask(EQ_VIEW, i, i + ED_BAR_T, 1u);
        return;
    }
    if (ed.ask.kind) {                   /* (the other way: no) */
        ed_ask_off();
        return;
    }
    if ((uint32_t)ed.bar + 1u >= pat_bars(p)) {
        app_warn("COPY", "THE PATTERN'S LAST BAR");
        return;
    }
    for (i = 0; i < pats.p[p].n;) {
        rc_ev_t *e = ed_at(p, i);
        if (e->t >= b0 + ED_BAR_T)
            break;
        int u = ed_is_loop(e) ? ed_up(p, i) : -1;
        if (e->t < b0 || !ed_shown(p, e) || (ed_is_loop(e) && ed_tail(p, e)) ||
            (u >= 0 && ed_at(p, (uint32_t)u)->t >= e->t + ED_BAR_T)) {   /* (a loop longer than the bar is there already) */
            i += rc_len(e);
            continue;
        }
        if (!ed_copy(p, i, (int32_t)ED_BAR_T)) {
            app_warn("COPY", "RECORDING FULL");
            break;
        }
        i += rc_len(e);
    }
    set_dirty = 1u;
    app_say("BAR", "COPIED");
}
static void ed_turn(int i, int32_t d)
{
    uint32_t p = ed.pat;
    pat_t *q = &pats.p[p];
    int sel = !!(ui.btn & 1u << B_SEL);
    char t[24];
    if (ed.lvl == ED_SESSION && ed.recit) {   /* (the REC item: recording or not) */
        ed_rec_turn(i, d);
        return;
    }
    if (ed_recording())
        return;
    if (ed.lvl == ED_SESSION && !ed_event_edit()) {
        if (sel) {
            if (i == 2) {
                ed.tool = ed_cycle(ed.tool, 4u, d);
                ed_value(i, t);
                app_say("TOOLS", t);
            } else if (i == 3) {
                ed_tool();
                return;
            } else
                return;
        } else if (i == 0)
            set.seq_launch = ed_cycle(set.seq_launch, ED_LAUNCH_N, d);
        else if (i == 1)
            set.seq_route = ed_cycle(set.seq_route, ED_ROUTE_N, d);
        else if (i == 2)
            set.seq_hold = ed_cycle(set.seq_hold, ED_LOOP_N, d);
        else if (i == 3) {
            ed.fx_amount = (uint8_t)clamp((int32_t)ed.fx_amount + 5 * d, 0, 100);
            brk_fx_set_wet_override_ctx(ch_fx, (float)ed.fx_amount * 0.01f);
            ed.fx_applied = 1u;
        }
        if (!sel) {
            if (i < 3)
                set_dirty = 1u;          /* (LAUNCH, ROUTE, HOLD: kept with the settings) */
            ed_value(i, t);
            app_say(ed_knob((uint32_t)i), t);
        }
        redraw_bf();
        return;
    }
    if (ed.lvl == ED_PATTERN && !ed_event_edit()) {
        if (i == 0) {                    /* BARS: 1, 2, 4, 8 (the events past the end kept, not played) */
            static const uint8_t B[4] = {1u, 2u, 4u, 8u};
            int32_t j = 0;
            while (j < 3 && B[j] < pat_bars(p))
                j++;
            if (!q->bars)
                rc_cut(p);
            q->bars = B[clamp(j + (d > 0 ? 1 : -1), 0, 3)];
            if (ed.bar >= q->bars)
                ed_goto(0u);
        } else if (i == 1) {             /* NEXT: itself, P1 .. P16 */
            int32_t n = q->next >= NPAT ? -1 : q->next;
            n = clamp(n + d, -1, (int32_t)NPAT - 1);
            q->next = (uint8_t)(n < 0 ? RC_SELF : (uint32_t)n);
        } else if (i == 2)               /* QUANT, 5 % a detent */
            q->quant = (uint8_t)clamp((int32_t)q->quant + 5 * d, 0, 100);
        else if (sel) {                  /* SEL + K4: the tool, done */
            ed_tool();
            return;
        } else
            ed.tool = (uint8_t)((ed.tool + (d > 0 ? 1u : 4u)) % 5u);
        set_dirty = 1u;
        rc_dirty = 1u;
    } else if (ed.lvl == ED_BAR && !ed_event_edit()) {
        if (i == 0) {                    /* SHIFT: the bar's events (the lane in focus) a 12th of a 16th a detent */
            uint32_t j, b0 = (uint32_t)ed.bar * ED_BAR_T;
            int32_t dt = d * (int32_t)(RC_TPS / 12u);
            for (j = 0; j < q->n; j += rc_len(ed_at(p, j))) {
                rc_ev_t *e = ed_at(p, j);
                int u;
                if (e->t < b0 || e->t >= b0 + ED_BAR_T || !ed_shown(p, e))
                    continue;
                u = ed_up(p, j);
                if (u >= 0)
                    ed_at(p, (uint32_t)u)->t = (uint16_t)clamp((int32_t)ed_at(p, (uint32_t)u)->t + dt, 0, ed_lim(p));
                e->t = (uint16_t)clamp((int32_t)e->t + dt, 0, ed_lim(p));
            }
            ed_sort(p);
            rp_resync(p);                /* (playing: on from after now, nothing sent ahead twice) */
        } else if (i == 2 && sel) {
            ed_bar_tool(d);
            redraw_bf();
            return;
        } else
            return;
        set_dirty = 1u;
    } else if (!ed_ev_ok() && ed.focus == EF_LAYER) {   /* SHOTS / LOOPS: K1 picks what a white key puts there */
        rc_ev_t e = {0u, RC_SHOT_DN, 0u};
        if (i || !ed_snd_ok())
            return;
        ed.sound = (uint8_t)ed_snd_step(ed.sound, d);
        e.a = (uint8_t)(ed.sound - BRK_LY_LOOPS);
        if (ed.sound >= BRK_LY_LOOPS)
            ed_hear(&e);
#if CH_BASS_SESSION
    } else if (!ed_ev_ok() && ed.focus == EF_BASS) {   /* BASS: K1 picks the note a white key puts in */
        rc_ev_t e = {0u, RC_BASS_DN, 0u};
        if (i)
            return;
        ed.bnote = (uint8_t)clamp((int32_t)ed.bnote + d, 12, 96);
        e.a = ed.bnote;
        ed_hear(&e);
#endif
    } else if (!ed_ev_ok()) {            /* an empty 16th: K1 adds a hit there (the slice used last) */
        if (i || d < 0 || !ed_hit_add())
            return;
        ed_say();
        return;
    } else {
        rc_ev_t *e = ed_at(p, (uint32_t)ed.ev);
        uint32_t op = e->op & (uint8_t)~RC_FRESH;
        uint32_t l = ed_lane(e);
        int u = ed_up(p, (uint32_t)ed.ev), r = ed.ev;
        if (i == 0 && (l == EF_SLICES || (l == EF_PADS && op == RC_PAD_DN))) {
            uint32_t a = e->a, lo = op == RC_PAD_DN ? BRK_NPADS - 1u : 15u;
            uint32_t m = op == RC_PAD_DN ? 0xFFu : 15u;
            a = (a & ~m) | (uint32_t)clamp((int32_t)(a & m) + d, 0, (int32_t)lo);
            e->a = (uint8_t)a;
            if (u >= 0)
                ed_at(p, (uint32_t)u)->a = (uint8_t)((ed_at(p, (uint32_t)u)->a & ~m) | (a & m));
            if (op == RC_KEY_DN) {
                ed.slice = (uint8_t)(a & 15u);
                if (!playing_now()) {    /* (stopped: heard) */
                    brk_key_ctx(ch_engine, (int)(a & 15u), 1);
                    brk_key_ctx(ch_engine, (int)(a & 15u), 0);
                }
            }
            r = ed_find(p, e);
            rc_dirty = 1u;
#if CH_BASS_SESSION
        } else if (i == 0 && op == RC_BASS_DN) {   /* NOTE: a semitone a detent (its up's flags stay) */
            uint32_t n = (uint32_t)clamp((int32_t)(e->a & 127u) + d, 12, 96);
            e->a = (uint8_t)((e->a & RC_BASS_EXACT) | n);
            if (u >= 0)
                ed_at(p, (uint32_t)u)->a = (uint8_t)((ed_at(p, (uint32_t)u)->a & RC_BASS_EXACT) | n);
            ed.bnote = (uint8_t)n;
            ed_hear(e);
            rc_dirty = 1u;
#endif
        } else if (i == 0 && op == RC_CHROM_DN) {   /* NOTE: the key it was played on */
            e->a = (uint8_t)((e->a & 15u) | (uint32_t)clamp((int32_t)(e->a >> 4) + d, 0, 15) << 4);
            if (u >= 0)
                ed_at(p, (uint32_t)u)->a = e->a;
            rc_dirty = 1u;
        } else if (i == 0 && l == EF_LAYER) {   /* SOUND: another of the pack's; a shot to a loop or back: put in anew */
            uint32_t s = ed_snd_step(ed_snd(e), d), t0 = e->t;
            if (s == ed_snd(e))
                return;
            ed.sound = (uint8_t)s;
            if ((s < BRK_LY_LOOPS) != (op == RC_LOOP)) {
                ed_drop(p, (uint32_t)ed.ev);
                r = ed_snd_put(p, t0, RC_TPS);
            } else {
                uint32_t m = op == RC_LOOP ? 3u : 15u;
                e->a = (uint8_t)((e->a & ~m) | ((op == RC_LOOP ? s : s - BRK_LY_LOOPS) & m));
                if (u >= 0)
                    ed_at(p, (uint32_t)u)->a = (uint8_t)((ed_at(p, (uint32_t)u)->a & ~m) | (e->a & m));
            }
            if (r >= 0)
                ed_hear(ed_at(p, (uint32_t)r));
            rc_dirty = 1u;
        } else if (i == 1) {             /* NUDGE (SHIFT): a 12th of a 16th a detent; SEL: onto the 16th */
            int32_t dt = d * (int32_t)(RC_TPS / 12u);
            if (sel)
                dt = ((int32_t)e->t + (int32_t)RC_TPS / 2) / (int32_t)RC_TPS * (int32_t)RC_TPS - (int32_t)e->t;
            r = ed_shift(p, (uint32_t)ed.ev, dt, -1);
        } else if (i == 2 && u >= 0) {   /* LENGTH: a 12th of a 16th a detent */
            int32_t l = (int32_t)ed_at(p, (uint32_t)u)->t - (int32_t)e->t + d * (int32_t)(RC_TPS / 12u);
            if (op == RC_LOOP) {         /* (a loop: a beat) */
                const int32_t bt = 4 * (int32_t)RC_TPS;
                l = ((l - d * (int32_t)(RC_TPS / 12u) + bt / 2) / bt + d) * bt - 1;
                if (l < bt - 1)
                    l = bt - 1;
            }
            r = ed_shift(p, (uint32_t)ed.ev, 0, clamp(l, 1, (int32_t)ED_BAR_T * 8));
        } else if (i == 3 && op == RC_KEY_DN && !sel) {   /* VELOCITY: a 16th of full a detent */
            uint32_t v = (uint32_t)clamp((int32_t)ed_vel(e) + d, 1, 16);
            e->a = (uint8_t)((e->a & 15u) | (16u - v) << 4);
            ed_hear(e);
            rc_dirty = 1u;
        } else if (i == 3 && l == EF_AUTO && !sel) {   /* VALUE: a byte's setting up or down */
            if (op >= RC_SET8 && op < RC_SET32) {
                rc_ev_t *v = ed_at(p, (uint32_t)ed.ev + 1u);
                v->t = (uint16_t)clamp((int32_t)v->t + d, 0, 255);
                rc_dirty = 1u;
            } else
                return;
        } else if (i == 3 && sel) {      /* SEL + K4: left away, right copied to the next 16th */
            if (d < 0) {
                int32_t removed = ed.ev;
                ed_drop(p, (uint32_t)ed.ev);
                if (ed.lvl == ED_EVENT)
                    ed_into_event();
                else {
                    r = ed_step_ev(removed - 1, 1);
                    if (r < 0)
                        r = ed_step_ev((int32_t)q->n, -1);
                    ed_on(r);
                }
                r = ed.ev;
                app_say("EVENT", "DELETED");
            } else if (!ed_copy(p, (uint32_t)ed.ev, op == RC_LOOP && u >= 0 ? (int32_t)((ed_at(p, (uint32_t)u)->t - e->t) / RC_TPS + 1u) *
                                                     (int32_t)RC_TPS : (int32_t)RC_TPS))   /* (a loop: after itself) */
                app_warn("COPY", "NO ROOM");
            else
                app_say("EVENT", "COPIED");
            set_dirty = 1u;
            ed.ev = (int16_t)r;
            redraw_bf();
            return;
        } else
            return;
        ed_on(r);
        set_dirty = 1u;
    }
    ed_value(i, t);
    app_say(ed_knob((uint32_t)i), t);
    redraw_bf();
}

/* --- the zoomed roll, its four tracks; SUPER uses the header and tab row too. --- */
#define ED_TRACK_TOP (ed_superzoom() ? 0 : 44)
#define ED_TRACK_BOTTOM (ed_superzoom() ? 212 : 190)
#define ED_TRACK_HEAD_OPEN 15
#define ED_TRACK_HEAD_CLOSED 7
#if CH_SEQ_MAP
#define ED_MAP_H 19                      /* the map over the open track (ed_draw_map) */
#define ED_TABS_H 8                      /* the tracks' names under it (ed_draw_tabs) */
static int ed_map_on(void) { return ed.focus != EF_ALL && !(ed.lvl == ED_SESSION && ed.recit); }   /* (not REC's card) */
#define ED_TRACK_REST (ed_map_on() ? ED_MAP_H + ED_TABS_H : (EF_N - 2) * ED_TRACK_HEAD_CLOSED)
#else
#define ED_TRACK_REST ((EF_N - 2) * ED_TRACK_HEAD_CLOSED)
#endif
#define ED_TRACK_BODY (ED_TRACK_BOTTOM - ED_TRACK_TOP - ED_TRACK_HEAD_OPEN - ED_TRACK_REST)
#define ED_GRID_X 34
#define ED_GRID_W 200
#define ED_OV_X 20
#define ED_OV_W 214
#define ED_OV_HEAD 14
#define ED_OV_GAP 4
#define ED_OV_UNITS(track) ((track) == EF_PADS || (track) == EF_AUTO ? 2u : 5u)   /* a line's height, a piano roll's (TE-25) */
static const char *const ED_OV_LANE[EF_N] = {"ALL", "FX", "SL", "SHOT", "AUTO",
#if CH_BASS_SESSION
                                             "BASS",
#endif
};
#define ED_ICE RGB(150, 220, 255)        /* the bass's colour everywhere (SUBWAY's) */
static uint16_t ed_lane_color(uint32_t lane);
static const char *const ED_AUTO_NAME[EA_N] = {"BREAK", "TEMPO", "FX", "FX PADS", "SLICES", "FILTER", "GEN", "LAYER", "OTHER"};

/* 3x5 labels keep all 16 piano-roll rows legible in the FM-1's 240-pixel screen. */
static void ed_micro_text(int32_t x, int32_t y, const char *s, uint16_t c)
{
    static const uint8_t G[38][5] = {
        {7, 5, 5, 5, 7}, {2, 6, 2, 2, 7}, {7, 1, 7, 4, 7}, {7, 1, 7, 1, 7}, {5, 5, 7, 1, 1},
        {7, 4, 7, 1, 7}, {7, 4, 7, 5, 7}, {7, 1, 2, 2, 2}, {7, 5, 7, 5, 7}, {7, 5, 7, 1, 7},
        {2, 5, 7, 5, 5}, {6, 5, 6, 5, 6}, {3, 4, 4, 4, 3}, {6, 5, 5, 5, 6}, {7, 4, 6, 4, 7},
        {7, 4, 6, 4, 4}, {3, 4, 5, 5, 3}, {5, 5, 7, 5, 5}, {7, 2, 2, 2, 7}, {1, 1, 1, 5, 7},
        {5, 5, 6, 5, 5}, {4, 4, 4, 4, 7}, {5, 7, 7, 5, 5}, {5, 7, 7, 7, 5}, {2, 5, 5, 5, 2},
        {6, 5, 6, 4, 4}, {2, 5, 5, 7, 3}, {6, 5, 6, 5, 5}, {3, 4, 2, 1, 6}, {7, 2, 2, 2, 2},
        {5, 5, 5, 5, 7}, {5, 5, 5, 5, 2}, {5, 5, 7, 7, 5}, {5, 5, 2, 5, 5}, {5, 5, 2, 2, 2},
        {7, 1, 2, 4, 7}, {5, 7, 5, 7, 5}, {0, 0, 7, 0, 0}};   /* (36 '#', 37 '-': the bass's notes) */
    for (; *s; s++, x += 4) {
        uint32_t i, row, col;
        unsigned char ch = (unsigned char)*s;
        if (ch >= '0' && ch <= '9')
            i = ch - '0';
        else if (ch >= 'A' && ch <= 'Z')
            i = 10u + ch - 'A';
        else if (ch == '#' || ch == '-')
            i = ch == '#' ? 36u : 37u;
        else
            continue;
        for (row = 0; row < 5u; row++)
            for (col = 0; col < 3u; col++)
                if (G[i][row] & (1u << (2u - col)))
                    cv_rect(x + (int32_t)col, y + (int32_t)row, 1, 1, c);
    }
}

/* SEQ track identity uses the five fixed CHOPPAH accents. Keep these independent of pack themes so roles and
 * automation lanes stay recognizable from one break to the next. */
static uint16_t ed_row_color(uint32_t row)
{
    static const uint16_t BRAND[5] = {
        RGB(244, 181, 68), /* #F4B544 */ RGB(228, 119, 85), /* #E47755 */ RGB(121, 183, 162), /* #79B7A2 */
        RGB(109, 159, 196), /* #6D9FC4 */ RGB(165, 140, 203) /* #A58CCB */
    };
    return BRAND[row % 5u];
}
static uint16_t ed_row_ink(uint16_t c) { return rgb_mix(c, C_WHITE, 48u); }
static uint16_t ed_lane_color(uint32_t lane)   /* a track's colour: the five accents, the bass ice */
{
#if CH_BASS_SESSION
    if (lane == EF_BASS)
        return ED_ICE;
#endif
    return ed_row_color(lane - 1u);
}
static uint16_t ed_wave_ink(uint16_t c)
{
    uint32_t r = 31u - ((c >> 11) & 31u), g = 63u - ((c >> 5) & 63u), b = 31u - (c & 31u);
    uint16_t opposite = (uint16_t)((r << 11) | (g << 5) | b);
    return rgb_mix(opposite, C_WHITE, 32u); /* complementary bar color, lifted slightly against the black grid */
}
static uint16_t ed_pad_color(uint32_t pad)
{
    static const uint8_t GROUP_HUE[4] = {0u, 2u, 4u, 3u}; /* each four-pad group keeps one distinct accent */
    return ed_row_color(GROUP_HUE[(pad / 4u) & 3u]);
}
static uint16_t ed_auto_color(uint32_t row)
{
    /* Spread the warmer accents apart; FILTER and GEN are deliberately easy to tell apart. */
    static const uint8_t HUE[EA_N] = {0u, 2u, 1u, 3u, 4u, 0u, 2u, 1u, 3u};
    return ed_row_color(HUE[row % EA_N]);
}
static uint16_t ed_snd_color(uint32_t s) { return ed_row_color(s < BRK_LY_LOOPS ? 2u * s : s + 1u); }
static uint32_t ed_slice_roles(uint32_t slice) { return roles_now[slice] & ((1u << N_ROLES) - 1u); }
static uint16_t ed_role_color(uint32_t role)
{
    static const uint8_t ROW[N_ROLES] = {0u, 3u, 2u, 4u}; /* KICK amber, SNARE blue, HAT green, PERC purple */
    return ed_row_color(ROW[role % N_ROLES]);
}
static uint16_t ed_slice_color(uint32_t slice)
{
    uint32_t r, n = 0u, roles = ed_slice_roles(slice);
    uint16_t c = C_GRAY;
    for (r = 0; r < N_ROLES; r++)
        if (roles >> r & 1u)
            c = n++ ? rgb_mix(c, ed_role_color(r), 128u) : ed_role_color(r);
    return n ? c : C_GRAY;
}
static void ed_slice_label(int32_t x, int32_t y, uint32_t slice)
{
    static const char *const NAME[N_ROLES] = {"KICK", "SNARE", "HAT", "PERC"};
    static const char TAG[N_ROLES] = {'K', 'S', 'H', 'P'};
    uint32_t r, roles = ed_slice_roles(slice), n = 0u, only = 0u;
    char num[4];
    int_text((int32_t)slice + 1, num);   /* (its number, as the foot's SLICE says it: rows of one role told apart) */
    ed_micro_text(x, y, num, C_GRAY);
    x += 4 * (int32_t)text_len(num) + 3;
    for (r = 0; r < N_ROLES; r++)
        if (roles >> r & 1u) {
            n++;
            only = r;
        }
    if (n == 1u) {
        ed_micro_text(x, y, NAME[only], ed_row_ink(ed_role_color(only)));
    } else if (n > 1u) {
        for (r = 0; r < N_ROLES; r++)
            if (roles >> r & 1u) {
                char tag[2] = {TAG[r], 0};
                ed_micro_text(x, y, tag, ed_row_ink(ed_role_color(r)));
                x += 5;
            }
    }
#if CH_SEQ_MAP
    else if (ed_ghost(slice))
        ed_micro_text(x, y, "GHOST", C_GRAY);
#endif
}

static int32_t ed_track_head(uint32_t track) { return track == ed.focus ? ED_TRACK_HEAD_OPEN : ED_TRACK_HEAD_CLOSED; }
static void ed_track_geo(uint32_t track, int32_t *head_y, int32_t *body_y)
{
    uint32_t k;
    *head_y = ED_TRACK_TOP;
#if CH_SEQ_MAP
    if (ed_map_on()) {                   /* (the open track's: the others are tabs) */
        *head_y += ED_MAP_H;
        *body_y = *head_y + ED_TRACK_HEAD_OPEN;
        return;
    }
#endif
    for (k = 1u; k < track; k++) {
        *head_y += ed_track_head(k);
        if (k == ed.focus)
            *head_y += ED_TRACK_BODY;
    }
    *body_y = *head_y + ed_track_head(track);
}
static void ed_row_geo(int32_t gy, int32_t gh, uint32_t row, uint32_t count, int32_t *y, int32_t *h)
{
    int32_t y0 = gy + (int32_t)(row * (uint32_t)gh / count);
    int32_t y1 = gy + (int32_t)((row + 1u) * (uint32_t)gh / count);
    *y = y0;
    *h = y1 - y0;
}
static uint32_t ed_view_base_span(uint32_t p) { return ed.lvl >= ED_BAR ? ED_BAR_T : pat_ticks(p); }
static uint32_t ed_view_base_lo(void) { return ed.lvl >= ED_BAR ? (uint32_t)ed.bar * ED_BAR_T : 0u; }
static uint32_t ed_view_span(uint32_t p)
{
    uint32_t span = ed_view_base_span(p), zoom;
    if (ed.lvl == ED_SESSION) {
        if (ed.zoom < 4u)
            return pat_ticks(p);
        zoom = ed.zoom - 4u;
    } else
        zoom = ed.zoom;
    while (zoom-- && span > RC_TPS)
        span = (span + 1u) / 2u;
    return span < RC_TPS ? RC_TPS : span;
}
static int ed_follows(uint32_t p)        /* the view goes with the playhead (nothing picked or held) */
{
    return rp.run && !ed.hold && set.pattern % NPAT == p && !(ed_event_edit() && ed_ev_ok());
}
/* where the view starts: the pattern (or the bar) in pages of the zoom's span, the one with the place in it (or the
 * playhead), so each white key keeps its column while you edit */
static uint32_t ed_view_lo(uint32_t p, const brk_status_t *st)
{
    uint32_t span = ed_view_span(p), base = ed_view_base_lo(), room = ed_view_base_span(p), at = ed_place();
    if (span >= room)
        return base;
    if (ed_follows(p)) {
        int32_t now = rc_tick(st) - (int32_t)rp.t0;
        at = now > 0 ? (uint32_t)now : 0u;
    }
    at = at > base ? (at - base) / span * span : 0u;
    return base + (at + span > room ? room - span : at);
}
static uint32_t ed_view(uint32_t *span)  /* the timeline's window now: its first tick, its ticks */
{
    brk_status_t st;
    brk_status_ctx(ch_engine, &st);
    *span = ed_view_span(ed.pat);
    return ed_view_lo(ed.pat, &st);
}
/* a white key's part of the window, a 16th of it: the ticks t with (t - lo) * 16 / span = i */
static uint32_t ed_cell_at(uint32_t i, uint32_t lo, uint32_t span) { return lo + (i * span + 15u) / 16u; }
static void ed_key_cell(uint32_t i, uint32_t *a, uint32_t *b)
{
    uint32_t span, lo = ed_view(&span);
    *a = ed_cell_at(i, lo, span);
    *b = ed_cell_at(i + 1u, lo, span);
}
static void ed_cell(uint32_t t, uint32_t *a, uint32_t *b)   /* the part tick t is in */
{
    uint32_t span, lo = ed_view(&span), i = t > lo ? (t - lo) * 16u / span : 0u;
    ed_key_cell(i > 15u ? 15u : i, a, b);
}
static uint32_t ed_zoom_max(void)
{
    uint32_t span = ed_view_base_span(ed.pat), n = ed.lvl == ED_SESSION ? 4u : 0u;
    while (span > RC_TPS) {
        span = (span + 1u) / 2u;
        n++;
    }
    return n;
}
static int ed_superzoom(void) { return ed.zoom > ed_zoom_max(); }
static void ed_zoom_name(char *t)
{
    uint32_t span;
    t[0] = 0;
    if (ed_superzoom()) {
        text_cat(t, "SUPER");
        return;
    }
    if (ed.lvl == ED_SESSION && ed.zoom < 4u) {
        uint32_t bars = 128u >> ed.zoom;
        int_text((int32_t)bars, t);
        text_cat(t, " BARS");
        if (ed.zoom) {
            uint32_t pages = 128u / bars;
            text_cat(t, " ");
            int_text((int32_t)(ed.session_bar / bars) + 1, t + text_len(t));
            text_cat(t, "/");
            int_text((int32_t)pages, t + text_len(t));
        }
        return;
    }
    span = ed_view_span(ed.pat);
    if (span >= ED_BAR_T) {
        int_text((int32_t)(span / ED_BAR_T), t);
        text_cat(t, span == ED_BAR_T ? " BAR" : " BARS");
    } else {
        text_cat(t, "1/");
        int_text((int32_t)(ED_BAR_T / span), t + 2);
        text_cat(t, " BAR");
    }
}
static void ed_zoom_turn(int32_t d)
{
    uint8_t zoom;
    int was_edit, now_edit;
    char t[24];
    uint32_t now = plat_ms(), since = now - ed.zoom_at;
    ed.zoom_at = now;
    if (!d || (ed.lvl == ED_SESSION && ed.recit))
        return;
    if (ed.road || (d < 0 && ed.lvl == ED_SESSION && !ed.zoom)) {   /* left of 128 bars: HIGHWAY; right: SESSION again */
        if (since >= 250u)               /* (a fast spin stops at 128 bars) */
            ed_road(ed.road + (d < 0 ? 1 : -1));
        return;
    }
    was_edit = ed_event_edit();
    zoom = (uint8_t)clamp((int32_t)ed.zoom + d, 0, (int32_t)ed_zoom_max() + 1);
    if (zoom == ed.zoom)
        return;
    ed.zoom = zoom;
    if (ed.lvl == ED_SESSION && ed.zoom >= 4u && ed.focus == EF_ALL)
        ed.focus = EF_SLICES;           /* opening the pattern needs one accordion track to show its timeline */
    if (ed.lvl == ED_SESSION && ed.zoom >= 4u && ed.bar >= pat_bars(ed.pat))
        ed_goto(0u);                     /* (from the blank bars after a short pattern) */
    now_edit = ed_event_edit();
    if (!was_edit && now_edit) {
        ed.hold = 1u;
        ed_pick();
    } else if (was_edit && !now_edit) {
        ed.ev = -1;
        ed.hold = 0u;
    }
    if (was_edit != now_edit)
        app_say("SELECT", now_edit ? "EVENT EDIT" : "NAVIGATION");
    else {
        ed_zoom_name(t);
        app_say("ZOOM", t);
    }
    ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
}
static int32_t ed_x_at(int32_t t, uint32_t lo, uint32_t span)
{
    return ED_GRID_X + ((t - (int32_t)lo) * ED_GRID_W) / (int32_t)span;
}
static uint32_t ed_auto_row(const rc_ev_t *e)
{
    uint32_t op = e->op & (uint8_t)~RC_FRESH;
    if (op == RC_LOOP || op == RC_SHOT_DN || op == RC_SHOT_UP || op == RC_CHROM_DN || op == RC_CHROM_UP)
        return EA_LAYER;
    return op < RC_SET8 ? (uint32_t)EA_OTHER : ED_SETTING[ed_setting(ed_setting_off(e))].row;
}
static void ed_track_summary(uint32_t p, uint32_t track, char *t)   /* its events, then how many slices, or the first two
                                          * pads or kinds of move (" +": more) */
{
    uint32_t i, n = 0u, has = 0u, k, shown = 0u, count = track == EF_SLICES || track == EF_LAYER;   /* (how many, not which) */
    const pat_t *q = &pats.p[p];
    t[0] = 0;
    for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
        const rc_ev_t *e = ed_at(p, i);
        uint32_t lane = ed_lane(e), op = e->op & (uint8_t)~RC_FRESH;
        if (ed_state(p, e) || lane != track || ((track == EF_LAYER || track > EF_AUTO) && ed_tail(p, e)))
            continue;
        n++;
        if (track == EF_AUTO)
            has |= 1u << ed_auto_row(e);
        else if (track == EF_LAYER)
            has |= 1u << ed_snd(e);
        else if (op == RC_KEY_DN || op == RC_PAD_DN || op == RC_PFX)   /* (a track's own only: lane) */
            has |= 1u << (e->a & 15u);
    }
    int_text((int32_t)n, t);
#if CH_BASS_SESSION
    if (track == EF_BASS) {              /* its notes, the lowest and the highest */
        uint32_t lo = 127u, hi = 0u;
        char a[8], b[8];
        for (i = 0; i < q->n; i += rc_len(ed_at(p, i)))
            if ((ed_at(p, i)->op & (uint8_t)~RC_FRESH) == RC_BASS_DN) {
                uint32_t v = ed_at(p, i)->a & 127u;
                lo = v < lo ? v : lo;
                hi = v > hi ? v : hi;
            }
        text_cat(t, " NOTES");
        if (lo <= hi) {
            note_text((int32_t)lo, a);
            note_text((int32_t)hi, b);
            text_cat(t, " / ");
            text_cat(t, a);
            if (hi != lo) {
                text_cat(t, "-");
                text_cat(t, b);
            }
        }
        return;
    }
#endif
    text_cat(t, track == EF_AUTO ? " CHANGES" : " EVENTS");
    for (k = 0; k < (count ? ED_SNDS : NPFX); k++)
        if (has >> k & 1u && ++shown <= 2u && !count) {
            text_cat(t, shown == 1u || track == EF_AUTO ? " / " : " ");
            text_cat(t, track == EF_AUTO ? ED_AUTO_NAME[k] : PAD_NAME[k]);
        }
    if (count) {
        text_cat(t, " / ");
        int_text((int32_t)shown, t + text_len(t));
        text_cat(t, track == EF_SLICES ? " SLICES" : " SOUNDS");
    } else if (!shown)
        text_cat(t, track == EF_AUTO ? " / NO MOVES" : " / NO PADS");
    else if (shown > 2u)
        text_cat(t, " +");
}
static void ed_draw_header(uint32_t p, uint32_t track)
{
    int32_t y, body, h = ed_track_head(track);
    char t[48];
    char lane[24];
    const char *label = ED_LANE[track];
    ed_track_geo(track, &y, &body);
    ed_track_summary(p, track, t);
    if (ed_superzoom() && track == ed.focus) {
        lane[0] = 0;
        text_cat(lane, ED_LANE[track]);
        text_cat(lane, " EDIT");
        label = lane;                   /* the selected lane header keeps event-edit mode visible in SUPERZOOM */
    }
    cv_rect(4, y, 232, h - 1, track == ed.focus ? C_BLOCK_HI : C_BLOCK);
    if (track == ed.focus) {
        cv_text(9, y + 1, &FONT_T, label, C_BLACK);
        cv_text(230 - text_w(&FONT_T, t), y + 1, &FONT_T, t, C_BLACK);
    } else {
        ed_micro_text(9, y + (h - 5) / 2, ED_LANE[track], C_GRAY);
        ed_micro_text(230 - (int32_t)(text_len(t) * 4u), y + (h - 5) / 2, t, C_DIM);
    }
    if (track == ed.focus)
        cv_frame(4, y, 232, h - 1, C_WHITE);
    (void)body;
}
static void ed_draw_time_base(const brk_status_t *st, uint32_t p, int32_t body_y, int32_t body_h,
                              int32_t *grid_y, int32_t *grid_h, uint32_t *lo, uint32_t *span)
{
    uint32_t i, bars, first_bar;
    int32_t place = -1, place_w = 0;
    *span = ed_view_span(p);
    *lo = ed_view_lo(p, st);
    *grid_y = body_y + 8;
    *grid_h = body_h - 8;
    cv_rect(4, body_y, 232, body_h, C_BLACK);
    cv_rect(4, body_y, 232, 8, C_BLACK);
    cv_rect(ED_GRID_X, *grid_y, ED_GRID_W, *grid_h, C_BLACK);
    if (!ed_follows(p)) {                /* the place picked: its white key's column */
        uint32_t k = ed_place() > *lo ? (ed_place() - *lo) * 16u / *span : 0u;
        place = ed_x_at((int32_t)ed_cell_at(k > 15u ? 15u : k, *lo, *span), *lo, *span);
        place_w = ed_x_at((int32_t)ed_cell_at(k > 15u ? 16u : k + 1u, *lo, *span), *lo, *span) - place;
        cv_rect(place, *grid_y, place_w, *grid_h, rgb_mix(C_HI, C_BLACK, 208u));
    }
    if (ed.ask.kind)                     /* a clear asked: its part of the track, red */
        ed_red(ed_x_at((int32_t)(ed.ask.lo - p * ED_SLOT_T), *lo, *span), ed_x_at((int32_t)(ed.ask.hi - p * ED_SLOT_T), *lo, *span),
               ED_GRID_X, ED_GRID_X + ED_GRID_W, *grid_y, *grid_h);
    for (i = 0; i <= 16u; i++)           /* the sixteen white keys' columns, faint */
        cv_rect(ed_x_at((int32_t)ed_cell_at(i, *lo, *span), *lo, *span), *grid_y, 1, *grid_h, rgb_mix(C_BLOCK, C_BLACK, 128u));
    for (i = (*lo + 4u * RC_TPS - 1u) / (4u * RC_TPS) * 4u * RC_TPS; i <= *lo + *span; i += 4u * RC_TPS)
        cv_rect(ed_x_at((int32_t)i, *lo, *span), *grid_y, 1, *grid_h, i % ED_BAR_T ? C_BLOCK : C_LINE);
    first_bar = *lo / ED_BAR_T;
    bars = (*lo + *span - 1u) / ED_BAR_T - first_bar + 1u;
    if (ED_GRID_W * ED_BAR_T / *span >= 16u) {
        for (i = 0; i < bars; i++) {
            char label[4] = {'B', 0, 0, 0};
            int32_t x0 = ed_x_at((int32_t)((first_bar + i) * ED_BAR_T), *lo, *span);
            if (x0 < ED_GRID_X)
                x0 = ED_GRID_X;
            int_text((int32_t)(first_bar + i + 1u), label + 1);
            ed_micro_text(x0 + 2, body_y + 1, label, C_GRAY);
        }
    } else {
        char label[12] = "BAR ";
        int_text((int32_t)first_bar + 1, label + 4);
        ed_micro_text(ED_GRID_X + 2, body_y + 1, label, C_GRAY);
    }
    if (ed.lvl == ED_PATTERN && !ed.zoom) {   /* SELECT's bar, SEQ's way in */
        int32_t x0 = ed_x_at((int32_t)(ed.bar * ED_BAR_T), *lo, *span);
        cv_frame(x0, *grid_y, ed_x_at((int32_t)((ed.bar + 1u) * ED_BAR_T), *lo, *span) - x0, *grid_h, C_WHITE);
    } else if (place >= 0 && !ed.ask.kind)
        cv_frame(place, *grid_y, place_w > 1 ? place_w + 1 : 2, *grid_h, C_WHITE);
    if (ed.loop_pat == (int8_t)ed.pat) { /* a nudge: an amber line over its part */
        int32_t x0 = ed_x_at((int32_t)(ed.loop_lo < *lo ? *lo : ed.loop_lo), *lo, *span), hi = ed.loop_lo + ed.loop_len;
        int32_t x1 = ed_x_at(hi > (int32_t)(*lo + *span) ? (int32_t)(*lo + *span) : hi, *lo, *span);
        if (x1 > x0 && ed.loop_lo < *lo + *span) {
            cv_rect(x0, *grid_y, x1 - x0, 3, C_HI);
            if (ed.loop_lo >= *lo)       /* (and its edges down the tracks: where it goes round) */
                cv_rect(x0, *grid_y, 1, *grid_h, C_HI);
            if (hi <= (int32_t)(*lo + *span))
                cv_rect(x1 - 1, *grid_y, 1, *grid_h, C_HI);
        }
    }
}
static void ed_draw_playhead(const brk_status_t *st, uint32_t p, int32_t gy, int32_t gh, uint32_t lo, uint32_t span)
{
    int32_t now = rp.run && set.pattern % NPAT == p ? rc_tick(st) - (int32_t)rp.t0 : -1;
    if (now >= (int32_t)lo && (uint32_t)now < lo + span)
        cv_rect(ed_x_at(now, lo, span), gy, 1, gh, th_warn);
#if !CH_SEQ_MAP                          /* (the map shows them) */
    else if (now >= (int32_t)pat_ticks(p) && (uint32_t)now < ed_session_ticks(p) && lo + span >= pat_ticks(p)) {
        char t[40] = "BAR ";             /* (past the pattern, in its slot's blank bars: where the session is) */
        int32_t w;
        int_text((int32_t)((uint32_t)now / ED_BAR_T) + 1, t + 4);
        text_cat(t, " OF 8 - THE BREAK ALONE");
        w = 4 * (int32_t)text_len(t) + 4;
        cv_rect(ED_GRID_X + ED_GRID_W - 2, gy, 2, gh, th_warn);
        cv_rect(ED_GRID_X + ED_GRID_W - 4 - w, gy + gh / 2 - 5, w, 11, C_BLACK);
        cv_frame(ED_GRID_X + ED_GRID_W - 4 - w, gy + gh / 2 - 5, w, 11, th_warn);
        ed_micro_text(ED_GRID_X + ED_GRID_W - 2 - w, gy + gh / 2 - 2, t, th_warn);
    }
#endif
}
static void ed_draw_pads(uint32_t p, int32_t gy, int32_t gh, uint32_t lo, uint32_t span)
{
    uint32_t i;
    uint32_t row_end[6] = {0u, 0u, 0u, 0u, 0u, 0u};
    const pat_t *q = &pats.p[p];
    /* FX is one shared event lane. Simultaneous/overlapping pad events occupy compact subrows,
     * rather than reserving a permanent row for every pad. */
    for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
        const rc_ev_t *e = ed_at(p, i);
        uint32_t op = e->op & (uint8_t)~RC_FRESH, pad, end_tick, row;
        int32_t x0, x1, yy, rh;
        int u;
        uint16_t color;
        if (ed_state(p, e) || (op != RC_PAD_DN && op != RC_PFX))
            continue;
        pad = e->a & 15u;
        if (pad >= NPFX)
            continue;
        u = op == RC_PAD_DN ? ed_up(p, i) : -1;
        end_tick = u >= 0 ? ed_at(p, (uint32_t)u)->t : (uint32_t)e->t + RC_TPS / 4u;
        if (end_tick <= e->t)
            end_tick = (uint32_t)e->t + 1u;
        if ((uint32_t)e->t >= lo + span || end_tick <= lo)
            continue;
        for (row = 0; row < 5u && row_end[row] > e->t; row++)
            ;
        if (row >= 5u)
            row = 4u; /* dense chords share the final compact row; their labels remain time-ordered */
        row_end[row] = end_tick;
        x0 = ed_x_at(e->t, lo, span);
        x1 = ed_x_at((int32_t)end_tick, lo, span);
        if (x1 < x0 + 10)
            x1 = x0 + 10;
        if (x0 < ED_GRID_X)
            x0 = ED_GRID_X;
        if (x1 > ED_GRID_X + ED_GRID_W)
            x1 = ED_GRID_X + ED_GRID_W;
        if (x0 >= ED_GRID_X + ED_GRID_W || x1 <= ED_GRID_X)
            continue;
        ed_row_geo(gy, gh, row, 5u, &yy, &rh);
        yy++;
        rh -= 2;
        color = (ed_event_edit() && (int32_t)i == ed.ev) ? C_WHITE :
                op == RC_PFX ? ed_row_ink(ed_pad_color(pad)) : ed_pad_color(pad);
        cv_rect(x0, yy, x1 - x0, rh > 2 ? rh : 2, color);
        if (x1 - x0 >= text_w(&FONT_XS, PAD_NAME[pad]) + 4 && rh >= FONT_XS.h + 2)
            cv_text(x0 + 2, yy + 1, &FONT_XS, PAD_NAME[pad], C_BLACK);
        else if (x1 - x0 >= 3)
            cv_rect(x0 + 1, yy + 1, 1, rh > 3 ? rh - 2 : 1, C_BLACK);
    }
}
/* a hit's sound d ticks after its down, as the key plays it held (brk_keyset): its LENGTH from its START, round
 * again every LENGTH (PINGPONG back every other time, REVERSE backwards, ONE SHOT once, then quiet), at the break's own
 * time: the peak there (blk_px), -1 the loop's seam. Drawn at the timeline's scale, not the slice stretched over the
 * hit (20 Dec 2026) */
static int32_t ed_hit_wave(uint32_t s, int32_t d, int32_t px)   /* (px: the ticks a column) */
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    const brk_keyset_t *k = &set.keys[s % BRK_KEYS];
    float steps, at, ns;
    uint32_t n, x, pos;
    if (!b || !b->nslices || !b->bars || s >= b->nslices || d < 0)
        return 0;
    steps = BRK_KEY_SLICES[k->len % BRK_KEY_LENS] * (float)(b->bars * 16u) / (float)b->nslices;   /* its loop, in 16ths */
    at = (float)d / (float)RC_TPS;
    n = (uint32_t)(at / steps);
    at -= (float)n * steps;
    if (n && at * (float)RC_TPS < (float)px)
        return -1;
    if (n && k->mode == KEY_ONESHOT)
        return 0;
    if (k->mode == KEY_REVERSE || (k->mode == KEY_PINGPONG && (n & 1u)))
        at = steps - at;
    ns = (float)b->len / (float)(b->bars * 16u);   /* a 16th in the break's samples */
    pos = b->slice[s] + (uint32_t)(k->start & 15u) * (b->slice[s + 1u] - b->slice[s]) / 16u + (uint32_t)(at * ns);
    if (pos >= b->len)
        return 0;
    for (x = s; x + 1u < b->nslices && b->slice[x + 1u] <= pos; x++)
        ;
    if (x >= blk_n || b->slice[x + 1u] <= b->slice[x])
        return 0;
    {                                    /* (between two of its BLK_W peaks: so a close view isn't in steps) */
        uint32_t f = (pos - b->slice[x]) * (BLK_W * 16u) / (b->slice[x + 1u] - b->slice[x]), c = f / 16u % BLK_W;
        int32_t a0 = blk_px[x][c], a1 = c + 1u < BLK_W ? blk_px[x][c + 1u] : x + 1u < blk_n ? blk_px[x + 1u][0] : 0;
        return a0 + (a1 - a0) * (int32_t)(f % 16u) / 16;
    }
}
static void ed_draw_slices(uint32_t p, int32_t gy, int32_t gh, uint32_t lo, uint32_t span)
{
    uint8_t wave_max[BLK_N], wave_top = 1u;
    uint8_t row_of[16], row_slice[16];
    uint32_t i, visible = 0u, active = 0u, rows = 0u;
    int32_t row_h, y;
    const pat_t *q = &pats.p[p];
    for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
        const rc_ev_t *e = ed_at(p, i);
        uint32_t op = e->op & (uint8_t)~RC_FRESH, slice;
        if (ed_state(p, e) || op != RC_KEY_DN)
            continue;
        slice = e->a & 15u;
        active |= 1u << slice;
        if (!rp.run) {
            int u = ed_up(p, i);
            uint32_t end = u >= 0 ? ed_at(p, (uint32_t)u)->t : e->t + 1u;
            if (end <= e->t)
                end = e->t + 1u;
            if (e->t < lo + span && end > lo)
                visible |= 1u << slice;
        }
    }
    if (!rp.run && visible)
        active = visible;               /* stopped views expand the slices actually present in the window */
    if (!active)
        active = 0xFFFFu;                /* an empty view keeps the full slice map available */
    for (i = 0; i < 16u; i++)
        row_of[i] = 0xFFu;
    for (i = 16u; i-- > 0u;)
        if (active & (1u << i)) {
            row_of[i] = (uint8_t)rows;
            row_slice[rows++] = (uint8_t)i;
        }
    for (i = 0; i < BLK_N; i++) {
        uint32_t c;
        wave_max[i] = 1u;
        for (c = 0; i < blk_n && c < BLK_W; c++)
            if (blk_px[i][c] > wave_max[i])
                wave_max[i] = blk_px[i][c];
        if (wave_max[i] > wave_top)
            wave_top = wave_max[i];     /* (one scale for all: a key's loop runs on into the slices after it) */
    }
    for (i = 0; i < rows; i++) {
        uint32_t slice = row_slice[i];
        ed_row_geo(gy, gh, i, rows, &y, &row_h);
        if (row_h >= (CH_SEQ_MAP ? 6 : 7))   /* (thinner: the labels would run into each other) */
            ed_slice_label(1, y + (row_h - 5) / 2, slice);
    }
    if (active == 0xFFFFu && !visible) { /* nothing here: what a key does, not sixteen rows of names */
        const char *w = ed_event_edit() ? "EMPTY - A WHITE KEY ADDS A SLICE" : "EMPTY";
        cv_rect(ED_GRID_X + 2, gy + gh / 2 - 4, 4 * (int32_t)text_len(w) + 3, 9, C_BLACK);
        ed_micro_text(ED_GRID_X + 4, gy + gh / 2 - 2, w, C_GRAY);
    }
    for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
        const rc_ev_t *e = ed_at(p, i);
        uint32_t op = e->op & (uint8_t)~RC_FRESH, slice;
        int32_t x0, x1, row, row_y, row_h;
        int u;
        uint16_t color, wave_ink;
        if (ed_state(p, e) || op != RC_KEY_DN)
            continue;
        slice = e->a & 15u;
        if (row_of[slice] == 0xFFu)
            continue;
        row = row_of[slice];
        x0 = ed_x_at(e->t, lo, span);
        u = ed_up(p, i);
        x1 = u >= 0 ? ed_x_at(ed_at(p, (uint32_t)u)->t, lo, span) : x0 + 2;
        if (x1 <= x0)
            x1 = x0 + 2;
        if (x0 < ED_GRID_X)
            x0 = ED_GRID_X;
        if (x1 > ED_GRID_X + ED_GRID_W)
            x1 = ED_GRID_X + ED_GRID_W;
        if (x0 >= ED_GRID_X + ED_GRID_W || x1 <= ED_GRID_X)
            continue;
        ed_row_geo(gy, gh, (uint32_t)row, rows, &row_y, &row_h);
        color = ed_event_edit() && (int32_t)i == ed.ev ? C_WHITE : ed_slice_color(slice);
        cv_rect(x0, row_y + 1, x1 - x0, row_h > 2 ? row_h - 1 : 1, color);
        if (span <= ED_BAR_T && x1 - x0 >= 8 && row_h >= 4 && slice < blk_n) {
            wave_ink = ed_wave_ink(ed_slice_color(slice)); /* complement of the brand-color bar, clear over black */
            for (int32_t wx = x0 + 1; wx < x1 - 1; wx++) {
                int32_t amp = ed_hit_wave(slice, (int32_t)lo + (wx - ED_GRID_X) * (int32_t)span / ED_GRID_W - (int32_t)e->t,
                                          (int32_t)span / ED_GRID_W + 1);
                if (amp < 0) {           /* the key's loop going round: its seam */
                    cv_rect(wx, row_y + 1, 1, row_h > 2 ? row_h - 1 : 1, C_BLACK);
                    continue;
                }
                amp = amp * (row_h - 2) / wave_top;
                cv_rect(wx, row_y + (row_h - amp) / 2, 1, amp < 1 ? 1 : amp, wave_ink);
            }
        }
    }
}
static void ed_draw_auto(uint32_t p, int32_t gy, int32_t gh, uint32_t lo, uint32_t span)
{
    uint32_t i;
    uint32_t row_end[6] = {0u, 0u, 0u, 0u, 0u, 0u};
    const pat_t *q = &pats.p[p];
    static const char *const SHORT[EA_N] = {"BRK", "BPM", "FX", "PADS", "SLICE", "FILT", "GEN", "LAYER", "MOVE"};
    /* Automation is a single event stream. Parameter families are labels on events, not tracks;
     * concurrent changes stack only as much as the current time window requires. */
    for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
        const rc_ev_t *e = ed_at(p, i);
        uint32_t kind = ed_auto_row(e), end_tick, row;
        int32_t x0, x1, yy, rh;
        uint16_t color;
        if (ed_state(p, e) || ed_lane(e) != EF_AUTO)
            continue;
        end_tick = (uint32_t)e->t + RC_TPS / 4u;
        if ((uint32_t)e->t >= lo + span || end_tick <= lo)
            continue;
        for (row = 0; row < 5u && row_end[row] > e->t; row++)
            ;
        if (row >= 5u)
            row = 4u;
        row_end[row] = end_tick;
        x0 = ed_x_at(e->t, lo, span);
        x1 = ed_x_at((int32_t)end_tick, lo, span);
        if (x1 < x0 + 12)
            x1 = x0 + 12;
        if (x0 < ED_GRID_X)
            x0 = ED_GRID_X;
        if (x1 > ED_GRID_X + ED_GRID_W)
            x1 = ED_GRID_X + ED_GRID_W;
        if (x0 >= ED_GRID_X + ED_GRID_W || x1 <= ED_GRID_X)
            continue;
        ed_row_geo(gy, gh, row, 5u, &yy, &rh);
        yy++;
        rh -= 2;
        color = (ed_event_edit() && (int32_t)i == ed.ev) ? C_WHITE : ed_auto_color(kind);
        cv_rect(x0, yy, x1 - x0, rh > 2 ? rh : 2, color);
        if (x1 - x0 >= text_w(&FONT_XS, SHORT[kind]) + 4 && rh >= FONT_XS.h + 2)
            cv_text(x0 + 2, yy + 1, &FONT_XS, SHORT[kind], C_BLACK);
        else if (x1 - x0 >= 3)
            cv_rect(x0 + 1, yy + 1, 1, rh > 3 ? rh - 2 : 1, C_BLACK);
    }
}
static uint32_t ed_rank(uint32_t m, uint32_t s)   /* how many of m's bits are under bit s */
{
    uint32_t n = 0u;
    for (m &= (1u << s) - 1u; m; m &= m - 1u)
        n++;
    return n;
}
/* SHOTS / LOOPS: a row for each of the pack's sounds in the pattern, and for the one a key puts in next (nothing in it
 * yet: all the pack has). A block is as long as its key is held, a loop's as it is on, its bars marked; a shot's thin line
 * is how long it sounds */
static void ed_draw_layer(uint32_t p, int32_t gy, int32_t gh, uint32_t lo, uint32_t span)
{
    uint32_t i, s, has = 0u, rows = 0u;
    int32_t y, h;
    const pat_t *q = &pats.p[p];
    for (i = 0; i < q->n; i += rc_len(ed_at(p, i)))
        if (ed_lane(ed_at(p, i)) == EF_LAYER && !ed_state(p, ed_at(p, i)))
            has |= 1u << ed_snd(ed_at(p, i));
    for (s = 0; !has && s < ED_SNDS; s++)
        rows |= (uint32_t)ed_snd_has(s) << s;
    has |= rows;
    if (ed_snd_ok())
        has |= 1u << ed.sound;
    if (!has) {
        cv_text(ED_GRID_X + 32, gy + gh / 2 - 14, &FONT_T, "NO SHOTS OR LOOPS", C_GRAY);
        cv_text(ED_GRID_X + 32, gy + gh / 2 + 2, &FONT_T, "PACKS: CHOPPAH.APP", C_DIM);
        return;
    }
    for (rows = 0u, s = 0u; s < ED_SNDS; s++)
        rows += has >> s & 1u;
    for (s = 0; s < ED_SNDS; s++)
        if (has >> s & 1u) {
            char t[16] = "";
            const char *nm = ed_snd_label(s);
            ed_row_geo(gy, gh, rows - 1u - ed_rank(has, s), rows, &y, &h);
            if (!nm[0])
                ed_snd_name(s, t);
            else
                text_cat(t, nm);
            t[7] = 0;
            ed_micro_text(4, y + (h - 5) / 2, t, s == ed.sound ? C_WHITE : ed_row_ink(ed_snd_color(s)));
        }
    for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
        const rc_ev_t *e = ed_at(p, i);
        uint32_t end, b;
        int32_t x0, x1, x2;
        uint16_t c;
        int u, sel = ed_event_edit() && (int32_t)i == ed.ev;
        if (ed_lane(e) != EF_LAYER || ed_state(p, e) || ed_tail(p, e))
            continue;
        s = ed_snd(e);
        u = ed_up(p, i);
        end = u >= 0 ? ed_at(p, (uint32_t)u)->t + 1u : ed_is_loop(e) && e->a & 4u ? pat_ticks(p) : e->t + RC_TPS / 4u;
        b = end;
        if (s >= BRK_LY_LOOPS && lyS[s - BRK_LY_LOOPS].d)   /* (the ms it sounds, in ticks) */
            b = e->t + lyS[s - BRK_LY_LOOPS].len * 10u / (lyS[s - BRK_LY_LOOPS].rate / 100u) * set.tempo_x10 / 1250u;
        if (e->t >= lo + span || (end <= lo && b <= lo))
            continue;
        x0 = clamp(ed_x_at(e->t, lo, span), ED_GRID_X, ED_GRID_X + ED_GRID_W);
        x1 = clamp(ed_x_at((int32_t)end, lo, span), x0 + 2, ED_GRID_X + ED_GRID_W);
        x2 = clamp(ed_x_at((int32_t)b, lo, span), x1, ED_GRID_X + ED_GRID_W);
        ed_row_geo(gy, gh, rows - 1u - ed_rank(has, s), rows, &y, &h);
        c = sel && !ed_is_loop(e) ? C_WHITE : ed_snd_color(s);   /* (a loop picked: a white frame, it is wide) */
        cv_rect(x1, y + h / 2, x2 - x1, 1, c);
        if (end <= lo)
            continue;
        cv_rect(x0, y + 1, x1 - x0, h > 2 ? h - 1 : 1, c);
        for (b = (e->t / ED_BAR_T + 1u) * ED_BAR_T; b < end; b += ED_BAR_T)
            if (b > lo && b < lo + span)
                cv_rect(ed_x_at((int32_t)b, lo, span), y + 1, 1, h - 1, rgb_mix(c, C_BLACK, 128u));
        if (h >= FONT_XS.h + 1 && x1 - x0 >= text_w(&FONT_XS, ed_snd_label(s)) + 6)
            cv_text(x0 + 3, y + (h - FONT_XS.h) / 2 + 1, &FONT_XS, ed_snd_label(s), C_BLACK);
        if (sel && ed_is_loop(e) && h > 4) {
            cv_frame(x0, y + 1, x1 - x0, h - 1, C_WHITE);
            cv_frame(x0 + 1, y + 2, x1 - x0 - 2, h - 3, C_WHITE);
        }
    }
}
#if CH_BASS_SESSION
/* BASS: a piano roll of the pattern's notes, a row a semitone (an octave at the least), each block as long as its note
 * plays (to its up), its name in it where there is room; the note a key puts in next lit on the left */
static void ed_draw_bass(uint32_t p, int32_t gy, int32_t gh, uint32_t lo, uint32_t span)
{
    const pat_t *q = &pats.p[p];
    uint32_t i, nlo = ed.bnote, nhi = ed.bnote, rows, r;
    for (i = 0; i < q->n; i += rc_len(ed_at(p, i)))
        if ((ed_at(p, i)->op & (uint8_t)~RC_FRESH) == RC_BASS_DN && !ed_state(p, ed_at(p, i))) {
            uint32_t v = ed_at(p, i)->a & 127u;
            nlo = v < nlo ? v : nlo;
            nhi = v > nhi ? v : nhi;
        }
    if (nhi - nlo < 11u) {               /* (an octave at the least, around them) */
        uint32_t pad = 11u - (nhi - nlo);
        nlo = nlo > pad / 2u ? nlo - pad / 2u : 0u;
        nhi = nlo + 11u;
    }
    rows = nhi - nlo + 1u;
    for (r = 0; r < rows; r++) {         /* the rows: Cs marked, the next note lit */
        int32_t y, h;
        uint32_t n = nhi - r;
        ed_row_geo(gy, gh, r, rows, &y, &h);
        if (n % 12u == 0u || n == ed.bnote) {
            char t[8];
            note_text((int32_t)n, t);
            if (h >= 6)
                ed_micro_text(4, y + (h - 5) / 2, t, n == ed.bnote ? C_WHITE : rgb_mix(ED_ICE, C_BLACK, 110u));
            cv_rect(ED_GRID_X, y + h - 1, ED_GRID_W, 1, rgb_mix(C_LINE, C_BLACK, n % 12u ? 200u : 120u));
        }
    }
    for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
        const rc_ev_t *e = ed_at(p, i);
        uint32_t end, n;
        int32_t x0, x1, y, h;
        int u, sel = ed_event_edit() && (int32_t)i == ed.ev;
        if ((e->op & (uint8_t)~RC_FRESH) != RC_BASS_DN || ed_state(p, e))
            continue;
        u = ed_up(p, i);
        end = u >= 0 ? ed_at(p, (uint32_t)u)->t + 1u : pat_ticks(p);
        if (e->t >= lo + span || end <= lo)
            continue;
        n = e->a & 127u;
        x0 = clamp(ed_x_at(e->t, lo, span), ED_GRID_X, ED_GRID_X + ED_GRID_W);
        x1 = clamp(ed_x_at((int32_t)end, lo, span), x0 + 2, ED_GRID_X + ED_GRID_W);
        ed_row_geo(gy, gh, nhi - n, rows, &y, &h);
        cv_rect(x0, y, x1 - x0, h > 1 ? h - 1 : 1, sel ? C_WHITE : ED_ICE);
        if (x1 - x0 > 2 && h > 3)        /* (its start) */
            cv_rect(x0, y, 1, h - 1, sel ? C_HI : RGB(60, 84, 118));
        if (e->a & RC_BASS_EXACT && x1 - x0 > 5 && h > 4)   /* (the split's: a dot, at its tick) */
            cv_rect(x0 + 2, y + (h - 1) / 2, 2, 1, C_BLACK);
        if (h >= 6 && x1 - x0 >= 14) {
            char t[8];
            note_text((int32_t)n, t);
            if (x1 - x0 >= (int32_t)text_len(t) * 4 + 4)
                ed_micro_text(x0 + 3, y + (h - 5) / 2, t, C_BLACK);
        }
    }
}
#endif
static int ed_overview_event(uint32_t p, const rc_ev_t *e, uint32_t *track, uint32_t *subrow, uint16_t *color)
{
    uint32_t op = e->op & (uint8_t)~RC_FRESH, lane = ed_lane(e);
    if (ed_state(p, e))
        return 0;
    if (lane == EF_SLICES && op == RC_KEY_DN) {
        uint32_t slice = e->a & 15u;
        *track = lane;
        *subrow = 15u - slice;
        *color = ed_slice_color(slice);
    } else if (lane == EF_PADS && (op == RC_PAD_DN || op == RC_PFX)) {
        uint32_t pad = e->a & 15u;
        *track = lane;
        *subrow = 0u;                /* all FX pads share one overview event lane */
        *color = ed_pad_color(pad);
    } else if (lane == EF_LAYER && !ed_tail(p, e)) {
        *track = lane;
        *subrow = CH_SEQ_ROLLS ? ED_SNDS - 1u - ed_snd(e) : 0u;   /* (a row a sound, a semitone: ed_ov_rolls) */
        *color = ed_snd_color(ed_snd(e));
#if CH_BASS_SESSION
    } else if (lane == EF_BASS && op == RC_BASS_DN) {
        *track = lane;
        *subrow = CH_SEQ_ROLLS ? 127u - (e->a & 127u) : 0u;
        *color = ED_ICE;
#endif
    } else if (lane == EF_AUTO) {
        *track = lane;
        *subrow = 0u;                /* automation parameters are labels, not permanent sub-lanes */
        *color = ed_auto_color(ed_auto_row(e));
    } else
        return 0;
    return 1;
}
static void ed_overview_col(uint32_t bar, uint32_t first, uint32_t count, int32_t *x, int32_t *w)
{
    uint32_t col = bar - first;
    int32_t x0 = ED_OV_X + (int32_t)(col * (uint32_t)ED_OV_W / count);
    int32_t x1 = ED_OV_X + (int32_t)((col + 1u) * (uint32_t)ED_OV_W / count);
    *x = x0;
    *w = x1 - x0;
}
static uint32_t ed_chain_rank(uint32_t pattern)
{
    uint32_t i;
    for (i = 0; i < set.seq_chain_len; i++)
        if (set.seq_chain[i] == pattern)
            return i + 1u;
    return 0u;
}
#if CH_SEQ_ROLLS
/* the overview's piano rolls (TE-25): the rows SHOTS / LOOPS and BASS need, from the whole session, so they stay where
 * they are from page to page. *snds: the sounds used, a bit each; the return: the highest note's row, *n rows from there,
 * an octave at the least */
static int32_t ed_ov_rolls(uint32_t *snds, int32_t *n)
{
    uint32_t p, i, track, sub;
    int32_t a = 127, b = 0;
    uint16_t c;
    *snds = 0u;
    for (p = 0; p < NPAT; p++)
        for (i = 0; i < pats.p[p].n; i += rc_len(ed_at(p, i)))
            if (ed_overview_event(p, ed_at(p, i), &track, &sub, &c)) {
                if (track == EF_LAYER)
                    *snds |= 1u << sub;
#if CH_BASS_SESSION
                if (track == EF_BASS) {
                    a = (int32_t)sub < a ? (int32_t)sub : a;
                    b = (int32_t)sub > b ? (int32_t)sub : b;
                }
#endif
            }
    *n = b - a + 1;
    if (*n < 12) {
        a -= (12 - *n) / 2;
        *n = 12;
    }
    return a;
}
#endif
static void ed_draw_session_overview(const brk_status_t *st)
{
    static const uint8_t ORDER[EF_N - 1] = {EF_SLICES, EF_PADS, EF_LAYER,
#if CH_BASS_SESSION
                                            EF_BASS,
#endif
                                            EF_AUTO};
    uint8_t visible[EF_N] = {0u};
#if !CH_SEQ_ROLLS
    uint8_t row_slot[EF_N] = {0u};
#endif
    int32_t row_y[EF_N] = {0}, row_h[EF_N] = {0};
    uint32_t p, i, track, subrow, shown = 0u, k, first, count, end, p0, p1;
    int32_t body_y = ED_TRACK_TOP + ED_OV_HEAD, body_h = ED_TRACK_BOTTOM - body_y;
#if CH_SEQ_ROLLS
    uint32_t snds, units = 0u;
    int32_t bass_n, bass_top = ed_ov_rolls(&snds, &bass_n);
#endif
    ed_overview_window(&first, &count);
    end = first + count;
    p0 = first / RC_BARS_MAX;
    p1 = (end - 1u) / RC_BARS_MAX;
    cv_rect(4, ED_TRACK_TOP, 232, ED_TRACK_BOTTOM - ED_TRACK_TOP, C_BLACK);

    /* Each pattern owns a fixed eight-bar slot. Short patterns and empty slots leave blank space; later patterns
     * never slide left when one is shorter or empty. */
    for (p = p0; p <= p1; p++) {
        const pat_t *q = &pats.p[p];
        for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
            uint32_t bar = p * RC_BARS_MAX + ed_at(p, i)->t / ED_BAR_T;
            uint16_t color;
            if (ed_at(p, i)->t < pat_ticks(p) && bar >= first && bar < end &&
                ed_overview_event(p, ed_at(p, i), &track, &subrow, &color))
                visible[track] = 1u;
        }
    }
    for (k = 0; k < EF_N - 1u; k++)
        if (visible[ORDER[k]]) {
#if CH_SEQ_ROLLS
            units += ED_OV_UNITS(ORDER[k]);
            shown++;
#else
            row_slot[ORDER[k]] = (uint8_t)shown++;
#endif
        }

    /* Each column is one bar. Pattern boundaries are stronger than the inner bar guides. */
    for (i = first; i < end; i++) {
        uint32_t local = i % RC_BARS_MAX;
        int32_t x, w;
        int selected = i == ed.session_bar;
        ed_overview_col(i, first, count, &x, &w);
        if (selected)
            cv_rect(x, body_y, w, body_h, rgb_mix(C_HI, C_BLACK, 224u));
        cv_rect(x, body_y, 1, body_h, local == 0u ? C_LINE : rgb_mix(C_LINE, C_BLACK, 128u));
    }

    /* Pattern headers span their complete eight-bar slots, so P1..P16 remain legible even at the full 128-bar zoom. */
    for (p = p0; p <= p1; p++) {
        int32_t x, w, last_x, last_w;
        char t[4], rank_text[4];
        uint16_t bg, ink;
        uint32_t rank = ed_chain_rank(p);
        int queued_flash = ed.queued == (int8_t)p && ((plat_ms() / 180u) & 1u) == 0u;
        ed_overview_col(p * RC_BARS_MAX, first, count, &x, &w);
        ed_overview_col(p * RC_BARS_MAX + RC_BARS_MAX - 1u, first, count, &last_x, &last_w);
        w = last_x + last_w - x;
        if (queued_flash) {
            bg = C_WHITE;
            ink = C_BLACK;
        } else if (p == ed.pat) {
            bg = C_HI;
            ink = C_BLACK;
        } else if (rp.run && p == set.pattern % NPAT) {
            bg = C_BLOCK;
            ink = C_HI;
        } else {
            bg = C_BLACK;
            ink = C_DIM;
        }
        cv_rect(x, ED_TRACK_TOP, w, ED_OV_HEAD - 1, bg);
        t[0] = 'P';
        int_text((int32_t)p + 1, t + 1);
        if (w >= (int32_t)text_len(t) * 4)
            ed_micro_text(x + (w - (int32_t)text_len(t) * 4) / 2, ED_TRACK_TOP + 2, t, ink);
        if (rank && w >= 20) {
            int_text((int32_t)rank, rank_text);
            ed_micro_text(x + 1, ED_TRACK_TOP + 1, rank_text, ink == C_BLACK ? C_BLACK : C_HI);
        }
        if (ed.loop_pat == (int8_t)p && !ed.zoom)   /* (closer, the bars' numbers are there) */
            ed_micro_text(x + 1, ED_TRACK_TOP + 7, "L", ink);
        for (i = p * RC_BARS_MAX; i < (p + 1u) * RC_BARS_MAX; i++) {
            int32_t bx, bw;
            char bar_text[4];
            ed_overview_col(i, first, count, &bx, &bw);
            int_text((int32_t)(i % RC_BARS_MAX) + 1, bar_text);
            if (bw >= (int32_t)text_len(bar_text) * 4 + 2)
                ed_micro_text(bx + (bw - (int32_t)text_len(bar_text) * 4) / 2, ED_TRACK_TOP + 8,
                              bar_text, ink);
        }
    }
    if (ed.loop_pat >= 0) {              /* a nudge: an amber line over its bars */
        uint32_t lo = (uint32_t)ed.loop_pat * RC_BARS_MAX + ed.loop_lo / ED_BAR_T, hi = lo + (ed.loop_len + ED_BAR_T - 1u) / ED_BAR_T;
        for (i = lo < first ? first : lo; i < hi && i < end; i++) {
            int32_t x, w;
            ed_overview_col(i, first, count, &x, &w);
            cv_rect(x, body_y, w, 3, C_HI);
        }
    }
    if (!shown) {
        cv_text(8, body_y + body_h / 2 - 5, &FONT_T, "NO RECORDED TRACKS", C_DIM);
    } else {
        int32_t gap = shown > 1u ? ED_OV_GAP : 0;
        int32_t rows_h = body_h - (int32_t)(shown - 1u) * gap;
#if CH_SEQ_ROLLS
        int32_t at = body_y;
#endif
        for (k = 0; k < EF_N - 1u; k++) {
            const char *name;
            uint16_t color;
            uint32_t lane = ORDER[k];
            int32_t y, h;
            if (!visible[lane])
                continue;
#if CH_SEQ_ROLLS
            y = at;                      /* (a piano roll is two and a half times a line) */
            h = (int32_t)(ED_OV_UNITS(lane) * (uint32_t)rows_h / units);
            at += h + gap;
#else
            ed_row_geo(body_y, rows_h, row_slot[lane], shown, &y, &h);
            y += (int32_t)row_slot[lane] * gap;
#endif
            row_y[lane] = y;
            row_h[lane] = h;
            name = ED_OV_LANE[lane];
            color = lane == ed.focus || ed.focus == EF_ALL ? C_WHITE : ed_lane_color(lane);
            ed_micro_text(2, y + (h - 5) / 2, name, color);
            if (ed.ask.kind && (ed.ask.kind >= EQ_PAT || color == C_WHITE)) {   /* a clear asked: its part of the rows */
                const int32_t f = (int32_t)(first * ED_BAR_T), c = (int32_t)(count * ED_BAR_T / 2u);
                ed_red(ED_OV_X + ((int32_t)ed.ask.lo - f) * (ED_OV_W / 2) / c, ED_OV_X + ((int32_t)ed.ask.hi - f) * (ED_OV_W / 2) / c,
                       ED_OV_X, ED_OV_X + ED_OV_W, y, h);
            }
        }
        for (p = p0; p <= p1; p++) {
            const pat_t *q = &pats.p[p];
            for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
                uint32_t tick = p * RC_BARS_MAX * ED_BAR_T + ed_at(p, i)->t;
                uint32_t bar = tick / ED_BAR_T;
                uint16_t color;
                int32_t px, py, ih, iw, bh = 2;
                uint32_t rows;
                if (ed_at(p, i)->t >= pat_ticks(p) || bar < first || bar >= end ||
                    !ed_overview_event(p, ed_at(p, i), &track, &subrow, &color) || !visible[track])
                    continue;
                rows = track == EF_SLICES ? 16u : 1u; /* FX and automation share one lane; slices retain their 16 roles */
                ih = row_h[track] - 4;
                if (ih < 1)
                    ih = 1;
#if CH_SEQ_ROLLS
                if (track == EF_LAYER) {
                    rows = ed_rank(snds, ED_SNDS);
                    subrow = ed_rank(snds, subrow);
                }
#if CH_BASS_SESSION
                if (track == EF_BASS) {
                    rows = (uint32_t)bass_n;
                    subrow -= (uint32_t)bass_top;
                }
#endif
                if (rows > 1u)           /* (few rows: blocks as high as they allow, to 6) */
                    bh = clamp(ih / (int32_t)rows - 1, 2, 6);
                else                     /* (a line's: on the line, beside its name) */
                    subrow = 1u, rows = 2u;
#endif
                py = row_y[track] + 2 + (int32_t)(subrow * (uint32_t)ih / rows);
                px = ED_OV_X + (int32_t)((tick - first * ED_BAR_T) * (uint32_t)ED_OV_W /
                                          (count * ED_BAR_T));
                if (px >= ED_OV_X + ED_OV_W)
                    px = ED_OV_X + ED_OV_W - 1;
                iw = 2;
                if (track == EF_LAYER ? ed_is_loop(ed_at(p, i)) : track > EF_AUTO) {   /* (a loop, a bass note: as long as it plays) */
                    int u = ed_up(p, i);
                    if (u >= 0)
                        iw = clamp((int32_t)((uint32_t)(ed_at(p, (uint32_t)u)->t - ed_at(p, i)->t) * (uint32_t)ED_OV_W /
                                             (count * ED_BAR_T)), 2, ED_OV_X + ED_OV_W - px);
                }
                cv_rect(px, py, iw, bh, ed.ask.kind && ed_asked(p, ed_at(p, i)) ? C_WHITE : color);
            }
        }
    }

    /* The playhead spans pattern slots, not the current pattern's local eight-bar window. */
    if (rp.run) {
        int32_t now = rc_tick(st) - (int32_t)rp.t0;
        if (now >= 0) {
            uint32_t tick = (set.pattern % NPAT) * RC_BARS_MAX * ED_BAR_T + (uint32_t)now;
            uint32_t lo = first * ED_BAR_T, hi = end * ED_BAR_T;
            if (tick >= lo && tick < hi) {
                int32_t x = ED_OV_X + (int32_t)((tick - lo) * (uint32_t)ED_OV_W / (count * ED_BAR_T));
                cv_rect(x, body_y, 2, body_h, C_HI);
            }
        }
    }
}
static void ed_draw_rec_card(int32_t y, int32_t h)
{
    uint32_t i;
    char value[24];
    static const uint8_t X[4] = {8u, 124u, 8u, 124u}, Y[4] = {18u, 18u, 54u, 54u};
    cv_text(8, y + 2, &FONT_T, "RECORDING SETUP", C_HI);
    for (i = 0; i < 4u; i++) {
        value[0] = 0;
        ed_rec_value((int)i, value);
        cv_rect(X[i], y + Y[i], 106, 29, C_BLOCK);
        cv_text(X[i] + 4, y + Y[i] + 2, &FONT_XS, ED_REC_K[i], C_DIM);
        cv_text(X[i] + 4, y + Y[i] + 13, &FONT_T, value, C_WHITE);
    }
    cv_text(8, y + h - 14, &FONT_XS, set.rec_mode == RM_NEW ? "REC, THEN PLAY OR MIDI START" : "REC OVERDUBS WHILE PLAYING", C_GRAY);
}
static void ed_draw_body(const brk_status_t *st, uint32_t p, uint32_t track)
{
    int32_t head, by, gy, gh;
    uint32_t lo, span;
    ed_track_geo(track, &head, &by);
    if (ed.lvl == ED_SESSION && ed.recit) {   /* (the card alone: no bars, grid or playhead under it) */
        ed_draw_rec_card(by, ED_TRACK_BODY);
        return;
    }
    ed_draw_time_base(st, p, by, ED_TRACK_BODY, &gy, &gh, &lo, &span);
    if (track == EF_PADS)
        ed_draw_pads(p, gy, gh, lo, span);
    else if (track == EF_SLICES)
        ed_draw_slices(p, gy, gh, lo, span);
    else if (track == EF_LAYER)
        ed_draw_layer(p, gy, gh, lo, span);
#if CH_BASS_SESSION
    else if (track == EF_BASS)
        ed_draw_bass(p, gy, gh, lo, span);
#endif
    else
        ed_draw_auto(p, gy, gh, lo, span);
    ed_draw_playhead(st, p, gy, gh, lo, span);
    (void)head;
}
#if CH_SEQ_MAP
/* the map over the open track (TE-24): the session's sixteen patterns, each filled as far as it has bars; under them the
 * pattern's eight bars, the open track's events in them, what the grid shows framed, the playhead. A short pattern's
 * blank bars are part of it: where the session goes through them (ORDER) they say so, lit while it is there */
static void ed_draw_map(const brk_status_t *st, uint32_t p)
{
    const int32_t top = ED_TRACK_TOP + 1, y = top + 5, h = 12;
    const pat_t *q = &pats.p[p];
    uint32_t i, bars = pat_bars(p), span = ed_view_span(p), lo = ed_view_lo(p, st), at = ed_place(), track, sub;
    int32_t now = rp.run && set.pattern % NPAT == p ? rc_tick(st) - (int32_t)rp.t0 : -1, x, w;
    char t[8] = "P";
    uint16_t c;
    if (y + h + cv_oy <= 0)     /* (the first strip's only) */
        return;
    if (now >= (int32_t)ED_SLOT_T)
        now = -1;
    for (i = 0; i < NPAT; i++) {         /* the session */
        x = ED_GRID_X + (int32_t)(i * ED_GRID_W / NPAT);
        cv_rect(x, top, ED_GRID_W / NPAT - 1, 3, i == p ? rgb_mix(C_HI, C_BLACK, 160u) : C_BLOCK);
        cv_rect(x, top, (int32_t)(pats.p[i].bars * (ED_GRID_W / NPAT - 1u) / RC_BARS_MAX), 3, i == p ? C_HI : C_GRAY);
    }
    if (ed_follows(p) && now >= 0)
        at = (uint32_t)now;
    int_text((int32_t)p + 1, t + 1);     /* where: the pattern, the bar (the playhead's, or the place picked) */
    ed_micro_text(5, top, t, C_HI);
    t[0] = 0;
    text_cat(t, "BAR ");
    int_text((int32_t)(at / ED_BAR_T) + 1, t + 4);
    ed_micro_text(5, y + 4, t, C_GRAY);
    for (i = 0; i < RC_BARS_MAX; i++) {
        x = ED_GRID_X + (int32_t)i * (ED_GRID_W / RC_BARS_MAX);
        cv_rect(x, y, ED_GRID_W / RC_BARS_MAX - 1, h, i < bars ? C_BLOCK : rgb_mix(C_BLOCK, C_BLACK, 144u));
    }
    x = ED_GRID_X + (int32_t)(lo * ED_GRID_W / ED_SLOT_T);   /* the view: lit, framed over the events */
    w = (int32_t)(span * ED_GRID_W / ED_SLOT_T);
    if (w < 4) {                         /* (close up: still seen) */
        x -= (4 - w) / 2;
        w = 4;
    }
    x = clamp(x, ED_GRID_X, ED_GRID_X + ED_GRID_W - w);
    cv_rect(x, y, w, h, rgb_mix(C_HI, C_BLACK, 176u));
    for (i = 0; i < q->n; i += rc_len(ed_at(p, i))) {
        const rc_ev_t *e = ed_at(p, i);
        if (e->t >= pat_ticks(p) || !ed_overview_event(p, e, &track, &sub, &c) || track != ed.focus)
            continue;
        if (ed_event_edit() && (int32_t)i == ed.ev)
            c = C_WHITE;
        if (track == EF_SLICES)
            cv_rect(ED_GRID_X + (int32_t)(e->t * ED_GRID_W / ED_SLOT_T), y + 1 + (int32_t)(sub * 9u / 15u), 2, 1, c);
        else
            cv_rect(ED_GRID_X + (int32_t)(e->t * ED_GRID_W / ED_SLOT_T), y + 4, 2, 4, c);
    }
    if (bars < RC_BARS_MAX && ed_slot_bars(p) > bars)
        ed_micro_text(ED_GRID_X + (int32_t)(bars + RC_BARS_MAX) * (ED_GRID_W / RC_BARS_MAX) / 2 - 20, y + 4, "BREAK ONLY",
                      now >= (int32_t)pat_ticks(p) ? C_HI : C_GRAY);
    cv_frame(x, y, w, h, C_WHITE);
    if (now >= 0)
        cv_rect(ED_GRID_X + (int32_t)((uint32_t)now * ED_GRID_W / ED_SLOT_T), y, 1, h, th_warn);
}
static void ed_draw_tabs(uint32_t p)     /* the tracks, the open one lit: in its colour where it has something */
{
    static const uint8_t X[] = {0u, 5u, 41u, 73u, 133u, 181u};   /* (EF_*'s order) */
    int32_t y = ED_TRACK_BOTTOM - ED_TABS_H;
    uint32_t i, k, has = 0u;
    if (y + cv_oy >= 60)
        return;
    for (i = 0; i < pats.p[p].n; i += rc_len(ed_at(p, i)))
        if (!ed_state(p, ed_at(p, i)))
            has |= 1u << ed_lane(ed_at(p, i));
    cv_rect(4, y, 232, ED_TABS_H, C_BLACK);
    for (k = 1u; k < EF_N; k++) {
        if (k == ed.focus)
            cv_rect(X[k] - 1, y + 1, 4 * (int32_t)text_len(ED_LANE[k]) + 1, 7, C_BLOCK_HI);
        ed_micro_text(X[k], y + 2, ED_LANE[k], k == ed.focus ? C_BLACK : has >> k & 1u ? ed_lane_color(k) : C_DIM);
    }
}
#endif
static void ed_scene(const brk_status_t *st)
{
    uint32_t track, p = ed.pat;
    if (ed_overview() && !ed.recit) {
        ed_draw_session_overview(st);
        return;
    }
#if CH_SEQ_MAP
    if (ed_map_on()) {
        ed_draw_map(st, p);
        ed_draw_header(p, ed.focus);
        ed_draw_body(st, p, ed.focus);
        ed_draw_tabs(p);
        return;
    }
#endif
    for (track = 1u; track < EF_N; track++)
        ed_draw_header(p, track);
    if (ed.focus != EF_ALL)
        ed_draw_body(st, p, ed.focus);
}

static int ed_session_next(uint32_t current, uint32_t *next)
{
    const pat_t *q;
    uint32_t i;
    if (!ed.route_active || rc.on || ui.rec)
        return 0;
    current %= NPAT;
    if (set.seq_route == ED_ROUTE_LINKS) {
        q = &pats.p[current];
        *next = q->bars && q->next < NPAT ? q->next : current;
    } else if (set.seq_route == ED_ROUTE_CUSTOM && set.seq_chain_len) {
        for (i = 0; i < set.seq_chain_len && set.seq_chain[i] != current; i++)
            ;
        *next = set.seq_chain[i < set.seq_chain_len ? (i + 1u) % set.seq_chain_len : 0u];
    } else
        *next = (current + 1u) % NPAT;
    return 1;
}
static int ed_session_launch_due(uint32_t now, uint32_t *next)
{
    if (ed.queued < 0 || !rp.run || rc.on || ui.rec || (int32_t)(now - ed.queue_at) < 0)
        return 0;
    *next = (uint32_t)ed.queued;
    return 1;
}
/* what begins next, at tick b (the pattern's end) or a launch before it: its take's break asked for in the bar before */
static void ed_look_ahead(int32_t now, uint32_t b)
{
    uint32_t cur = set.pattern % NPAT, nx = cur;
    if (rc.on || ui.rec || ed_looping())
        return;
    if (ed.queued >= 0 && (int32_t)(ed.queue_at - b) <= 0)
        rp_look_ahead((uint32_t)ed.queued, 1, now, ed.queue_at);
    else if (pat_next >= 0)
        rp_look_ahead((uint32_t)pat_next, (uint32_t)pat_next != cur, now, b);
    else {
        if (!ed_session_next(cur, &nx) && pats.p[cur].bars && pats.p[cur].next < NPAT)
            nx = pats.p[cur].next;
        rp_look_ahead(nx, 0, now, b);
    }
}
static void ed_session_launched(uint32_t next)
{
    ed.queued = -1;                      /* (the break: from its bar 1 with the pattern, rp_begin's ed_align) */
    if (ed_asking()) {             /* (a clear on the screen: the view stays; with the playhead after it) */
        ed.ask_hold = 0u;
        return;
    }
    ed.pat = (uint8_t)(next % NPAT);
    ed.hold = 0u;
    ed.ev = -1;
    ed.placed = 0u;
    ed_goto(0u);
    if (ed_event_edit())
        ed_pick();
    ed.recit = 0u;
    redraw_bf();
}
static void ed_session_stopped(void)
{
    if (ed.queued >= 0) {
        set.pattern = (uint8_t)ed.queued;
        ed.pat = set.pattern;
        ed.queued = -1;
        pat_apply();
        set_dirty = 1u;
    }
    if (ed.perf_ready) {
        ed.loop_pat = ed.press_key = -1;
        ed.loop_shift = 0u;
        pat_apply();
    }
    redraw_bf();
}

static void draw_edit(const brk_status_t *st)
{
    /* The shared canvas holds at most 60 rows. SUPER draws all 212 main-view rows in four safe bands so the old
     * effect-pad strip cannot remain underneath the editor. */
    static const uint8_t TOP[4] = {44u, 104u, 164u, 0u}, H[4] = {60u, 60u, 28u, 0u};
    static const uint8_t ST[4] = {0u, 60u, 120u, 180u}, SH[4] = {60u, 60u, 60u, 32u};
    int super = ed_superzoom();
    const uint8_t *top = super ? ST : TOP, *height = super ? SH : H;
    uint32_t count = super ? 4u : 3u;
    static uint8_t was;
    uint32_t b;
    if (was && !super) {                 /* out of SUPER: the two rows between the header and the tabs are nobody's */
        cv_strip(2);
        cv_blit(0, 28);
    }
    was = (uint8_t)super;
    for (b = 0; b < count; b++) {
        cv_strip(height[b]);
        cv_oy = -(int32_t)top[b];
        ed_scene(st);
        cv_oy = 0;
        cv_blit(0, top[b]);
    }
}
static int ed_keys(void) { return ui.page == PG_SEQ && !rc.on && !ui.rec && ed.road < 2u; }   /* the white keys edit (recording:
                                          * they play, as everywhere) */
static void ed_frame(const brk_status_t *st)   /* every frame on SEQ: follow the playhead (SESSION, PATTERN) */
{
    static uint32_t drawn_at, perf_drawn_at;
    int run = rp.run != 0u;
    uint32_t now = plat_ms();
    int session = ui.page == PG_SEQ && ed.lvl == ED_SESSION && !ed.recit;
    if (ed.perf_ready && ed.press_key >= 0 && !(ui.keys & 1u << WK[(uint32_t)ed.press_key]))
        ed_press_end();                  /* (let go on another page, or while recording) */
    if (ed_keys() && ed.press_key >= 0 && !ed.press_long && now - ed.press_at >= 300u)
        ed_loop_on();
    if (ed.loop_shift && set.gen.complexity > 0.0f) {   /* (the GENERATOR turned up: the break is its own again) */
        ed.loop_shift = 0u;
        pat_apply();
    }
    if (session) {
        if (!ed.fx_applied) {
            brk_fx_set_wet_override_ctx(ch_fx, (float)ed.fx_amount * 0.01f);
            ed.fx_applied = 1u;
        }
        if (ed.queued >= 0 && now - perf_drawn_at >= 125u) {
            perf_drawn_at = now;
            ui.redraw |= RG_BLOCKS;
        }
    } else if (ed.fx_applied) {
        brk_fx_set_wet_override_ctx(ch_fx, -1.0f);
        ed.fx_applied = 0u;
    }
    if (ui.page != PG_SEQ) {
        if (ed_asking())
            ed_ask_off();                /* (another page came up by itself) */
        return;
    }
    if (ed.loop_pat >= 0 && now - perf_drawn_at >= 60u) {
        perf_drawn_at = now;
        ui.redraw |= RG_BLOCKS;
    }
    if (run && !ed.ran && !ed_event_edit() && !ed.ask.kind)
        ed.hold = 0u;                    /* (PLAY lets the overview follow; selected events keep the edit view) */
    ed.ran = (uint8_t)run;
    if (!run || ed.lvl > ED_PATTERN)
        return;
    if (ed_event_edit()) {
        if (ed.pat == set.pattern % NPAT && (uint32_t)(plat_ms() - drawn_at) >= 33u) {
            drawn_at = plat_ms();
            ui.redraw |= RG_BLOCKS;
        }
        return;
    }
    if (ed.hold && ed.pat == set.pattern % NPAT && rp.run && !ed_asking()) {   /* (walked away while playing: the
                                          * playhead come to the bar picked, the view goes with it again) */
        int32_t at = rc_tick(st) - (int32_t)rp.t0;
        if (at >= 0 && (uint32_t)at / ED_BAR_T == ed.bar && (ed.lvl == ED_SESSION || ed.lvl == ED_PATTERN))
            ed.hold = 0u;
    }
    if (ed.hold)
        return;
    if (ed.pat != set.pattern % NPAT || (ed.lvl == ED_PATTERN && st->steps) ||
        (ed.lvl == ED_SESSION && rp.run && !ed.hold)) {
        int32_t now = rc_tick(st) - (int32_t)rp.t0;
        uint32_t bar = now > 0 ? (uint32_t)now / ED_BAR_T : 0u;
        if (ed.pat != set.pattern % NPAT || (ed.lvl == ED_PATTERN && bar != ed.bar && bar < pat_bars(ed.pat)) ||
            (ed.lvl == ED_SESSION && rp.run && !ed.hold)) {
            ed.pat = (uint8_t)(set.pattern % NPAT);
            ed_goto(bar < pat_bars(ed.pat) || (ed_overview() && bar < RC_BARS_MAX) ? bar * ED_BAR_T : 0u);
            redraw_bf();
        }
    }
    if (run && ed.pat == set.pattern % NPAT && (uint32_t)(plat_ms() - drawn_at) >= 33u) {
        drawn_at = plat_ms();
        ui.redraw |= RG_BLOCKS;           /* the piano-roll playhead moves with playback, about 30 fps */
    }
}
/* the white keys' lights, each its part of the view (ed_key): lit where the open track has something (64-16 bars: the
 * place), the place picked dim, blinking on a slice; the playhead's flipped. 128 bars: the pattern playing lit, a queued
 * one flashing, the recorded and the chained ones dim. -> lit; *dim the dim ones */
static uint32_t ed_lit(uint32_t *dim)
{
    uint32_t m = 0u, d = 0u, i, a, n, p = ed.pat, flash = (plat_ms() / 180u) & 1u;
    brk_status_t st;
    int32_t now;
    brk_status_ctx(ch_engine, &st);
    now = rp.run ? rc_tick(&st) - (int32_t)rp.t0 : -1;
    if (ed_overview() && (ed.recit || !ed.zoom)) {
        for (i = 0; i < NPAT; i++)
            if (pats.p[i].bars || (!ed.recit && (ed_chain_rank(i) || ed.queued == (int8_t)i)))
                d |= 1u << i;
        if (ed.recit) {
            *dim = 0u;
            return d;
        }
        m = 1u << (rp.run ? set.pattern % NPAT : p);
        if (ed.queued >= 0 && !flash)
            m |= 1u << (uint32_t)ed.queued;
    } else if (ed_overview()) {
        ed_overview_window(&a, &n);
        for (i = 0; i < 16u; i++) {
            uint32_t bar = a + i * n / 16u;
            if (bar % RC_BARS_MAX < pats.p[bar / RC_BARS_MAX].bars)
                d |= 1u << i;
        }
        m = 1u << (ed.session_bar - a) * 16u / n;
        if (ed.loop_pat >= 0)            /* (a nudge's bars lit) */
            for (i = 0; i < 16u; i++) {
                int32_t t = (int32_t)((a + i * n / 16u) * ED_BAR_T) - (int32_t)((uint32_t)ed.loop_pat * RC_BARS_MAX * ED_BAR_T + ed.loop_lo);
                if (t < (int32_t)ed.loop_len && t + (int32_t)(n / 16u * ED_BAR_T) > 0)
                    m |= 1u << i;
            }
        i = set.pattern % NPAT * RC_BARS_MAX + (uint32_t)now / ED_BAR_T;
        if (now >= 0 && ed.hold && !ed_looping() && i >= a && i < a + n)
            m ^= 1u << (i - a) * 16u / n;
    } else {
        a = ed_view_lo(p, &st);
        n = ed_view_span(p);
        for (i = 0; i < pats.p[p].n && ed_at(p, i)->t < a + n; i += rc_len(ed_at(p, i)))
            if (ed_at(p, i)->t >= a && ed_selectable(p, ed_at(p, i)))
                m |= 1u << (ed_at(p, i)->t - a) * 16u / n;
        i = ed_place();
        if (!ed_follows(p) && i >= a && i < a + n) {
            i = 1u << (i - a) * 16u / n;
            d = i;
            if (flash)
                m &= ~i;
        }
        if (ed.loop_pat == (int8_t)p)    /* (a nudge's keys lit) */
            for (i = 0; i < 16u; i++)
                if (ed_cell_at(i, a, n) >= ed.loop_lo && ed_cell_at(i, a, n) < (uint32_t)ed.loop_lo + ed.loop_len)
                    m |= 1u << i;
        if (set.pattern % NPAT == p && now >= (int32_t)a && now < (int32_t)(a + n) && !ed_looping()) {
            i = 1u << ((uint32_t)now - a) * 16u / n;
            m ^= i;
            d &= ~i;
        }
    }
    *dim = d & ~m;
    return m;
}
/* SEL + REC on SEQ: a punch on what is framed (SESSION: the pattern; else the bar), or off (ui/rec.c rc_punch) */
static void ed_punch(void)
{
    uint32_t p = ed.pat;
    if (ed.lvl == ED_SESSION)
        rc_punch(p, 0u, pat_ticks(p));
    else
        rc_punch(p, (uint32_t)ed.bar * ED_BAR_T, ((uint32_t)ed.bar + 1u) * ED_BAR_T);
}
