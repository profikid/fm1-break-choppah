/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: EDIT, the session editor (docs/PRD_TAKE_EDITOR.md, 7 Dec 2026). One view of everything recorded, zoomed
 * into level by level: SESSION (the 16 patterns) > PATTERN (its bars) > BAR (its 16ths) > EVENT (one thing played).
 * SELECT walks the items of the level, SEL + SELECT the lane in focus (ALL, HITS, PADS, LAYER, MOVES), EDIT zooms in,
 * SEL + EDIT out, the white keys jump to an item, K1-K4 change what is framed (SEL + K3 / K4: the destructive ones).
 * It edits the recorder's own events (ui/rec.c: rc_ev, pats), in place, then puts them back in time order (ed_sort).
 * (Part of app.c's unity: included after ui/rec.c.) */

enum { ED_SESSION, ED_PATTERN, ED_BAR, ED_EVENT, ED_NLVL };
enum { EF_ALL, EF_HITS, EF_PADS, EF_LAYER, EF_MOVES, EF_N };
static const char *const ED_LVL[ED_NLVL] = {"SESSION", "PATTERN", "BAR", "EVENT"};
static const char *const ED_LANE[EF_N] = {"ALL", "HITS", "PADS", "LAYER", "MOVES"};
_Static_assert((int)EF_HITS == (int)RL_HITS && (int)EF_PADS == (int)RL_PADS && (int)EF_LAYER == (int)RL_LAYER &&
               (int)EF_MOVES == (int)RL_MOVES,
               "EDIT's lanes are the recorder's (ui/rec.c)");
static struct {
    uint8_t lvl, pat, bar, step;         /* the level, and what is framed at each */
    uint8_t focus;                       /* the lane in focus (EF_*) */
    uint8_t tool;                        /* K4 TOOLS' pick */
    uint8_t hold;                        /* SELECT walked: the view stays there while playing (the next PLAY lets go) */
    uint8_t ran;                         /* (the transport ran when last looked) */
    uint8_t slice;                       /* the slice a new hit gets: the one used last */
    int16_t ev;                          /* EVENT: the event's index in its pattern, -1 an empty 16th */
    uint8_t recit;                       /* SESSION: the REC item framed (its first item, before P1) */
} ed = {ED_SESSION, 0u, 0u, 0u, EF_ALL, 0u, 0u, 0u, 0u, -1, 0u};
static uint32_t ed_focus_mask(void) { return ed.focus == EF_ALL ? 0x1Eu : 1u << ed.focus; }   /* (REC's LANES: FOCUS) */
static uint32_t ed_vel(const rc_ev_t *e) { return e->op == RC_KEY_DN ? 16u - (e->a >> 4) : 16u; }   /* a hit's, 1..16 */

#define ED_BAR_T (16u * RC_TPS)          /* a bar's ticks */
static rc_ev_t *ed_at(uint32_t p, uint32_t i) { return &rc_ev[pats.p[p].first + i]; }

/* the lane an event shows in (its down: an up belongs to its down, a value to its setting), 0 none */
static uint32_t ed_lane(const rc_ev_t *e)
{
    switch (e->op) {
    case RC_KEY_DN: case RC_ROLE: return EF_HITS;
    case RC_PAD_DN: case RC_PFX: return EF_PADS;
    case RC_SHOT_DN: case RC_CHROM_DN: case RC_LOOP: return EF_LAYER;
    case RC_HALF: case RC_JOG: return EF_MOVES;
    default: return e->op >= RC_SET8 ? EF_MOVES : 0u;
    }
}
static int ed_state(uint32_t p, const rc_ev_t *e)   /* part of a take's STATE (how the FM-1 was set): not shown */
{
    return (pats.p[p].flags & PF_TAKE) && !e->t && (e->op >= RC_SET8 || e->op == RC_PFX || e->op == RC_HALF ||
                                                   e->op == RC_LOOP);
}
static int ed_shown(uint32_t p, const rc_ev_t *e)   /* in the lane in focus, and not the STATE */
{
    uint32_t l = ed_lane(e);
    return l && (ed.focus == EF_ALL || ed.focus == l) && !ed_state(p, e);
}
static int ed_held(uint32_t op) { return op == RC_KEY_DN || op == RC_PAD_DN || op == RC_SHOT_DN || op == RC_CHROM_DN; }
static uint32_t ed_k(const rc_ev_t *e)   /* what pairs a down with its up: the key, the pad, the shot, the note */
{
    return e->op == RC_CHROM_DN || e->op == RC_CHROM_UP ? e->a >> 4 & 15u : e->op == RC_PAD_DN || e->op == RC_PAD_UP
           ? e->a : e->a & 15u;
}
static int ed_up(uint32_t p, uint32_t i) /* the up that goes with the down at i, -1 none */
{
    const rc_ev_t *d = ed_at(p, i);
    uint32_t k, n = pats.p[p].n;
    if (!ed_held(d->op))
        return -1;
    for (k = i + 1u; k < n; k += rc_len(ed_at(p, k))) {
        const rc_ev_t *e = ed_at(p, k);
        if (e->op == d->op + 1u && ed_k(e) == ed_k(d))
            return (int)k;
        if (e->op == d->op && ed_k(e) == ed_k(d))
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
    if (u >= 0)
        rc_remove(p, (uint32_t)u, 1u);
    rc_remove(p, i, rc_len(ed_at(p, i)));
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
        (void)rc_insert(p, j + k, s[k]);
    if (u >= 0) {
        up.t = (uint16_t)clamp((int32_t)up.t + dt, t, ed_lim(p));
        (void)rc_insert(p, rc_slot_for(p, up.t), up);
    }
    return 1;
}
/* a new event (a hit, a pad) at tick t, held a 16th */
static int ed_add(uint32_t p, uint32_t op, uint32_t a, uint32_t t)
{
    rc_ev_t d, u;
    pat_t *q = &pats.p[p];
    if (pats.nev + 2u > RC_SLOTS)
        return -1;
    if (!q->bars) {                      /* a pattern without a recording gets one, empty */
        rc_cut(p);
        q->bars = (uint8_t)rc_break_bars();
    }
    d.t = (uint16_t)t;
    d.op = (uint8_t)op;
    d.a = (uint8_t)a;
    u = d;
    u.op = (uint8_t)(op + 1u);
    u.t = (uint16_t)clamp((int32_t)t + (int32_t)RC_TPS - 10, (int32_t)t, ed_lim(p));
    (void)rc_insert(p, rc_slot_for(p, d.t), d);
    (void)rc_insert(p, rc_slot_for(p, u.t), u);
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
        if ((int32_t)e->t < b0 || (int32_t)e->t >= b0 + (int32_t)ED_BAR_T || !ed_shown(p, e))
            continue;
        if (dir > 0 && i > from)
            return i;
        if (dir < 0 && i >= from)
            return last;
        last = i;
    }
    return dir < 0 ? last : -1;
}
static int ed_ev_ok(void)                /* EVENT on an event that is there */
{
    return ed.lvl == ED_EVENT && ed.ev >= 0 && (uint32_t)ed.ev < pats.p[ed.pat].n;
}
static void ed_name(char *t, const rc_ev_t *e)   /* an event in words: "HIT 5", "PAD GLT", "SHOT 3", "MOVE @412" */
{
    t[0] = 0;
    switch (e->op) {
    case RC_KEY_DN: text_cat(t, "HIT "); int_text((int32_t)(e->a & 15u) + 1, t + 4); break;
    case RC_ROLE: text_cat(t, "ROLE "); int_text(e->a, t + 5); break;
    case RC_PAD_DN: text_cat(t, "PAD "); text_cat(t, e->a < BRK_NPADS ? PAD_NAME[e->a] : "?"); break;
    case RC_PFX: text_cat(t, "KEY FX "); int_text((int32_t)(e->a & 15u) + 1, t + 7); break;
    case RC_SHOT_DN: text_cat(t, "SHOT "); int_text((int32_t)(e->a & 15u) + 1, t + 5); break;
    case RC_CHROM_DN: text_cat(t, "NOTE S"); int_text((int32_t)(e->a & 15u) + 1, t + 6); break;
    case RC_LOOP: text_cat(t, "LOOP L"); int_text((int32_t)(e->a & 3u) + 1, t + 6); text_cat(t, e->a & 4u ? " ON" : " OFF");
        break;
    case RC_HALF: text_cat(t, "HALF"); break;
    case RC_JOG: text_cat(t, "SCRATCH"); break;
    default: text_cat(t, "MOVE @"); int_text((int32_t)((uint32_t)(e->op & 15u) << 8 | e->a), t + 6);
    }
}

/* --- the controls --- */
static void ed_open(void)                /* EDIT from another page: SESSION, the pattern playing framed */
{
    ed.lvl = ED_SESSION;
    ed.recit = 0u;
    ed.pat = (uint8_t)(set.pattern % NPAT);
    ed.bar = ed.step = 0u;
    ed.ev = -1;
    ed.hold = 0u;
    ui.page = PG_EDIT;
}
static void ed_say(void)                 /* where you are, said */
{
    char t[24];
    t[0] = 0;
    if (ed.lvl == ED_SESSION && ed.recit)
        text_cat(t, "REC");
    else if (ed.lvl == ED_SESSION) {
        t[0] = 'P';
        int_text((int32_t)ed.pat + 1, t + 1);
    } else if (ed.lvl == ED_PATTERN) {
        text_cat(t, "BAR ");
        int_text((int32_t)ed.bar + 1, t + 4);
    } else if (ed.lvl == ED_BAR) {
        text_cat(t, "16TH ");
        int_text((int32_t)ed.step + 1, t + 5);
    } else if (ed_ev_ok())
        ed_name(t, ed_at(ed.pat, (uint32_t)ed.ev));
    else
        text_cat(t, "EMPTY 16TH");
    app_say(ED_LVL[ed.lvl], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    foot_dirty = 1u;
}
static void ed_into_event(void)          /* BAR > EVENT: the 16th's first event, or the empty 16th */
{
    int32_t i = ed_walk_ev(ed.pat, -1, 1);
    ed.ev = -1;
    while (i >= 0 && ed_at(ed.pat, (uint32_t)i)->t / RC_TPS < (uint32_t)ed.bar * 16u + ed.step)
        i = ed_walk_ev(ed.pat, i, 1);
    if (i >= 0 && ed_at(ed.pat, (uint32_t)i)->t / RC_TPS == (uint32_t)ed.bar * 16u + ed.step)
        ed.ev = (int16_t)i;
}
static void ed_zoom(int out)             /* EDIT: in (from EVENT round to SESSION); SEL + EDIT: out */
{
    if (out)
        ed.lvl = ed.lvl ? (uint8_t)(ed.lvl - 1u) : 0u;
    else if (ed.lvl == ED_SESSION && ed.recit)
        ;                                /* (the REC item: nothing to zoom into) */
    else if (ed.lvl == ED_EVENT)
        ed.lvl = ED_SESSION;
    else {
        ed.lvl++;
        if (ed.lvl == ED_PATTERN && ed.bar >= pat_bars(ed.pat))
            ed.bar = 0u;
        if (ed.lvl == ED_EVENT)
            ed_into_event();
    }
    ed_say();
}
static void ed_walk(int32_t d)           /* SELECT: the level's next or previous item (stopping at the ends) */
{
    ed.hold = 1u;
    if (ed.lvl == ED_SESSION) {          /* REC, then P1 .. P16 */
        int32_t k = clamp((ed.recit ? -1 : (int32_t)ed.pat) + d, -1, (int32_t)NPAT - 1);
        ed.recit = (uint8_t)(k < 0);
        if (k >= 0)
            ed.pat = (uint8_t)k;
    }
    else if (ed.lvl == ED_PATTERN)
        ed.bar = (uint8_t)clamp((int32_t)ed.bar + d, 0, (int32_t)pat_bars(ed.pat) - 1);
    else if (ed.lvl == ED_BAR)
        ed.step = (uint8_t)clamp((int32_t)ed.step + d, 0, 15);
    else {                               /* EVENT: the bar's next event in the lane in focus */
        int32_t i = ed.ev;
        if (i < 0) {                     /* (from an empty 16th: the events either side of it) */
            ed_into_event();
            i = ed_walk_ev(ed.pat, -1, 1);
            while (i >= 0 && (int32_t)(ed_at(ed.pat, (uint32_t)i)->t / RC_TPS) < (int32_t)ed.bar * 16 + ed.step)
                i = ed_walk_ev(ed.pat, i, 1);
            if (d < 0)
                i = ed_walk_ev(ed.pat, i < 0 ? (int32_t)pats.p[ed.pat].n : i, -1);
        } else
            i = ed_walk_ev(ed.pat, i, d);
        if (i >= 0) {
            ed.ev = (int16_t)i;
            ed.step = (uint8_t)(ed_at(ed.pat, (uint32_t)i)->t / RC_TPS % 16u);
        }
    }
    ed_say();
}
static void ed_lane_turn(int32_t d)      /* SEL + SELECT: the lane in focus */
{
    ed.focus = (uint8_t)((ed.focus + (d > 0 ? 1u : EF_N - 1u)) % EF_N);
    if (ed.lvl == ED_EVENT && ed_ev_ok() && !ed_shown(ed.pat, ed_at(ed.pat, (uint32_t)ed.ev)))
        ed_into_event();
    app_say("LANE", ED_LANE[ed.focus]);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

/* the white keys: an item of the level; EVENT on a hit, its slice (stopped: heard) */
static void ed_key(uint32_t i, int down)
{
    if (ed.lvl == ED_EVENT && ed_ev_ok() && ed_at(ed.pat, (uint32_t)ed.ev)->op == RC_KEY_DN) {
        rc_ev_t *e = ed_at(ed.pat, (uint32_t)ed.ev);
        int u = ed_up(ed.pat, (uint32_t)ed.ev);
        if (!playing_now())
            brk_key((int)i, down);
        if (!down)
            return;
        e->a = (uint8_t)((e->a & 0xF0u) | i);
        if (u >= 0)
            ed_at(ed.pat, (uint32_t)u)->a = (uint8_t)(e->a & 15u);
        ed.slice = (uint8_t)i;
        rc_dirty = 1u;
        set_dirty = 1u;
        ed_say();
        return;
    }
    if (!down)
        return;
    if (ed.lvl == ED_SESSION) {
        ed.pat = (uint8_t)i;
        ed.recit = 0u;
    } else if (ed.lvl == ED_PATTERN) {
        if (i >= pat_bars(ed.pat)) {
            app_say("BAR", "PAST THE PATTERN'S END");
            return;
        }
        ed.bar = (uint8_t)i;
    } else if (ed.lvl == ED_BAR)
        ed.step = (uint8_t)i;
    else {                               /* EVENT, not on a hit: the bar's 16th, its first event */
        ed.step = (uint8_t)i;
        ed_into_event();
    }
    ed.hold = 1u;
    ed_say();
}

/* --- the knobs --- */
static const char *const ED_TOOL_S[2] = {"COPY", "CLEAR"}, *const ED_TOOL_P[4] = {"DOUBLE", "CLEAR", "BAKE QUANT", "COPY"};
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
    else if (i == 2)
        text_cat(t, set.rec_lanes == RL_ALL ? "ALL" : set.rec_lanes == RL_FOCUS ? "FOCUS"
                    : ED_LANE[(set.rec_lanes - RL_FOCUS) % EF_N]);
    else
        text_cat(t, ED_COUNT[set.rec_count % 3u]);
}
static void ed_rec_turn(int i, int32_t d)
{
    char t[24];
    if (i == 0)
        set.rec_src = (uint8_t)clamp((int32_t)set.rec_src + d, 0, RS_N - 1);
    else if (i == 1)
        set.rec_mode = (uint8_t)clamp((int32_t)set.rec_mode + d, 0, RM_N - 1);
    else if (i == 2)                     /* ALL, FOCUS, HITS, PADS, LAYER, MOVES */
        set.rec_lanes = (uint8_t)clamp((int32_t)set.rec_lanes + d, 0, (int32_t)(RL_FOCUS + RL_MOVES));
    else
        set.rec_count = (uint8_t)clamp((int32_t)set.rec_count + d, 0, 2);
    set_dirty = 1u;
    t[0] = 0;
    ed_rec_value(i, t);
    app_say(ED_REC_K[i & 3], t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static const char *ed_knob(uint32_t i)   /* the knob's name */
{
    if (ed.lvl == ED_SESSION && ed.recit)
        return ED_REC_K[i & 3u];
    static const char *const K[ED_EVENT][4] = {{"QUANT", "NEXT", "", "TOOLS"}, {"BARS", "NEXT", "QUANT", "TOOLS"},
                                               {"SHIFT", "", "DEL COPY", ""}};
    if (ed.lvl < ED_EVENT)
        return K[ed.lvl][i & 3u];
    if (!ed_ev_ok())
        return i ? "" : "ADD HIT";
    {
        const rc_ev_t *e = ed_at(ed.pat, (uint32_t)ed.ev);
        uint32_t l = ed_lane(e);
        static const char *const KE[EF_N][4] = {{"", "", "", ""}, {"SLICE", "NUDGE", "LENGTH", "VELOCITY"},
                                                {"PAD", "NUDGE", "LENGTH", "DEL COPY"},
                                                {"SOUND", "NUDGE", "LENGTH", "DEL COPY"},
                                                {"", "SHIFT", "", "VALUE"}};
        if (i == 2u && !ed_held(e->op))
            return "";
        return KE[l][i & 3u];
    }
}
static void ed_value(int i, char *t)     /* the knob's value */
{
    const pat_t *q = &pats.p[ed.pat];
    t[0] = 0;
    if (ed.lvl == ED_SESSION && ed.recit) {
        ed_rec_value(i, t);
        return;
    }
    if (ed.lvl == ED_SESSION || ed.lvl == ED_PATTERN) {
        int k = ed.lvl == ED_SESSION ? (i == 0 ? 2 : i == 2 ? -1 : i) : i;   /* (SESSION: K1 is QUANT) */
        if (k == 0) {
            if (!q->bars)
                text_cat(t, "NONE");
            else {
                int_text(q->bars, t);
                text_cat(t, q->bars == 1u ? " BAR" : " BARS");
            }
        } else if (k == 1) {
            if (q->next >= NPAT)
                text_cat(t, "ITSELF");
            else {
                t[0] = 'P';
                int_text((int32_t)q->next + 1, t + 1);
            }
        } else if (k == 2) {
            int_text(q->quant, t);
            text_cat(t, "%");
        } else if (k == 3) {
            text_cat(t, ed.lvl == ED_SESSION ? ED_TOOL_S[ed.tool % 2u] : ED_TOOL_P[ed.tool % 4u]);
        }
        return;
    }
    if (ed.lvl == ED_BAR) {
        if (i == 0)
            text_cat(t, "L R");
        else if (i == 2)
            text_cat(t, "SEL: L R");
        return;
    }
    if (!ed_ev_ok()) {
        if (i == 0)
            text_cat(t, "SLICE ");
        if (i == 0)
            int_text((int32_t)ed.slice + 1, t + 6);
        return;
    }
    {
        const rc_ev_t *e = ed_at(ed.pat, (uint32_t)ed.ev);
        int u = ed_up(ed.pat, (uint32_t)ed.ev);
        if (i == 0) {
            if (e->op == RC_PAD_DN)
                text_cat(t, e->a < BRK_NPADS ? PAD_NAME[e->a] : "?");
            else if (e->op == RC_KEY_DN)
                int_text((int32_t)(e->a & 15u) + 1, t);
            else if (e->op == RC_SHOT_DN || e->op == RC_CHROM_DN || e->op == RC_PFX) {
                t[0] = e->op == RC_PFX ? 'K' : 'S';
                int_text((int32_t)(e->a & 15u) + 1, t + 1);
            } else
                ed_name(t, e);
        } else if (i == 1) {             /* how far off its 16th (a 16th is 100 %) */
            int32_t x = ((int32_t)e->t - (int32_t)((e->t + RC_TPS / 2u) / RC_TPS * RC_TPS)) * 100 / (int32_t)RC_TPS;
            if (x > 0)
                text_cat(t, "+");
            int_text(x, t + text_len(t));
            text_cat(t, "%");
        } else if (i == 2 && u >= 0) {   /* held: in 16ths */
            tenths_text(((int32_t)ed_at(ed.pat, (uint32_t)u)->t - (int32_t)e->t) * 10 / (int32_t)RC_TPS, t);
            text_cat(t, " 16TH");
        } else if (i == 3 && e->op == RC_KEY_DN) {   /* VELOCITY: 1..16 (SEL: away, copied) */
            int_text((int32_t)ed_vel(e), t);
            text_cat(t, "/16");
        } else if (i == 3 && ed_lane(e) == EF_MOVES) {
            if (e->op >= RC_SET8 && e->op < RC_SET32)
                int_text((int32_t)ed_at(ed.pat, (uint32_t)ed.ev + 1u)->t, t);
            else
                text_cat(t, "-");
        } else if (i == 3)
            text_cat(t, "SEL: L R");
    }
}
static void ed_clear(uint32_t p)         /* a pattern's recording and its lanes away */
{
    pat_t *q = &pats.p[p];
    if (set.pattern % NPAT == p)
        rp.on = 0u;
    rc_cut(p);
    q->bars = 0u;
    q->next = RC_SELF;
    q->flags = q->quant = 0u;
    q->lane[LANE_KICK] = q->lane[LANE_SNARE] = q->lane[LANE_HAT] = 0u;
}
static void ed_tool(void)                /* SEL + K4 on SESSION or PATTERN: the tool picked, done */
{
    uint32_t p = ed.pat, i, k, n;
    pat_t *q = &pats.p[p];
    const char *tl = ed.lvl == ED_SESSION ? ED_TOOL_S[ed.tool % 2u] : ED_TOOL_P[ed.tool % 4u];
    if (tl[1] == 'L') {                  /* CLEAR */
        ed_clear(p);
        pat_apply();
    } else if (tl[0] == 'C') {           /* COPY: into the next empty pattern, chained after this one */
        uint32_t e = NPAT;
        for (k = 1u; k < NPAT && e >= NPAT; k++)
            if (!pats.p[(p + k) % NPAT].bars && !pats.p[(p + k) % NPAT].n)
                e = (p + k) % NPAT;
        if (!q->bars || e >= NPAT || pats.nev + q->n > RC_SLOTS) {
            app_warn("COPY", !q->bars ? "NOTHING RECORDED" : e >= NPAT ? "NO EMPTY PATTERN" : "RECORDING FULL");
            return;
        }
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
        ui.redraw |= RG_BLOCKS | RG_FOOT;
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
                (void)rc_insert(p, q->n, s[n]);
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
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void ed_bar_tool(int32_t d)       /* SEL + K3 on BAR: left clears the bar (the lane in focus), right copies it
                                          * to the next */
{
    uint32_t p = ed.pat, i, b0 = (uint32_t)ed.bar * ED_BAR_T;
    if (d > 0 && (uint32_t)ed.bar + 1u >= pat_bars(p)) {
        app_warn("COPY", "THE PATTERN'S LAST BAR");
        return;
    }
    for (i = 0; i < pats.p[p].n;) {
        rc_ev_t *e = ed_at(p, i);
        if (e->t >= b0 + ED_BAR_T)
            break;
        if (e->t < b0 || !ed_shown(p, e)) {
            i += rc_len(e);
            continue;
        }
        if (d < 0)
            ed_drop(p, i);
        else {
            if (!ed_copy(p, i, (int32_t)ED_BAR_T)) {
                app_warn("COPY", "RECORDING FULL");
                break;
            }
            i += rc_len(e);
        }
    }
    set_dirty = 1u;
    app_say("BAR", d < 0 ? "CLEARED" : "COPIED");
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
    if (rc.on) {
        app_warn("EDIT", "RECORDING: EDIT AFTER");
        return;
    }
    if (ed.lvl == ED_SESSION || ed.lvl == ED_PATTERN) {
        int k = ed.lvl == ED_SESSION ? (i == 0 ? 2 : i == 2 ? -1 : i) : i;
        if (k < 0)
            return;
        if (k == 0) {                    /* BARS: 1, 2, 4, 8 (the events past the end kept, not played) */
            static const uint8_t B[4] = {1u, 2u, 4u, 8u};
            int32_t j = 0;
            while (j < 3 && B[j] < pat_bars(p))
                j++;
            if (!q->bars)
                rc_cut(p);
            q->bars = B[clamp(j + (d > 0 ? 1 : -1), 0, 3)];
            if (ed.bar >= q->bars)
                ed.bar = 0u;
        } else if (k == 1) {             /* NEXT: itself, P1 .. P16 */
            int32_t n = q->next >= NPAT ? -1 : q->next;
            n = clamp(n + d, -1, (int32_t)NPAT - 1);
            q->next = (uint8_t)(n < 0 ? RC_SELF : (uint32_t)n);
        } else if (k == 2)               /* QUANT, 5 % a detent */
            q->quant = (uint8_t)clamp((int32_t)q->quant + 5 * d, 0, 100);
        else if (sel) {                  /* SEL + K4: the tool, done */
            ed_tool();
            return;
        } else
            ed.tool = (uint8_t)((ed.tool + (d > 0 ? 1u : 3u)) % (ed.lvl == ED_SESSION ? 2u : 4u));
        set_dirty = 1u;
        rc_dirty = 1u;
    } else if (ed.lvl == ED_BAR) {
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
        } else if (i == 2 && sel) {
            ed_bar_tool(d);
            ui.redraw |= RG_BLOCKS | RG_FOOT;
            return;
        } else
            return;
        set_dirty = 1u;
    } else if (!ed_ev_ok()) {            /* an empty 16th: K1 adds a hit there (the slice used last) */
        int r;
        if (i || d < 0)
            return;
        r = ed_add(p, RC_KEY_DN, ed.slice, ((uint32_t)ed.bar * 16u + ed.step) * RC_TPS);
        if (r < 0) {
            app_warn("EDIT", "RECORDING FULL");
            return;
        }
        ed.ev = (int16_t)r;
        set_dirty = 1u;
        ed_say();
        return;
    } else {
        rc_ev_t *e = ed_at(p, (uint32_t)ed.ev);
        uint32_t l = ed_lane(e);
        int u = ed_up(p, (uint32_t)ed.ev), r = ed.ev;
        if (i == 0 && l != EF_MOVES) {   /* SLICE, PAD, SOUND: another (its up too) */
            uint32_t a = e->a, lo = e->op == RC_LOOP ? 3u : e->op == RC_PAD_DN ? BRK_NPADS - 1u : 15u;
            uint32_t m = e->op == RC_PAD_DN || e->op == RC_ROLE ? 0xFFu : e->op == RC_LOOP ? 3u : 15u;
            if (e->op == RC_ROLE)
                lo = 3u;
            a = (a & ~m) | (uint32_t)clamp((int32_t)(a & m) + d, 0, (int32_t)lo);
            e->a = (uint8_t)a;
            if (u >= 0)
                ed_at(p, (uint32_t)u)->a = (uint8_t)(e->op == RC_CHROM_DN ? a : (ed_at(p, (uint32_t)u)->a & ~m) | (a & m));
            if (e->op == RC_KEY_DN) {
                ed.slice = (uint8_t)(a & 15u);
                if (!playing_now()) {    /* (stopped: heard) */
                    brk_key((int)(a & 15u), 1);
                    brk_key((int)(a & 15u), 0);
                }
            }
            r = ed_find(p, e);
            rc_dirty = 1u;
        } else if (i == 1) {             /* NUDGE (SHIFT): a 12th of a 16th a detent; SEL: onto the 16th */
            int32_t dt = d * (int32_t)(RC_TPS / 12u);
            if (sel)
                dt = ((int32_t)e->t + (int32_t)RC_TPS / 2) / (int32_t)RC_TPS * (int32_t)RC_TPS - (int32_t)e->t;
            r = ed_shift(p, (uint32_t)ed.ev, dt, -1);
        } else if (i == 2 && u >= 0) {   /* LENGTH: a 12th of a 16th a detent */
            int32_t l = (int32_t)ed_at(p, (uint32_t)u)->t - (int32_t)e->t + d * (int32_t)(RC_TPS / 12u);
            r = ed_shift(p, (uint32_t)ed.ev, 0, clamp(l, 1, (int32_t)ED_BAR_T * 8));
        } else if (i == 3 && e->op == RC_KEY_DN && !sel) {   /* VELOCITY: a 16th of full a detent */
            uint32_t v = (uint32_t)clamp((int32_t)ed_vel(e) + d, 1, 16);
            e->a = (uint8_t)((e->a & 15u) | (16u - v) << 4);
            if (!playing_now()) {        /* (stopped: heard) */
                brk_key_vel((int)(e->a & 15u), 1, v);
                brk_key((int)(e->a & 15u), 0);
            }
            rc_dirty = 1u;
        } else if (i == 3 && l == EF_MOVES && !sel) {   /* VALUE: a byte's setting up or down */
            if (e->op >= RC_SET8 && e->op < RC_SET32) {
                rc_ev_t *v = ed_at(p, (uint32_t)ed.ev + 1u);
                v->t = (uint16_t)clamp((int32_t)v->t + d, 0, 255);
                rc_dirty = 1u;
            } else
                return;
        } else if (i == 3 && sel) {      /* SEL + K4: left away, right copied to the next 16th */
            if (d < 0) {
                ed_drop(p, (uint32_t)ed.ev);
                ed_into_event();
                r = ed.ev;
                app_say("EVENT", "DELETED");
            } else if (!ed_copy(p, (uint32_t)ed.ev, (int32_t)RC_TPS))
                app_warn("COPY", "NO ROOM");
            else
                app_say("EVENT", "COPIED");
            set_dirty = 1u;
            ed.ev = (int16_t)r;
            ui.redraw |= RG_BLOCKS | RG_FOOT;
            return;
        } else
            return;
        ed.ev = (int16_t)r;
        if (r >= 0)
            ed.step = (uint8_t)(ed_at(p, (uint32_t)r)->t / RC_TPS % 16u);
        set_dirty = 1u;
    }
    ed_value(i, t);
    app_say(ed_knob((uint32_t)i), t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}

/* --- the view (44..191: the overview, the lanes, the info line) --- */
#define ED_OV_Y 46                       /* the overview strip: the 16 patterns */
#define ED_LN_Y 66                       /* the lanes */
#define ED_LN_H 98
#define ED_INFO_Y 170                    /* the info line */
static void ed_lanes_geo(uint32_t l, int32_t *y, int32_t *h)   /* lane l's rows (1..4) */
{
    if (ed.focus == EF_ALL) {
        *h = ED_LN_H / 4 - 2;
        *y = ED_LN_Y + (int32_t)(l - 1u) * (ED_LN_H / 4);
    } else {
        int32_t k = (int32_t)l - 1, f = (int32_t)ed.focus - 1;
        *h = l == ed.focus ? ED_LN_H - 3 * 8 - 2 : 6;
        *y = ED_LN_Y + (k < f ? k * 8 : k == f ? k * 8 : (int32_t)(ED_LN_H - 3 * 8) + (k - 1) * 8);
    }
}
static void ed_scene(const brk_status_t *st)   /* everything, in screen rows (each strip draws its own rows) */
{
    uint32_t p = ed.pat, i, l, span, lo;
    const pat_t *q = &pats.p[p];
    int32_t x, y, h, now = rp.run && set.pattern % NPAT == p ? rc_tick(st) - (int32_t)rp.t0 : -1;
    int32_t held[16 + NPFX + 16];
    char t[40];
    /* the overview: the 16 patterns, a cell each (recorded: lit, its events as ticks), the one framed white, the one
     * playing underlined */
    for (i = 0; i < NPAT; i++) {
        const pat_t *r = &pats.p[i];
        x = (int32_t)i * 15;
        cv_rect(x + 1, ED_OV_Y, 13, 14, r->bars ? C_BLOCK : C_BLACK);
        if (!r->bars)
            cv_frame(x + 1, ED_OV_Y, 13, 14, C_LINE);
        else
            cv_rect(x + 2, ED_OV_Y + 12 - (int32_t)(r->n > 110u ? 11u : r->n / 10u), 11,
                    1 + (int32_t)(r->n > 110u ? 11u : r->n / 10u), C_DIM);
        t[0] = 0;
        int_text((int32_t)i + 1, t);
        cv_text(x + 1 + (13 - text_w(&FONT_XS, t)) / 2, ED_OV_Y + 2, &FONT_XS, t, r->bars ? C_HI : C_DIM);
        if (i == p && !(ed.recit && ed.lvl == ED_SESSION))
            cv_frame(x, ED_OV_Y - 1, 15, 16, C_WHITE);
        if (rp.run && set.pattern % NPAT == i)
            cv_rect(x + 1, ED_OV_Y + 15, 13, 2, rc.on ? th_warn : C_AMB);
        if (rc.punch && rc.punch_p == i) /* (a punch armed there: a red corner) */
            cv_rect(x + 10, ED_OV_Y + 1, 3, 3, th_warn);
    }
    if (ed.lvl == ED_SESSION && ed.recit) {   /* the REC item: how recording goes, in words */
        static const char *const LB[EF_N] = {"", "H", "P", "L", "M"};
        uint32_t m = rc_lanes_now();
        cv_frame(4, ED_LN_Y - 2, 232, ED_LN_H + 2, C_WHITE);
        t[0] = 0;
        text_cat(t, "REC: ");
        text_cat(t, ED_MODE[set.rec_mode % RM_N]);
        text_cat(t, set.rec_mode == RM_NEW ? " TAKE" : " OVERDUB");
        cv_text(12, ED_LN_Y + 4, &FONT_T, t, C_HI);
        t[0] = 0;
        text_cat(t, set.rec_mode == RM_NEW ? "REC, THEN PLAY OR MIDI START" : "PLAYING: REC RECORDS AT ONCE");
        cv_text(12, ED_LN_Y + 24, &FONT_XS, t, C_GRAY);
        t[0] = 0;
        text_cat(t, "FROM ");
        text_cat(t, ED_SRC[set.rec_src % RS_N]);
        text_cat(t, "  MIDI CH ");
        if (set.midi_ch)
            int_text(set.midi_ch, t + text_len(t));
        else
            text_cat(t, "ALL");
        cv_text(12, ED_LN_Y + 38, &FONT_XS, t, C_GRAY);
        cv_text(12, ED_LN_Y + 52, &FONT_XS, "NOTES 48-63 SLICES, 64-74 PADS", C_DIM);
        for (l = 1u; l < EF_N; l++) {    /* the lanes armed, lit */
            x = 12 + (int32_t)(l - 1u) * 22;
            cv_rect(x, ED_LN_Y + 68, 18, 16, m >> l & 1u ? C_AMB : C_BLOCK);
            cv_text(x + 5, ED_LN_Y + 72, &FONT_XS, LB[l], m >> l & 1u ? C_BLACK : C_DIM);
        }
        t[0] = 0;
        if (set.rec_count) {
            text_cat(t, "COUNT-IN ");
            text_cat(t, ED_COUNT[set.rec_count % 3u]);
        }
        cv_text(110, ED_LN_Y + 72, &FONT_XS, t, C_GRAY);
        t[0] = 0;
        if (rc.punch) {
            text_cat(t, "PUNCH: P");
            int_text((int32_t)rc.punch_p + 1, t + text_len(t));
            if ((uint32_t)(rc.punch_hi - rc.punch_lo) <= ED_BAR_T) {
                text_cat(t, " BAR ");
                int_text((int32_t)(rc.punch_lo / ED_BAR_T) + 1, t + text_len(t));
            }
        } else
            text_cat(t, "SEL + REC ON A BAR: PUNCH");
        cv_text(6, ED_INFO_Y, &FONT_XS, t, C_GRAY);
        return;
    }
    /* the lanes: the time shown (SESSION / PATTERN: the pattern; BAR / EVENT: the bar) */
    span = ed.lvl >= ED_BAR ? ED_BAR_T : pat_ticks(p);
    lo = ed.lvl >= ED_BAR ? (uint32_t)ed.bar * ED_BAR_T : 0u;
    for (l = 1u; l < EF_N; l++) {
        static const char *const LN[EF_N] = {"", "H", "P", "L", "M"};
        ed_lanes_geo(l, &y, &h);
        cv_rect(10, y, 230, h, ed.focus == l ? C_BLOCK : C_BLACK);
        if (h >= 8)
            cv_text(1, y + (h - 8) / 2, &FONT_T, LN[l], ed.focus == l ? C_HI : C_DIM);
    }
    if (ed.lvl >= ED_BAR)                /* the 16ths (the one framed white), or the bars */
        for (i = 0; i < 16u; i++) {
            x = 10 + (int32_t)(i * 230u / 16u);
            cv_rect(x, ED_LN_Y - 2, 1, ED_LN_H + 2, (i & 3u) ? C_BLACK : C_LINE);
            if (i == ed.step && ed.lvl == ED_BAR)
                cv_frame(x, ED_LN_Y - 2, 230 / 16 + 1, ED_LN_H + 2, C_WHITE);
        }
    else
        for (i = 0; i < pat_bars(p); i++) {
            x = 10 + (int32_t)(i * 230u / pat_bars(p));
            cv_rect(x, ED_LN_Y - 2, 1, ED_LN_H + 2, C_LINE);
            if (i == ed.bar && ed.lvl == ED_PATTERN)
                cv_frame(x, ED_LN_Y - 2, (int32_t)(230u / pat_bars(p)) + 1, ED_LN_H + 2, C_WHITE);
        }
    for (i = 0; i < sizeof held / sizeof held[0]; i++)
        held[i] = -1;
    for (i = 0; i < q->n; i += rc_len(&rc_ev[q->first + i])) {   /* the events */
        const rc_ev_t *e = &rc_ev[q->first + i];
        int32_t ex, s = e->op < RC_NOPS ? rc_hit_slot(e->op, e->a) : -1;
        uint32_t ln = ed_lane(e);
        int fr = ed.lvl == ED_EVENT && (int32_t)i == ed.ev;
        uint16_t c;
        if (ed_state(p, e))
            continue;
        ex = (int32_t)e->t - (int32_t)lo;
        x = 10 + (ex < 0 ? -1 : ex >= (int32_t)span ? 230 : ex * 230 / (int32_t)span);
        if (s >= 0 && !ed_held(e->op)) { /* an up: its down's block, from down to up */
            if (held[s] >= 0) {
                uint32_t dl = e->op == RC_KEY_UP ? EF_HITS : e->op == RC_PAD_UP ? EF_PADS : EF_LAYER;
                int32_t x0 = held[s] & 0xFFFF, f = held[s] >> 16 & 1, vh;
                ed_lanes_geo(dl, &y, &h);
                vh = (h - 2) * (int32_t)(held[s] >> 17 & 31) / 16;   /* (its velocity: how tall) */
                if (vh < 2)
                    vh = 2;
                if (x0 <= 239 && x >= 10) {
                    int32_t a = x0 < 10 ? 10 : x0, w = (x > 239 ? 239 : x) - a + 1;
                    cv_rect(a, y + 1 + (h - 2 - vh), w, vh, f ? C_WHITE : dl == ed.focus || ed.focus == EF_ALL ? C_AMB : C_DIM);
                    if (dl == EF_HITS && w >= 9 && h >= 10) {   /* its slice's number */
                        t[0] = 0;
                        int_text((int32_t)(e->a & 15u) + 1, t);
                        cv_text(a + 2, y + (h - 8) / 2, &FONT_XS, t, C_BLACK);
                    }
                }
                held[s] = -1;
            }
            continue;
        }
        if (!ln)
            continue;
        if (s >= 0) {                    /* a down: where its block begins */
            held[s] = (x < 0 ? 0 : x) | fr << 16 | (int32_t)ed_vel(e) << 17;
            if (x < 10 || x > 239)
                continue;
        } else if (x < 10 || x > 239)
            continue;
        ed_lanes_geo(ln, &y, &h);
        c = fr ? C_WHITE : ln == ed.focus || ed.focus == EF_ALL ? C_HI : C_GRAY;
        cv_rect(x, y, fr ? 2 : 1, h, c);
        if (fr)
            cv_frame(x - 2, y - 2, 6, h + 4, C_WHITE);
    }
    if (now >= 0 && (uint32_t)now >= lo && (uint32_t)now < lo + span)   /* the playhead */
        cv_rect(10 + (now - (int32_t)lo) * 230 / (int32_t)span, ED_LN_Y - 2, 1, ED_LN_H + 2, th_warn);
    /* the info line: the selection in words, then what it holds */
    {
        uint32_t by[EF_N] = {0u, 0u, 0u, 0u, 0u}, n;
        int32_t from = ed.lvl == ED_SESSION || ed.lvl == ED_PATTERN ? (ed.lvl == ED_PATTERN ? (int32_t)ed.bar * (int32_t)ED_BAR_T : 0)
                       : (int32_t)lo + (int32_t)ed.step * (int32_t)RC_TPS;
        int32_t to = ed.lvl == ED_SESSION ? (int32_t)pat_ticks(p) : ed.lvl == ED_PATTERN ? from + (int32_t)ED_BAR_T
                     : from + (int32_t)RC_TPS;
        t[0] = 0;
        if (ed.lvl == ED_EVENT) {
            if (ed_ev_ok()) {
                ed_name(t, ed_at(p, (uint32_t)ed.ev));
                text_cat(t, " AT 16TH ");
                int_text((int32_t)ed.step + 1, t + text_len(t));
            } else
                text_cat(t, "EMPTY 16TH: K1 ADDS A HIT");
        } else {
            n = ed_count(p, from, to, by);
            if (ed.lvl == ED_SESSION) {
                t[0] = 'P';
                int_text((int32_t)p + 1, t + 1);
            } else {
                text_cat(t, ed.lvl == ED_PATTERN ? "BAR " : "16TH ");
                int_text(ed.lvl == ED_PATTERN ? (int32_t)ed.bar + 1 : (int32_t)ed.step + 1, t + text_len(t));
            }
            text_cat(t, ": ");
            if (ed.lvl == ED_SESSION && !q->bars)
                text_cat(t, "NOTHING RECORDED");
            else {
                int_text((int32_t)n, t + text_len(t));
                text_cat(t, n == 1u ? " EVENT" : " EVENTS");
                for (l = 1u; l < EF_N; l++)
                    if (by[l] && (ed.focus == EF_ALL || ed.focus == l)) {
                        static const char *const LB[EF_N] = {"", " H", " P", " L", " M"};
                        text_cat(t, LB[l]);
                        int_text((int32_t)by[l], t + text_len(t));
                    }
            }
        }
        cv_text(6, ED_INFO_Y, &FONT_XS, t, C_GRAY);
        t[0] = 0;                        /* right: the lane in focus, the room */
        text_cat(t, ED_LANE[ed.focus]);
        text_cat(t, "  ");
        int_text((int32_t)pats.nev, t + text_len(t));
        text_cat(t, "/");
        int_text((int32_t)RC_SLOTS, t + text_len(t));
        cv_text(234 - text_w(&FONT_XS, t), ED_INFO_Y + 10, &FONT_XS, t, C_DIM);
    }
}
static void draw_edit(const brk_status_t *st)
{
    static const uint8_t TOP[3] = {44u, 104u, 164u}, H[3] = {60u, 60u, 28u};
    uint32_t b;
    for (b = 0; b < 3u; b++) {           /* (three strips of the canvas, the same picture: each its rows) */
        cv_begin(240, H[b], C_BLACK);
        cv_oy = -(int32_t)TOP[b];
        ed_scene(st);
        cv_oy = 0;
        cv_blit(0, TOP[b]);
    }
}
static void ed_frame(const brk_status_t *st)   /* every frame on EDIT: follow the playhead (SESSION, PATTERN) */
{
    int run = rp.run != 0u;
    if (run && !ed.ran)
        ed.hold = 0u;                    /* (PLAY lets the view follow again) */
    ed.ran = (uint8_t)run;
    if (!run || ed.hold || ed.lvl > ED_PATTERN)
        return;
    if (ed.pat != set.pattern % NPAT || (ed.lvl == ED_PATTERN && st->steps)) {
        int32_t now = rc_tick(st) - (int32_t)rp.t0;
        uint32_t bar = now > 0 ? (uint32_t)now / ED_BAR_T : 0u;
        if (ed.pat != set.pattern % NPAT || (ed.lvl == ED_PATTERN && bar != ed.bar && bar < pat_bars(ed.pat))) {
            ed.pat = (uint8_t)(set.pattern % NPAT);
            if (bar < pat_bars(ed.pat))
                ed.bar = (uint8_t)bar;
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        }
    }
}
static int ed_keys(void) { return ui.page == PG_EDIT && !rc.on && !ui.rec; }   /* the white keys edit (recording:
                                          * they play, as everywhere) */
static uint32_t ed_lit(void)             /* the white keys' lights: the level's items (with something in them), the
                                          * one framed flipped */
{
    uint32_t m = 0u, i, f = ed.lvl == ED_SESSION ? ed.pat : ed.lvl == ED_PATTERN ? ed.bar : ed.step;
    for (i = 0; i < 16u; i++) {
        int32_t a = ed.lvl == ED_PATTERN ? (int32_t)(i * ED_BAR_T) : (int32_t)(((uint32_t)ed.bar * 16u + i) * RC_TPS);
        if (ed.lvl == ED_SESSION ? pats.p[i].bars != 0u : ed.lvl == ED_PATTERN ? i < pat_bars(ed.pat) &&
            ed_count(ed.pat, a, a + (int32_t)ED_BAR_T, 0) : ed_count(ed.pat, a, a + (int32_t)RC_TPS, 0) != 0u)
            m |= 1u << i;
    }
    return ed.lvl == ED_SESSION && ed.recit ? m : m ^ 1u << (f & 15u);
}
/* SEL + REC on EDIT: a punch on what is framed (SESSION: the pattern; else the bar), or off (ui/rec.c rc_punch) */
static void ed_punch(void)
{
    uint32_t p = ed.pat;
    if (ed.lvl == ED_SESSION)
        rc_punch(p, 0u, pat_ticks(p));
    else
        rc_punch(p, (uint32_t)ed.bar * ED_BAR_T, ((uint32_t)ed.bar + 1u) * ED_BAR_T);
}
