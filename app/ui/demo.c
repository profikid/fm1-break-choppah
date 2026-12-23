/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the demo (PRD B-54). Left alone for a minute while stopped (three while playing), the FM-1 shows three
 * scenes in turn, forty seconds each (two minutes the round), on the tempo (the break's beat while it plays, a clock of
 * its own stopped). Any key, button or knob ends it, and does nothing else. The 2.0 scenes (CH_DEMO_2):
 * WILD RIDE (the break's slices on a rollercoaster that builds itself as it goes, never the same twice; CHOPPERS' rider
 * catches each and it bursts), BARREL ROLL (the rider in a square tunnel that rolls a quarter turn on each snare, the
 * name cut in four and thrown round with it) and VORTEX (rings in the slices' shapes, a snare a shockwave down the
 * tube). A kick and a snare are the Slice Map's, of the slice that sounds (stopped: of the loop's next). The pack
 * arriving, below, runs the vortex. They draw with ui/highway.c's, ui/chopper.c's and ui/subway.c's own functions: the
 * flash is full. (Part of app.c's unity: included there in order, after screen.c.) */

#define DEMO_IDLE_MS 60000u              /* stopped: a minute untouched */
#define DEMO_IDLE_PLAY_MS 180000u        /* playing: three */
#define DEMO_SCENE_MS 40000u
#define DEMO_SCENES 3u
#define DEMO_FRAME_MS 40u                /* 25 frames a second */

#define RIDE_KEEP 8u                     /* (a power of two; the view needs five) */
static struct {
    uint8_t on;
    uint32_t t0, drawn;
    float beat, frac;                    /* where it is, in beats; and within the beat (0..1) */
#if CH_DEMO_2
    int32_t eighth;                      /* the slice the rider is at, counted on; */
    uint8_t slice, to;                   /* the one heard last; the quarter turn BARREL ROLL is on its way to, */
    float roll, x, lean;                 /* and where it is; the lane WILD RIDE's rider is in, its tilt */
    uint32_t pop;                        /* (ms) its last catch */
    float ride, was, end, yaw;           /* WILD RIDE: the beats ridden, the beat last seen, where the track ends so far
                                          * and which way it goes there (turns), */
    float at[RIDE_KEEP], way[RIDE_KEEP]; /* its last pieces: where each begins, which way, */
    uint8_t piece[RIDE_KEEP], n;         /* which (128: to the left); how many laid */
    uint8_t night;                       /* WILD RIDE by night (R-12) */
    float gx, gz, high, look;            /* over the ground: its grid's place, the height; how far ahead the camera looks */
#else
    uint8_t chop;                        /* WAVE: the slice chopped out of line this beat */
    int32_t step;                        /* the 16th playing (0..15), for the chopped slice */
    uint32_t rng;
#endif
} demo;

static void demo_start(uint32_t now)
{
    uint32_t i;
    for (i = 0; i < sizeof demo; i++)
        ((uint8_t *)&demo)[i] = 0u;
    demo.on = 1u;
    demo.t0 = now;
#if CH_DEMO_2
    demo.slice = 255u;
    hw.seed = (hw.seed ^ now) * 2654435761u | 1u;      /* (another ride each time, after a power-on too) */
    hw.built = now;
    hw.kick_at = hw.snare_at = now - 1000u;
    for (i = 0; i < HW_PARTS; i++)
        hw.part[i].life = 0u;
#else
    demo.rng = now | 1u;
    demo.step = -1;
#endif
    lcd_fill(0, 0, 240, 240, C_BLACK);
}

static void demo_end(void)
{
    demo.on = 0u;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.redraw = RG_ALL;
}

static uint32_t demo_scene(uint32_t now) { return (now - demo.t0) / DEMO_SCENE_MS % DEMO_SCENES; }

/* the beat: the break's while it plays, else the tempo's own clock; WAVE: a new beat chops a slice */
static void demo_clock(uint32_t now)
{
    brk_status_t st;
    if (now - demo.t0 >= DEMO_SCENES * DEMO_SCENE_MS)
        demo.t0 += DEMO_SCENES * DEMO_SCENE_MS;   /* a new round: the clock stays small, so it stays smooth */
#if !CH_DEMO_2
    int32_t step;
#endif
    brk_status_ctx(ch_engine, &st);
    demo.beat = st.playing && st.bar16 >= 0 ? (float)(st.bar % 64u) * 4.0f + ((float)st.bar16 + st.phase) * 0.25f
                                           : (float)(now - demo.t0) * brk_get_tempo_ctx(ch_engine) * (1.0f / 60000.0f);
    demo.frac = demo.beat - (float)(int32_t)demo.beat;
#if !CH_DEMO_2
    step = (int32_t)(demo.beat * 4.0f) & 15;
    if (step == demo.step)
        return;
    demo.step = step;
    if (!(step & 3))
        demo.chop = (uint8_t)(brk_rand(&demo.rng) % 16u);
#endif
}

#if CH_DEMO_2
/* --- the 2.0 scenes --- */
#define DEMO_FAR 7                       /* the tunnel's length, beats */
static struct { float bx, by, c, s, t; } dv;   /* this frame's view: the bend, the roll, the seconds */

static float demo_ease(float a, float to, float k) { return a + (to - a) * brk_clampf(hw.dt * k, 0.0f, 1.0f); }
static uint32_t demo_role(uint32_t s)    /* a slice's first role (none: PERC's colour) */
{
    uint32_t r, m = ed_slice_roles(s & 15u);
    for (r = 0; r < N_ROLES - 1u && !(m >> r & 1u); r++)
        ;
    return r;
}
static float demo_env(uint32_t s, uint32_t q)   /* slice s's level at column q of BLK_W, 0..1 */
{
    s &= 15u;
    return s < blk_n ? (float)blk_px[s][q] / (float)hw.wave_max[s] : 0.5f;
}
static void demo_bend(float z, float *x, float *y)   /* the tube's middle, z 0 near .. 1 far */
{
    *x = 120.0f + dv.bx * z * z;
    *y = 120.0f + dv.by * z * z;
}
static void demo_seg(const float *a, const float *b, uint16_t c, int wide)
{
    sw_seg(a[0], a[1], b[0], b[1], c);
    if (wide) {
        sw_seg(a[0] + 1.0f, a[1], b[0] + 1.0f, b[1], c);
        sw_seg(a[0], a[1] + 1.0f, b[0], b[1] + 1.0f, c);
    }
}
static void demo_stars(void)             /* rushing past, their places worked out, none kept */
{
    uint32_t i;
    for (i = 1; i < 25u; i++) {
        uint32_t h = i * 2654435761u;
        float z = (float)(h >> 8 & 255u) * (1.0f / 256.0f) + dv.t * 0.4f, a = (float)(h >> 16 & 255u) * (1.0f / 256.0f), r, x, y;
        z = 1.0f - (z - (float)(int32_t)z);
        r = (float)(9u + (h >> 24) % 14u) / (z + 0.03f);
        demo_bend(z, &x, &y);
        hw_rect(x + r * brk_sin_turns(a + 0.25f), y + r * brk_sin_turns(a), z < 0.2f ? 2.0f : 1.0f, z < 0.2f ? 2.0f : 1.0f,
                hw_dark(SW_ICE, 60u + (uint32_t)(z * 180.0f)));
    }
}

/* once a frame: what just sounded, where the rider and the tunnel are */
static void demo_build(const brk_status_t *st, uint32_t now, uint32_t sc)
{
    float t = demo.beat * 2.0f, x;
    uint32_t s = st->playing && st->slice >= 0 ? (uint32_t)st->slice & 15u : (uint32_t)t & 15u, r;
    hw.dt = (float)(now - hw.built > 100u ? 100u : now - hw.built) * 0.001f;
    hw.built = now;
    dv.t = (float)(now - demo.t0) * 0.001f;
    if (s != demo.slice) {
        demo.slice = (uint8_t)s;
        r = ed_slice_roles(s);
        if (r & 1u << ROLE_KICK)
            hw.kick_at = now;
        if (r & 1u << ROLE_SNARE) {
            hw.snare_at = now;
            demo.to += sc == 1u;
        }
    }
    hw_peaks();
    hw_fade(now, 0.0f);
    if (sc == 1u) {
        x = demo.roll;
        demo.roll = demo_ease(x, (float)demo.to, 7.0f);
        x = demo.roll - x;
        demo.lean = demo_ease(demo.lean, brk_clampf(x * -0.5f, -0.1f, 0.1f), 14.0f);
        if (x > 0.03f)
            hw_spark(104.0f, 226.0f, ROLE_KICK, 2u, 110);
        if (demo.to > 7u) {              /* (round and round: four quarters are none) */
            demo.to -= 4u;
            demo.roll -= 4.0f;
        }
        dv.c = brk_sin_turns(demo.roll * 0.25f + 0.25f);
        dv.s = brk_sin_turns(demo.roll * 0.25f);
        dv.bx = 34.0f * brk_sin_turns(dv.t * 0.08f);
        dv.by = 22.0f * brk_sin_turns(dv.t * 0.06f + 0.25f);
    }
}

static void demo_at(float d, uint32_t w, float q, float *p)   /* wall w (0 the floor) d beats on, q across it (-1 .. 1) */
{
    float z = d * (1.0f / (float)DEMO_FAR), k = 128.0f / (0.62f + d * 1.15f), x = (q * dv.c - dv.s) * k,
          y = (q * dv.s + dv.c) * k, cx, cy;
    for (; w; w--) {
        float t = x;
        x = -y;
        y = t;
    }
    demo_bend(z, &cx, &cy);
    p[0] = cx + x;
    p[1] = cy + y - 8.0f;
}
/* the name in four bands, a wall each: as the tunnel turns a quarter they fly off, left and right by turns, one after
 * the other, and slam back in from the other side */
static void demo_name(void)
{
    int32_t y0 = cv_y0, y1 = cv_y1, i, h = (int32_t)FONT_B.h / 2, x = 120 - text_w(&FONT_B, APP_NAME), y = 112 - 2 * h;
    float left = (float)demo.to - demo.roll;
    for (i = 0; i < 4; i++) {
        float q = brk_clampf(left * (1.0f + 0.35f * (float)i), 0.0f, 1.0f);
        q = q > 0.5f ? (1.0f - q) * (1.0f - q) : -q * q;   /* (whole again soon: it has to be read) */
        if (i & 1)
            q = -q;
        cv_y0 = clamp(y + i * h + cv_oy, y0, y1);
        cv_y1 = clamp(y + (i + 1) * h + cv_oy, y0, y1);
        cv_text2(x + (int32_t)(q * 880.0f), y, &FONT_B, APP_NAME, C_WHITE);
    }
    cv_y0 = y0;
    cv_y1 = y1;
}
static void demo_barrel(void)            /* BARREL ROLL */
{
    float t = demo.beat * 2.0f, a[2], b[2];
    int32_t i, near = (int32_t)t;
    uint32_t w, g;
    demo_stars();
    for (i = near + 2 * DEMO_FAR; i >= near; i--) {   /* the frames, an 8th apart, and the slices on the walls, four lanes each */
        float d = ((float)i - t) * 0.5f, p[8];
        uint32_t s = (uint32_t)i & 15u, far = d > 0.0f ? (uint32_t)(d * 30.0f) : 0u;
        if (d > 0.0f)
            for (w = 0; w < 4u; w++) {
                demo_at(d, w, -1.0f, a);
                demo_at(d, w, 1.0f, b);
                demo_seg(a, b, hw_dark(i & 3 ? C_HI : C_WHITE, 20u + far), d < (i & 3 ? 1.0f : 2.0f));
            }
        for (g = 0; g <= 5u; g++) {      /* its waveform, five pieces from its start on */
            float e = d + 0.08f * (float)g, m = (float)(s & 3u) * 0.5f - 0.75f, h = 0.06f + 0.18f * demo_env(s, 5u * g);
            demo_at(e < -0.12f ? -0.12f : e, s >> 2, m - h, &p[g & 1u ? 6 : 0]);
            demo_at(e < -0.12f ? -0.12f : e, s >> 2, m + h, &p[g & 1u ? 4 : 2]);
            if (g)
                demo_quad(p, i == near ? C_WHITE : hw_dark(ed_slice_color(s), far));
        }
    }
    for (w = 0; w < 4u; w++) {
        demo_at(-0.1f, w, -1.0f, a);
        demo_at((float)DEMO_FAR, w, -1.0f, b);
        demo_seg(a, b, rgb_mix(C_DIM, C_HI, hv.kick), 0);
    }
    demo_name();
    gm_sprite(120.0f + 10.0f * brk_sin_turns(demo.beat * 0.5f), 230.0f - (float)hv.kick * 0.05f, 1.0f, gm_ink(0u), demo.lean, 0u);
    hw_pieces();
}

/* VORTEX: seventeen rings of twenty-four dots rushing at you, two a beat (a kick a jolt), each the shape of its slice,
 * each dot joined round its ring and to the next ring's (the seams run in spiral arms). The far end bends round to a
 * glowing core; a snare is a shockwave that runs from it to you. Every fourth ring white */
#define WH_RINGS 17u
#define WH_DOTS 24u
static void demo_wormhole(uint32_t now, int32_t top)
{
    float run = demo.beat * 2.0f + (float)hv.kick * (0.5f / 256.0f), fr = run - (float)(int32_t)run, spin, X, Y;
    float wave = 1.0f - (float)(now - hw.snare_at) * (1.0f / 380.0f), p[2u * WH_DOTS], q[2];
    uint32_t i, j, have = 0u;
    int32_t g;
    dv.t = (float)(now - demo.t0) * 0.001f;
    dv.bx = 70.0f * brk_sin_turns(dv.t * 0.0875f);
    dv.by = 60.0f * brk_sin_turns(dv.t * 0.0637f + 0.32f);
    spin = dv.t * 0.09f;
    cv_oy = -top;
    demo_stars();
    for (i = WH_RINGS; i-- > 0u;) {      /* far to near: the near ones over */
        float w = ((float)i + 1.0f - fr) * (1.0f / (float)WH_RINGS), r = 11.0f / (w + 0.05f), hit = brk_absf(w - wave) * 7.0f;
        uint32_t n = (uint32_t)(int32_t)run + i, far = (uint32_t)(w * 215.0f), shock = wave > -0.1f && hit < 1.0f;
        uint16_t c = shock ? SW_ICE : rgb_mix(C_HI, ed_slice_color(n & 15u), 140u);
        float sz = 1.0f + 7.0f * (1.0f - w) * (1.0f - w) + (shock ? 2.0f : 0.0f), x0 = 0.0f, y0 = 0.0f, a[2];
        if (r > 270.0f) {
            have = 0u;
            continue;                    /* (behind the eye) */
        }
        if (shock)
            r *= 1.22f - 0.22f * hit;
        demo_bend(w, &X, &Y);
        for (j = 0; j <= WH_DOTS; j++) {
            if (j < WH_DOTS) {
                float rr = r * (1.0f + (j & 1u ? 0.36f : -0.06f) * demo_env(n, j % 12u * 2u)),
                      th = (float)j * (1.0f / (float)WH_DOTS) + (float)n * 0.031f + spin;
                q[0] = X + rr * brk_sin_turns(th + 0.25f);
                q[1] = Y + rr * brk_sin_turns(th);
                if (have)
                    demo_seg(&p[2u * j], q, hw_dark(shock ? SW_ICE : C_AMB, 50u + far), 0);   /* the seam */
                p[2u * j] = q[0];
                p[2u * j + 1u] = q[1];
            } else
                q[0] = x0, q[1] = y0;
            if (j)
                demo_seg(a, q, hw_dark(n % 4u ? c : C_WHITE, far), w < 0.2f);
            else
                x0 = q[0], y0 = q[1];
            a[0] = q[0], a[1] = q[1];
            hw_rect(q[0] - sz * 0.5f, q[1] - sz * 0.5f, sz, sz, n % 4u == 0u || (j + n) % 6u == 0u ? C_WHITE : hw_dark(c, far));
        }
        have = 1u;
    }
    demo_bend(1.0f, &X, &Y);
    for (g = 4; g >= 1; g--) {           /* the core, swelling with a kick */
        float r = (float)g * (3.0f + (float)hv.kick * (2.7f / 256.0f));
        hw_rect(X - r, Y - r, 2.0f * r, 2.0f * r, g == 1 ? C_WHITE : g == 2 ? C_HI : g == 3 ? C_AMB : C_BLOCK);
    }
    cv_oy = 0;
}

/* --- WILD RIDE: a rollercoaster that builds itself. The track is a direction for every beat (which way, how steep, how
 * far rolled over, in turns): pieces end to end, each beginning and ending level, so any fits after any. Everything is
 * then seen from the camera, which rides it: the track ahead, the ground and the stars, each frame anew. */
#define RIDE_N 60u                       /* the track ahead, in RIDE_DS beats */
#define RIDE_DS 0.14f
#define RIDE_AT 5u                       /* the rider: this many of those ahead of what sounds */
#define RIDE_V 2.7f                      /* a beat's length; the track is 1.5 to either side */
#define RIDE_HALF 1.5f
#define RIDE_BIG 7u                      /* the first ones turn you over */
#define RIDE_FLAT 11u
#define RIDE_BACK 5u                     /* half a loop and a flip: that is what turns it round */
static const struct {                    /* in hundredths: of a turn, of the piece's length, of a beat (look) */
    uint8_t beats, look;
    int8_t way, sway;                    /* it leaves you turned this far; there and back */
    uint8_t climb, by;                   /* over backwards this far, by then */
    int8_t hump, rise;                   /* up and down (a drop: down first), up a little */
    uint8_t roll, from;                  /* rolled over this far, from then on */
    int8_t bank, tilt;                   /* leaning in; one way, then the other */
} RIDE[] = {{6, 35, 6, 0, 100, 100, 0, 0, 0, 0, 0, 0},      /* a loop */
            {10, 35, 10, 0, 200, 100, 0, 0, 0, 0, 0, 0},    /* two */
            {5, 0, 0, 0, 0, 100, 0, 0, 100, 0, 0, 0},       /* a corkscrew */
            {8, 0, 0, 0, 0, 100, 0, 2, 200, 0, 0, 0},       /* two */
            {10, 35, 0, 0, 100, 60, 0, 0, 100, 57, 0, 0},   /* a loop straight into a corkscrew */
            {7, 35, 50, 0, 50, 60, 0, 0, 50, 50, 0, 0},     /* half a loop and a flip: back the other way */
            {8, 30, 100, 0, 0, 100, 0, 4, 0, 0, 15, 0},     /* a spiral */
            {4, 0, 0, 0, 0, 100, 10, 0, 0, 0, 0, 0},        /* a hill */
            {4, 30, 0, 0, 0, 100, -13, 0, 0, 0, 0, 0},      /* a drop */
            {4, 0, 20, 0, 0, 100, 0, 0, 0, 0, 13, 0},       /* a turn */
            {5, 20, 0, 12, 0, 100, 3, 0, 0, 0, 0, 12},      /* an S */
            {2, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0}};        /* flat: the first */
typedef struct { float e[3], u[3], f[3]; } ride_dir_t;       /* across, down, ahead */
typedef struct { float c[3], e[3], u[3]; } ride_sec_t;       /* a place on the track (the camera's view), across, down */

static uint32_t ride_piece(float s)      /* the piece s beats on, laying more as the view gets there */
{
    uint32_t i, k, r;
    while (demo.end < s + 1.0f) {
        do {                             /* a big one after the start and after a small one, else either; none of the last three */
            r = brk_rand(&hw.seed) >> 8;
            k = demo.n && (demo.piece[(demo.n - 1u) % RIDE_KEEP] & 127u) < RIDE_BIG && r % 20u < 11u
                    ? RIDE_BIG + (r >> 5) % 4u : (r >> 5) % RIDE_BIG;
            if (!demo.n)
                k = RIDE_FLAT;
            for (i = 1; i < 4u && i <= demo.n && (demo.piece[(demo.n - i) % RIDE_KEEP] & 127u) != k; i++)
                ;
        } while (i < 4u && i <= demo.n);
        i = demo.n % RIDE_KEEP;
        r = r >> 14 & 1u;
        demo.piece[i] = (uint8_t)(k | r << 7);
        demo.at[i] = demo.end;
        demo.way[i] = demo.yaw;
        demo.end += (float)RIDE[k].beats;
        demo.yaw += (float)RIDE[k].way * (r ? -0.01f : 0.01f);
        if (++demo.n == 4u * RIDE_KEEP)  /* (n only says where; never 0 again) */
            demo.n = 3u * RIDE_KEEP;
    }
    for (i = demo.n - 1u, k = 1u; k < RIDE_KEEP && k < demo.n && demo.at[i % RIDE_KEEP] > s; k++)
        i--;
    return i % RIDE_KEEP;
}
static float ride_ease(float t)
{
    t = brk_clampf(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
static void ride_at(float s, ride_dir_t *d)
{
    uint32_t i = ride_piece(s), k = demo.piece[i] & 127u;
    float t = brk_clampf((s - demo.at[i]) / (float)RIDE[k].beats, 0.0f, 1.0f), dir = demo.piece[i] & 128u ? -0.01f : 0.01f;
    float hump = brk_sin_turns(t) * 4.0f * t * (1.0f - t), bank = brk_sin_turns(t * 0.5f), a, b, c, sa, ca, sb, cb, sc, cc;
    bank *= bank;
    a = demo.way[i] + dir * ((k == RIDE_BACK ? 0.0f : (float)RIDE[k].way * ride_ease(t)) + (float)RIDE[k].sway * hump);
    b = 0.01f * ((float)RIDE[k].climb * ride_ease(t * 100.0f / (float)RIDE[k].by) + (float)RIDE[k].hump * hump +
                 (float)RIDE[k].rise * bank);
    c = dir * ((float)RIDE[k].roll * ride_ease((t * 100.0f - (float)RIDE[k].from) / (float)(100u - RIDE[k].from)) +
               (float)RIDE[k].bank * bank + (float)RIDE[k].tilt * hump);
    sa = brk_sin_turns(a), ca = brk_sin_turns(a + 0.25f);
    sb = brk_sin_turns(b), cb = brk_sin_turns(b + 0.25f);
    sc = brk_sin_turns(c), cc = brk_sin_turns(c + 0.25f);
    d->e[0] = ca * cc + sa * sb * sc, d->e[1] = cb * sc, d->e[2] = ca * sb * sc - sa * cc;
    d->u[0] = sa * sb * cc - ca * sc, d->u[1] = cb * cc, d->u[2] = sa * sc + ca * sb * cc;
    d->f[0] = sa * cb, d->f[1] = -sb, d->f[2] = ca * cb;
}
static void ride_see(const ride_dir_t *cam, const float *v, float *o)   /* v as the camera has it */
{
    o[0] = cam->e[0] * v[0] + cam->e[1] * v[1] + cam->e[2] * v[2];
    o[1] = cam->u[0] * v[0] + cam->u[1] * v[1] + cam->u[2] * v[2];
    o[2] = cam->f[0] * v[0] + cam->f[1] * v[1] + cam->f[2] * v[2];
}
static float ride_dot(const ride_sec_t *q, float x, float y, float *p)   /* x across, y up: on the screen; its size (0: behind you) */
{
    float z, v[3];
    uint32_t i;
    for (i = 0; i < 3u; i++)
        v[i] = q->c[i] + q->e[i] * x + q->u[i] * (1.25f - y);
    z = v[2] + 0.55f;
    if (z < 0.16f)
        return 0.0f;
    z = 150.0f / z;
    p[0] = 120.0f + v[0] * z;
    p[1] = 120.0f + v[1] * z;
    return z;
}
/* four corners: x0 at y0 and x1 at y1 on a, then x1 at y2 and x0 at y3 on b */
static void ride_quad(const ride_sec_t *a, const ride_sec_t *b, float x0, float x1, float y0, float y1, float y2, float y3, uint16_t c)
{
    float p[8];
    if (ride_dot(a, x0, y0, p) > 0.0f && ride_dot(a, x1, y1, p + 2) > 0.0f && ride_dot(b, x1, y2, p + 4) > 0.0f &&
        ride_dot(b, x0, y3, p + 6) > 0.0f)
        demo_quad(p, c);
}
static float ride_lane(int32_t l) { return ((float)(l & 15) - 7.5f) * (0.94f * RIDE_HALF / 8.0f); }

static ride_dir_t ride_cam;              /* this frame's camera */

static void ride_build(uint32_t now, ride_sec_t *sec)   /* once a frame: along the track, and what is ahead of the camera */
{
    float d = demo.beat - demo.was, o[3] = {0.0f, 0.0f, 0.0f}, f[3], p[2], x = demo.x, z;
    ride_dir_t dir;
    uint32_t i, k;
    int32_t j;
    if (!demo.n) {                       /* a new ride: flat, low over the ground */
        demo.high = 1.9f;
        d = 0.0f;
#if CH_UNLOCKS
        demo.night = (uint8_t)(ul_open(UL_NIGHT) && !(ul.rides++ & 1u));   /* (every other one, the first by night) */
#endif
    }
    demo.was = demo.beat;
    if (d < 0.0f || d > 2.0f)            /* (the transport jumped: the ride goes on) */
        d = 0.0f;
    demo.ride += d;
    i = ride_piece(demo.ride);
    k = demo.piece[i] & 127u;            /* the camera looks a little ahead, less where the track turns over */
    demo.look = demo_ease(demo.look, demo.at[i] + (float)RIDE[k].beats - demo.ride > 0.8f ? (float)RIDE[k].look * 0.01f : 0.0f, 4.5f);
    ride_at(demo.ride, &dir);
    demo.gx += dir.f[0] * d * (0.3f * RIDE_V);
    demo.gz += dir.f[2] * d * (0.3f * RIDE_V);
    demo.gx -= (float)(int32_t)demo.gx;
    demo.gz -= (float)(int32_t)demo.gz;
    demo.high = demo_ease(demo.high - dir.f[1] * d * RIDE_V, demo.ride < 2.0f ? 1.9f : 6.0f, 0.9f);
    if (demo.high < 1.6f)
        demo.high = 1.6f;
    ride_at(demo.ride + 0.65f - demo.look, &ride_cam);
    for (i = 0; i <= RIDE_N; i++) {
        ride_at(demo.ride + (float)i * RIDE_DS, &dir);
        ride_see(&ride_cam, dir.e, sec[i].e);
        ride_see(&ride_cam, dir.u, sec[i].u);
        ride_see(&ride_cam, dir.f, f);
        for (k = 0; k < 3u; k++) {
            sec[i].c[k] = o[k];
            o[k] += f[k] * (RIDE_DS * RIDE_V);
        }
    }
    d = (demo.beat + (float)RIDE_AT * RIDE_DS) * 2.0f;
    j = (int32_t)d;                      /* the slice's lane until it is past, then on to the next's */
    demo.x = demo_ease(x, ride_lane(d - (float)j > 0.35f ? j + 1 : j), 9.0f);
    demo.lean = demo_ease(demo.lean, brk_clampf((demo.x - x) * 0.9f, -0.09f, 0.09f), 14.0f);
    if (j != demo.eighth) {              /* caught: it bursts */
        demo.eighth = j;
        demo.pop = now;
        z = ride_dot(&sec[RIDE_AT], demo.x, 0.0f, p);
        if (z > 0.0f)
            hw_spark(p[0], p[1] - 24.0f, demo_role((uint32_t)j), 12u, 150);
    }
}
#define RIDE_ICE RGB(150, 220, 255)      /* by night: the rails and the grid, */
#define RIDE_VIO RGB(206, 92, 232)       /* the edges, a kick, the glow */
static uint16_t ride_hi(void) { return demo.night ? RIDE_ICE : C_HI; }
static void ride_ground(void)            /* the sky's glow, the ground and its grid, in twos; the stars */
{
    uint16_t glow[16], line[16], c, *px, night = hw_dark(C_LINE, 190u);
    uint32_t i, x, y, lit = (demo.night ? 60u : 46u) + (hv.snare > hv.kick * 3u / 4u ? hv.snare / 2u : hv.kick / 3u);
    float dn, a, b, X, Z;
    for (i = 0; i < 16u; i++) {
        glow[i] = swap16(hw_dark(hv.snare > hv.kick * 3u / 4u ? ed_role_color(1u) : demo.night ? RIDE_VIO : C_HI, 256u - (lit > 200u ? 200u : lit) * i * i / 225u));
        line[i] = swap16(hw_dark(demo.night ? RGB(64, 120, 255) : C_AMB, 110u + 9u * i));
    }
    night = swap16(night);
    for (y = 0; y < cv_h; y += 2u) {
        b = ((float)((int32_t)y - cv_oy) - 120.0f) * (1.0f / 150.0f);
        dn = ride_cam.u[1] * b + ride_cam.f[1] - 0.8f * ride_cam.e[1];   /* how far down each looks */
        X = ride_cam.u[0] * b + ride_cam.f[0] - 0.8f * ride_cam.e[0];
        Z = ride_cam.u[2] * b + ride_cam.f[2] - 0.8f * ride_cam.e[2];
        px = &cv_px[y * cv_w];
        for (x = 0; x < 240u; x += 2u, dn += ride_cam.e[1] * (2.0f / 150.0f), X += ride_cam.e[0] * (2.0f / 150.0f),
            Z += ride_cam.e[2] * (2.0f / 150.0f)) {
            if (dn < 0.13f) {            /* the horizon and up from it */
                a = dn < 0.0f ? 1.0f + dn * 4.5f : 1.0f - dn * 6.0f;
                if (a < 0.07f)
                    continue;            /* (the night, as it is) */
                c = glow[(uint32_t)(a * 15.0f)];
            } else {
                a = (demo.high + 1.25f) * 0.3f / dn;   /* where it meets the ground, in squares */
                b = demo.gx + X * a + 512.0f;
                b -= (float)(int32_t)b;
                c = night;
                if (b >= 0.025f + a * 0.007f) {
                    b = demo.gz + Z * a + 512.0f;
                    b -= (float)(int32_t)b;
                }
                if (b < 0.025f + a * 0.007f)
                    c = line[a < 15.0f ? (uint32_t)a : 15u];
            }
            px[x] = px[x + 1u] = px[x + cv_w] = px[x + cv_w + 1u] = c;
        }
    }
    for (i = 1; i < (demo.night ? 130u : 60u); i++) {   /* they stay where they are, all over the sky */
        uint32_t h = i * 2654435761u;
        float v[3], o[3];
        v[0] = (float)(h >> 24) - 127.5f;
        v[1] = -(float)(h >> 16 & 127u);
        v[2] = (float)(h >> 8 & 255u) - 127.5f;
        ride_see(&ride_cam, v, o);
        if (o[2] > 16.0f)
            hw_rect(120.0f + o[0] * 150.0f / o[2], 120.0f + o[1] * 150.0f / o[2], i % 7u ? 1.0f : 2.0f, i % 7u ? 1.0f : 2.0f,
                    i % 3u ? C_GRAY : i & 1u ? SW_ICE : C_HI);
    }
}
#if CH_UNLOCKS
static void ride_moon(void)              /* the moon, in its place in the sky */
{
    static const float AT[3] = {-0.45f, -0.42f, 0.8f};
    static const uint8_t HALF[17] = {17, 17, 17, 17, 16, 16, 16, 15, 15, 14, 14, 13, 12, 11, 9, 8, 6};
    float o[3];
    int32_t x, y, i;
    ride_see(&ride_cam, AT, o);
    if (o[2] < 0.2f)
        return;
    x = hw_i(120.0f + o[0] * 150.0f / o[2]), y = hw_i(120.0f + o[1] * 150.0f / o[2]);
    for (i = -16; i <= 16; i++) {
        int32_t w = HALF[i < 0 ? -i : i];
        cv_rect(x - w, y + i, 2 * w, 1, RGB(226, 236, 250));
        cv_rect(x + w - w / 3, y + i, w / 3, 1, RGB(150, 168, 204));   /* (its dark side) */
    }
    cv_rect(x - 8, y - 6, 6, 5, RGB(186, 200, 226));
    cv_rect(x + 1, y + 3, 5, 4, RGB(186, 200, 226));
    cv_rect(x - 5, y + 8, 3, 3, RGB(186, 200, 226));
}
#endif
static void ride_gate(const ride_sec_t *q, int32_t j, uint32_t far)   /* a gate a bar, its opening where the slice is */
{
    uint32_t pad = gm_pad((uint32_t)j >> 3), i;
    float g = ride_lane(j), z, p[2];
    uint16_t c = hw_dark(ed_pad_color(pad), far), dim = hw_dark(ed_pad_color(pad), 90u + far / 2u);
    int32_t w = text_w(&FONT_T, PAD_NAME[pad]);
    for (i = 0; i < 2u; i++) {
        float x0 = i ? g + 0.42f : -RIDE_HALF, x1 = i ? RIDE_HALF : g - 0.42f, x = i ? g + 0.42f : g - 0.47f;
        ride_quad(q, q, x0, x1, 0.0f, 0.0f, 0.5f, 0.5f, dim);
        ride_quad(q, q, x0, x1, 0.5f, 0.5f, 0.56f, 0.56f, c);
        ride_quad(q, q, x, x + 0.05f, 0.0f, 0.0f, 1.2f, 1.2f, c);
    }
    ride_quad(q, q, g - 0.47f, g + 0.47f, 1.15f, 1.15f, 1.22f, 1.22f, c);
    z = ride_dot(q, g, 1.32f, p);
    if (z > 19.0f && z < 400.0f && p[0] > -40.0f && p[0] < 280.0f) {
        cv_rect(hw_i(p[0]) - w / 2 - 4, hw_i(p[1]) - 7, w + 7, 13, c);
        cv_text(hw_i(p[0]) - w / 2, hw_i(p[1]) - 6, &FONT_T, PAD_NAME[pad], C_BLACK);
    }
}
static void demo_ride(const ride_sec_t *sec, uint32_t now)   /* WILD RIDE */
{
    uint32_t i, g, age = now - demo.pop;
    float p[2], q[2], z, down[3];
    static const float DOWN[3] = {0.0f, 1.0f, 0.0f};
    ride_ground();
#if CH_UNLOCKS
    if (demo.night)
        ride_moon();
#endif
    ride_see(&ride_cam, DOWN, down);
    for (i = RIDE_N; i-- > 0u;) {        /* the track, far to near */
        const ride_sec_t *a = &sec[i], *b = &sec[i + 1u];
        float s = demo.beat + (float)i * RIDE_DS, t = s * 2.0f, h = demo.high - down[0] * a->c[0] - down[1] * a->c[1] - down[2] * a->c[2];
        int32_t j = (int32_t)t;
        uint32_t far = i * 3u, near = (uint32_t)(int32_t)(demo.ride * (1.0f / RIDE_DS)) + i;   /* (of the track, not of the view) */
        uint16_t c = hw_dark(C_DIM, ((int32_t)(s * 4.0f) & 1 ? 120u : 166u) + far / 2u);
        if (near % 8u == 0u && h > 0.4f && ride_dot(a, 0.0f, -0.1f, p) > 0.0f) {   /* a pylon, down to the ground */
            ride_sec_t foot = *a;
            for (g = 0; g < 3u; g++)
                foot.c[g] += down[g] * h;
            if (ride_dot(&foot, 0.0f, 0.0f, q) > 0.0f)
                demo_seg(p, q, hw_dark(C_DIM, 40u + far), i < 18u);
        }
        age = now - hw.kick_at;          /* a kick runs away down the track */
        if (age < 320u && i * 6u + 14u > age && i * 6u < age + 14u)
            c = hw_dark(demo.night ? RIDE_VIO : C_AMB, 80u + far);
        ride_quad(a, b, -RIDE_HALF, RIDE_HALF, 0.0f, 0.0f, 0.0f, 0.0f, c);
        for (g = 0; g < 3u && !(i & 1u); g++) {   /* the lanes, dashed */
            z = ((float)g - 1.0f) * 0.5f * RIDE_HALF;
            if (ride_dot(a, z, 0.0f, p) > 0.0f && ride_dot(b, z, 0.0f, q) > 0.0f)
                demo_seg(p, q, hw_dark(C_DIM, far), 0);
        }
        for (g = 0; g < 2u; g++) {       /* its edges and rails */
            z = g ? RIDE_HALF : -RIDE_HALF;
            ride_quad(a, b, z * 0.94f, z, 0.0f, 0.0f, 0.0f, 0.0f, hw_dark((int32_t)(s * 4.0f) & 1 ? ride_hi() : demo.night ? RIDE_VIO : gm_ink(0u), far));
            if (ride_dot(a, z, 0.33f, p) > 0.0f) {
                if (ride_dot(b, z, 0.33f, q) > 0.0f)
                    demo_seg(p, q, hw_dark(ride_hi(), far), i < 16u);
                if (near % 4u == 0u && ride_dot(a, z, 0.0f, q) > 0.0f)
                    demo_seg(p, q, hw_dark(ride_hi(), far), i < 9u);
            }
        }
        t -= (float)j;
        if (t < 0.84f && j > demo.eighth) {   /* the slices not caught yet, their waveform the block */
            float w = 0.055f + 0.165f * demo_env((uint32_t)j, (uint32_t)(t * 30.0f)), x = ride_lane(j);
            uint16_t col = ed_slice_color((uint32_t)j & 15u);
            ride_quad(a, b, x - w, x + w, 0.02f, 0.02f, 0.02f, 0.02f, hw_dark(col, 120u + far / 2u));
            ride_quad(a, b, x - w, x + w, 0.12f, 0.12f, 0.12f, 0.12f, hw_dark(col, far));
        }
        if (((int32_t)(s * 2.0f + 2.0f * RIDE_DS) & 7) == 4 && (j & 7) == 3 && j + 1 > demo.eighth)
            ride_gate(b, j + 1, far);
    }
    {                                    /* the rider, over it all, turned as the track is under it, and the ring of its catch */
        const ride_sec_t *a = &sec[RIDE_AT];
        float ex = a->e[0], ey = a->e[1], ax = brk_absf(ex), ay = brk_absf(ey), turn = ax > ay ? ay / ax : ax / (ay + 0.001f);
        z = ride_dot(a, demo.x, (float)hv.kick * 0.0004f, p) * (1.0f / 92.0f);
        turn *= 0.1685f - 0.0435f * turn;   /* (the angle, near enough) */
        turn = ay > ax ? 0.25f - turn : turn;
        turn = ex < 0.0f ? 0.5f - turn : turn;
        if (z > 0.0f)
            gm_sprite(p[0], p[1], z > 1.3f ? 1.3f : z, gm_ink(0u), (ey < 0.0f ? -turn : turn) + demo.lean, 0u);
        age = now - demo.pop;
        if (age < 256u) {
            int32_t r = hw_i((31.0f + (float)age * 0.22f) * z);
            cv_frame(hw_i(p[0]) - r, hw_i(p[1] - 32.0f * z) - r, 2 * r, 2 * r, hw_dark(C_WHITE, age));
        }
    }
    hw_pieces();
    if (hv.snare) {
        g = hv.snare > 150u ? 3u : 2u;
        cv_textn(120 - (int32_t)g * text_w(&FONT_B, "CHOP") / 2, 10, &FONT_B, "CHOP",
                 hw_dark(C_WHITE, hv.snare > 255u ? 0u : 256u - hv.snare), g);
    } else
        cv_text((240 - text_w(&FONT_B, APP_NAME)) / 2, 18, &FONT_B, APP_NAME, C_HI);
}

static void demo_frame(uint32_t now)
{
    uint32_t sc;
    int32_t top;
    brk_status_t st;
    ride_sec_t sec[RIDE_N + 1u];         /* (2.2 KB of the main loop's 24 KB stack: the RAM is full) */
    if (now - demo.drawn < DEMO_FRAME_MS)
        return;
    demo.drawn = now;
    demo_clock(now);
    sc = demo_scene(now);
    brk_status_ctx(ch_engine, &st);
    demo_build(&st, now, sc);
    if (sc == 0u)
        ride_build(now, sec);
    else
        demo.n = 0u, demo.ride = demo.end = 0.0f;   /* (a new track the next time round) */
    for (top = 0; top < 240; top += 60) {   /* the whole screen, in four strips */
        cv_begin(240, 60, C_BLACK);
        cv_oy = -top;
        if (sc == 0u)
            demo_ride(sec, now);
        else if (sc == 1u)
            demo_barrel();
        else
            demo_wormhole(now, top);
        cv_oy = -top;
        if (now - demo.t0 < 10000u && demo.frac < 0.6f)   /* the foot, blinking on the beat, ten seconds a round */
            cv_text((240 - text_w(&FONT_T, "TOUCH TO RETURN  /  SEL+ENV GUIDE")) / 2, 222, &FONT_T,
                    "TOUCH TO RETURN  /  SEL+ENV GUIDE", C_AMB);
        cv_oy = 0;
        cv_blit(0, (uint32_t)top);
    }
}
#else
/* near to far: near (z under a), C_HI (under b), C_DIM */
static uint16_t demo_depth(float z, float a, float b, uint16_t near) { return z < a ? near : z < b ? C_HI : C_DIM; }

static void demo_wave(uint32_t now, int32_t top)   /* WAVE: the break scrolling under a playhead, a slice chopped each beat */
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    int32_t x, shift = (int32_t)(demo.beat * 30.0f) % 240;   /* (two bars across the screen) */
    cv_text((240 - text_w(&FONT_XS, b ? b->name : "")) / 2, 20 - top, &FONT_XS, b ? b->name : "", C_GRAY);
    cv_text2((240 - text2_w(&FONT_B, "CHOP")) / 2, 38 - top, &FONT_B, "CHOP", C_WHITE);
    for (x = 0; x < 240; x++) {
        int32_t src = (x + shift) % 240, sl = src / 15, h = (int32_t)wave_px[src] * 5 / 2 + 1, hot = sl == demo.chop;
        cv_rect(x, 150 - top - (hot ? 16 : 0) - h, 1, 2 * h,
                hot ? C_WHITE : x >= 112 && x < 128 ? C_BLOCK_HI : (sl & 1) ? C_HI : C_AMB);
    }
    cv_rect(120, 84 - top, 1, 132, C_WHITE);   /* the playhead */
    (void)now;
}

static void demo_tunnel(uint32_t now, int32_t top)   /* TUNNEL: squares rushing out from the name */
{
    uint32_t i;
    float run = demo.beat * 0.5f;        /* a new square every half beat */
    for (i = 0; i < 8u; i++) {
        float z = 1.0f - ((float)i + (run - (float)(int32_t)run)) * 0.125f;   /* 1 far .. 0 near */
        int32_t r = 12 + (int32_t)(150.0f * (1.0f - z) * (1.0f - z)), x = 120 - r, y = 120 - top - r;
        uint16_t c = ((uint32_t)(int32_t)run - i) % 4u == 0u ? C_WHITE : demo_depth(z, 0.4f, 0.7f, C_BLOCK_HI);
        if (r > 170)
            continue;
        cv_frame(x, y, 2 * r, 2 * r, c); /* (two of them, one inside the other: 2 pixels wide) */
        cv_frame(x + 1, y + 1, 2 * r - 2, 2 * r - 2, c);
    }
    (void)now;
    cv_rect(40, 98 - top, 160, 46, C_BLACK);
    cv_text2((240 - text2_w(&FONT_B, APP_NAME)) / 2, 102 - top, &FONT_B, APP_NAME, C_WHITE);
}

/* WORMHOLE: fourteen rings of twenty-four dots rushing at you, two a beat (a jolt on each beat), each turned a little
 * from the last, and each dot joined to its next ring's by a line: a wireframe tube whose seams run in spiral arms.
 * The far end bends round (the rings' centres follow a slow curve, the farther the more) to a glowing core. Near
 * rings bigger, brighter, their dots larger; every fourth ring white */
#define WH_RINGS 14u
#define WH_DOTS 24u
static void demo_wormhole(uint32_t now, int32_t top)
{
    float t = (float)(now - demo.t0) * 0.001f, f = demo.frac;
    float run = demo.beat * 2.0f + (f < 0.2f ? f * 2.5f : 0.5f), fr = run - (float)(int32_t)run;
    float bx = brk_sin_turns(t * 0.07f), by = brk_sin_turns(t * 0.05f + 0.3f), spin = t * 0.08f;
    int16_t px[WH_DOTS], py[WH_DOTS];    /* the farther ring's dots, for the seams */
    uint32_t i, j, have = 0u;
    int32_t g, cx = 120 + (int32_t)(70.0f * bx), cy = 120 + (int32_t)(60.0f * by) - top;
    for (i = WH_RINGS; i-- > 0u;) {      /* far to near: the near ones over */
        float w = 1.0f - ((float)i + fr) / (float)WH_RINGS;   /* 1 far .. 0 near */
        float r = 9.0f / (w + 0.055f), cxf = 120.0f + 70.0f * bx * w * w, cyf = 120.0f + 60.0f * by * w * w;
        uint32_t n = (uint32_t)(int32_t)run - i;   /* the ring's own number, as it comes closer */
        int32_t sz = 1 + (int32_t)(7.0f * (1.0f - w) * (1.0f - w)), ry = (int32_t)cyf - top;
        uint16_t seam = w < 0.35f ? C_HI : w < 0.7f ? C_AMB : C_BLOCK;
        if (w <= 0.0f || r > 260.0f) {
            have = 0u;
            continue;                    /* (behind the eye) */
        }
        for (j = 0; j < WH_DOTS; j++) {
            float a = (float)j * (1.0f / (float)WH_DOTS) + (float)n * 0.031f + spin;
            int32_t x = (int32_t)(cxf + r * brk_sin_turns(a + 0.25f)), y = ry + (int32_t)(r * brk_sin_turns(a));
            if (have && (y > -40 || py[j] > -40) && (y < 100 || py[j] < 100))
                cv_line(px[j], py[j], x, y, seam);   /* the seam from the farther ring */
            if (y + sz >= 0 && y - sz < 60)
                cv_rect(x - sz / 2, y - sz / 2, sz, sz,
                        n % 4u == 0u || (j + n) % 6u == 0u ? C_WHITE : demo_depth(w, 0.35f, 0.7f, C_BLOCK_HI));
            px[j] = (int16_t)x;
            py[j] = (int16_t)y;
        }
        have = 1u;
    }
    for (g = 4; g >= 1; g--)             /* the core: where the far end bends to, glowing, over the far seams */
        cv_rect(cx - g * 3, cy - g * 3, g * 6, g * 6, g == 1 ? C_WHITE : g == 2 ? C_BLOCK_HI : g == 3 ? C_HI : C_BLOCK);
}

static void demo_frame(uint32_t now)
{
    uint32_t sc;
    int32_t top;
    if (now - demo.drawn < DEMO_FRAME_MS)
        return;
    demo.drawn = now;
    demo_clock(now);
    sc = demo_scene(now);
    for (top = 0; top < 240; top += 60) {   /* the whole screen, in four strips */
        cv_begin(240, 60, C_BLACK);
        if (sc == 0u)
            demo_wave(now, top);
        else if (sc == 1u)
            demo_tunnel(now, top);
        else
            demo_wormhole(now, top);
        if (sc != 2u && top == 180 && demo.frac < 0.6f)   /* the foot: PRESS ANY KEY, blinking on the beat */
            cv_text((240 - text_w(&FONT_T, "TOUCH TO RETURN  /  SEL+ENV GUIDE")) / 2, 42, &FONT_T,
                    "TOUCH TO RETURN  /  SEL+ENV GUIDE", C_AMB);
        cv_blit(0, (uint32_t)top);
    }
}
#endif

static uint32_t demo_keys(const uint8_t *key, uint32_t i, uint32_t n, uint32_t step)   /* their lights' bits */
{
    uint32_t m = 0u;
    for (; i < n; i += step)
        m |= 1u << key[i];
    return m;
}

#if CH_DEMO_2
/* the demo's lights, each scene's own. The buttons go round their PATH: WILD RIDE outwards from the middle on each slice,
 * BARREL ROLL's light with the roll, VORTEX's two opposite. The keys: WILD RIDE the slice caught and the next two
 * coming, a light on the black ones that swings with the track's roll, all of them on a snare; BARREL ROLL the four slices of the wall underfoot, the one that sounds, the black ones
 * swept as it rolls (still: a kick's level); VORTEX two swirling round, a kick jolting them, a snare running out */
static uint32_t demo_btn(int32_t i)
{
    i = (int32_t)PATH[(uint32_t)(i + 2 * (int32_t)NB) % NB];
    return i == B_PLAY ? LED_PLAY_GREEN : 1u << i;   /* (PLAY: its green LED) */
}
static uint32_t demo_black(int32_t i) { return (uint32_t)i < 11u ? 1u << BK[i] : 0u; }
static void demo_leds(uint32_t now)
{
    uint32_t sc = demo_scene(now), b, mid, k = 0u, km = 0u, kd = demo_keys(WK, 0u, 16u, 1u), i;
    int32_t h, r;
    float t = demo.beat * 2.0f;
    if (sc == 0u) {
        i = (uint32_t)demo.eighth;
        k = 1u << WK[i & 15u];
        km = 1u << WK[(i + 1u) & 15u];
        kd = 1u << WK[(i + 2u) & 15u];
        h = 5 + hw_i(ride_cam.e[1] * 4.6f);
        k |= hv.snare > 64u ? demo_keys(BK, 0u, 11u, 1u) : demo_black(h);
        km |= demo_black(h - 1) | demo_black(h + 1);
        r = (int32_t)((t - (float)(int32_t)t) * 7.0f);
        b = demo_btn(6 - r) | demo_btn(7 + r);
        mid = r ? demo_btn(7 - r) | demo_btn(6 + r) : 0u;
    } else {
        if (sc == 1u) {
            float left = (float)demo.to - demo.roll;
            i = (4u - (demo.to & 3u)) & 3u;   /* the wall underfoot */
            km = demo_keys(WK, 4u * i, 4u * i + 4u, 1u);
            k = 1u << WK[demo.slice & 15u];
            r = left > 0.06f ? (int32_t)((1.0f - left) * 11.0f) : -9;
            k |= demo_black(r);
            km |= demo_black(r - 1) | demo_black(r - 2);
            if (r < 0)
                for (r = (int32_t)(hv.kick >> 6); r > 0; r--)
                    km |= demo_black(5 - r) | demo_black(5 + r);
            h = (int32_t)(demo.roll * (float)NB * 0.5f);
        } else {
            i = (uint32_t)(t * 4.0f) + (hv.kick >> 7);
            for (r = 0; r < 16; r += 8) {
                k |= 1u << WK[(i + (uint32_t)r) & 15u];
                km |= 1u << WK[(i + (uint32_t)r + 15u) & 15u] | 1u << WK[(i + (uint32_t)r + 14u) & 15u];
            }
            r = (int32_t)(now - hw.snare_at) / 60;
            if (r < 6)
                k |= demo_black(5 - r) | demo_black(5 + r);
            h = (int32_t)(t * 1.75f) % (int32_t)NB;
        }
        b = demo_btn(h);
        mid = demo_btn(h - 1) | demo_btn(h - 2);
        if (sc == 2u) {
            b |= demo_btn(h + 7);
            mid |= demo_btn(h + 6) | demo_btn(h + 5);
        }
    }
    plat_lights(b, k, ((1u << NB) - 1u) & ~(1u << B_PLAY) & ~b, kd & ~(k | km), 1);
    plat_lights_mid(mid & ((1u << NB) - 1u) & ~b, km & ~k);
}
#else
/* the demo's lights: the buttons' comet (the start screen's PATH, round and round), and the keys with each scene */
static void demo_leds(uint32_t now)
{
    uint32_t t = now - demo.t0, head = t / 70u % NB, b, mid, k = 0u, km = 0u, kd = 0u, sc = demo_scene(now);
    float f = demo.frac;
    b = 1u << PATH[head];
    mid = (1u << PATH[(head + NB - 1u) % NB] | 1u << PATH[(head + NB - 2u) % NB]) & ~(1u << B_PLAY);
    if (b & 1u << B_PLAY)
        b = LED_PLAY_GREEN;              /* (PLAY: its green LED) */
    if (sc == 0u) {                      /* WAVE: the slice under the playhead and the one chopped; black: ping-pong */
        int32_t p = (int32_t)(t / 60u % 20u);
        k |= 1u << WK[((120 + (int32_t)(demo.beat * 30.0f)) % 240) / 15];   /* (the beat is never negative) */
        km |= 1u << WK[demo.chop % 16u];
        p = p < 11 ? p : 20 - p;
        k |= 1u << BK[p % 11];
        if (p > 0)
            km |= 1u << BK[(p - 1) % 11];
    } else {                             /* TUNNEL: out from the middle keys, each half beat; WORMHOLE: two lights
                                          * swirling round the white keys, the black on the beat */
        kd = demo_keys(WK, 0u, 16u, 1u);
        if (sc == 1u) {
            float h = demo.beat * 2.0f;
            int32_t r = (int32_t)((h - (float)(int32_t)h) * 8.0f);
            k |= 1u << WK[7 - r] | 1u << WK[8 + r];
            if (r > 0)
                km |= 1u << WK[8 - r] | 1u << WK[7 + r];
            if (f < 0.15f)
                k |= demo_keys(BK, 0u, 11u, 1u);
        } else {
            uint32_t p = t / 45u % 16u;
            k |= 1u << WK[p] | 1u << WK[(p + 8u) % 16u];
            km |= 1u << WK[(p + 15u) % 16u] | 1u << WK[(p + 7u) % 16u];
            if (f < 0.2f)
                k |= demo_keys(BK, (uint32_t)(int32_t)demo.beat & 1u, 11u, 2u);
        }
    }
    plat_lights(b, k, (((1u << NB) - 1u) & ~(1u << B_PLAY)) | LED_PLAY_GREEN, kd & ~k, 1);
    plat_lights_mid(mid, km);
}
#endif

/* the pack arriving (PRD S-034): while the break manager or the hub writes a pack (app_sysex BEGIN, DATA, COMMIT), the
 * demo's WORMHOLE rushes behind the pack's name and a bar of what has come, faster as it fills, the white keys filling
 * with it; PACK LOADED when the last bank checks. BEGIN may carry {size, the pack's bytes in all, the bytes sent
 * before this bank, the name (16)} (breaks.html and fm1link.js since 1.7.1); a page that sends the size alone gets the
 * bank's own bar and "PACK". A touch while it comes hides it (and does nothing else: PLAY would stop the writes);
 * once loaded a touch ends it and works as ever; nothing from the link for 5 s and it goes (the send died) */
#define UP_IDLE_MS 5000u
#define UP_DONE_MS 2500u
#define UP_FRAME_MS 60u                  /* (a little slower than the demo's: the main loop also takes the frames) */
static struct {
    uint8_t on, done, hide, again;      /* again: a frame or a bank refused (the page sends it again) */
    uint32_t t0, last, drawn, total, before, got;   /* the pack's bytes: in all, before this bank, come */
    float run;                           /* the tunnel's beats, run on at the bar's pace */
    char name[17];
} up;

static void up_end(void)
{
    if (!up.on)
        return;
    up.on = 0u;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.redraw = RG_ALL;
}

/* BEGIN: total and before the pack's bytes (0: this bank alone), name its 16 bytes (or none) */
static void up_begin(uint32_t size, uint32_t total, uint32_t before, const uint8_t *name, uint32_t now)
{
    uint32_t i;
    if (!before || up.done) {            /* a pack from its start */
        up.hide = 0u;
        up.done = 0u;
        up.run = 16.0f;                  /* (the WORMHOLE's rings number from its beats: past the first 14) */
        up.t0 = now;
        up.name[0] = 0;
    }
    if (name) {
        for (i = 0; i < 16u && name[i]; i++)
            up.name[i] = name[i] >= 32u && name[i] < 127u ? (char)name[i] : '?';
        up.name[i] = 0;
        for (; i && up.name[i - 1u] == ' '; i--)
            up.name[i - 1u] = 0;
    }
    if (!up.name[0])
        text_cat(up.name, "PACK");
    up.total = total > before ? total : before + size;
    up.got = up.before = before;
    up.last = now;
    if (!up.on && !up.hide) {
        up.on = 1u;
        up.drawn = now - UP_FRAME_MS;
        demo.t0 = now;                   /* (the WORMHOLE's own clock: the demo is off) */
        lcd_fill(0, 0, 240, 240, C_BLACK);
    }
}
static void up_data(uint32_t in_bank, uint32_t now)   /* DATA: this bank's bytes come so far */
{
    uint32_t got = up.before + in_bank;
    up.again = 0u;
    if (got > up.got)
        up.got = got;
    up.last = now;
}
static void up_commit(int ok, uint32_t size, uint32_t now)   /* COMMIT: the bank (size bytes) checked (ok) or not */
{
    up.again = (uint8_t)!ok;             /* (not: the page sends it again from BEGIN, or gives up: the 5 s) */
    if (!ok)
        return;
    up_data(size, now);
    if (up.got >= up.total) {
        up.done = 1u;
        up.got = up.total;
    }
}

/* 1: the screen is the upload's this frame */
static int up_frame(uint32_t now)
{
    float p;
    int32_t top, w;
    char t[8];
    const char *hd;
    if (!up.on)
        return 0;
    if (ui.touched) {                    /* receiving: hidden till the next pack, the touch nothing else (PLAY would stop
                                          * the writes); loaded: gone, the touch does what it does */
        up.hide = !up.done;
        if (up.done)                     /* (loaded, and a touch took it away: that touch, not GLO > PACK) */
            pk_fresh = 0u;
        up_end();
        if (up.hide)
            ui.touched = 0u;
        return up.hide;
    }
    if (now - up.last > (up.done ? UP_DONE_MS : UP_IDLE_MS)) {
        up.hide = 0u;
        up_end();
        if (!up.done)
            app_warn("PACK NOT LOADED", "SEND IT AGAIN");
        return 0;
    }
    if (now - up.drawn < UP_FRAME_MS)
        return 1;
    p = up.total ? (float)up.got / (float)up.total : 0.0f;
    up.run += (float)(now - up.drawn) * (up.done ? 0.008f : 0.0012f + 0.003f * p);
    up.drawn = now;
    demo.beat = up.run;
    demo.frac = up.run - (float)(int32_t)up.run;
    w = (int32_t)(196.0f * p);
    pct_text(p, t);
#if CH_DEMO_2
    hv.kick = 0u;                        /* (nothing sounds: the tube alone) */
    hw.snare_at = now - 1000u;
    hw_peaks();
#endif
    hd = up.done ? "PACK LOADED" : up.again ? "TRYING AGAIN" : "RECEIVING PACK";
    for (top = 0; top < 240; top += 60) {
        const char *nm = up.name;
        int32_t big = text2_w(&FONT_B, nm) <= 216;
        cv_begin(240, 60, C_BLACK);
        demo_wormhole(now, top);
        cv_rect(12, 76 - top, 216, 92, C_BLACK);   /* the panel over the tunnel */
        cv_frame(12, 76 - top, 216, 92, up.done ? C_WHITE : C_HI);
        cv_text((240 - text_w(&FONT_T, hd)) / 2, 84 - top, &FONT_T, hd, up.done ? C_WHITE : C_AMB);
        if (big)
            cv_text2((240 - text2_w(&FONT_B, nm)) / 2, 100 - top, &FONT_B, nm, C_WHITE);
        else
            cv_text((240 - text_w(&FONT_B, nm)) / 2, 108 - top, &FONT_B, nm, C_WHITE);
        cv_frame(20, 138 - top, 200, 12, C_HI);    /* the bar: what has come, its edge white */
        cv_rect(22, 140 - top, w, 8, C_BLOCK_HI);
        if (w > 2 && !up.done)
            cv_rect(22 + w - 2, 140 - top, 2, 8, C_WHITE);
        cv_text((240 - text_w(&FONT_XS, t)) / 2, 151 - top, &FONT_XS, t, C_GRAY);
        cv_blit(0, (uint32_t)top);
    }
    return 1;
}

/* its lights: the white keys fill with the bar (the next one blinking), the buttons' comet; all of them on the beat
 * once it's loaded */
static void up_leds(uint32_t now)
{
    uint32_t t = now - up.t0, head = t / 70u % NB, b, k = 0u, km = 0u, i;
    uint32_t n = up.total ? (uint32_t)(16.0f * (float)up.got / (float)up.total) : 0u;
    b = 1u << PATH[head];
    if (b & 1u << B_PLAY)
        b = LED_PLAY_GREEN;
    for (i = 0; i < 16u && i < n; i++)
        k |= 1u << WK[i];
    if (n < 16u && t / 150u % 2u)
        km |= 1u << WK[n];
    if (up.done && t / 200u % 2u)
        k |= demo_keys(WK, 0u, 16u, 1u) | demo_keys(BK, 0u, 11u, 1u);
    plat_lights(b, k, (((1u << NB) - 1u) & ~(1u << B_PLAY)) | LED_PLAY_GREEN, demo_keys(WK, 0u, 16u, 1u) & ~k, 1);
    plat_lights_mid(0u, km);
}

#if CH_UNLOCKS
#define UL_SHOW_MS 6000u
#define UL_QUIET_MS 3500u
/* UNLOCKED (R-12): what has opened, over the demo's tunnel; only after a while with nothing sounding or touched. A touch
 * takes it away and does what it does. 1: the screen is its own this frame */
static int ul_frame(uint32_t now)
{
    uint32_t i;
    int32_t top;
    char t[24];
    if (!ul.on) {
        if (!ul.ask || demo.on || ui.intro || ui.lobo_t || ui.help || ui.rec || ui.keys || playing_now() ||
            (int32_t)(now - ui.idle_t) < (int32_t)UL_QUIET_MS)
            return 0;
        for (i = 0; !(ul.ask >> i & 1u); i++)
            ;
        ul.ask &= (uint8_t)~(1u << i);
        ul.on = (uint8_t)(i + 1u);
        ul.t0 = now;
        ul.drawn = now - UP_FRAME_MS;
        demo.t0 = now;
        app_say("UNLOCKED", UL[i].name);
        ui.msg_until = 0u;               /* (said; the picture shows it) */
        lcd_fill(0, 0, 240, 240, C_BLACK);
    } else if (ui.touched || playing_now() || now - ul.t0 > UL_SHOW_MS) {
        ul.on = 0u;
        lcd_fill(0, 0, 240, 240, C_BLACK);
        ui.redraw = RG_ALL;
        return 0;
    }
    if (now - ul.drawn < UP_FRAME_MS)
        return 1;
    ul.drawn = now;
    i = ul.on - 1u;
    demo.beat = 16.0f + (float)(now - ul.t0) * 0.004f;
    demo.frac = demo.beat - (float)(int32_t)demo.beat;
#if CH_DEMO_2
    hv.kick = 0u;
    hw.snare_at = now - (now - ul.t0 < 1000u ? now - ul.t0 : 1000u);   /* (it opens with a shockwave) */
    hw_peaks();
#endif
    int_text((int32_t)UL[i].bars, t);
    text_cat(t, " BARS PLAYED");
    for (top = 0; top < 240; top += 60) {
        cv_begin(240, 60, C_BLACK);
        demo_wormhole(now, top);
        cv_rect(8, 70 - top, 224, 100, C_BLACK);
        cv_frame(8, 70 - top, 224, 100, C_HI);
        cv_rect(8, 70 - top, 224, 22, C_HI);
        cv_text((240 - text_w(&FONT_B, "UNLOCKED")) / 2, 72 - top, &FONT_B, "UNLOCKED", C_BLACK);
        cv_text2((240 - text2_w(&FONT_B, UL[i].name)) / 2, 97 - top, &FONT_B, UL[i].name, C_WHITE);
        cv_text((240 - text_w(&FONT_T, UL[i].what)) / 2, 132 - top, &FONT_T, UL[i].what, C_HI);
        cv_text((240 - text_w(&FONT_XS, t)) / 2, 151 - top, &FONT_XS, t, C_GRAY);
        cv_blit(0, (uint32_t)top);
    }
    return 1;
}
#endif
