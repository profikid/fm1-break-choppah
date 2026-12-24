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
#if CH_BASS_SUBWAY                       /* (source 1, the fills' until 6 Dec 2026, is EDIT's bass: PRD_BASS v2) */
static const char *const RT_NAME[RT_ROWS] = {"BREAK", "BASS", "LOOPS", "SHOTS", "MASTER"};
#define RT_NV 4u                         /* the sources shown: BREAK, LOOPS, SHOTS, BASS (their engine index: RT_VIS) */
static const uint8_t RT_VIS[RT_NV] = {0u, 2u, 3u, 1u};
#else
static const char *const RT_NAME[RT_ROWS] = {"BREAK", "", "LOOPS", "SHOTS", "MASTER"};
#define RT_NV 3u                         /* the sources shown: BREAK, LOOPS, SHOTS (their engine index: RT_VIS) */
static const uint8_t RT_VIS[RT_NV] = {0u, 2u, 3u};
#endif
#if CH_BUSES
#define RT_BUS 5u                        /* ROUTE's rows past MASTER: the buses, A at 5 */
static const char *rt_name(uint32_t r) { return r < RT_BUS ? RT_NAME[r] : BUS_NAME[r - RT_BUS]; }
#else
static const char *rt_name(uint32_t r) { return RT_NAME[r]; }
#endif
static uint8_t *rt_level(uint32_t s)    /* source s's fader: the MIXER's LEVELS */
{
#if CH_BASS_SUBWAY
    if (s == 1u)
        return &set.bass_level;
#endif
    return s == 2u ? &set.lane_level : s == 3u ? &set.shot_level : &set.brk_level;
}
#if CH_BUSES
static uint32_t rt_step(uint32_t r, int up)   /* ROUTE's row after r (up: before it): the sources, A to D, MASTER */
{
    static const uint8_t ORD[] = {0u, 2u, 3u,
#if CH_BASS_SUBWAY
                                  1u,
#endif
                                  RT_BUS, RT_BUS + 1u, RT_BUS + 2u, RT_BUS + 3u, RT_MASTER};
    uint32_t k = 0u;
    while (ORD[k] != r)
        k++;
    return ORD[up ? k - (k > 0u) : k + (k + 1u < sizeof ORD)];
}
#else
static uint32_t rt_step(uint32_t r, int up)   /* ROUTE's row after r (up: before it), over the sources shown, then
                                               * MASTER */
{
    uint32_t k;
    if (r == RT_MASTER)
        return up ? RT_VIS[RT_NV - 1u] : RT_MASTER;
    for (k = 0; k < RT_NV && RT_VIS[k] != r; k++)
        ;
    if (up)
        return k ? RT_VIS[k - 1u] : RT_VIS[0];
    return k + 1u < RT_NV ? RT_VIS[k + 1u] : RT_MASTER;
}
#endif
static void pct_int(uint32_t v, char *t)
{
    int_text((int32_t)v, t);
    text_cat(t, "%");
}
#if CH_BUSES
static int rt_shift(void) { return ui.mpage == 1u && ui.btn >> B_SEL & 1u; }   /* SEL on ROUTE: a source's K2 is its WET */
#endif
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
#if CH_BUSES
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
#endif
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
#if CH_BUSES
    static const char *const K[3][4] = {{"LEVEL", "BUS", "SEND", "DJ"}, {"FX", "PADS", "CLICK", "OUT"}, {"LEVEL", "WET", "INTO", ""}};
    return K[ui.rt_row == RT_MASTER ? 1 : ui.rt_row >= RT_BUS || (i == 1 && rt_shift()) ? 2 : 0][i & 3];
#else
    static const char *const K[2][4] = {{"LEVEL", "WET", "SEND", "DJ"}, {"FX", "PADS", "CLICK", "OUT"}};
    return K[ui.rt_row == RT_MASTER][i & 3];
#endif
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
#if CH_BUSES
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
#endif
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
#if CH_BUSES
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
#else
static void rt_in_at(int32_t d)          /* ROUTE: PRESETS, the slot the row's source goes in at */
{
    uint32_t r = ui.rt_row;
    char t[12] = "IN AT ";
    if (r == RT_MASTER) {
        app_say("MASTER", "AFTER SLOT 6");
        return;
    }
    set.rt_at[r] = (uint8_t)clamp((int32_t)set.rt_at[r] + (d > 0 ? 1 : -1), 0, BRK_FX_SLOTS - 1);
    text_cat(t, SLOT_NUM[set.rt_at[r]]);
    app_say(RT_NAME[r], t);
    redraw_bf();
    changed();
}
#endif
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
#if CH_BUSES
    brk_fx_buses_ctx(ch_fx, &set.fxb, set.rt_send);
