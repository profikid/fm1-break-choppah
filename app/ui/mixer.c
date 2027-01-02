/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the full-screen LFO mixer. It owns the entire content area below the header; no waveform or slicer
 * content is drawn behind it. (Part of app.c's unity: included there in order.) */

/* ------------------------------------------------------------------ ROUTE --- */
/* The sources (BREAK, LOOPS, SHOTS; the engine's source 1, FILLS, is gone with the fills) and MASTER, one under another. A source goes into the chain at its
 * slot (PRESETS: IN AT) and through every slot after it; WET is its share through, the rest goes around. SELECT
 * picks the row, K1 LEVEL (its MIXER fader), K2 WET, K3 SEND (into the chain's DELAY and REVERB), K4 DJ (the DJ filter
 * on it). MASTER, after slot 6: K1 FX, K2 PADS, K3 CLICK, K4 OUT */
static int home_full(void)               /* HOME's PERFORM / GENERATOR with a split in: its two halves take the area */
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    return (ui.page == PG_HOME || ui.page == PG_GEN) && b && b->split;
}
static int nowave(void)                  /* FX, GLOBAL, the whole LFO mixer and HOME's split own the content area: no
                                          * waveform */
{
    int home_roller = ui.page == PG_HOME && ui.shown >= PAD_ROLL8 && ui.shown <= PAD_ROLL32;
    return ui.page == PG_FX || ui.page == PG_GLOBAL || ui.page == PG_MIX || ui.page == PG_SEQ || home_full() ||
           home_roller;
}
static int key_full(void)                /* no waveform on the screen: a held key's loop view takes it all (44..191) */
{
    return nowave() || ui.page == PG_TAP || ui.page == PG_ARP;
}
#define RT_ROWS 5u
#define RT_MASTER 4u
static const char *const RT_NAME[RT_ROWS] = {"BREAK", "BASS", "LOOPS", "SHOTS", "MASTER"};
#define RT_NV 4u                         /* the sources shown: BREAK, LOOPS, SHOTS, BASS (their engine index: RT_VIS) */
static const uint8_t RT_VIS[RT_NV] = {0u, 2u, 3u, 1u};
#define RT_BUS 5u                        /* ROUTE's rows past MASTER: the buses, A at 5 */
static const char *rt_name(uint32_t r) { return r < RT_BUS ? RT_NAME[r] : BUS_NAME[r - RT_BUS]; }
static uint8_t *rt_level(uint32_t s)    /* source s's fader: the MIXER's LEVELS */
{
    if (s == 1u)
        return &set.bass_level;
    return s == 2u ? &set.lane_level : s == 3u ? &set.shot_level : &set.brk_level;
}
static uint32_t rt_step(uint32_t r, int up)   /* ROUTE's row after r (up: before it): the sources, A to D, MASTER */
{
    static const uint8_t ORD[] = {0u, 2u, 3u,
                                  1u,
                                  RT_BUS, RT_BUS + 1u, RT_BUS + 2u, RT_BUS + 3u, RT_MASTER};
    uint32_t k = 0u;
    while (ORD[k] != r)
        k++;
    return ORD[up ? k - (k > 0u) : k + (k + 1u < sizeof ORD)];
}
static void pct_int(uint32_t v, char *t)
{
    int_text((int32_t)v, t);
    text_cat(t, "%");
}
static int rt_shift(void) { return ui.mpage == 1u && ui.btn >> B_SEL & 1u; }   /* SEL on ROUTE: a source's K2 is its WET */
static void rt_value(int i, char *t)     /* ROUTE's knob i on the row the cursor is on */
{
    uint32_t r = ui.rt_row;
    t[0] = 0;
    if (r == RT_MASTER) {
        if (i == 0)
            pct_text(set.fx.wet, t);
        else if (i == 3) {
            if (set.out_db > 0)
                text_cat(t, "+");
            int_text(set.out_db, t);
            text_cat(t, " DB");
        } else
            pct_int(i == 1 ? set.pads_level : set.click, t);
        return;
    }
    if (r >= RT_BUS) {                   /* a bus: LEVEL, WET, INTO */
        r -= RT_BUS;
        if (i == 2)
            text_cat(t, BUS_NAME[set.fxb.into[r] % 5u]);
        else if (i < 2)
            pct_int(i ? set.fxb.wet[r] : set.fxb.level[r], t);
        return;
    }
    if (i == 1 && !rt_shift()) {
        text_cat(t, src_bus_name(set.fxb.src[r]));
        return;
    }
    if (i == 0)
        pct_int(*rt_level(r), t);
    else if (i == 1) {
        if (set.rt_wet[r])
            pct_int(set.rt_wet[r], t);
        else
            text_cat(t, "AROUND");
    } else if (i == 2)
        pct_int(set.rt_send[r], t);
    else
        text_cat(t, set.rt_dj >> r & 1u ? "ON" : "OFF");
}
static const char *rt_knob(int i)        /* its name */
{
    static const char *const K[3][4] = {{"LEVEL", "BUS", "SEND", "DJ"}, {"FX", "PADS", "CLICK", "OUT"}, {"LEVEL", "WET", "INTO", ""}};
    return K[ui.rt_row == RT_MASTER ? 1 : ui.rt_row >= RT_BUS || (i == 1 && rt_shift()) ? 2 : 0][i & 3];
}
static void rt_turn(int i, int32_t d)    /* ROUTE: a knob */
{
    uint32_t r = ui.rt_row;
    char t[12];
    if (r == RT_MASTER) {
        if (i == 0)
            set.fx.wet = knob_f(set.fx.wet, d, 0.02f, 0.0f, 1.0f);
        else if (i == 1)
            set.pads_level = (uint8_t)clamp((int32_t)set.pads_level + d * 2, 0, 100);
        else if (i == 2)
            set.click = (uint8_t)clamp((int32_t)set.click + d * 5, 0, 100);
        else
            set.out_db = (int8_t)clamp((int32_t)set.out_db + d, -12, 6);
    }
    else if (r >= RT_BUS) {
        uint8_t *v = i ? &set.fxb.wet[r - RT_BUS] : &set.fxb.level[r - RT_BUS];
        if (i > 2)
            return;
        if (i == 2) {                    /* INTO: a bus past this one (one that comes back round to it passed over) */
            uint32_t b = r - RT_BUS, to = set.fxb.into[b];
            do
                to += d > 0 ? 1u : ~0u;
            while (to < BUS_M && to > b && bus_reach(to) >> b & 1u);
            if (to > b && to <= BUS_M)
                set.fxb.into[b] = (uint8_t)to;
        } else
            *v = (uint8_t)clamp((int32_t)*v + d * 2, 0, 100);
    } else if (i == 1 && !rt_shift())
        src_bus_turn(&set.fxb.src[r], d);
    else if (i == 0) {
        uint8_t *lv = rt_level(r);
        *lv = (uint8_t)clamp((int32_t)*lv + d * 2, 0, 100);
    } else if (i == 1)
        set.rt_wet[r] = (uint8_t)clamp((int32_t)set.rt_wet[r] + d * 2, 0, 100);
    else if (i == 2)
        set.rt_send[r] = (uint8_t)clamp((int32_t)set.rt_send[r] + d * 2, 0, 100);
    else
        set.rt_dj = (uint8_t)(d > 0 ? set.rt_dj | 1u << r : set.rt_dj & ~(1u << r));
    rt_value(i, t);
    app_say(i == 0 && r != RT_MASTER ? rt_name(r) : i == 3 && r < RT_MASTER ? "DJ FILTER" : rt_knob(i), t);
    redraw_bf();
}
static void rt_in_at(int32_t d)          /* ROUTE: PRESETS, where the row's source is sent: ECHO (the DUB's and the REVERB's
                                          * tails alone), or a bus */
{
    uint32_t r = ui.rt_row;
    if (ui.mpage != 1u || r >= RT_MASTER)
        return;
    src_bus_turn(&set.fxb.send_to[r], d);
    app_say("SEND TO", set.fxb.send_to[r] < BUS_M ? BUS_NAME[set.fxb.send_to[r]] : "ECHO");
    redraw_bf();
    changed();
}
/* CC 70..76 in (M-012): LEVELS' four faders in their order, MASTER's PADS, HOME's GATE and DJ FILTER, whatever page is
 * up; the sound at once (REC takes it as a move), said and drawn at the next frame */
