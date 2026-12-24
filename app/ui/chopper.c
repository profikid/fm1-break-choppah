/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: CHOPPERS, a game on HIGHWAY's road for one or two players (docs/PRD_TAKE_EDITOR.md TE-16): the page left of
 * HIGHWAY (ed.road 2). Two knobs a rider: K1 / K3 steer (a detent, a lane), K2 / K4 the gas (up the road: at the slices
 * first, worth more, seen later; it runs down by itself). What a rider catches is heard, what nobody catches is all but
 * silent (gm_duck, app_render's BREAK fader). An FX pad is a wall with an opening: ridden through, it sounds and hits the
 * other rider. Ride into the other one and you shove it, off the road if it is near the edge.
 * A ride lasts as long as the lives do (SELECT on the title: 3, 5, 9, 15 or no limit): into a wall or off the road costs
 * one, every 200 points is one more, the last one riding wins. It goes through the session in order from the pattern
 * picked, round and round (gm_clock: gm.lap); every 16 bars is a level, the openings narrower, from the fourth a gate in
 * every bar. A bar without a pad has one of its own (gm_made), one without slices the plain break's. The rules stand on
 * the title, a card at a time (gm_cards); what just happened is said in words (gm_tell). The recording is never touched.
 * What was caught is kept a byte a 32nd of a bar, eight bars round (gm.by), so the road itself stays HIGHWAY's: hw_events
 * reads it, drawing (gm_wall, gm_color) or, with hv.who, meeting the riders (gm_touch).
 * (Part of app.c's unity: included after ui/highway.c.) */

#define GM_LEVEL 16u                     /* a level, in bars */
#define GM_MORE 200                      /* points for a life */
#if CH_CHOPPERS_POINTS
#define GM_POP 700u                      /* (ms) a catch's +N shown (and what more comes in it added) */
#else
#define GM_POP 450u
#endif
#define GM_ITEM 0x80u                    /* gm.by: a slice starts here; bits 0-1 who caught it, 2-3 who opened the gate */
enum { GM_TITLE, GM_RIDE, GM_OVER };
typedef struct {
    float x, lean, gas, up, p;           /* the lane it is drawn in, its tilt, the gas, as it shows, the bar it is at */
    float down, safe, dub, dbl, hex, hex0, shove, bang;   /* until when (bars): fallen, nothing hits it, echoes beside it, all counts
                                          * double, a pad on it (from hex0); how hard it steers; banged just now */
    uint32_t pop_at, bot_at, hit_at;     /* (ms: +N shown since pop_at, the last points won at hit_at) */
    int16_t score, pop, more;       /* (more: the points its next life comes at) */
    int8_t lane, off, pad, from, half;   /* (off: which side it went off the road; pad: the one on it; from: a roll's lane) */
    uint8_t n, lives;                    /* (which 8th of the pad on it) */
} gm_rider_t;
static struct {
    gm_rider_t r[2];
    uint8_t by[256];
    float t0, near, back;
    uint32_t over_at, bang_at, told_at;  /* (ms) */
    const char *told;
    int16_t best, rode;
    uint8_t clr, mode, ran, two, human, alone, first, route, look, banger, lap, limit, tell, level, bikes, face;   /* bikes: who
                                          * is on the RACER (bits); face: the bike gm_sprite draws */
    int8_t to, gap, pad;
} gm = {.pad = -1, .two = 1u, .limit = 2u};
static const uint8_t GM_LIVES[5] = {3u, 5u, 9u, 15u, 0u};   /* (0: no limit) */

static int gm_on(void) { return hw_on() && ed.road == 2u; }
static int gm_riding(void) { return gm.mode == GM_RIDE && gm.ran; }
static uint8_t *gm_at(float bar) { return &gm.by[(uint32_t)(bar * 32.0f + 0.02f) & 255u]; }
static uint16_t gm_ink(uint32_t i) { return i ? RGB(228, 236, 250) : RGB(255, 104, 72); }
static float gm_gap(float bar)           /* a gate's opening, its middle: the same all bar */
{
    return 3.0f + (float)(((uint32_t)bar * 2654435761u >> 24) % 10u);
}
static uint32_t gm_pad(uint32_t bar) { return bar * 3u % BRK_NPADS; }   /* (a bar with no pad recorded: its own) */
static uint32_t gm_level(float bar)
{
    return gm.mode != GM_RIDE || bar < gm.t0 + 1.0f ? 1u : 1u + (uint32_t)(bar - gm.t0 - 1.0f) / GM_LEVEL;
}
static int gm_made(uint32_t bar) { return bar & 1u || gm_level((float)bar) > 3u; }
static float gm_half(float bar)          /* half an opening, in lanes: level 8 is as narrow as it gets */
{
    uint32_t l = gm_level(bar);
    return 3.4f - 0.2f * (float)(l > 8u ? 7u : l - 1u);
}
static void gm_tell(uint32_t w, const char *what)   /* what just happened to rider w, in words */
{
    if (gm.mode != GM_RIDE)
        return;
    gm.tell = (uint8_t)w;
    gm.told = what;
    gm.told_at = plat_ms();
}
static uint16_t gm_color(float bar, uint16_t c)
{
    uint32_t by = *gm_at(bar) & 3u;
    return by ? gm_ink(by - 1u) : bar < gm.back || (gm.mode == GM_RIDE && bar < gm.t0 + 1.0f) ? hw_dark(c, 185u) : c;
}
static int gm_hexed(const gm_rider_t *r, uint32_t pads) { return hw.t < r->hex && pads >> r->pad & 1u; }
static void gm_spark(const gm_rider_t *r, float up, uint32_t role, uint32_t n)
{
    float u = hw_u(r->p), s = hw_s(u);
    hw_spark(hv.cx + (r->x - 7.5f) * hv.lane * s, hw_y(u, s) - up * s, role, n, 110);
}
static void gm_points(gm_rider_t *r, int32_t n)
{
    if (gm.mode != GM_RIDE)
        return;
    r->score = (int16_t)clamp(r->score + n, 0, 30000);
#if CH_CHOPPERS_POINTS
    r->hit_at = plat_ms();
    if (r->pop > 0 && r->hit_at - r->pop_at < GM_POP)   /* (catches one after another: added up, while it shows) */
        r->pop = (int16_t)(r->pop + n);
    else
#endif
    {
        r->pop = (int16_t)n;
        r->pop_at = plat_ms();
    }
    if (r->score >= r->more && GM_LIVES[gm.limit]) {
        r->more = (int16_t)(r->more + GM_MORE);
        r->lives++;
        gm_tell(r == &gm.r[1], "GETS ONE MORE LIFE");
    }
}
static void gm_fall(gm_rider_t *r, int32_t off)   /* into a wall, or (off: -1, 1) off the road */
{
    r->down = hw.t + (off ? 0.75f : 0.5f);
    r->safe = r->down + 1.5f;
    r->off = (int8_t)off;
    r->gas = r->hex = 0.0f;
    gm_tell(r == &gm.r[1], off ? "BANGED OFF THE ROAD: LOSES A LIFE" : "HIT THE WALL: LOSES A LIFE");
    if (gm.mode == GM_RIDE && r->lives)
        r->lives--;
    r->pop = 0;
    gm_spark(r, 14.0f, 0u, 14u);
}
/* --- the road's slices and gates as a rider gets to them (hw_events calls it with hv.who), or looks ahead (gm.look) --- */
static void gm_touch(int key, float bar, uint32_t a)
{
    uint32_t w = hv.who;
    uint8_t *by = gm_at(bar);
    gm_rider_t *r = &gm.r[w - 1u], *o = &gm.r[2u - w];
    float d = r->x - (key ? (float)a : gm_gap(bar));
    int32_t v = key && ed_slice_roles(a) & 3u ? 2 : 1;
    static const char *const HEX[BRK_NPADS] = {"IS THROWN BACK", "IS THROWN BACK", "IS THROWN BACK", "STEERS BACKWARDS",
                                               "SLIPS ABOUT", "STEERS AT HALF SPEED", "IS STUCK", "IS HARD TO SEE",
                                               "IS THROWN ANYWHERE", "CATCHES LESS", ""};
    if (d < 0.0f)
        d = -d;
    if (gm.look) {                       /* the machine: what is nearest, some of it overlooked */
        if (!key)
            gm.gap = (int8_t)gm_gap(bar);
        else if (bar < gm.near && bar < r->p + 0.42f && !(*by & 3u) && ((uint32_t)(bar * 32.0f) * 2654435761u >> (20u + w) & 7u) > 2u) {
            gm.near = bar;
            gm.to = (int8_t)a;
        }
        return;
    }
    if (gm.mode == GM_RIDE && bar < gm.t0 + 1.0f)
        return;
    if (key) {
        float reach = gm_hexed(r, 1u << PAD_FILTER) ? 0.7f : 1.75f;
        *by |= GM_ITEM;
        if (*by & 3u || hw.t < r->down || (d > reach && (hw.t > r->dub || d < 4.0f - reach || d > 4.0f + reach)))
            return;
        *by |= (uint8_t)w;
        gm_spark(r, 4.0f, ed_slice_roles(a) & 1u ? 0u : v > 1 ? 1u : 2u, CH_CHOPPERS_POINTS ? 8u : 3u);
        gm_points(r, v * (1 + (int32_t)(r->gas * 0.334f)) * (hw.t < r->dbl ? 2 : 1));
    } else if (hw.t >= r->down) {
        if (d >= gm_half(bar) - 0.2f) {
            if (hw.t > r->safe)
                gm_fall(r, 0);
        } else if (!(*by & 12u)) {       /* the first one through */
            *by |= (uint8_t)(w << 2);
            if (a == PAD_DUB)
                r->dub = hw.t + 2.0f;
            else if (!gm.two)
                r->dbl = hw.t + 1.0f;
            else {
                o->hex0 = hw.t;
                o->hex = hw.t + (a == PAD_TAPESTOP ? 0.5f : 1.25f);
                o->pad = (int8_t)a;
                o->from = o->lane;
                o->n = 0u;
            }
            if (a == PAD_DUB || !gm.two)
                r->pad = (int8_t)a;
            gm_tell((a == PAD_DUB || !gm.two) == (r == &gm.r[1]), a == PAD_DUB ? "ECHOES CATCH TOO" : !gm.two ? "ALL COUNTS DOUBLE" : HEX[a]);
        }
    }
}
static void gm_steer(gm_rider_t *r, int32_t d)
{
    if (hw.t < r->down || gm_hexed(r, 1u << PAD_TAPESTOP))
        return;
    if (gm_hexed(r, 1u << PAD_REVERSE))
        d = -d;
    if (gm_hexed(r, 1u << PAD_HALF)) {
        r->half = (int8_t)(r->half + d);
        d = r->half / 2;
        r->half = (int8_t)(r->half - d * 2);
    }
    r->lane = (int8_t)clamp(r->lane + d, 0, 15);
    r->shove = brk_clampf(r->shove + (float)d, -5.0f, 5.0f);
}
static void gm_bot(gm_rider_t *r, uint32_t w, uint32_t now)
{
    gm_rider_t *o = &gm.r[1u - w];
    uint32_t dice = brk_rand(&hw.seed) >> 8;
    int32_t d;
    if (now - r->bot_at < 48u)
        return;
    r->bot_at = now;
    if ((dice & 31u) < 4u && r->gas < 4.5f)
        r->gas += 1.0f;
    gm.near = 99999.0f;
    gm.to = r->lane;
    gm.gap = -1;
    hv.a = r->p;
    hv.b = r->p + 0.9f;
    gm.look = 1u;
    hv.who = (uint8_t)(w + 1u);
    hw_events(1);
    hv.who = gm.look = 0u;
    d = (gm.gap >= 0 ? gm.gap : gm.to) - r->lane;
    if (gm.gap < 0 && gm.two && (dice >> 5 & 7u) == 0u && o->lane + r->lane < 31 && (o->lane < 4 || o->lane > 11) &&
        (o->lane - r->lane) * (o->lane - 7) > 0 && hw.t > o->safe)
        d = o->lane - r->lane;           /* (near the edge, and not itself: off with it) */
    if (d > 1 || d < -1)
        gm_steer(r, (d > 0 ? 1 : -1) * (gm_hexed(r, 1u << PAD_REVERSE) ? -1 : 1));
}
static void gm_ride(gm_rider_t *r, uint32_t w, float dt, float bars)
{
    float p0 = r->p, x0 = r->x, lo = 0.05f * hv.n;
    if (r->off && hw.t >= r->down) {     /* (back on it, in the middle) */
        r->off = 0;
        r->lane = (int8_t)(7u + w);
        r->x = x0 = (float)r->lane;
    }
    r->gas = brk_clampf(r->gas - bars * 0.9f, 0.0f, 9.0f);
    r->up += (r->gas - r->up) * brk_clampf(dt * 9.0f, 0.0f, 1.0f);
    r->shove -= r->shove * brk_clampf(dt * 7.0f, 0.0f, 1.0f);
    if (hw.t < r->hex) {                 /* what a pad does to a rider, an 8th at a time */
        uint32_t k = (uint32_t)((hw.t - r->hex0) * 8.0f), dice = brk_rand(&hw.seed) >> 8 & 15u;
        if (k != r->n) {
            r->n = (uint8_t)k;
            if (r->pad <= PAD_ROLL32)
                r->lane = r->from;
            else if (r->pad == PAD_GLITCH)
                r->lane = (int8_t)clamp(r->lane + (int32_t)(dice >> 1) - 4, 0, 15);
            else if (r->pad == PAD_RANDOM && !(k & 3u))
                r->lane = (int8_t)dice;
            else if (r->pad == PAD_TAPESTOP)
                r->gas = 0.0f;
        }
    }
    r->x += r->off ? (float)r->off * dt * 8.0f : ((float)r->lane - r->x) * brk_clampf(dt * 20.0f, 0.0f, 1.0f);
    r->lean += (brk_clampf((r->x - x0) / dt * 0.006f, -0.09f, 0.09f) - r->lean) * brk_clampf(dt * 16.0f, 0.0f, 1.0f);
    if (lo < 0.11f)                      /* (never closer: what it catches is known before it sounds) */
        lo = 0.11f;
    r->p = hw.t + lo + (0.4f * hv.n - lo) * r->up * (1.0f / 9.0f);
    if (r->p > p0 && r->p < p0 + 1.0f) {
        hv.a = p0;
        hv.b = r->p;
        hv.who = (uint8_t)(w + 1u);
        hw_events(1);
        hv.who = 0u;
    }
}
static void gm_bang(void)                /* side by side: the one that steers shoves the other, the harder the further */
{
    gm_rider_t *a = &gm.r[0], *b = &gm.r[1];
    float d = b->x - a->x, p = b->p - a->p, f;
    int32_t way, n;
    if (d > 2.3f || d < -2.3f || p > 0.09f * hv.n || p < -0.09f * hv.n || hw.t < a->safe || hw.t < b->safe ||
        hw.t < a->bang || (gm.mode == GM_RIDE && hw.t < gm.t0 + 1.0f))
        return;
    if (b->shove * b->shove > a->shove * a->shove) {
        gm_rider_t *t = a;
        a = b, b = t, d = -d;
    }
    f = a->shove < 0.0f ? -a->shove : a->shove;
    way = d > 0.1f ? 1 : d < -0.1f ? -1 : a->shove < 0.0f ? -1 : 1;
    n = b->lane + way * (1 + (int32_t)(f + 0.5f));
    a->lane = (int8_t)clamp(a->lane - way, 0, 15);
    a->shove = b->shove = 0.0f;
    a->bang = b->bang = hw.t + 0.75f;    /* (one shove, then time to get away) */
    gm_spark(b, 16.0f, 3u, 8u);
    if (n < 0 || n > 15) {               /* off the road: 10 points */
        gm_fall(b, way);
        gm_points(a, 10);
        gm.bang_at = plat_ms();
        gm.banger = a == &gm.r[1];
    } else
        b->lane = (int8_t)n;
}
static int gm_panel(void) { return gm.mode != GM_RIDE; }   /* the title, or who won: the road makes room for words */
static float gm_wait(float t)            /* nothing plays: a ride about to begin, or the road going by on its own */
{
    return gm.mode == GM_RIDE && !gm.ran ? gm.t0 : t < 120.0f ? t : 0.0f;
}
/* --- a ride: begun, over --- */
static float gm_clock(float bar)         /* the session's bar as the ride counts them: on past its end, lap after lap */
{
    if (!gm_riding())
        return bar;
    if (bar + 128.0f * (float)gm.lap < hw.t - 64.0f)
        gm.lap++;
    return bar + 128.0f * (float)gm.lap;
}
static void gm_reset(void)
{
    uint32_t i;
    memset(gm.by, 0, sizeof gm.by);
    memset(gm.r, 0, sizeof gm.r);
    gm.over_at = plat_ms();
    for (i = 0; i < 2u; i++) {
        gm.r[i].lane = i ? 11 : 4;
        gm.r[i].x = (float)gm.r[i].lane;
        gm.r[i].gas = 1.0f;
        gm.r[i].more = GM_MORE;
        gm.r[i].lives = GM_LIVES[gm.limit];
        gm.r[i].p = hw.t;
    }
}
static int32_t gm_won(void)              /* 0 player 1, 1 player 2 (the lives, then the points), -1 a draw */
{
    const gm_rider_t *a = &gm.r[0], *b = &gm.r[1];
    return !a->lives != !b->lives ? !a->lives : a->score == b->score ? -1 : b->score > a->score;
}
static const char *gm_result(void)
{
    return !gm.two ? "RIDE OVER" : gm_won() < 0 ? "DRAW" : gm_won() ? "P2 WINS" : "P1 WINS";
}
static int32_t gm_bars(void) { return hw.t > gm.t0 + 1.0f ? (int32_t)(hw.t - gm.t0) - 1 : 0; }
static void gm_end(uint32_t mode, int stop)
{
    if (gm.mode == GM_RIDE) {
        set.seq_route = gm.route;
        if (stop) {
            transport(0, 0);
            set.pattern = gm.first;
            pat_apply();
        }
        if (gm.pad >= 0)
            brk_pad_ctx(ch_engine, gm.pad, 0);
        gm.pad = -1;
        gm.rode = (int16_t)gm_bars();
        gm.level = (uint8_t)gm_level(hw.t);
        if (!gm.two && gm.rode > gm.best)
            gm.best = gm.rode;
    }
    gm_duck = 0u;
    gm.mode = (uint8_t)mode;
    gm.over_at = plat_ms();
    if (mode == GM_OVER) {               /* (said; the picture shows it large) */
        app_say("CHOPPERS", gm_result());
        ui.msg_until = 0u;
    }
    gm.two |= mode == GM_TITLE;
    gm.human = 0u;
}
static void gm_start(uint32_t human)
{
    int play = playing_now();
    if (rc.on || ui.rec) {
        app_warn("CHOPPERS", "REC IS ON");
        return;
    }
    gm.first = (uint8_t)(set.pattern % NPAT);
    gm.route = set.seq_route;
    set.seq_route = ED_ROUTE_ORDER;
    ed.route_active = 1u;
    pat_next = ed.queued = ed.loop_pat = -1;
    set.play_mode = PM_SONG;
    pat_apply();
    if (play)
        transport(1, 1);
    else
        play_start();
    muted = 0u;
    gm.t0 = (float)(set.pattern * RC_BARS_MAX);
    gm.lap = 0u;
    gm.human = (uint8_t)human;
    gm.two = (uint8_t)(!gm.alone || human > 1u);
    gm.ran = 0u;
    gm.mode = GM_RIDE;
    hw.t = gm.t0;
    gm_reset();
    app_say("CHOPPERS", "GO");
    ui.msg_until = 0u;
}
static void gm_play(void)                /* PLAY: a ride, or enough of it */
{
    if (gm.mode == GM_RIDE)
        gm_end(GM_OVER, 1);
    else
        gm_start(1u);
}
static void gm_turn(int i, int32_t d)    /* K1 steer, K2 gas; K3, K4 player 2's, who is in with the first turn of them */
{
    uint32_t w = (uint32_t)i >> 1;
    gm_rider_t *r = &gm.r[w];
    if (gm.mode != GM_RIDE) {
        if (gm.mode == GM_TITLE || plat_ms() - gm.over_at > 1500u)
            gm_start(1u << w);
        return;
    }
    if (!gm.two) {
        if (w) {
            r->safe = hw.t + 1.0f;
            r->p = hw.t;
            r->lives = GM_LIVES[gm.limit];
            gm.two = 1u;
        }
    }
    gm.human |= (uint8_t)(1u << w);
    if (!(i & 1))
        gm_steer(r, d);
    else if (hw.t >= r->down)
        r->gas = brk_clampf(r->gas + (float)d, 0.0f, 9.0f);
}
static void gm_riders(void)              /* PRESETS: who rides against you while nobody has K3 and K4 */
{
    gm.alone ^= 1u;
    if (gm.mode == GM_RIDE && !(gm.human & 2u))
        gm.two = !gm.alone;
    app_say("RIDERS", gm.alone ? "ALONE" : "VS MACHINE");
    if (gm_panel())
        ui.msg_until = 0u;               /* (said; the title shows it) */
}
#if CH_UNLOCKS
static const char *gm_bikes_name(void)
{
    static const char *const N[4] = {"BOTH CHOPPERS", "P1 RACER", "P2 RACER", "BOTH RACERS"};
    return N[gm.bikes & 3u];
}
static void gm_bikes(int32_t d)          /* SEL + PRESETS, once the RACER is open (R-12): who rides which (the looks alone) */
{
    gm.bikes = (uint8_t)((gm.bikes + (d > 0 ? 1u : 3u)) & 3u);
    app_say("BIKES", gm_bikes_name());
}
#endif
static int gm_lives(int32_t d)           /* SELECT on the title: the lives (on a ride it zooms, as on HIGHWAY) */
{
    if (gm.mode == GM_RIDE)
        return 0;
    gm.limit = (uint8_t)clamp((int32_t)gm.limit + d, 0, 4);
    if (GM_LIVES[gm.limit])
        say_int("LIVES", GM_LIVES[gm.limit], "");
    else
        app_say("LIVES", "NO LIMIT");
    ui.msg_until = 0u;
    return 1;
}
static int gm_shut(uint32_t p, const rc_ev_t *e)   /* the playback's pad (rp_fire): nobody rode through its gate */
{
    return gm_riding() && !(gm.by[(p * RC_BARS_MAX * ED_BAR_T + e->t) / (RC_TPS / 2u) & 255u] & 12u) && hw.t >= gm.t0 + 0.9f;
}
static void gm_poll(int32_t at)          /* every pass while the session runs (rc_poll): what is heard */
{
    uint32_t t = set.pattern % NPAT * RC_BARS_MAX * ED_BAR_T + (uint32_t)(at < 0 ? 0 : at), c;
    uint32_t b = hv.plain0 + ((t / ED_BAR_T - hv.plain0) & 127u);   /* (the ride's count of it: gm_clock) */
    int32_t pad = -1;
    if (!gm_riding())
        return;
    c = gm.by[(t + RC_TPS / 6u) / (RC_TPS / 2u) & 255u];   /* (~15 ms on: the fader is eased) */
    if (c & GM_ITEM)
        gm_duck = !(c & 3u);
    if (b - hv.plain0 < 8u && gm_made(b) && hv.bare >> (b - hv.plain0) & 1u && t % ED_BAR_T >= 12u * RC_TPS &&
        gm.by[(b * 32u + 24u) & 255u] & 12u)
        pad = (int32_t)gm_pad(b);
    if (pad != gm.pad) {
        if (gm.pad >= 0)
            brk_pad_ctx(ch_engine, gm.pad, 0);
        if (pad >= 0)
            brk_pad_ctx(ch_engine, pad, 1);
        gm.pad = (int8_t)pad;
    }
}
static void gm_step(uint32_t now)        /* once a frame, the view built */
{
    float dt = hw.dt > 0.001f ? hw.dt : 0.001f, bars = dt * (float)set.tempo_x10 * (1.0f / 2400.0f);
    uint8_t c = (uint8_t)((uint32_t)(hw.t * 32.0f) + 160u);
    int32_t at = ed_play_at();
    uint32_t w = now - gm.bang_at;
    if (gm_riding())
        ui.idle_t = now;                 /* (the demo doesn't cut in on a ride) */
    if (w < 240u)                        /* (one banged off: the whole road shakes) */
        hv.cx += (now >> 5 & 1u ? 1.0f : -1.0f) * (float)(240u - w) * 0.03f;
    if (gm.mode == GM_RIDE && !gm.ran) {
        if (at < 0 || at > (int32_t)ED_BAR_T / 2)
            return;                      /* (on its way to the pattern's top) */
        gm.ran = 1u;
    } else if (gm.mode == GM_RIDE && at < 0)
        gm_end(GM_TITLE, 0);             /* (stopped by a clock, by MIDI) */
    else if (gm.mode == GM_OVER && now - gm.over_at > 15000u)
        gm.mode = GM_TITLE, gm.two = 1u, gm.over_at = now;
    while (gm.clr != c)
        gm.by[gm.clr++] = 0u;
    for (w = 0; w < 1u + gm.two; w++) {
        if (!(gm.human >> w & 1u))
            gm_bot(&gm.r[w], w, now);
        gm_ride(&gm.r[w], w, dt, bars);
    }
    if (gm.two)
        gm_bang();
    for (w = 0; w < 1u + gm.two && gm.mode == GM_RIDE; w++)
        if (GM_LIVES[gm.limit] && !gm.r[w].lives && hw.t >= gm.r[w].down)
            gm_end(GM_OVER, 1);          /* (its last fall shown to the end) */
    gm.back = gm.two && gm.r[1].p < gm.r[0].p ? gm.r[1].p : gm.r[0].p;
}

/* --- the picture --- */
static void gm_wall(float bar, float to, uint32_t pad)   /* an FX pad: a wall across the road, its opening, its name on it */
{
    float u = hw_u(bar), v = hw_u(to), s = hw_s(u), y = hw_y(u, s), g = gm_gap(bar) - 7.5f, l = hv.lane * s;
    int open = *gm_at(bar) & 12u;
    float h = (open ? 10.0f : 40.0f) * s, top = 74.0f * s, o = gm_half(bar), x1 = hv.cx + (g - o) * l, x2 = hv.cx + (g + o) * l;
    uint16_t c = ed_pad_color(pad), dim = hw_dark(c, 140u);
    int32_t w = text_w(&FONT_T, PAD_NAME[pad]), x, ty = hw_i(y - top) - 12;
    if (v > 1.0f)
        v = 1.0f;
    if (u < v) {                         /* as long as it lasts: both edges in its colour */
        hw_quad(u < -0.07f ? -0.07f : u, v, -8.6f, -8.1f, open ? c : dim);
        hw_quad(u < -0.07f ? -0.07f : u, v, 8.1f, 8.6f, open ? c : dim);
    }
    if (u < -0.07f || u > 1.0f || hw_out(y - top - 14.0f, y))
        return;
    hw_rect(hv.cx - 8.4f * l, y - h, x1 - hv.cx + 8.4f * l, h, dim);
    hw_rect(hv.cx - 8.4f * l, y - h, x1 - hv.cx + 8.4f * l, 3.0f * s, c);
    hw_rect(x2, y - h, hv.cx + 8.4f * l - x2, h, dim);
    hw_rect(x2, y - h, hv.cx + 8.4f * l - x2, 3.0f * s, c);
    hw_rect(x1 - 2.0f * s, y - top, 4.0f * s, top, c);
    hw_rect(x2 - 2.0f * s, y - top, 4.0f * s, top, c);
    if (open || s < 0.17f) {
        hw_rect(x1, y - top, x2 - x1, 2.0f * s, c);
        return;
    }
    x = hw_i((x1 + x2) * 0.5f) - w / 2;
    if (x1 < (float)(x - 4))
        hw_rect(x1, (float)ty, x2 - x1, 13.0f, c);
    cv_rect(x - 4, ty, w + 7, 13, c);
    if (x1 < (float)(x - 4))
        cv_rect(hw_i(x1), ty, hw_i(x2 - x1), 13, c);
    cv_text(x, ty + 1, &FONT_T, PAD_NAME[pad], C_BLACK);
}
static void gm_sprite(float x, float y, float s, uint16_t ink, float turn, uint32_t dark)   /* a chopper from behind */
{
    static const uint8_t PX[1u + CH_UNLOCKS][24][6] = {   /* its left half and the middle, a nibble a pixel */
        {{0x00, 0x00, 0x00, 0x00, 0x01, 0x11}, {0x00, 0x00, 0x00, 0x00, 0x11, 0x11}, {0x00, 0x00, 0x00, 0x00, 0x11, 0x22},
         {0x00, 0x00, 0x00, 0x00, 0x11, 0x11}, {0x00, 0x00, 0x00, 0x00, 0x31, 0x11}, {0x00, 0x00, 0x00, 0x00, 0x03, 0x33},
         {0x00, 0x00, 0x00, 0x44, 0x44, 0x44}, {0x66, 0x00, 0x04, 0x44, 0x44, 0x11}, {0x65, 0x50, 0x44, 0x44, 0x41, 0x11},
         {0x05, 0x54, 0x44, 0x44, 0x11, 0x33}, {0x00, 0x44, 0x40, 0x44, 0x11, 0x33}, {0x00, 0x00, 0x00, 0x44, 0x41, 0x11},
         {0x00, 0x00, 0x00, 0x44, 0x44, 0x11}, {0x00, 0x00, 0x00, 0x44, 0x44, 0x44}, {0x00, 0x00, 0x07, 0x77, 0x44, 0x44},
         {0x00, 0x00, 0x07, 0x77, 0x78, 0x88}, {0x00, 0x00, 0x77, 0x70, 0x38, 0x88}, {0x00, 0x00, 0x77, 0x70, 0x99, 0x99},
         {0x00, 0x00, 0x55, 0x00, 0x99, 0xA9}, {0x00, 0x00, 0x55, 0x50, 0x99, 0x99}, {0x00, 0x00, 0x05, 0x50, 0x99, 0xA9},
         {0x00, 0x00, 0x00, 0x00, 0x99, 0x99}, {0x00, 0x00, 0x00, 0x00, 0x99, 0xA9}, {0x00, 0x00, 0x00, 0x00, 0x09, 0x99}},
#if CH_UNLOCKS
        {{0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00, 0x01, 0x11},
         {0x00, 0x00, 0x00, 0x00, 0x11, 0x12}, {0x00, 0x00, 0x00, 0x01, 0x11, 0x12}, {0x00, 0x00, 0x00, 0x03, 0x33, 0x33},
         {0x00, 0x00, 0x00, 0x01, 0x11, 0x12}, {0x00, 0x00, 0x01, 0x11, 0x11, 0x12}, {0x00, 0x00, 0x11, 0x14, 0x41, 0x12},
         {0x00, 0x01, 0x14, 0x44, 0x41, 0x12}, {0x06, 0x11, 0x04, 0x44, 0x41, 0x12}, {0x06, 0x60, 0x04, 0x44, 0x41, 0x12},
         {0x00, 0x00, 0x00, 0x44, 0x44, 0x11}, {0x00, 0x00, 0x01, 0x11, 0x11, 0x11}, {0x00, 0x00, 0x11, 0x11, 0x11, 0x11},
         {0x00, 0x01, 0x18, 0x81, 0x11, 0x11}, {0x00, 0x01, 0x18, 0x81, 0x11, 0x33}, {0x00, 0x00, 0x01, 0x11, 0x33, 0x33},
         {0x00, 0x00, 0x55, 0x00, 0x39, 0x99}, {0x00, 0x00, 0x55, 0x00, 0x99, 0x99}, {0x00, 0x00, 0x05, 0x00, 0x9A, 0x9A},
         {0x00, 0x00, 0x00, 0x00, 0x99, 0x99}, {0x00, 0x00, 0x00, 0x00, 0x9A, 0x9A}, {0x00, 0x00, 0x00, 0x00, 0x09, 0x99}},   /* the RACER (R-12) */
#endif
    };
    static const uint16_t PAL[11] = {0u, 0u, RGB(255, 255, 255), 0u, RGB(52, 52, 62), RGB(192, 192, 202), RGB(106, 106, 116),
                                     RGB(36, 48, 74), RGB(255, 48, 32), RGB(32, 32, 38), RGB(85, 85, 94)};
    float k = 65536.0f / (2.8f * s);
    int32_t c = (int32_t)(brk_sin_turns(turn + 0.25f) * k), q = (int32_t)(brk_sin_turns(turn) * k);
    int32_t r = (int32_t)(68.0f * s) + 2, i, j, x0 = hw_i(x), y0 = hw_i(y) + cv_oy;
    for (j = -r; j <= (turn > 0.1f || turn < -0.1f ? r : 3); j++) {
        uint16_t *px = &cv_px[(y0 + j) * (int32_t)cv_w + x0];
        if (y0 + j < 0 || y0 + j >= (int32_t)cv_h)
            continue;
        for (i = -r; i <= r; i++) {
            int32_t u = (i * c - j * q + (23 << 15)) >> 16, v = (i * q + j * c + (24 << 16)) >> 16;
            uint32_t n;
            if (u < 0 || u > 22 || v < 0 || v > 23 || x0 + i < 0 || x0 + i > 239)
                continue;
            if (u > 11)
                u = 22 - u;
            n = PX[gm.face][v][u >> 1] >> (u & 1 ? 0 : 4) & 15u;
            if (n)
                px[i] = swap16(hw_dark(n == 1u ? ink : PAL[n], dark));
        }
    }
}
static void gm_bike(uint32_t w)
{
    const gm_rider_t *r = &gm.r[w];
    float u = hw_u(r->p), s = hw_s(u), x = hv.cx + (r->x - 7.5f) * hv.lane * s, y = hw_y(u, s), fall = r->down - hw.t, turn = r->lean;
    uint32_t age = plat_ms() - r->pop_at;
    uint16_t ink = gm_ink(w);
    char t[12];
    if (hw_out(y - 100.0f, y + 70.0f))
        return;
    if (hv.hump > 0.0f)                  /* (a kick: it takes off) */
        y -= hv.hump * 0.5f * s;
    if (fall > 0.0f) {                   /* head over heels; off the road, down beside it */
        turn = fall * (r->off < 0 ? 2.6f : -2.6f);
        y += r->off ? (0.75f - fall) * (0.75f - fall) * 160.0f * s - 24.0f * s * fall : -30.0f * s * fall;
    } else if ((hw.t < r->safe && (uint32_t)(hw.t * 16.0f) & 1u) || (gm_hexed(r, 1u << PAD_GATE) && (uint32_t)(hw.t * 16.0f) & 3u))
        return;                          /* (blinking: just back; GAT: hardly to be seen) */
#if CH_UNLOCKS
    gm.face = gm.bikes >> w & 1u;
#endif
    if (hw.t < r->dub) {                 /* DUB: its echoes */
        gm_sprite(x - 4.0f * hv.lane * s, y, s, ink, turn, 130u);
        gm_sprite(x + 4.0f * hv.lane * s, y, s, ink, turn, 130u);
    }
    gm_sprite(x, y, s, ink, turn, gm_hexed(r, 1u << PAD_FILTER) ? 130u : 0u);
    gm.face = 0u;
    if (hw.t < r->hex || hw.t < r->dbl || hw.t < r->dub) {   /* the pad on it */
        int32_t l = text_w(&FONT_T, PAD_NAME[r->pad]), a = clamp(hw_i(x) - l / 2, 5, 235 - l), b = hw_i(y - 72.0f * s) - 14;
        cv_rect(a - 4, b, l + 7, 13, ed_pad_color((uint32_t)r->pad));
        cv_text(a, b + 1, &FONT_T, PAD_NAME[r->pad], C_BLACK);
    }
#if CH_CHOPPERS_POINTS
    if (age < GM_POP && r->pop > 0 && gm.mode == GM_RIDE) {   /* a catch: a ring going out from the bike, +N over it */
        int32_t q = (int32_t)(plat_ms() - r->hit_at), rr = hw_i((30.0f + (float)q * 0.16f) * s), cx = hw_i(x), cy = hw_i(y - 34.0f * s), l;
        uint16_t c = hw_dark(ink, (uint32_t)q);
        if (q < 240) {                   /* (each catch its own ring) */
            cv_rect(cx - rr, cy - rr, 2 * rr, 2, c);
            cv_rect(cx - rr, cy + rr - 2, 2 * rr, 2, c);
            cv_rect(cx - rr, cy - rr, 2, 2 * rr, c);
            cv_rect(cx + rr - 2, cy - rr, 2, 2 * rr, c);
        }
        t[0] = '+';
        int_text(r->pop, t + 1);
        l = text_w(&FONT_B, t);
        cx = clamp(cx - l / 2, 4, 236 - l);
        cy = hw_i(y - 80.0f * s) - 18 - (int32_t)age / 24;
        cv_rect(cx - 3, cy - 1, l + 6, 17, C_BLACK);
        cv_text(cx, cy, &FONT_B, t, q < 200 ? C_WHITE : ink);
    }
#else
    if (age < GM_POP && r->pop && gm.mode == GM_RIDE) {
        t[0] = '+';
        int_text(r->pop, r->pop > 0 ? t + 1 : t);
        cv_text(hw_i(x + (w ? 26.0f : -40.0f) * s), hw_i(y - 42.0f * s) - (int32_t)age / 16, &FONT_T, t, r->pop > 0 ? C_HI : th_warn);
    }
#endif
}
static void gm_scene(void)               /* the road's things and the riders, far to near */
{
    uint32_t w = gm.two && gm.r[1].p > gm.r[0].p, i;
    hv.b = 99999.0f;
    for (i = 0; i < 1u + gm.two; i++, w ^= 1u) {
        hv.a = gm.r[w].p;
        hw_events(1);
        gm_bike(w);
        hv.b = hv.a;
    }
    hv.a = -99999.0f;
    hw_events(1);
}
static void gm_mid(int32_t y, const char *s, uint16_t c) { cv_text2(120 - text_w(&FONT_B, s), y, &FONT_B, s, c); }
static void gm_line(int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { cv_text(120 - text_w(f, s) / 2, y, f, s, c); }
static void gm_cards(uint32_t now)       /* the title's words: the goal, what is good, what is bad ..., then the two choices */
{
    static const char *const CARD[5u + CH_UNLOCKS][3] = {
        {"THE GOAL", "CATCH THE SLICES: YOU HEAR WHAT YOU CATCH", "STAY ON THE ROAD. THE LAST ONE RIDING WINS"},
        {"GOOD", "A SLICE 1 POINT, A KICK OR SNARE 2", "EVERY 200 POINTS: ONE MORE LIFE"},
        {"BAD", "INTO A WALL, OR BANGED OFF THE ROAD:", "THAT COSTS YOU A LIFE"},
        {"GATES", "BE THE FIRST THROUGH THE OPENING:", "THE EFFECT HITS THE OTHER ONE"},
        {"KNOBS", "K1 STEER, K2 GAS. PLAYER 2: K3, K4", "GAS: MORE POINTS, LESS TIME TO SEE"},
#if CH_UNLOCKS
        {"BIKES", "SEL + PRESETS: CHOPPER OR RACER", ""}
#endif
    };
#if CH_UNLOCKS
    uint32_t k = (now - gm.over_at) / 3500u % (ul_open(UL_RACER) ? 6u : 5u);   /* (the goal first) */
#else
    uint32_t k = (now - gm.over_at) / 3500u % 5u;   /* (the goal first) */
#endif
    const char *h = CARD[k][0], *a = CARD[k][1], *b = CARD[k][2];
    char t[48], u[48];
    if (gm.alone)
        b = k == 0u ? "STAY ON THE ROAD, AS LONG AS YOU CAN" : k == 3u ? "THE EFFECT SOUNDS, ALL COUNTS DOUBLE" : b;
#if CH_UNLOCKS
    if (k == 5u)
        b = gm_bikes_name();
#endif
    if (gm.alone && k == 3u)
        a = "RIDE THROUGH THE OPENING:";
    cv_rect(0, 150, 240, 90, C_BLACK);
    if (gm.mode == GM_OVER) {            /* how it went, in their place */
        h = t;
        t[0] = u[0] = 0;
        if (gm.two) {
            text_cat(t, "P1 ");
            int_text(gm.r[0].score, t + 3);
            text_cat(t, "   P2 ");
            int_text(gm.r[1].score, t + text_len(t));
        } else {
            int_text(gm.r[0].score, t);
            text_cat(t, " POINTS");
        }
        int_text(gm.rode, u);
        text_cat(u, " BARS, LEVEL ");
        int_text(gm.level, u + text_len(u));
        a = u;
        b = !gm.two && gm.rode && gm.rode == gm.best ? "YOUR LONGEST YET" : "EVERY 16 BARS THE GATES GET NARROWER";
        k = 0u;
    }
    gm_line(153, &FONT_B, h, k == 2u ? th_warn : k == 1u ? ed_pad_color(PAD_HALF) : C_HI);
    gm_line(172, &FONT_T, a, C_WHITE);
    gm_line(186, &FONT_T, b, C_WHITE);
    t[0] = 0;
    if (GM_LIVES[gm.limit]) {
        int_text(GM_LIVES[gm.limit], t);
        text_cat(t, " LIVES");
    } else
        text_cat(t, "NO LIMIT");
    cv_rect(0, 203, 240, 1, C_LINE);
    cv_text(cv_text(8, 207, &FONT_T, "SELECT ", C_GRAY), 207, &FONT_T, t, C_HI);
    h = gm.alone ? "ALONE" : "VS MACHINE";
    cv_text(cv_text(232 - text_w(&FONT_T, "PRESETS ") - text_w(&FONT_T, h), 207, &FONT_T, "PRESETS ", C_GRAY), 207, &FONT_T, h, C_HI);
    if (now >> 9 & 3u)
        gm_line(221, &FONT_B, "PLAY, OR TURN A KNOB", C_WHITE);
}
static void gm_text(void)                /* over it: the title and its words; on a ride the scores, the lives, what happens */
{
    char t[40];
    const char *m = t;
    uint32_t w, i, now = plat_ms(), lv = gm_level(hw.t);
    int32_t l, v, x;
    if (gm_panel()) {
        gm_mid(4, gm.mode == GM_OVER ? gm_result() : "CHOPPERS", gm.mode == GM_OVER && gm.two && gm_won() >= 0 ? gm_ink((uint32_t)gm_won()) : C_HI);
        gm_cards(now);
        return;
    }
    for (w = 0; w < 1u + gm.two; w++) {
        const gm_rider_t *r = &gm.r[w];
#if CH_CHOPPERS_POINTS
        uint32_t age = now - r->pop_at, hit = now - r->hit_at, lit = r->pop > 0 && hit < 200u;
#endif
        int_text(r->score, t);
        l = text2_w(&FONT_B, t);
#if CH_CHOPPERS_POINTS
        if (r->pop > 0 && age < GM_POP) {   /* points won: the score lit, its side of the screen, +N beside it */
            if (lit)
                cv_rect(w ? 230 - l : 2, 0, l + 8, 30, gm_ink(w));
            if (hit < 256u)
                cv_rect(w ? 237 : 0, 46, 3, 194, hw_dark(gm_ink(w), hit));
        }
        cv_text2(w ? 234 - l : 6, 0, &FONT_B, t, lit ? C_BLACK : gm_ink(w));
#else
        cv_text2(w ? 234 - l : 6, 0, &FONT_B, t, gm_ink(w));
#endif
        for (i = 0; i < (r->lives > 9u ? 1u : r->lives); i++) {   /* its lives, hearts (over nine: a number) */
            x = w ? 227 - (int32_t)i * 9 : 6 + (int32_t)i * 9;
            cv_rect(x, 33, 3, 3, gm_ink(w));
            cv_rect(x + 4, 33, 3, 3, gm_ink(w));
            cv_rect(x, 35, 7, 2, gm_ink(w));
            cv_rect(x + 1, 37, 5, 1, gm_ink(w));
            cv_rect(x + 2, 38, 3, 1, gm_ink(w));
        }
        if (r->lives > 9u) {
            int_text(r->lives, t);
            cv_text(w ? 223 - text_w(&FONT_T, t) : 17, 30, &FONT_T, t, gm_ink(w));
        }
        v = (int32_t)(r->gas * 7.0f);
        cv_rect(w ? 234 - v : 6, 42, v, 2, gm_ink(w));
        v = (1 + (int32_t)(r->gas * 0.334f)) * (hw.t < r->dbl ? 2 : 1);
        t[0] = 'X';
        int_text(v, t + 1);
#if CH_CHOPPERS_POINTS
        if (r->pop > 0 && now - r->pop_at < GM_POP) {   /* (in the multiplier's place: what was just won) */
            t[0] = '+';
            int_text(r->pop, t + 1);
            cv_text(w ? 226 - l - text_w(&FONT_B, t) : 14 + l, 8, &FONT_B, t, gm_ink(w));
        } else
#endif
        cv_text(w ? 212 - l : 14 + l, 14, &FONT_T, t, v > 1 ? C_HI : C_GRAY);
    }
    v = (int32_t)((hw.t - gm.t0) * 4.0f);
    if (v < 4) {                         /* the count-in */
        t[0] = (char)('3' - v);
        t[1] = 0;
        if (v > 2)
            m = "GO";
        cv_textn(120 - 2 * text_w(&FONT_B, m), 84, &FONT_B, m, C_WHITE, 4u);
        gm_tell(2u, "CATCH THE SLICES, MISS THE WALLS");
    } else {
        t[0] = 0;
        text_cat(t, "LEVEL ");
        int_text((int32_t)lv, t + 6);
        gm_line(2, &FONT_T, t, C_GRAY);
        if (now - gm.bang_at < 600u)
            gm_mid(46, "BANG!", gm_ink(gm.banger));
        else if (lv > 1u && gm_level(hw.t - 0.75f) != lv)
            gm_mid(46, t, C_HI);
        else if (!(gm.human & 2u) && v < 20)
            cv_text(234 - text_w(&FONT_T, "TURN K3 TO JOIN"), 47, &FONT_T, "TURN K3 TO JOIN", C_GRAY);
    }
    if (gm.told && now - gm.told_at < 1500u) {
        t[0] = 0;
        if (gm.tell < 2u)
            text_cat(t, gm.tell ? "P2 " : "P1 ");
        text_cat(t, gm.told);
        l = text_w(&FONT_T, t);
        cv_rect(116 - l / 2, 206, l + 8, 14, C_BLACK);
        gm_line(207, &FONT_T, t, gm.tell < 2u ? gm_ink(gm.tell) : C_WHITE);
    }
}