#endif
    brk_fx_route_ctx(ch_fx, set.rt_at, w, set.rt_dj, (float)set.pads_level * 0.01f, brk_exp2f((float)set.out_db * (1.0f / 6.0206f)));
}
#if CH_BUSES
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
#else
static int rt_passes(uint32_t s, uint32_t k)   /* source s goes through slot k (in before it, some of it through) */
{
    return k >= set.rt_at[s] && set.rt_wet[s] && *rt_level(s);
}
/* the compact ROUTE picture: six FX slots, the three source rows and MASTER */
static void rt_row_draw(uint32_t r, int32_t y)
{
    uint32_t here = ui.rt_row == r, k;
    int32_t yc = y + 6, x;
    char t[12];
    if (here) {
        cv_rect(0, y, 240, 15, C_BLOCK);
        cv_rect(0, y, 2, 15, C_HI);
    }
    cv_text(6, y, &FONT_XS, RT_NAME[r], here ? C_HI : C_WHITE);
    cv_rect(6, y + 11, 40, 2, C_LINE);   /* its level (MASTER: its FX) */
    {
        float lv = r == RT_MASTER ? set.fx.wet : (float)*rt_level(r) * 0.01f;
        cv_rect(6, y + 11, (int32_t)(40.0f * brk_clampf(lv, 0.0f, 1.0f) + 0.5f), 2, here ? C_HI : C_GRAY);
    }
    t[0] = 0;
    if (r == RT_MASTER) {                /* after slot 6: the pads, the limiter, OUT */
        cv_rect(52, yc - 1, 138, 2, C_WHITE);
        cv_line(186, yc - 4, 190, yc - 1, C_WHITE);
        cv_line(186, yc + 2, 190, yc - 1, C_WHITE);
        cv_rect(98, y + 1, 34, 13, C_BLOCK);
        cv_frame(98, y + 1, 34, 13, C_LINE);
        cv_text(103, y + 1, &FONT_T, "PADS", C_GRAY);
        cv_rect(140, y + 1, 28, 13, C_BLOCK);
        cv_frame(140, y + 1, 28, 13, C_LINE);
        cv_text(146, y + 1, &FONT_T, "LIM", C_GRAY);
        {
            char db[8];
            if (set.out_db > 0) text_cat(t, "+");
            int_text(set.out_db, db);
            text_cat(t, db);
        }
        text_cat(t, " DB");
    } else {
        uint32_t at = set.rt_at[r], wet = set.rt_wet[r];
        int32_t xin = 60 + (int32_t)at * 20;
        if (set.rt_dj >> r & 1u)         /* the DJ filter on it */
            cv_text(42, y, &FONT_T, "DJ", C_HI);
        for (x = 52; x < xin - 2; x += 3)   /* the slots it skips: dotted */
            cv_rect(x, yc, 1, 1, C_LINE);
        if (wet) {                       /* its share through: in at its slot, on to OUT */
            cv_rect(xin, yc - 1, 190 - xin, 2, wet >= 50u ? C_HI : C_AMB);
            cv_rect(xin - 5, yc - 3, 2, 7, wet >= 50u ? C_HI : C_AMB);
            cv_rect(xin - 3, yc - 2, 2, 5, wet >= 50u ? C_HI : C_AMB);
            cv_rect(xin - 1, yc - 1, 2, 3, wet >= 50u ? C_HI : C_AMB);
            cv_line(186, yc - 4, 190, yc - 1, wet >= 50u ? C_HI : C_AMB);
            cv_line(186, yc + 2, 190, yc - 1, wet >= 50u ? C_HI : C_AMB);
        }
        if (wet < 100u) {                /* the dry share goes around the FX slots */
            cv_rect(52, yc + 7, 138, 1, C_GRAY);
            cv_line(186, yc + 4, 190, yc + 7, C_GRAY);
            cv_line(186, yc + 10, 190, yc + 7, C_GRAY);
        }
        for (k = at; wet && k < BRK_FX_SLOTS; k++) {   /* a square at each slot it goes through */
            const brk_fxslot_t *sl = chs(k);
            int32_t cx = 70 + (int32_t)k * 20;
            if (sl->type == FXT_EMPTY)
                continue;
            cv_rect(cx - 3, yc - 3, 7, 7, here ? C_BLOCK : C_BLACK);
            if (sl->on)
                cv_rect(cx - 2, yc - 2, 5, 5, C_HI);
            else
                cv_frame(cx - 2, yc - 2, 5, 5, C_GRAY);
        }
        pct_int(*rt_level(r), t);
    }
    cv_text(236 - text_w(&FONT_T, t), y + 1, &FONT_T, t, here ? C_WHITE : C_GRAY);
}
static void rt_picture(int32_t y)
{
    uint32_t k;
    for (k = 0; k < BRK_FX_SLOTS; k++) { /* the slots, as FX's tab bar shows them: amber on, grey bypassed, an outline
                                          * empty */
        const brk_fxslot_t *sl = chs(k);
        int32_t x = 63 + (int32_t)k * 20, op = sl->on && sl->type != FXT_EMPTY;
        if (sl->type == FXT_EMPTY)
            cv_frame(x, y + 2, 13, 11, C_LINE);
        else
            cv_rect(x, y + 2, 13, 11, op ? C_HI : C_LINE);
        cv_text(x + 4, y + 1, &FONT_T, SLOT_NUM[k], op ? C_BLACK : sl->type == FXT_EMPTY ? C_LINE : C_GRAY);
    }
    cv_text(196, y + 1, &FONT_T, "OUT", C_GRAY);
    for (k = 0; k < RT_NV; k++)
        rt_row_draw(RT_VIS[k], y + 13 + (int32_t)k * 15);
    {
        int32_t m = y + 13 + (int32_t)RT_NV * 15;   /* (MASTER under the sources) */
        cv_rect(0, m, 240, 1, C_BLOCK);
        rt_row_draw(RT_MASTER, m + 2);
        cv_rect(8, m + 22, 14, 2, C_AMB);
        cv_text(26, m + 18, &FONT_XS, "WET", C_GRAY);
        cv_rect(68, m + 22, 14, 2, C_GRAY);
        cv_text(86, m + 18, &FONT_XS, "DRY", C_GRAY);
        cv_text(142, m + 18, &FONT_XS, "LEFT TO RIGHT", C_DIM);
    }
}
#endif
/* LFO knob values: source levels normally; route-row values while SEL is held. */
static int mix_routed(void)             /* K1-K4 are ROUTE's row's: with SEL, and with the buses on ROUTE itself */
{
    return (ui.btn >> B_SEL & 1u) || (CH_BUSES && ui.mpage == 1u);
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

#if !CH_MIX_TABS
static void mix_section(int32_t y, const char *name, uint32_t active, const char *summary)
{
    cv_rect(0, y, 240, 15, active ? C_BLOCK : C_BLACK);
    if (active) cv_rect(0, y, 2, 15, C_HI);
    cv_text(7, y + 1, &FONT_T, name, active ? C_HI : C_GRAY);
    cv_text(234 - text_w(&FONT_T, summary), y + 1, &FONT_T, summary, C_GRAY);
    cv_rect(0, y + 14, 240, 1, C_LINE);
}

#endif
#define MIX_ROW (CH_MIX_TABS ? 24 : 16)  /* a fader's row */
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
    if (!CH_MIX_TABS) cv_text(6, y + 18 + 16 * (int32_t)RT_NV, &FONT_XS, RT_NV > 3u ? "K1-K4 SOURCE LEVELS   LFO: ROUTE / GROOVE"
                                                                  : "K1-K3 SOURCE LEVELS   LFO: ROUTE / GROOVE", C_GRAY);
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

#if CH_MIX_TABS
static void draw_mixer_view(void)        /* LEVELS, ROUTE or GROOVE: the open tab has all the rows */
{
    if (ui.mpage == 0u)
        draw_levels(10);
    else if (ui.mpage == 1u)
        rt_picture(CH_BUSES ? 2 : 24);
    else
        draw_groove(16);
}
#else
static void draw_mixer_view(void)
{
    static const char *const SECTION[3] = {"LEVELS", "ROUTE", "GROOVE"};
    int32_t y = 0;
    if (ui.mpage == 0u) {
        mix_section(y, SECTION[0], 1u, "MASTER OUT");
        y += 15;
        draw_levels(y);
        y += 95;
        mix_section(y, SECTION[1], 0u, "FX ROUTING");
        y += 15;
        mix_section(y, SECTION[2], 0u, "SWING");
    } else if (ui.mpage == 1u) {
        mix_section(y, SECTION[0], 0u, "LEVELS");
        y += 15;
        mix_section(y, SECTION[1], 1u, RT_NAME[ui.rt_row]);
        y += 15;
        rt_picture(y);
        y += RT_NV > 3u ? 103 : 92;
        mix_section(y, SECTION[2], 0u, "SWING");
    } else {
        mix_section(y, SECTION[0], 0u, "LEVELS");
        y += 15;
        mix_section(y, SECTION[1], 0u, "FX ROUTING");
        y += 15;
        mix_section(y, SECTION[2], 1u, "K1");
        y += 15;
        draw_groove(y);
    }
}
#endif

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