static const char *const MIX_CC[16] = {"BREAK LV", "LOOPS LV", "SHOTS LV", "BASS LV", "PADS LV", "GATE", "DJ FILTER", "FX",
                                       "CMPLX", "SWING", "BASS T1", "BASS T2", "BASS T3", "BASS DRV", "BASS LFO", "BASS GLD"};
static uint8_t *mix_pct(uint32_t i)      /* what CC 70 + i sets, where that is a byte 0..100: the faders, the bass's */
{
    return i < RT_NV ? rt_level(RT_VIS[i]) : i == 4u ? &set.pads_level : i < 10u ? 0 : i < 14u ? bass_val(BSEC_TONE, i - 10u)
           : i == 14u ? bass_val(BSEC_MOD, 1u) : bass_val(BSEC_ENGINE, 3u);
}
static const char *cc_name(uint32_t c, char *t)
{
    static const char *const ONE[6] = {"BREAK", "PATTERN", "NEXT BRK", "NEXT PAT", "PLAY", "CLOCK X2"};
    uint32_t k = c >= CC_FX4 ? 16u + c - CC_FX4 : c - CC_FX0;
    t[0] = 0;
    if (c >= CC_K1 && c < CC_K1 + 4u)
        int_cat(t, "K", (int32_t)(c - CC_K1) + 1);
    else if ((c >= CC_FX0 && c < CC_FX0 + 16u) || (c >= CC_FX4 && c < CC_FX4 + 8u)) {
        int_cat(t, "FX", (int32_t)(k / 4u) + 1);
        if (k % 4u == 3u)
            text_cat(t, " MIX");
        else
            int_cat(t, " SET", (int32_t)(k % 4u) + 1);
    } else if (c >= CC_BRK && c <= CC_X2)
        text_cat(t, ONE[c - CC_BRK]);
    else if (c >= CC_PAD0 && c < CC_PAD0 + 11u) {
        text_cat(t, "PAD ");
        text_cat(t, PAD_NAME[c - CC_PAD0]);
    } else if (c >= CC_MIX && c < CC_MIX + CC_MIX_N)
        text_cat(t, MIX_CC[c - CC_MIX]);
    return t[0] ? t : 0;
}
static uint8_t mix_cc_at;                /* 1 + the last one come in (0: none since the frame) */
static void midi_mix_cc(uint32_t i, uint32_t v)
{
    uint8_t *p = mix_pct(i);
    if (p)
        *p = (uint8_t)((v * 100u + 63u) / 127u);
    else if (i == 5u) {                  /* (the knob's steps of 5 %) */
        uint32_t g = (v * 20u + 63u) / 127u * 5u;
        set.gate = (uint8_t)(g ? g : GATE_SHUT);
    } else if (i == 7u)
        set.fx.wet = (float)v * (1.0f / 127.0f);
    else if (i == 8u)
        set.gen.complexity = (float)v * (1.0f / 127.0f);
    else if (i == 9u)
        set.swing = (uint8_t)(50u + (v * 25u + 63u) / 127u);
    else                                 /* 64: off; left of it low-pass, right high-pass */
        set.fx.dj = ((float)v - 64.0f) * (v > 64u ? 1.0f / 63.0f : 1.0f / 64.0f);
    mix_cc_at = (uint8_t)(i + 1u);
}
/* TAKEOVER (M-019): a knob's CC waits until it reaches the value, so nothing jumps. cc_now: what CC c sets, as it is
 * (0..127; -1: nothing to reach, a button or a pick) */
