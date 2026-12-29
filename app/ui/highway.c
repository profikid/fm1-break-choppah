/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: HIGHWAY, the whole session as a road (docs/PRD_TAKE_EDITOR.md TE-14): the page left of SEQ's SESSION, the
 * whole screen, no header and no foot. Everything recorded comes at you: sixteen lanes, a slice each (its waveform the
 * block, its role's colour); the FX pads gates you drive through; the pack's one-shots stones over the middle; the automation rails along both sides. It only shows
 * and zooms (SELECT, 128 bars to a quarter of one): at 128 bars the road is seen from straight above, the closer the lower the eye.
 * What sounds moves it: a kick bumps the road and flies at you, a snare lights both sides, and a pad does to the
 * picture what it does to the break (a roll jumps back, REV drives backwards, STP brakes ...).
 * Nothing is kept of the recording: each band of rows reads the events again (rc_ev), so it costs no memory.
 * (Part of app.c's unity: included after ui/edit.c, which opens it: ed.road, ed.road_zoom.) */

#define HW_PARTS 20u
static struct {
    uint32_t drawn, built, kick_at, snare_at, seed;   /* (ms) */
    uint32_t pads;                       /* the pads sounding, a frame ago */
    int32_t slice;                       /* the slice sounding, a frame ago, */
    uint32_t count;                      /* how often it had come round, */
    float pos;                           /* and where in the break */
    float n, zoom;                       /* the bars seen; their target's, a pad's pinch on it */
#if CH_HW_GEMS
    float was;                           /* the road's bar a frame ago (a one-shot begun or over since) */
#endif
    float dt, t, off, at;                  /* the session's bar; the picture ahead of it or behind (a pad); a roll's start */
    float hand[BRK_NPADS];               /* each pad held by hand: the bar it went down on */
    uint8_t kick_lane, snare_lane, play, blur, wave_max[BLK_N];
    struct { int16_t x, y, vx, vy; uint8_t w, role, life; } part[HW_PARTS];   /* what flies off: pixels / 8 */
} hw;
/* this frame's view. u: how far up the road, 0 the screen's foot, 1 its horizon (n bars on) */
static struct {
    float lo, n, vt, k, depth, top, bot, cx, lane, hump, hump_at;
    uint32_t kick, snare;                /* 256 as it hits, down to 0 */
    float a, b;                          /* only what begins on bars a .. b (CHOPPERS: its riders in between) */
    uint32_t plain0;
    uint8_t who, plain, bare;          /* CHOPPERS: the rider that meets it (gm_touch) in place of drawing it; the bars
                                          * from plain0 on with no slice recorded, with no pad either */
} hv;

/* CHOPPERS, the page left of it, rides this road (ui/chopper.c) */
static void gm_touch(int key, float bar, uint32_t a);
static void gm_wall(float bar, float to, uint32_t pad);
static uint16_t gm_color(float bar, uint16_t c);
static uint32_t gm_pad(uint32_t bar);
static float gm_wait(float t);
static void gm_reset(void);
static void gm_step(uint32_t now);
static void gm_scene(void);
static void gm_text(void);
static float gm_clock(float bar);
static int gm_panel(void);
static int gm_made(uint32_t bar);
static int hw_game(void) { return ed.road == 2u; }
static uint32_t hw_last(uint32_t p) { return hw_game() || p < NPAT ? p : NPAT - 1u; }   /* (CHOPPERS goes round and round) */
static int hw_on(void) { return ui.page == PG_SEQ && ed.road && !ui.help && !ui.env_hold; }
static float hw_s(float u) { return 1.0f / (1.0f + (u < -0.08f ? -0.08f : u) * hv.depth); }   /* how big things are there */
static float hw_y(float u, float s)      /* its row */
{
    float y = hv.bot - (hv.bot - hv.top) * u * (1.0f + hv.depth) * s;
    if (hv.hump > 0.0f) {                /* a kick's bump, rolling away */
        float d = (u - hv.hump_at) * 6.0f;
        d = 1.0f - d * d;
        if (d > 0.0f)
            y -= hv.hump * d * d * s;
    }
    return y;
}
static float hw_u(float bar) { return (bar - hv.lo) / hv.n; }
static void hw_at(float *p, float x, float u, float h)   /* a point over the road */
{
    float s = hw_s(u);
    p[0] = hv.cx + x * hv.lane * s;
    p[1] = hw_y(u, s) - h * s * hv.k;
}
static int32_t hw_i(float v) { return (int32_t)(v + 4096.5f) - 4096; }   /* rounded, below 0 too */
static void hw_rect(float x, float y, float w, float h, uint16_t c)
{
    int32_t x0 = hw_i(x), y0 = hw_i(y), x1 = hw_i(x + w), y1 = hw_i(y + h);
    cv_rect(x0, y0, x1 > x0 ? x1 - x0 : 1, y1 > y0 ? y1 - y0 : 1, c);
}
static void demo_quad(const float *p, uint16_t c)   /* four corners round, filled, a row at a time */
{
    float lo = 999.0f, hi = -999.0f;
    int32_t y, y0 = -cv_oy, y1 = y0 + (int32_t)cv_h;
    uint32_t i;
    for (i = 1; i < 8u; i += 2u) {
        lo = p[i] < lo ? p[i] : lo;
        hi = p[i] > hi ? p[i] : hi;
    }
    if (lo > (float)y0)
        y0 = (int32_t)lo;
    if (hi < (float)y1)
        y1 = (int32_t)hi + 1;
    for (y = y0; y < y1; y++) {
        float f = (float)y, a = 999.0f, b = -999.0f;
        for (i = 0; i < 8u; i += 2u) {
            const float *q = &p[i], *r = &p[(i + 2u) & 7u];
            if ((q[1] <= f) != (r[1] <= f)) {
                float x = q[0] + (r[0] - q[0]) * (f - q[1]) / (r[1] - q[1]);
                a = x < a ? x : a;
                b = x > b ? x : b;
            }
        }
        if (b >= a)
            hw_rect(a, f, b - a, 1.0f, c);
    }
}
static uint16_t hw_dark(uint16_t c, uint32_t t) { return rgb_mix(c, C_BLACK, t); }   /* t of 256 towards the ground */
static int hw_out(float y0, float y1)    /* rows y0 .. y1 have nothing in this band */
{
    return y1 + (float)cv_oy < 0.0f || y0 + (float)cv_oy >= (float)cv_h;
}

/* --- once a frame: where we are, what just sounded --- */
static void hw_spark(float x, float y, uint32_t role, uint32_t count, int32_t speed)
{
    uint32_t i;
    for (i = 0; i < HW_PARTS && count; i++)
        if (!hw.part[i].life) {
            uint32_t r = brk_rand(&hw.seed);
            hw.part[i].x = (int16_t)(x * 8.0f);
            hw.part[i].y = (int16_t)(y * 8.0f);
            hw.part[i].vx = (int16_t)((int32_t)(r & 255u) * speed / 128 - speed);
            hw.part[i].vy = (int16_t)(-speed / 2 - (int32_t)(r >> 8 & 255u) * speed / 256);
            hw.part[i].w = (uint8_t)(1u + (r >> 16) % 3u);
            hw.part[i].role = (uint8_t)role;
            hw.part[i].life = 60u;
            count--;
        }
}
static float hw_pads(const brk_status_t *st, float bars)   /* the pads sounding bend the road's time -> their zoom */
{
    static const float ROLL[BRK_ROLL_DIVS] = {0.25f, 0.125f, 0.0625f, 0.03125f, 0.015625f, 0.0833333f, 0.0416667f,
                                              0.0208333f, 0.1875f, 0.375f, 0.5f, 0.1666667f};
    uint32_t i, p = st->pads, fresh = p & ~hw.pads;
    float speed = 1.0f, zoom = 1.0f, d;
    hw.pads = p;
    if (p & 7u) {                        /* a roll: back to where it began, every repeat */
        float l = ROLL[st->roll_div % BRK_ROLL_DIVS];
        if (fresh & 7u)
            hw.at = hw.t;
        d = hw.t - hw.at;
        if (d < 0.0f || d > 64.0f)
            d = 0.0f, hw.at = hw.t;
        hw.off = -(float)(int32_t)(d / l) * l;
        for (i = 0; i < st->roll_n && i < 9u; i++)
            zoom *= 0.95f;               /* (and a little closer each time) */
        return zoom;
    }
    if (p >> PAD_REVERSE & 1u)
        speed = -1.0f;
    else if (p >> PAD_HALF & 1u || st->stretch != 1.0f) {   /* (STRETCH let go: until it is back) */
        speed = st->dbl ? (float)st->dbl : st->stretch != 1.0f || cycling() ? 1.0f / st->stretch : set.pads.half_speed;
        zoom = speed > 1.0f ? 1.5f : 0.5f;
    } else if (p >> PAD_TAPESTOP & 1u)
        speed = st->scr ? st->scr_speed : st->tape;
    else if (p >> PAD_RANDOM & 1u && st->rnd_slice >= 0 && st->rnd_grid >= 0) {   /* where the slice was taken from */
        hw.off = (float)(st->rnd_slice - st->rnd_grid) * 0.125f;
        return 1.0f;
    } else if (p >> PAD_GLITCH & 1u) {
        hw.off = (float)((int32_t)((st->glt_part * 37u + (st->steps & 3u) * 5u) & 15u) - 8) * (1.0f / 48.0f);
        return 1.0f;
    }
    if (speed != 1.0f) {
        hw.off += bars * (speed - 1.0f);
        hw.off = brk_clampf(hw.off, -4.0f, 4.0f);
    } else
        hw.off = 0.0f;
    return zoom;
}
static void hw_fade(uint32_t now, float up)   /* the pieces fly on, a kick and a snare fade (the demo's too) */
{
    uint32_t i, c;
    for (i = 0; i < HW_PARTS; i++)
        if (hw.part[i].life) {
            int32_t ms = (int32_t)(hw.dt * 1000.0f);
            hw.part[i].vy = (int16_t)(hw.part[i].vy + ms * 3 / 8);
            hw.part[i].x = (int16_t)(hw.part[i].x + hw.part[i].vx * ms / 125);
            hw.part[i].y = (int16_t)(hw.part[i].y + hw.part[i].vy * ms / 125);
            hw.part[i].life = (uint8_t)(hw.part[i].y > 240 * 8 || hw.part[i].life < 2u ? 0u : hw.part[i].life - 1u);
        }
    c = now - hw.kick_at;
    hv.kick = c < 320u ? (320u - c) * (320u - c) / 400u : 0u;
    hv.hump = c < 600u ? 30.0f * hv.k * (float)(600u - c) * (float)(600u - c) * (1.0f / 360000.0f) : 0.0f;
    hv.hump_at = up + (float)(c < 600u ? c : 0u) * 0.0016f;
    c = now - hw.snare_at;
    hv.snare = c < 320u ? (320u - c) * (320u - c) / 400u : 0u;
}
static void hw_build(const brk_status_t *st, uint32_t now)
{
    static const uint8_t SPIN[2] = {22u, 8u};
    float dt, aim, z, up;
    int game = hw_game();
    uint32_t i, c, count;
    int32_t at = ed_play_at();
    dt = (float)(now - hw.built > 100u ? 100u : now - hw.built) * 0.001f;
    hw.built = now;
    hw.dt = dt;
    hw.play = (uint8_t)(at >= 0);
    aim = at >= 0 ? (float)(set.pattern % NPAT * RC_BARS_MAX) + (float)at * (1.0f / (float)ED_BAR_T)
                  : (float)(ed.pat * RC_BARS_MAX) + (float)ed_place() * (1.0f / (float)ED_BAR_T);
    if (game && at >= 0)
        aim = gm_clock(aim);
    z = at >= 0 ? dt * (float)set.tempo_x10 * (1.0f / 2400.0f) : 0.0f;   /* the bars gone by since the last frame */
    up = aim - hw.t - z;
    if (game && at < 0)                  /* (stopped: it rides on by itself) */
        hw.t = gm_wait(hw.t + dt * (float)set.tempo_x10 * (1.0f / 2400.0f));
    else
    if (at >= 0)                         /* (the engine's clock comes a block at a time: close up that would judder) */
        hw.t = hw.drawn && up < 0.03f && up > -0.03f ? hw.t + z + up * 0.2f : aim;
    else
        hw.t = !hw.drawn ? aim : hw.t + (aim - hw.t) * brk_clampf(dt * 10.0f, 0.0f, 1.0f);
    if (!game && st->pads & ~(1u << PAD_GATE | 1u << PAD_FILTER | 1u << PAD_DUB))
        z = hw_pads(st, z);
    else {                               /* let go: the road catches up */
        z = 1.0f;
        hw.pads = st->pads;
        hw.off -= hw.off * brk_clampf(dt * 12.0f, 0.0f, 1.0f);
    }
    hw.zoom += (z - hw.zoom) * brk_clampf(dt * (float)SPIN[z >= hw.zoom], 0.0f, 1.0f);
    hw.n += ((float)(512u >> ed.road_zoom) * 0.25f - hw.n) * brk_clampf(dt * 5.0f, 0.0f, 1.0f);
    for (i = 0; i < BRK_NPADS; i++)      /* the pads held by hand: gates of their own */
        if (!(ui.keys >> BK[i] & 1u))
            hw.hand[i] = -1.0f;
        else if (hw.hand[i] < 0.0f)
            hw.hand[i] = hw.t;
    c = game ? 0u : (uint32_t)(st->pads >> PAD_FILTER & 1u) * 7u;
    hw.blur = (uint8_t)(hw.blur + (hw.blur < c) - (hw.blur > c));
    blk_peaks(hw.wave_max);

    hv.n = hw.n < 100.0f ? hw.n * hw.zoom : hw.n;
    hv.k = brk_clampf((7.0f - brk_log2f_c(hv.n)) * (1.0f / 4.4f), 0.0f, 1.0f);   /* 0 from above .. 1 on the road */
    hv.depth = (game ? 6.0f : 9.0f) * hv.k;
    hv.top = 4.0f + 58.0f * hv.k;
    hv.bot = game && gm_panel() ? 150.0f : 237.0f + 9.0f * hv.k;
    hv.lane = 10.6f + 6.9f * hv.k;
    hv.cx = 120.0f + brk_sin_turns((float)(now % 12000u) * (1.0f / 12000.0f)) * 5.0f * hv.k;
    hv.vt = brk_clampf(hw.t + hw.off, 0.0f, game ? 99999.0f : 127.999f);
    hv.lo = brk_clampf(hv.vt - 0.09f * hv.n, -0.09f * hv.n * hv.k, 128.0f - hv.n * (1.0f - 0.91f * hv.k));   /* (from above
                                          * the window stays in the session; on the road the playhead stays put) */
    hv.a = -99999.0f;
    hv.b = 99999.0f;
    if (game) {                          /* what sounds is at the screen's foot; the bars where nothing was recorded */
        hv.lo = hv.vt;
        hv.plain0 = (uint32_t)hv.vt;
        hv.plain = hv.bare = 0xFFu;
        for (i = hv.plain0 / RC_BARS_MAX; i <= hv.plain0 / RC_BARS_MAX + 1u; i++)
            for (c = 0; c < pats.p[i % NPAT].n; c++) {
                const rc_ev_t *e = ed_at(i % NPAT, c);
                if ((e->op == RC_KEY_DN || e->op == RC_PAD_DN) && e->t < pat_ticks(i % NPAT)) {
                    uint32_t b = i * RC_BARS_MAX + e->t / ED_BAR_T - hv.plain0;
                    if (b < 8u) {
                        hv.bare &= (uint8_t)~(1u << b);
                        if (e->op == RC_KEY_DN)
                            hv.plain &= (uint8_t)~(1u << b);
                    }
                }
            }
    }

    /* a slice starting (or starting again: a roll's, a key's repeat, the loop's jump back): its roles move the picture */
    count = (uint32_t)st->roll_n << 16 ^ st->key_n;
    up = hw_u(hv.vt);
    if (st->slice >= 0 && st->slice < 16 && (st->slice != hw.slice || count != hw.count || st->pos + 600.0f < hw.pos)) {
        uint32_t r = ed_slice_roles((uint32_t)st->slice);
        float p[2];
        hw_at(p, (float)st->slice - 7.5f, up, 6.0f);
        if (r & 1u) {
            hw.kick_at = now;
            hw.kick_lane = (uint8_t)st->slice;
        }
        if (r & 2u) {
            hw.snare_at = now;
            hw.snare_lane = (uint8_t)st->slice;
            hw_spark(p[0], p[1], 1u, 2u + (uint32_t)(10.0f * hv.k), 70 + (int32_t)(90.0f * hv.k));
        }
    }
    hw.slice = st->slice;
    hw.count = count;
    hw.pos = st->pos;
    hw_fade(now, up);
}

/* --- the picture, a band of rows at a time (cv_oy) --- */
static void hw_quad(float u0, float u1, float x0, float x1, uint16_t c)   /* a strip of the road, x in lanes off its middle */
{
    float s0 = hw_s(u0), s1 = hw_s(u1), y0 = hw_y(u0, s0), y1 = hw_y(u1, s1), step, s;
    int32_t y, a = hw_i(y1), b = hw_i(y0), top = -cv_oy, end = (int32_t)cv_h - cv_oy;
    if (b <= a || hw_out(y1, y0))
        return;
    step = (s0 - s1) / (float)(b - a);
    y = a > top ? a : top;
    for (s = s1 + step * (float)(y - a); y < b && y < end; y++, s += step)
        hw_rect(hv.cx + x0 * hv.lane * s, (float)y, (x1 - x0) * hv.lane * s, 1.0f, c);
}
static void hw_ground(const brk_status_t *st)
{
    static const float Z[9] = {0.0f, 0.02f, 0.06f, 0.12f, 0.2f, 0.32f, 0.5f, 0.72f, 1.0f};   /* (closer near you) */
    uint32_t i, j, bump = hv.kick > 255u ? 255u : hv.kick, light = hv.snare > 255u ? 255u : hv.snare;
    uint16_t glow = light > bump ? ed_role_color(1u) : ed_role_color(0u), line = rgb_mix(C_LINE, C_HI, bump / 2u);
    uint32_t lit = light > bump ? light : bump / 2u;
    float step = hv.n > 32.0f ? 8.0f : hv.n > 8.0f ? 1.0f : hv.n > 1.5f ? 0.25f : 0.0625f, b;
    if (hv.k > 0.2f) {
        lit = 16u + lit * 3u / 8u;
        for (i = 0; i < 14u; i++)        /* the sky over the horizon */
            cv_rect(0, hw_i(hv.top) - 2 * (int32_t)i - 2, 240, 2, hw_dark(glow, 256u - lit * (14u - i) * (14u - i) / 196u));
        if (light > 8u)                  /* a snare: both sides light up */
            for (i = 0; i < 13u; i++) {
                uint16_t c = hw_dark(ed_role_color(1u), 256u - light * (13u - i) / 26u);
                cv_rect((int32_t)i * 2, hw_i(hv.top), 2, 240, c);
                cv_rect(238 - (int32_t)i * 2, hw_i(hv.top), 2, 240, c);
            }
        if (st->slice >= 0 && st->slice < 16 && !hw_game())   /* the lane that sounds, lit to the horizon */
            for (j = 0; j < 8u; j++)
                hw_quad(Z[j] - (j ? 0.0f : 0.05f), Z[j + 1u], (float)st->slice - 8.0f, (float)st->slice - 7.0f,
                        hw_dark(ed_slice_color((uint32_t)st->slice), 190u));
    }
    if (hv.n < 1.5f || hw_game()) {                 /* close: streaks beside the road and the lanes dashed, so you see how fast it goes */
        int32_t g = (int32_t)(hv.lo * 16.0f) - 1, last = (int32_t)((hv.lo + hv.n) * 16.0f);
        for (; g <= last; g++) {
            float a = (float)g * 0.0625f;
            for (i = 0; i < 9u; i++) {
                uint32_t h = ((uint32_t)g * 9u + i) * 2654435761u >> 16;
                float u0, u1, s0, s1, x = i < 3u ? ((float)i - 1.0f) * 4.0f * hv.lane
                                                 : (8.0f * hv.lane + 14.0f + (float)(h & 127u)) * (i & 1u ? 1.0f : -1.0f);
                u0 = hw_u(i < 3u ? a : a + (float)(h >> 7 & 15u) * 0.0039f);
                u1 = u0 + 0.03f / hv.n;
                if (u0 > 1.0f || u1 < -0.08f)
                    continue;
                s0 = hw_s(u0), s1 = hw_s(u1);
                if (hw_out(hw_y(u1, s1), hw_y(u0, s0)))
                    continue;
                for (j = 0; j < (s0 > 0.5f ? 2u : 1u); j++)
                    cv_line(hw_i(hv.cx + x * s0) + (int32_t)j, hw_i(hw_y(u0, s0)), hw_i(hv.cx + x * s1) + (int32_t)j,
                            hw_i(hw_y(u1, s1)), s0 > 0.45f ? C_GRAY : s0 > 0.2f ? C_DIM : C_LINE);
            }
        }
    }
    for (i = 0; i <= 16u; i += hv.n < 1.5f ? 16u : hv.k > 0.5f ? 4u : 2u)
        for (j = 0; j < 8u; j++) {
            float a = hw_s(Z[j]), z = hw_s(Z[j + 1u]), ya = hw_y(Z[j], a), yz = hw_y(Z[j + 1u], z);
            float x = ((float)i - 8.0f) * hv.lane;
            if (!hw_out(yz, ya))
                cv_line(hw_i(hv.cx + x * a), hw_i(ya), hw_i(hv.cx + x * z), hw_i(yz), C_LINE);
        }
    for (b = (float)(int32_t)(hv.lo / step) * step; b < hv.lo + hv.n && (b <= 128.0f || hw_game()); b += step) {
        float u = hw_u(b), s = hw_s(u), y = hw_y(u, s), four = b / (step * 4.0f);
        if (u < 0.0f || hw_out(y, y + 1.0f))
            continue;
        hw_rect(hv.cx - 8.0f * hv.lane * s, y, 16.0f * hv.lane * s, 1.0f,
                four - (float)(int32_t)four < 0.01f ? rgb_mix(line, C_DIM, 80u) : s > 0.2f ? line : hw_dark(line, 110u));
    }
}
#if CH_UNLOCKS
/* NIGHT CITY (R-12): beside the road the break stands as buildings, a slice each, in its own colour and as tall as its
 * waveform, two storeys of it from front to back; the one that sounds lights up. Near the ground only, never over the road */
static void hw_city(const brk_status_t *st)
{
    float step = hv.n > 12.0f ? 2.0f : hv.n > 6.0f ? 1.0f : hv.n > 3.0f ? 0.5f : hv.n > 1.5f ? 0.25f : hv.n > 0.7f ? 0.125f : 0.0625f;
    int32_t g, last = (int32_t)((hv.lo + hv.n) / step), first = (int32_t)((hv.lo - 0.06f * hv.n) / step);
    if (hv.k < 0.4f)
        return;
    for (g = last; g >= first && g >= 0; g--) {
        uint32_t side, c;
        if ((float)g * step >= 128.0f)
            continue;
        for (side = 0; side < 2u; side++) {
            uint32_t sl = ((uint32_t)g + side * 8u) & 15u, far;
            float dir = side ? 1.0f : -1.0f;
            uint16_t col = ed_slice_color(sl);
            if (sl >= blk_n)
                continue;
            for (c = 2u; c-- > 0u;) {
                float u0 = hw_u(((float)g + (float)c * 0.42f) * step), u1 = hw_u(((float)g + (float)c * 0.42f + 0.4f) * step), s0, s1,
                      x0, x1, y0, y1, h = 0.0f, w, p[8];
                uint32_t q;
                uint16_t ink;
                if (u0 > 1.0f || u1 < -0.05f)
                    continue;
                s0 = hw_s(u0), s1 = hw_s(u1), y0 = hw_y(u0, s0), y1 = hw_y(u1, s1);
                for (q = c * BLK_W / 2u; q < (c + 1u) * BLK_W / 2u; q++)
                    h = (float)blk_px[sl][q] > h ? (float)blk_px[sl][q] : h;
                h = (14.0f + 92.0f * h / (float)(hw.wave_max[sl] ? hw.wave_max[sl] : 1u)) * brk_clampf(hv.k * 2.0f - 0.8f, 0.0f, 1.0f);
                x0 = hv.cx + dir * (8.0f * hv.lane + 30.0f) * s0, x1 = hv.cx + dir * (8.0f * hv.lane + 30.0f) * s1;
                w = 46.0f * s0;
                if (hw_out(y1 - h * s1 - 2.0f, y0 + 1.0f) && hw_out(y0 - h * s0 - 2.0f, y0 + 1.0f))
                    continue;
                far = 70u + (uint32_t)(brk_clampf(u0, 0.0f, 1.0f) * 110.0f);
                ink = hw.play && st->slice == (int32_t)sl ? rgb_mix(col, C_WHITE, 60u) : hw_dark(col, far);
                p[0] = x0, p[1] = y0, p[2] = x1, p[3] = y1, p[4] = x1, p[5] = y1 - h * s1, p[6] = x0, p[7] = y0 - h * s0;
                demo_quad(p, hw_dark(ink, 176u));
                hw_rect(side ? x0 : x0 - w, y0 - h * s0, w, h * s0, hw_dark(ink, 206u));
                hw_rect(side ? x0 : x0 - w, y0 - h * s0, w, 2.0f * s0, ink);
                if (s0 > 0.3f)           /* its windows */
                    for (q = 0; q < 12u; q++) {
                        float wy = 8.0f + (float)(q >> 2) * 14.0f;
                        if (wy + 6.0f < h && (sl * 7u + q * 5u + c * 3u) % 7u > 2u)
                            hw_rect(x0 + dir * (7.0f + (float)(q & 3u) * 10.0f) * s0, y0 - (h - wy) * s0, 4.0f * s0, 5.0f * s0, ink);
                    }
            }
        }
    }
}
#endif
/* a move's height on its rail, 0..1: where its value lies in what it can be, as near as the recording tells */
static float hw_value(uint32_t p, uint32_t i)
{
    const rc_ev_t *e = ed_at(p, i);
    union { uint32_t w; float f; } v;
    if (e->op < RC_SET8)
        return 0.5f;                     /* (a loop, a shot, the split's half) */
    v.w = ed_setting_value(p, i);
    if (e->op < RC_SET32 || (v.f < 0.001f && v.f > -0.001f && v.w))   /* a byte (or four packed in a word): most are 0..100 */
        return brk_clampf((float)(v.w & 255u) * 0.01f, 0.05f, 1.0f);
    if (ed_setting_off(e) == RC_OFF(fx) + offsetof(brk_fx_t, dj))
        return brk_clampf(v.f * 0.5f + 0.5f, 0.05f, 1.0f);
    return v.f <= 1.0f ? brk_clampf(v.f, 0.05f, 1.0f) : brk_clampf(brk_log2f_c(v.f) * 0.07f, 0.05f, 1.0f);   /* Hz, ms */
}
static void hw_rail(uint32_t p, uint32_t i, float bar, float end)   /* every kind of move its own line; its height holds until its next one */
{
    uint32_t a = ed_auto_row(ed_at(p, i)), j;
    float v, b, step, side = a & 1u ? 1.0f : -1.0f;
    uint16_t c = ed_auto_color(a);
    if (end > bar + 0.5f)
        end = bar + 0.0625f;
    if (end < hv.lo)
        return;
    v = hw_value(p, i);
    step = hv.n * (1.0f / 90.0f);
    if (step < (end - bar) * 0.125f)
        step = (end - bar) * 0.125f;
    for (j = 0, b = bar; b < end && j < 8u; b += step, j++) {
        float u = hw_u(b), s = hw_s(u), y = hw_y(u, s), h = v * 88.0f * s * hv.k;
        float x = hv.cx + side * (8.0f * hv.lane + 6.0f + (float)(a >> 1) * 5.0f * hv.k + v * 18.0f * (1.0f - hv.k)) * s;
        if (u < -0.08f || u > 1.0f || hw_out(y - h, y))
            continue;
        if (hv.k > 0.1f)
            hw_rect(x, y - h, 2.0f * s, h, hw_dark(c, 176u - hv.snare * 3u / 8u));
        hw_rect(x, y - h, 3.0f * s, 2.0f * s, hv.snare ? rgb_mix(c, C_WHITE, hv.snare / 2u) : c);
    }
}
static void hw_gate(float from, float to, uint32_t pad, int on)   /* a pad held: a gate, a frame each time it repeats */
{
    float per = 0.125f, b, e = 8.0f * hv.lane + 9.0f;
    uint16_t c = ed_pad_color(pad), dim;
    if (from > hv.lo + hv.n || to < hv.lo - 0.1f)
        return;
    if (hv.k < 0.3f) {                   /* from above: a bar over the road */
        float y1 = hw_y(hw_u(to), hw_s(hw_u(to))), y0 = hw_y(hw_u(from), hw_s(hw_u(from)));
        if (!hw_out(y1, y0))
            hw_rect(hv.cx - e, y1, 2.0f * e, y0 - y1, hw_dark(c, on ? 60u : 150u));
        return;
    }
    if (on)
        c = rgb_mix(c, C_WHITE, 96u);
    dim = hw_dark(c, 120u);
    if (pad < 3u)
        per = pad == 0u ? 0.125f : pad == 1u ? 0.0625f : 0.03125f;
    if (per < (to - from) * 0.12f)
        per = (to - from) * 0.12f;
    for (b = from + (float)(int32_t)((to - from) / per) * per; b > from - 0.001f; b -= per) {
        float u = hw_u(b), s = hw_s(u), y = hw_y(u, s), w = e * s, h = 150.0f * s * hv.k, th;
        int first = b - per < from - 0.001f;
        uint16_t k = first ? c : dim;
        if (u < -0.05f || u > 1.0f || hw_out(y - h, y))
            continue;
        th = (first ? 4.0f : 1.6f) * s;
        hw_rect(hv.cx - w, y - h, th, h, k);
        hw_rect(hv.cx + w - th, y - h, th, h, k);
        hw_rect(hv.cx - w, y - h, 2.0f * w, th, k);
        if (first && s > 0.2f) {
            int32_t tw = text_w(&FONT_T, PAD_NAME[pad]), x = hw_i(hv.cx) - tw / 2, ty = hw_i(y - h);
            cv_rect(x - 4, ty, tw + 7, 13, k);
            cv_text(x, ty + 1, &FONT_T, PAD_NAME[pad], C_BLACK);
        }
    }
}
static void hw_block(float from, float to, uint32_t slice, uint32_t vel, int on)
{
    float u0 = hw_u(from), u1 = hw_u(to), s0, s1, y0, y1, x = (float)slice - 7.5f, lift, w = 0.0f, y = 0.0f;
    float begin = u0, whole = u1 - u0;   /* (all of it: what is drawn is cut at the screen's foot and the horizon) */
    uint16_t c = ed_slice_color(slice);
    int32_t i, m, g;
    if (hw_game())
        c = gm_color(from, c);
    if (u1 > 1.0f)
        u1 = 1.0f;
    if (u0 < -0.07f)
        u0 = -0.07f;
    if (u0 >= u1)
        return;
    s0 = hw_s(u0), s1 = hw_s(u1);
    y0 = hw_y(u0, s0), y1 = hw_y(u1, s1);
    lift = 7.0f * hv.k;
    if (hw_out(y1 - lift * s1 - (hw.pads >> PAD_DUB & 1u ? 40.0f : 0.0f), y0 + 8.0f))
        return;
    if (on)
        c = rgb_mix(c, C_WHITE, 140u);
    else if (s0 < 0.25f && hv.k > 0.5f)
        c = hw_dark(c, 90u);             /* (far: into the dark) */
    if (y0 - y1 < 2.5f) {
        hw_rect(hv.cx + (x - 0.45f) * hv.lane * s0, y1 - 1.0f, 0.9f * hv.lane * s0, y0 - y1, c);
        return;
    }
    m = (int32_t)(y0 - y1);
    if (m > (int32_t)BLK_W)              /* (long ones in finer steps, so their sides run straight along the road) */
        m = m < 3 * (int32_t)BLK_W ? (int32_t)BLK_W : m < 150 ? m / 3 : 50;
    for (g = hw.pads >> PAD_DUB & 1u && s0 > 0.2f ? 3 : 0; g >= 0; g--) {   /* DUB: its echoes behind it, up and away */
        uint16_t k = g ? hw_dark(c, 100u + 45u * (uint32_t)g) : c;
        float ya, sa = s1;
        ya = y1;
        for (i = m - 1; i >= 0; i--) {   /* the slice's waveform, its start nearest */
            float u = u0 + (u1 - u0) * (float)i / (float)m, s = hw_s(u), yb = hw_y(u, s);
            uint32_t q = (uint32_t)((u - begin) / whole * ((float)BLK_W - 0.01f));
            float env = slice < blk_n ? (float)blk_px[slice][q] / (float)hw.wave_max[slice] : 0.5f;
            w = hv.lane * 1.5f * (0.3f + 0.7f * env * (float)vel * 0.0625f) * s;
            y = ya - (lift + 12.0f * (float)g) * sa;
            hw_rect(hv.cx + x * hv.lane * s - w * 0.5f, y, w, yb - lift * s - (ya - lift * sa) + 1.0f, k);
            y = yb - (lift + 12.0f * (float)g) * s;
            ya = yb, sa = s;
        }
    }
    hw_rect(hv.cx + x * hv.lane * s0 - w * 0.5f, y, w, lift * s0 + 1.0f, hw_dark(c, 115u));   /* its near side */
    if (hv.k > 0.8f && s0 > 0.45f) {
        char t[4];
        int_text((int32_t)slice + 1, t);
        ed_micro_text(hw_i(hv.cx + x * hv.lane * s0) - 2 * (int32_t)text_len(t), hw_i(y) + 1, t, C_WHITE);
    }
}
static void hw_item(int key, float bar, float end, uint32_t a, uint32_t vel)
{
    int on = hw.play && hv.vt >= bar && hv.vt < end;
    if (bar < hv.a || bar >= hv.b)
        return;
    if (hv.who)
        gm_touch(key, bar, a);
    else if (key)
        hw_block(bar, end, a, vel, on);
    else if (hw_game())
        gm_wall(bar, end, a);
    else
        hw_gate(bar, end, a, on);
}
#if CH_BASS_SESSION
/* the bass (PRD_BASS 11.4): its notes a line painted on the road, across it by pitch (low left, high right), as long
 * as each plays, ice; the one sounding white; under the slices */
static void hw_bass(float bar, float end, uint32_t note)
{
    float x = brk_clampf(((float)note - 48.0f) * 0.31f, -7.6f, 7.6f);
    hw_quad(hw_u(bar), hw_u(end), x - 0.32f, x + 0.32f, hw.play && hv.vt >= bar && hv.vt < end ? C_WHITE : ED_ICE);
    hw_quad(hw_u(bar), hw_u(bar) + 0.004f, x - 0.6f, x + 0.6f, ED_ICE);   /* (its start: a bar across) */
}
#endif
#ifdef PLAT_HOST
static uint32_t hw_gems, hw_bursts;      /* (for a script: the one-shots drawn in the last frame, those burst) */
#endif
#if CH_HW_GEMS
/* a one-shot (TE-26): a cut stone over the middle of the road, spinning, its shadow under it, its tail as long as it
 * sounds. It stops at the playhead, white, while its tail reels in, and bursts when it is over. x: lanes off the middle */
static void hw_gem(float bar, float end, uint32_t s, float x)
{
    float u0 = hw_u(bar > hv.vt ? bar : hv.vt), u1 = hw_u(end), h, z, m, c0 = 0.0f, d0 = 0.0f, c1, d1, p[8], q[2];
    uint16_t c = ed_snd_color(s), k;
    uint32_t i, j;
    int on = hw.play && bar <= hv.vt;
    if (!cv_oy && hw.play) {             /* (once a frame: its hit, its burst) */
        int over = end > hw.was && end <= hv.vt;
        if (over || (bar > hw.was && on)) {
            hw_at(q, x, hw_u(hv.vt), 40.0f);
            for (i = 0; over && i < HW_PARTS; i++)   /* (all the pieces are its own) */
                hw.part[i].life = 0u;
#ifdef PLAT_HOST
            hw_bursts += (uint32_t)over;
#endif
            hw_spark(q[0], q[1], s + 1u, over ? HW_PARTS : 5u, over ? 170 : 90);
        }
    }
    if (end <= hv.vt || u0 > 1.0f)
        return;
#ifdef PLAT_HOST
    hw_gems += !cv_oy;
#endif
    z = hw_s(u0);
    h = 52.0f + 5.0f * brk_sin_turns(hw.t * 2.0f + bar);
    m = hv.lane * z * (0.25f + 1.5f * hv.k);   /* its size: from above a small one */
    hw_at(q, x, u0, h);
    if (u1 > 1.0f)
        u1 = 1.0f;
    if (on)
        c = rgb_mix(c, C_WHITE, 90u);
    else if (z < 0.2f)
        c = hw_dark(c, 64u);
    k = rgb_mix(C_LINE, C_BLACK, 128u);
    hw_quad(u0, u1, x - 0.5f, x + 0.5f, k);
    hw_rect(q[0] - m * 0.8f, q[1] + h * z * hv.k, m * 1.6f, m * 0.24f, k);
    for (i = 4u; i-- > 0u;) {            /* the tail, narrower and darker up the road */
        for (j = 0; j < 4u; j++) {
            float a = (float)(i + j / 2u), w = 0.8f - 0.15f * a;
            hw_at(p + 2u * j, j - 1u < 2u ? x + w : x - w, u0 + (u1 - u0) * 0.25f * a, h);
        }
        demo_quad(p, hw_dark(c, 80u + 36u * i));
    }
    for (i = 0; i < 7u; i++, c0 = c1, d0 = d1) {   /* the stone: six sides, those towards you, above and below its girdle */
        float a = hw.t * 1.1f + bar + (float)i * (1.0f / 6.0f);
        d1 = brk_sin_turns(a), c1 = brk_sin_turns(a + 0.25f);
        if (!i || d0 + d1 <= 0.0f)
            continue;
        j = (uint32_t)(56.0f * (c0 + c1) + 112.0f);   /* (the light from the left) */
        p[0] = q[0] + c0 * m, p[1] = q[1] + d0 * m * 0.28f;
        p[2] = q[0] + c1 * m, p[3] = q[1] + d1 * m * 0.28f;
        p[4] = p[6] = q[0];
        p[5] = p[7] = q[1] - m * 1.05f;
        demo_quad(p, rgb_mix(hw_dark(c, j / 2u), C_WHITE, 180u - j * 3u / 4u));
        p[5] = p[7] = q[1] + m * 1.25f;
        demo_quad(p, hw_dark(c, 60u + j * 3u / 4u));
    }
    if (z > 0.3f && hv.n <= 6.0f) {      /* its name */
        const char *t = ed_snd_label(s);
        int32_t w = 4 * (int32_t)text_len(t) + 3, tx = hw_i(q[0]) - w / 2, ty = hw_i(q[1] - m * 1.05f) - 11;
        cv_rect(tx, ty, w, 9, C_BLACK);
        ed_micro_text(tx + 2, ty + 2, t, C_WHITE);
    }
}
#endif
/* far to near, HE_BLOCKS the slices (and the one-shots), HE_ALL the pads' gates with them, HE_GATES those alone,
 * HE_BASS the bass's line, HE_RAILS the moves beside the road */
enum { HE_BLOCKS, HE_ALL, HE_GATES, HE_BASS, HE_RAILS };
static void hw_events(int what)
{
    float next[EA_N], from = CH_HW_GEMS ? hv.lo - 4.0f : hv.lo;   /* (a one-shot sounds on past its pattern's end; next: rails', gems') */
    uint32_t p, P, i, p0 = from < 8.0f ? 0u : (uint32_t)from / RC_BARS_MAX, p1 = (uint32_t)(hv.lo + hv.n) / RC_BARS_MAX;
    for (i = 0; i < EA_N; i++)
        next[i] = 99999.0f;
    if (hw_game() && what < HE_BASS) {   /* CHOPPERS: where nothing is recorded, the plain break, a pad of its own */
        const brk_break_t *b = brk_get_break_ctx(ch_engine);
        uint32_t k, n = b && b->bars ? b->nslices / b->bars : 0u;
        for (i = 8u; i-- > 0u;) {
            uint32_t bar = hv.plain0 + i;
            if (hv.bare >> i & 1u && gm_made(bar))
                hw_item(0, (float)bar + 0.75f, (float)bar + 1.0f, gm_pad(bar), 0u);
            if (!(hv.plain >> i & 1u))
                continue;
            for (k = n; k-- > 0u;)
                if ((float)bar + (float)k / (float)n < hv.lo + hv.n)
                    hw_item(1, (float)bar + (float)k / (float)n, (float)bar + ((float)k + 0.85f) / (float)n, (bar % b->bars * n + k) & 15u, 16u);
        }
    }
    for (P = hw_last(p1); P + 1u > p0; P--)
        for (p = P % NPAT, i = pats.p[p].n; i-- > 0u;) {
            const rc_ev_t *e = ed_at(p, i);
            uint32_t op = e->op & (uint8_t)~RC_FRESH, lane = ed_lane(e);
            int key = op == RC_KEY_DN, u, seen, shot = CH_HW_GEMS && !hw_game() && (op == RC_SHOT_DN || op == RC_CHROM_DN);
            float bar, end, *nx;
            if (what == HE_RAILS ? !op || op == RC_SHOT_UP || op == RC_CHROM_UP || (lane != EF_LAYER && lane != EF_AUTO) || shot
                : what == HE_BASS ? op != RC_BASS_DN
                : key || shot ? what == HE_GATES : what == HE_BLOCKS || (op != RC_PAD_DN && op != RC_PFX))
                continue;
            if (e->t >= pat_ticks(p) || ed_state(p, e))
                continue;
            bar = (float)(P * RC_BARS_MAX) + (float)e->t * (1.0f / (float)ED_BAR_T);
            seen = bar <= hv.lo + hv.n;
            if (what == HE_RAILS || shot) {
                nx = &next[shot ? 0u : ed_auto_row(e)];
                end = *nx;
                *nx = bar;
                if (!seen)
                    continue;
#if CH_HW_GEMS
                if (shot) {              /* (into the next one: beside the middle, that one on it) */
                    float to = bar + (float)(ed_shot_end(e) - e->t) * (1.0f / (float)ED_BAR_T);
                    hw_gem(bar, to, ed_snd(e), to <= end ? 0.0f : e->a & 1u ? 2.4f : -2.4f);
                } else
#endif
                    hw_rail(p, i, bar, end);
                continue;
            }
            if (!seen)
                continue;
            u = ed_up(p, i);
            end = u >= 0 ? bar + (float)(ed_at(p, (uint32_t)u)->t - e->t) * (1.0f / (float)ED_BAR_T) : bar + (what == HE_BASS ? 0.25f : 0.0625f);
            if (end < hv.lo)
                continue;
#if CH_BASS_SESSION
            if (what == HE_BASS)
                hw_bass(bar, end, e->a & 127u);
            else
#endif
            if (key || e->a < BRK_NPADS)
                hw_item(key, bar, end, key ? e->a & 15u : e->a, ed_vel(e));
        }
}
static void hw_pieces(void)
{
    uint32_t i;
    for (i = 0; i < HW_PARTS; i++)
        if (hw.part[i].life)
            cv_rect(hw.part[i].x / 8, hw.part[i].y / 8, hw.part[i].w, hw.part[i].w,
                    rgb_mix(hw.part[i].role > 3u ? ed_row_color(hw.part[i].role) : ed_role_color(hw.part[i].role), C_WHITE, 120u));
}
static void hw_front(uint32_t now)       /* what is nearest: the playhead, a kick flying at you, the pieces */
{
    float u = hw_u(hv.vt), s = hw_s(u), y = hw_y(u, s);
    uint32_t i, c = hw_game() ? 999u : now - hw.kick_at;
    for (i = 0; i < BRK_NPADS && !hw_game(); i++)   /* the pads you hold: gates to the end of what you see of them */
        if (hw.hand[i] >= 0.0f)
            hw_gate(hw.hand[i] < hv.vt ? hw.hand[i] : hv.vt, hv.vt + hv.n * 0.15f, i, 1);
    if (!hw_game())
        hw_rect(hv.cx - (8.0f * hv.lane + 6.0f) * s, y, (16.0f * hv.lane + 12.0f) * s, 1.0f, th_warn);
    if (c < 280u && hv.k > 0.3f) {
        float g = (float)c * (1.0f / 280.0f), w = 10.0f + 150.0f * g * g, h = w * 0.7f;
        float x = hv.cx + ((float)hw.kick_lane - 7.5f) * hv.lane * s * (1.0f - g), m = y - 6.0f + (126.0f - y) * g;
        uint16_t k = hw_dark(ed_role_color(0u), (uint32_t)(g * 220.0f));
        for (i = 0; i < 3u; i++)
            cv_frame(hw_i(x - w) + (int32_t)i, hw_i(m - h) + (int32_t)i, hw_i(2.0f * w) - 2 * (int32_t)i, hw_i(2.0f * h) + 3 - 2 * (int32_t)i, k);
    }
    hw_pieces();
}
static void hw_bend(const brk_status_t *st)   /* a pad's effect on the band drawn, row by row */
{
    uint16_t row[240];
    uint32_t y, x, w = hw.blur;
    int32_t top = -cv_oy;
    for (y = 0; y < cv_h; y++) {
        uint16_t *q = &cv_px[y * cv_w];
        uint32_t line = (uint32_t)top + y;
        if (st->pads >> PAD_GATE & 1u && !hw_game() && st->gate < 0.5f && line % 24u < 20u) {   /* GAT shut: the blinds down */
            for (x = 0; x < 240u; x++)
                q[x] = swap16(C_BLACK);
            continue;
        }
        if (st->pads >> PAD_GLITCH & 1u) {   /* GLT: slabs of the picture slip sideways */
            uint32_t h = (line / 17u + st->glt_part * 5u + (st->steps & 3u) * 3u) * 2654435761u >> 24;
            if (h < 110u) {
                uint32_t s = 20u + h * 2u;
                for (x = 0; x < 240u; x++)
                    row[x] = q[x];
                for (x = 0; x < 240u; x++)
                    q[x] = row[(x + s) % 240u];
            }
        }
        if (st->pads >> PAD_TAPESTOP & 1u && !st->scr && st->tape < 0.6f)   /* STP: the light goes with the speed */
            for (x = 0; x < 240u; x++) {
                uint32_t c = swap16(q[x]);
                c = st->tape < 0.25f ? c >> 2 & 0x39E7u : c >> 1 & 0x7BEFu;
                q[x] = swap16(c);
            }
        if (w) {                         /* FLT: out of focus */
            uint32_t r = 0u, g = 0u, b = 0u, n = 2u * w + 1u, inv = 65536u / n;
            for (x = 0; x < 240u; x++)
                row[x] = swap16(q[x]);
            for (x = 0; x < 240u + w; x++) {
                if (x < 240u)
                    r += row[x] >> 11, g += row[x] >> 5 & 63u, b += row[x] & 31u;
                if (x >= n)
                    r -= row[x - n] >> 11, g -= row[x - n] >> 5 & 63u, b -= row[x - n] & 31u;
                if (x >= w)
                    q[x - w] = swap16((r * inv >> 16) << 11 | (g * inv >> 16) << 5 | (b * inv >> 16));
            }
        }
    }
}
static void hw_band(const brk_status_t *st, uint32_t now, uint32_t top, uint32_t h)
{
    cv_strip(h);
    cv_oy = -(int32_t)top;
    hw_ground(st);
#if CH_UNLOCKS
    if (!hw_game() && ul_open(UL_CITY))
        hw_city(st);
#endif
    hw_events(HE_RAILS);
    if (hw_game())
        gm_scene();
    else {
#if CH_BASS_SESSION
        hw_events(HE_BASS);
#endif
        if (hv.k < 0.3f)
            hw_events(HE_GATES);                /* (from above the gates lie under the slices) */
        hw_events(hv.k >= 0.3f ? HE_ALL : HE_BLOCKS);
    }
    hw_front(now);
    if (hw.blur || st->pads & ((uint32_t)!hw_game() << PAD_GATE | 1u << PAD_GLITCH | 1u << PAD_TAPESTOP))
        hw_bend(st);
    if (hw_game())
        gm_text();
    if (now < ui.msg_until && top == 180u) {   /* no header here: what a control did, for a moment */
        int32_t w = text_w(&FONT_T, ui.msg[0]) + text_w(&FONT_T, ui.msg[1]) + 18, x;
        cv_rect(4, 221, w, 15, C_BLACK);
        x = cv_text(10, 223, &FONT_T, ui.msg[0], C_WHITE);
        cv_text(x + 6, 223, &FONT_T, ui.msg[1], C_HI);
    }
    cv_oy = 0;
    cv_blit(0, top);
}
static void hw_draw(const brk_status_t *st, uint32_t now)   /* ~30 times a second, the whole screen */
{
    uint32_t top = ui.guide ? 44u : 0u, h;   /* (the page guide's panel stays over the top) */
    if (now - hw.drawn < (ed.road_zoom > 6u ? 28u : 33u) && hw.drawn)   /* (the screen takes ~21 ms of it) */
        return;
    hw_build(st, now);
#ifdef PLAT_HOST
    hw_gems = 0u;
#endif
    if (hw_game()) {
        gm_step(now);
        hv.a = -99999.0f;
        hv.b = 99999.0f;
    }
    hw.drawn = now | 1u;
    for (; top < 240u; top += h) {
        h = 60u - top % 60u;
        hw_band(st, now, top, h);
        rc_poll();                       /* (the recording's events, on time between the bands) */
    }
#if CH_HW_GEMS
    hw.was = hv.vt;
#endif
}
static void hw_enter(void)               /* from above, down onto the road */
{
    hw.drawn = 0u;
    hw.n = 128.0f;
    hw.zoom = 1.0f;
    hw.off = 0.0f;
    hw.slice = -1;
    hw.seed |= 1u;
    hw.kick_at = hw.snare_at = plat_ms() - 1000u;
    if (hw_game())
        gm_reset();
}