static int32_t cc_now(uint32_t c)
{
    uint32_t i = c >= CC_FX4 ? 16u + c - CC_FX4 : c - CC_FX0, k = i % 4u;
    const uint8_t *p;
    float f;
    if ((c >= CC_FX0 && c < CC_FX0 + 16u) || (c >= CC_FX4 && c < CC_FX4 + 8u)) {
        const brk_fxslot_t *sl = chs(i / 4u);
        if (sl->type == FXT_EMPTY)
            return -1;
        f = k == 3u ? sl->mix : sl->type == FXT_BGATE && k == 2u ? chx(i / 4u)->x[3] : sl->p[k];
    } else if (c >= CC_MIX && c < CC_MIX + CC_MIX_N) {
        i = c - CC_MIX;
        p = mix_pct(i);
        if (p || i == 5u || i == 9u)
            return ((p ? *p : i == 5u ? gate_pct() : set.swing * 4 - 200) * 127 + 50) / 100;
        f = i == 6u ? 0.504f + set.fx.dj * 0.496f : i == 7u ? set.fx.wet : set.gen.complexity;
    } else
        return -1;
    return (int32_t)(f * 127.0f + 0.5f);
}
static uint8_t cc_wait;                  /* the job waiting, to be said at the next frame (128: its knob turns the other way) */
static int cc_waits(uint32_t c)          /* job c isn't its knob's yet */
{
    int32_t now = cc_now(c);
    return now >= 0 && cw_put[c - CC_FX0] != now + 1;
}
static void cc_go(uint32_t c, uint32_t v, int soft, int32_t lo, int32_t hi)   /* (lo, hi: its range, lo over hi: the other way round) */
{
    int32_t now = cc_now(c), to = lo < hi ? clamp(now, lo, hi) : clamp(now, hi, lo), was;
    if (now >= 0) {
        was = cw_was[c - CC_FX0] - 1;
        cw_was[c - CC_FX0] = (uint8_t)(v + 1u);
        if (soft && cc_waits(c) && (uint32_t)((int32_t)v - to + 2) > 4u
            && (was < 0 || (was < to) == ((int32_t)v < to))) {   /* (neither there nor past it) */
            cc_wait = (uint8_t)(c | (lo > hi ? 128u : 0u));
            return;
        }
    }
    midi_cc(c, v);
    if (now >= 0)
        cw_put[c - CC_FX0] = (uint8_t)(cc_now(c) + 1);
}
static void mix_cc_frame(void)           /* (input, each frame) */
{
    char t[16];
    uint32_t i = mix_cc_at - 1u;
    if (cc_wait) {
        uint32_t c = cc_wait & 127u;
        if (cc_name(c, t))
            app_say(t, (cw_was[c - CC_FX0] <= cc_now(c)) != cc_wait >> 7 ? "TURN UP" : "TURN DOWN");
        cc_wait = 0u;
    }
    if (!mix_cc_at)
        return;
    mix_cc_at = 0u;
    if (i == 5u && gate_pct() == 100) {
        t[0] = 0;
        text_cat(t, "OFF");
    } else if (i == 6u)
        dj_text(set.fx.dj, t);
    else
        pct_int(i == 9u ? set.swing : ((uint32_t)cc_now(CC_MIX + i) * 100u + 63u) / 127u, t);
    app_say(i < RT_NV ? RT_NAME[RT_VIS[i]] : i == 4u ? "PADS" : MIX_CC[i], t);
    redraw_bf();
    changed();
}
static void mix_walk(int32_t d)          /* SELECT: LEVELS, each route row, then GROOVE */
{
    int32_t n = d < 0 ? -d : d;
    while (n--) {
        if (d > 0) {
            if (ui.mpage == 0u) {
                ui.mpage = 1u;
                ui.rt_row = 0u;
            } else if (ui.mpage == 1u) {
                if (ui.rt_row != RT_MASTER)
                    ui.rt_row = (uint8_t)rt_step(ui.rt_row, 0);
                else
                    ui.mpage = 2u;
            } else
                break;
        } else if (ui.mpage == 2u) {
            ui.mpage = 1u;
            ui.rt_row = RT_MASTER;
        } else if (ui.mpage == 1u) {
            if (ui.rt_row != RT_VIS[0])
                ui.rt_row = (uint8_t)rt_step(ui.rt_row, 1);
            else
                ui.mpage = 0u;
        } else
            break;
    }
    page_say();
    redraw_bf();
}
static void route_push(void)             /* ROUTE's settings into the engine (every pass: single words) */
{
    float w[BRK_SRC];
    uint32_t s;
    for (s = 0; s < BRK_SRC; s++)
        w[s] = (float)set.rt_wet[s] * 0.01f;
    brk_fx_buses_ctx(ch_fx, &set.fxb, set.rt_send);
    brk_fx_route_ctx(ch_fx, set.rt_at, w, set.rt_dj, (float)set.pads_level * 0.01f, brk_exp2f((float)set.out_db * (1.0f / 6.0206f)));
}
/* ROUTE's picture: the sources at the left, the buses and MASTER at the right, a wire from each source to its bus (its SEND
 * thin and amber), and down the right edge each effect's own sound that goes to another bus */
#define RB_Y(i) (2 + (int32_t)(i) * 28)
static const char *fx_short(uint32_t t);
static void rt_wire(int32_t x0, int32_t y0, int32_t xm, int32_t x1, int32_t y1, int32_t w, uint16_t c)
{
    cv_rect(x0 < xm ? x0 : xm, y0, x0 < xm ? xm - x0 + w : x0 - xm, w, c);
    cv_rect(xm, y0 < y1 ? y0 : y1, w, (y0 < y1 ? y1 - y0 : y0 - y1) + w, c);
    cv_rect(x1 < xm ? x1 : xm, y1, x1 < xm ? xm - x1 : x1 - xm, w, c);
}
static void rt_picture(int32_t y)
{
    uint32_t i, k, r = ui.rt_row, on = 0u;   /* on: the buses the row's sound gets to */
    if (r >= RT_BUS)
        on = 1u << (r - RT_BUS);
    else if (r == RT_MASTER)
        on = 1u << BUS_M;
    else
        on = bus_reach(set.fxb.src[r]) | (set.rt_send[r] && set.fxb.send_to[r] < BUS_M ? bus_reach(set.fxb.send_to[r]) : 0u);
    for (k = 0; k < 2u * RT_NV; k++) {   /* the wires, the row's own last */
        uint32_t s = RT_VIS[k % RT_NV], b = set.fxb.src[s], to = set.fxb.send_to[s];
        int32_t ys = y + RB_Y(k % RT_NV) + 8, xm = 66 + (int32_t)(k % RT_NV) * 6;
        if ((s == r) != (k >= RT_NV))
            continue;
        if (set.rt_send[s] && to < BUS_M)
            rt_wire(58, ys + 9, xm + 3, 102, y + RB_Y(to) + 18, 1, s == r ? C_AMB : C_DIM);
        rt_wire(58, ys, xm, 102, y + RB_Y(b) + 8, s == r ? 2 : 1, s == r ? C_HI : b < BUS_M ? C_GRAY : C_DIM);
    }
    for (k = 0; k < RT_NV; k++) {
        uint32_t s = RT_VIS[k], here = s == r;
        int32_t yb = y + RB_Y(k);
        cv_rect(2, yb, 56, 24, here ? C_BLOCK : C_BLACK);
        cv_frame(2, yb, 56, 24, here ? C_HI : C_LINE);
        cv_text(7, yb + 2, &FONT_T, RT_NAME[s], here ? C_HI : C_WHITE);
        if (set.rt_dj >> s & 1u)
            cv_text(43, yb + 2, &FONT_T, "DJ", C_AMB);
        cv_rect(7, yb + 18, 46, 2, C_LINE);
        cv_rect(7, yb + 18, (int32_t)*rt_level(s) * 46 / 100, 2, here ? C_HI : C_GRAY);
    }
    for (i = 0; i <= BUS_M; i++) {
        uint32_t lit = on >> i & 1u, here = r == (i < BUS_M ? RT_BUS + i : RT_MASTER), p;
        int32_t yb = y + RB_Y(i), x = 120;
        cv_rect(102, yb, 122, 24, here ? C_BLOCK : C_BLACK);
        cv_frame(102, yb, 122, 24, here ? C_HI : lit ? C_AMB : C_LINE);
        cv_rect(102, yb, 14, 24, lit ? C_HI : C_LINE);
        cv_text(106, yb + 5, &FONT_T, i < BUS_M ? BUS_NAME[i] : "M", lit ? C_BLACK : C_WHITE);
        for (p = 0; p < BRK_FX_SLOTS; p++)
            for (k = 0; k < BRK_FX_SLOTS; k++)
                if (set.fxb.slot[k] == (i << 4 | p) && (*chs(k)).type != FXT_EMPTY && x < 200) {
                    const char *nm = fx_short((*chs(k)).type);
                    int32_t w = text_w(&FONT_T, nm) + 3;
                    cv_rect(x, yb + 5, w, 13, fx_open(k) ? lit ? C_HI : C_GRAY : C_LINE);
                    cv_text(x + 2, yb + 5, &FONT_T, nm, fx_open(k) ? C_BLACK : C_GRAY);
                    x += w + 2;
                }
        cv_text(i < BUS_M ? 212 : 204, yb + 5, &FONT_T, i < BUS_M ? BUS_TO[set.fxb.into[i] % 5u + 1u] + 2 : "OUT", lit ? C_HI : C_GRAY);
    }
    for (k = 0; k < BRK_FX_SLOTS; k++)
        if (slot_to(k))
            rt_wire(224, y + RB_Y(slot_bus(k)) + 6, 227 + (int32_t)(k % 3u) * 4, 224, y + RB_Y(slot_to(k) - 1u) + 16, 2,
                    on >> slot_bus(k) & 1u ? C_HI : C_AMB);
}
/* LFO knob values: source levels normally; route-row values while SEL is held. */
static int mix_routed(void)             /* K1-K4 are ROUTE's row's: with SEL, and with the buses on ROUTE itself */
{
    return (ui.btn >> B_SEL & 1u) || ui.mpage == 1u;
}
static void mix_value(uint32_t h, int i, char *t)
{
    t[0] = 0;
    if (mix_routed()) {
        rt_value(i, t);
        return;
    }
    if (ui.mpage == 2u) {
        if (i == 0)
            pct_int(set.swing, t);
        return;
    }
    if (h == 1u) {
        rt_value(i, t);
        return;
    }
    if (h) {
        if (i == 0)
            pct_int(set.swing, t);
        return;
    }
    if (i >= (int)RT_NV)                 /* (K4: nothing on LEVELS) */
        return;
    if ((RT_VIS[i] == 2u && !ly_nl) || (RT_VIS[i] == 3u && !ly_ns))   /* the pack's loops, its shots: or none */
        text_cat(t, "NONE");
    else
        pct_int(*rt_level(RT_VIS[i]), t);
}

#define MIX_ROW 24  /* a fader's row */
static void mix_level_row(int32_t y, const char *name, const char *value, uint32_t level, uint32_t muted)
{
    int32_t x = 72, w = 128, fill = (int32_t)(w * (level > 100u ? 100u : level) / 100u);
    cv_text(6, y + 1, &FONT_T, name, muted ? C_DIM : C_WHITE);
    cv_rect(x, y + 5, w, 6, C_BLOCK);
    if (!muted && fill)
        cv_rect(x, y + 5, fill, 6, C_HI);
    if (!muted)
        cv_rect(x + (fill ? fill - 1 : 0), y + 3, 2, 10, C_WHITE);
    cv_text(235 - text_w(&FONT_T, value), y + 1, &FONT_T, value, muted ? C_DIM : C_WHITE);
}

static void draw_levels(int32_t y)
{
    uint32_t c;
    char value[12];
    for (c = 0; c < RT_NV; c++) {
        uint32_t r = RT_VIS[c], muted = (r == 2u && !ly_nl) || (r == 3u && !ly_ns);
        if (muted) {
            value[0] = 0;
            text_cat(value, "NONE");
        } else
            pct_int(*rt_level(r), value);
        mix_level_row(y + (int32_t)c * MIX_ROW, RT_NAME[r], value,
                      muted ? 0u : *rt_level(r), muted);
    }
    {
        char db[8];
        uint32_t out = (uint32_t)clamp((int32_t)set.out_db + 12, 0, 18) * 100u / 18u;
        value[0] = 0;
        if (set.out_db > 0) text_cat(value, "+");
        int_text(set.out_db, db);
        text_cat(value, db);
        text_cat(value, " DB");
        mix_level_row(y + MIX_ROW * (int32_t)RT_NV, RT_NAME[RT_MASTER], value, out, 0u);
    }
}

static void draw_groove(int32_t y)
{
    int32_t x = 8, w = 224, fill = (int32_t)(w * (set.swing - 50u) / 25u);
    char value[12];
    pct_int(set.swing, value);
    cv_text(8, y + 5, &FONT_T, "SWING", C_GRAY);
    cv_text2(8, y + 17, &FONT_B, value, C_WHITE);
    cv_text(232 - text_w(&FONT_T, "K1"), y + 8, &FONT_T, "K1", C_HI);
    cv_rect(x, y + 55, w, 7, C_BLOCK);
    cv_rect(x, y + 55, fill, 7, C_HI);
    cv_rect(x + (fill ? fill - 1 : 0), y + 52, 2, 13, C_WHITE);
    cv_text(x, y + 70, &FONT_XS, "50 STRAIGHT", C_GRAY);
    cv_text(232 - text_w(&FONT_XS, "75 HEAVY"), y + 70, &FONT_XS, "75 HEAVY", C_GRAY);
    cv_text(8, y + 88, &FONT_T, "TURN K1 TO CHANGE THE GROOVE", C_DIM);
}

static void draw_mixer_view(void)        /* LEVELS, ROUTE or GROOVE: the open tab has all the rows */
{
    if (ui.mpage == 0u)
        draw_levels(10);
    else if (ui.mpage == 1u)
        rt_picture(2);
    else
        draw_groove(16);
}

static void draw_mixer(void)
{
    uint32_t band;
    for (band = 0; band < 3u; band++) {
        uint32_t top = band * 60u, height = band < 2u ? 60u : 28u;
        cv_strip(height);
        cv_oy = -(int32_t)top;
        draw_mixer_view();
        cv_oy = 0;
        cv_blit(0, 44u + top);
    }
}
