/* SPDX-License-Identifier: MPL-2.0 */
/* EDIT's SUBWAY (docs/PRD_BASS.md v2, 3): the bass as a tunnel you fly down at the tempo. Every ring is born from the
 * bass's own output at that moment (bass_scope: one in eight samples, pitch-synced), so the tunnel is the sound's
 * history; it bends to the note, fogs with the tone, closes in on the break's kicks, and a new engine flies at you
 * through a gate. The whole screen, in bands of 60 rows (HIGHWAY's way), its own header, tabs and foot over it.
 * (Part of app.c's unity: included by ui/bass.c.) */
#define SW_RINGS 20u
#define SW_PTS 32u
#define SW_STARS 28u
#define SW_ZF 10.0f                      /* the far end */
#define SW_SP 0.5f                       /* between rings (a 16th) */
#define SW_F 96.0f                       /* the focal length, px */
#define SW_ICE RGB(150, 220, 255)
#define SW_BLUE RGB(60, 84, 118)
static struct {
    float z[SW_RINGS];
    int8_t w[SW_RINGS][SW_PTS];          /* its shape: the waveform round it (x 100) */
    uint8_t lit[SW_RINGS], n[SW_RINGS], dr[SW_RINGS], dt[SW_RINGS], rs[SW_RINGS], has[SW_RINGS];
} swr PLAT_POOL;
static struct {
    float z[SW_STARS];
    uint8_t a[SW_STARS], r[SW_STARS];
} sws PLAT_POOL;
static struct {
    uint32_t drawn, t;                   /* the last frame, its clock (ms) */
    uint8_t nr, on;                      /* rings in use; set up */
    float bx, by;                        /* the bend: where the far end goes */
    float pz;                            /* the gate's depth (0: none) */
    char pname[8];
    float flash;
    uint32_t seed;
} sw;

static uint32_t sw_rand(void)
{
    sw.seed = sw.seed * 1664525u + 1013904223u;
    return sw.seed >> 8;
}
static float sw_tone(void)                /* the engine's brightness, 0..1: the fog (FM's: its INDEX) */
{
    uint32_t e = set.bass_engine % BASS_ENGINE_COUNT;
    return (float)set.bass_p[e].tone[e == BASS_ENGINE_FM ? 1u : 0u] * 0.01f;
}
static void sw_snap(uint32_t i)           /* ring i born now: the bass's last period or two round it */
{
    uint32_t w = bass_scope_w, k, z = 0u, pk = 0u;
    float per = 2.0f * 5512.5f / (bsu.note >= 0 ? 440.0f * brk_exp2f((float)(bsu.note - 69) * (1.0f / 12.0f)) : 110.0f);
    int32_t start;
    if (per > 96.0f)
        per = 96.0f;
    if (per < 8.0f)
        per = 8.0f;
    start = (int32_t)w - 1 - (int32_t)per;
    for (k = 0; k < 24u; k++) {          /* a rising zero crossing to start from (pitch-synced) */
        int8_t a = bass_scope[(uint32_t)(start - (int32_t)k - 1) % BASS_SCOPE],
               b = bass_scope[(uint32_t)(start - (int32_t)k) % BASS_SCOPE];
        if (a <= 0 && b > 0) {
            z = k;
            break;
        }
    }
    for (k = 0; k < SW_PTS; k++) {
        int8_t v = bass_scope[(uint32_t)(start - (int32_t)z + (int32_t)((float)k * per / (float)SW_PTS)) % BASS_SCOPE];
        swr.w[i][k] = v;
        pk = (uint32_t)(v < 0 ? -v : v) > pk ? (uint32_t)(v < 0 ? -v : v) : pk;
    }
    swr.lit[i] = (uint8_t)(bsu.note >= 0 ? 255u : pk > 40u ? 255u : pk * 6u);
    swr.has[i] = pk > 2u;
    swr.n[i] = (uint8_t)(bsu.key >= 0 ? bsu.key : 7);
    swr.dr[i] = set.bass_p[set.bass_engine % BASS_ENGINE_COUNT].tone[3];
    swr.dt[i] = set.bass_engine == BASS_ENGINE_REESE ? set.bass_p[BASS_ENGINE_REESE].tone[1] : 0u;
    swr.rs[i] = set.bass_engine == BASS_ENGINE_REESE ? set.bass_p[BASS_ENGINE_REESE].tone[2]
                : set.bass_engine == BASS_ENGINE_ACID ? set.bass_p[BASS_ENGINE_ACID].tone[1] : 0u;
}
static void sw_step(uint32_t now)         /* the tunnel on: rings and stars toward you at the tempo */
{
    float dt = sw.t ? (float)(now - sw.t) * 0.001f : 0.0f, speed = SW_SP / (15.0f * 10.0f / (float)set.tempo_x10) * 0.9f;
    float ty = bsu.note >= 0 ? -(float)(bsu.key - 7) * 0.55f : 0.0f, tx = bsu.note >= 0 ? (float)((bsu.key * 5) % 7 - 3) * 0.2f : 0.0f;
    float k;
    uint32_t i, j;
    if (dt > 0.1f)
        dt = 0.1f;
    sw.t = now;
    if (!sw.on) {                        /* set up: the tunnel already there, quiet */
        sw.on = 1u;
        sw.seed ^= now | 1u;
        sw.nr = 0u;
        for (i = 0; i < SW_RINGS && 0.4f + (float)i * SW_SP < SW_ZF; i++) {
            swr.z[i] = 0.4f + (float)i * SW_SP;
            swr.has[i] = swr.lit[i] = 0u;
            swr.n[i] = 7u;
            swr.dt[i] = swr.rs[i] = swr.dr[i] = 0u;
            sw.nr++;
        }
        for (i = 0; i < SW_STARS; i++) {
            sws.z[i] = 0.3f + (float)(sw_rand() % 970u) * 0.01f;
            sws.a[i] = (uint8_t)sw_rand();
            sws.r[i] = (uint8_t)(14u + sw_rand() % 16u);
        }
        sw.bx = sw.by = 0.0f;
    }
    for (i = 0; i < sw.nr; i++)
        swr.z[i] -= speed * dt;
    while (sw.nr && swr.z[0] < 0.32f) {  /* behind the eye: gone */
        for (i = 1; i < sw.nr; i++) {
            swr.z[i - 1] = swr.z[i];
            for (j = 0; j < SW_PTS; j++)
                swr.w[i - 1][j] = swr.w[i][j];
            swr.lit[i - 1] = swr.lit[i];
            swr.n[i - 1] = swr.n[i];
            swr.dr[i - 1] = swr.dr[i];
            swr.dt[i - 1] = swr.dt[i];
            swr.rs[i - 1] = swr.rs[i];
            swr.has[i - 1] = swr.has[i];
        }
        sw.nr--;
    }
    while (sw.nr < SW_RINGS && (!sw.nr || swr.z[sw.nr - 1u] < SW_ZF - SW_SP)) {   /* a new ring at the far end */
        swr.z[sw.nr] = sw.nr ? swr.z[sw.nr - 1u] + SW_SP : SW_ZF;
        sw_snap(sw.nr);
        sw.nr++;
    }
    for (i = 0; i < SW_STARS; i++) {
        sws.z[i] -= speed * 1.6f * dt;
        if (sws.z[i] < 0.3f) {
            sws.z[i] = SW_ZF;
            sws.a[i] = (uint8_t)sw_rand();
        }
    }
    k = 1.0f - brk_exp2f(-dt / (0.04f + (float)set.bass_glide * 0.0035f));   /* the bend follows the note, GLIDE slower */
    sw.bx += (tx - sw.bx) * k;
    sw.by += (ty - sw.by) * k;
    if (bsu.portal) {                     /* a new engine: its gate down the tunnel */
        bsu.portal = 0u;
        sw.pz = 7.5f;
        sw.pname[0] = 0;
        text_cat(sw.pname, BASS_ENGINE_NAME[set.bass_engine % BASS_ENGINE_COUNT]);
    }
    if (sw.flash > 0.0f)
        sw.flash -= dt * 3.5f;
    if (sw.pz > 0.0f) {
        sw.pz -= speed * 1.2f * dt;
        if (sw.pz < 0.55f) {
            sw.pz = 0.0f;
            sw.flash = 1.0f;
        }
    }
}
static float sw_cx(float z) { return 120.0f + sw.bx * z * z * 0.12f; }
static float sw_cy(float z) { return 104.0f + sw.by * z * z * 0.12f; }
static uint16_t sw_fade(uint16_t c, float a)   /* c toward the ground as a falls to 0 */
{
    int32_t t = (int32_t)((1.0f - (a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a)) * 256.0f);
    return rgb_mix(c, C_BLACK, (uint32_t)(t > 255 ? 255 : t));
}
static void sw_seg(float x0, float y0, float x1, float y1, uint16_t c)   /* a line, only where this band is */
{
    float top = (float)-cv_oy, bot = top + (float)cv_h;
    if ((y0 < top - 1.0f && y1 < top - 1.0f) || (y0 >= bot + 1.0f && y1 >= bot + 1.0f) ||
        (x0 < -2.0f && x1 < -2.0f) || (x0 > 242.0f && x1 > 242.0f))
        return;
    if (x0 < -300.0f || x0 > 540.0f || x1 < -300.0f || x1 > 540.0f || y0 < -300.0f || y0 > 540.0f || y1 < -300.0f ||
        y1 > 540.0f)
        return;                          /* (huge near the eye: cv_line's walk stays short) */
    cv_line((int32_t)x0, (int32_t)y0, (int32_t)x1, (int32_t)y1, c);
}
static void sw_tunnel(float dk)           /* the rails, the stars, the rings far to near, the gate */
{
    float fog = 3.0f + sw_tone() * 8.0f, top = (float)-cv_oy;
    uint32_t i, j, a;
    for (i = 0; i < SW_STARS; i++) {     /* stars */
        float z = sws.z[i], th = (float)sws.a[i] * (1.0f / 256.0f), r = (float)sws.r[i] * 0.1f * SW_F / z;
        int32_t x = (int32_t)(sw_cx(z) + r * brk_sin_turns(th + 0.25f)), y = (int32_t)(sw_cy(z) + r * brk_sin_turns(th)),
                s = z < 2.0f ? 2 : 1;
        if ((float)y >= top - 2.0f && (float)y < top + (float)cv_h + 2.0f)
            cv_rect(x, y, s, s, sw_fade(SW_ICE, (1.0f - z / SW_ZF) * 0.8f));
    }
    for (a = 0; a < 8u; a++) {           /* rails: lengthwise, through the rings' plain circles */
        float th = (float)a * 0.125f, sx = brk_sin_turns(th + 0.25f), sy = brk_sin_turns(th), px = 0.0f, py = 0.0f;
        for (i = sw.nr; i-- > 0u;) {
            float z = swr.z[i], r = (1.15f - (swr.lit[i] > 12u ? (float)swr.n[i] * 0.025f : 0.0f)) * (1.0f - dk * 0.3f) * SW_F / z,
                  x = sw_cx(z) + sx * r, y = sw_cy(z) + sy * r;
            if (i + 1u < sw.nr)
                sw_seg(px, py, x, y, sw_fade(SW_BLUE, 0.35f + 0.5f * (1.0f - z / SW_ZF)));
            px = x;
            py = y;
        }
    }
    for (i = sw.nr; i-- > 0u;) {         /* rings, far to near: the near over */
        float z = swr.z[i], al = (1.0f - z / fog) * (z < 0.9f ? z / 0.9f : 1.0f), lit = (float)swr.lit[i] * (1.0f / 255.0f);
        float base = (1.15f - (lit > 0.05f ? (float)swr.n[i] * 0.025f : 0.0f)) * (1.0f - dk * 0.3f), r = base * SW_F / z;
        float X = sw_cx(z), Y = sw_cy(z), px = 0.0f, py = 0.0f, fx = 0.0f, fy = 0.0f;
        uint32_t pass, passes = swr.has[i] && swr.dt[i] > 2u ? 2u : 1u;
        uint16_t col;
        if (al <= 0.02f || r > 600.0f)
            continue;
        if (!swr.has[i] || lit < 0.05f)
            col = sw_fade(SW_BLUE, al * 0.9f);
        else
            col = sw_fade(rgb_mix(C_HI, th_warn, (uint32_t)swr.dr[i] * 2u), al * (0.35f + 0.65f * lit));
        if (Y + r < top - 4.0f || Y - r > top + (float)cv_h + 4.0f)
            continue;                    /* (not in this band) */
        for (pass = 0; pass < passes; pass++) {
            float rot = pass ? (float)swr.dt[i] * 0.004f + (float)(sw.t % 4000u) * 0.00025f : 0.0f;
            uint16_t c = pass ? sw_fade(C_AMB, al * 0.7f * lit) : col;
            for (j = 0; j <= SW_PTS; j++) {
                uint32_t q = j % SW_PTS;
                float amp = swr.has[i] ? (float)swr.w[i][q] * 0.0055f : 0.0f, jit, rq, th, x, y;
                if (amp > 0.32f) amp = 0.32f;
                if (amp < -0.32f) amp = -0.32f;
                jit = swr.has[i] ? (float)((int32_t)((q * 2654435761u + i * 40503u) >> 27) - 16) * 0.0005f * (float)swr.dr[i] * lit : 0.0f;
                rq = r * (1.0f + amp + jit);
                th = (float)q * (1.0f / (float)SW_PTS) + rot;
                x = X + rq * brk_sin_turns(th + 0.25f);
                y = Y + rq * brk_sin_turns(th);
                if (j)
                    sw_seg(px, py, x, y, c);
                else {
                    fx = x;
                    fy = y;
                }
                px = x;
                py = y;
            }
            (void)fx;
            (void)fy;
        }
        if (lit > 0.05f && swr.rs[i] > 25u) {   /* RES: a white ring inside */
            float rr = r * 0.84f, qx = 0.0f, qy = 0.0f;
            uint16_t c = sw_fade(C_WHITE, al * (float)swr.rs[i] * 0.0055f * lit);
            for (j = 0; j <= 24u; j++) {
                float th = (float)(j % 24u) * (1.0f / 24.0f), x = X + rr * brk_sin_turns(th + 0.25f), y = Y + rr * brk_sin_turns(th);
                if (j)
                    sw_seg(qx, qy, x, y, c);
                qx = x;
                qy = y;
            }
        }
    }
    if (sw.pz > 0.0f) {                  /* the gate with the engine's name */
        float z = sw.pz, w = 1.5f * SW_F / z, h = 1.0f * SW_F / z, X = sw_cx(z), Y = sw_cy(z), pa = 1.0f - z / 9.0f;
        uint16_t c = sw_fade(C_HI, pa);
        int32_t x0 = (int32_t)(X - w / 2.0f), y0 = (int32_t)(Y - h / 2.0f), ww = (int32_t)w, hh = (int32_t)h,
                tw = text_w(z < 2.0f ? &FONT_B : &FONT_T, sw.pname) + 8, th = z < 2.0f ? 17 : 12;
        int32_t lw = z < 1.5f ? 3 : z < 3.0f ? 2 : 1;
        cv_rect(x0, y0, ww, lw, c);
        cv_rect(x0, y0 + hh - lw, ww, lw, c);
        cv_rect(x0, y0, lw, hh, c);
        cv_rect(x0 + ww - lw, y0, lw, hh, c);
        cv_rect((int32_t)X - tw / 2, y0 - th, tw, th, c);
        cv_text((int32_t)X - tw / 2 + 4, y0 - th + 1, z < 2.0f ? &FONT_B : &FONT_T, sw.pname, C_BLACK);
    }
}
static void sw_post(float dk)             /* the band's pixels: the header's fade, the duck's orange edges, the flash */
{
    uint32_t y, x;
    int32_t top = -cv_oy;
    for (y = 0; y < cv_h; y++) {
        uint32_t line = (uint32_t)top + y;
        uint16_t *q = &cv_px[y * cv_w];
        if (line < 40u)                  /* under the header: darker toward the top */
            for (x = 0; x < 240u; x++) {
                uint32_t c = swap16(q[x]);
                q[x] = swap16(line < 26u ? c >> 2 & 0x39E7u : c >> 1 & 0x7BEFu);
            }
        if (dk > 0.08f && line < 190u) { /* the duck: the walls flush orange at the edges */
            uint16_t c = rgb_mix(th_warn, C_BLACK, (uint32_t)(256.0f - dk * 200.0f));
            uint32_t e = (uint32_t)(dk * 7.0f) + 1u;
            for (x = 0; x < e; x++)
                q[x] = q[239u - x] = swap16(c);
            if (line < e || line + e >= 190u)
                for (x = 0; x < 240u; x++)
                    q[x] = swap16(c);
        }
        if (sw.flash > 0.0f && line < 190u)
            for (x = 0; x < 240u; x++)
                q[x] = swap16(rgb_mix(C_WHITE, swap16(q[x]), (uint32_t)(256.0f - sw.flash * 140.0f)));
    }
}
static void sw_chrome(int32_t top, uint32_t now)   /* header, tabs and foot, over the tunnel */
{
    char t[24];
    uint32_t i, s = set.bass_sec % BSEC_N;
    int32_t x;
    if (top < 40) {
        if (now < ui.msg_until) {        /* what a control did, for a moment, in the name's place */
            x = cv_text(8, 3, &FONT_B, ui.msg[0], C_WHITE);
            cv_text(x + 6, 3, &FONT_B, ui.msg[1], C_HI);
        } else
            cv_text(8, 3, &FONT_B, BASS_ENGINE_NAME[set.bass_engine % BASS_ENGINE_COUNT], C_HI);
        note_text(bsu.note, t);
        cv_text(232 - text_w(&FONT_T, t), 3, &FONT_T, t, C_WHITE);
        t[0] = 0;
        int_text(set.tempo_x10 / 10, t);
        text_cat(t, " ");
        text_cat(t, tempo_label(ext_active()));
        cv_text(232 - text_w(&FONT_XS, t), 15, &FONT_XS, t, ext_active() ? C_AMB : C_GRAY);
        x = cv_text(8, 23, &FONT_T, "EDIT", C_GRAY);
        x = cv_text(x + 4, 23, &FONT_T, ">", C_DIM);
        x = cv_text(x + 4, 23, &FONT_T, "BASS", C_GRAY);
        x = cv_text(x + 4, 23, &FONT_T, ">", C_DIM);
        cv_text(x + 4, 23, &FONT_T, BSEC_NAME[s], C_HI);
    }
    if (top + (int32_t)cv_h > 188) {     /* the sections as tabs */
        cv_rect(0, 188, 240, 17, C_BLACK);
        for (i = 0; i < BSEC_N; i++) {
            int32_t bx = 8 + (int32_t)i * 45, w = 42;
            if (i == s) {
                cv_rect(bx, 190, w, 13, C_HI);
                cv_text(bx + (w - text_w(&FONT_T, BSEC_NAME[i])) / 2, 191, &FONT_T, BSEC_NAME[i], C_BLACK);
            } else {
                cv_rect(bx, 190, w, 1, C_DIM);
                cv_rect(bx, 202, w, 1, C_DIM);
                cv_rect(bx, 190, 1, 13, C_DIM);
                cv_rect(bx + w - 1, 190, 1, 13, C_DIM);
                cv_text(bx + (w - text_w(&FONT_T, BSEC_NAME[i])) / 2, 191, &FONT_T, BSEC_NAME[i], C_GRAY);
            }
        }
    }
    if (top + (int32_t)cv_h > 205) {     /* K1-K4 */
        cv_rect(0, 205, 240, 35, C_BLACK);
        for (i = 0; i < 4u; i++) {
            int on = bass_knob_on(i);
            x = 8 + (int32_t)i * 58;
            bass_ui_value((int)i, t);
            cv_text(x, 208, &FONT_XS, bass_knob_name(i), on ? C_HI : C_DIM);
            cv_text(x, 219, text_w(&FONT_B, t) > 54 ? &FONT_T : &FONT_B, t, on ? C_WHITE : C_DIM);
        }
    }
}
static int sw_on(void) { return ui.page == PG_BASS; }
static void sw_draw(uint32_t now)         /* ~30 times a second, the whole screen (HIGHWAY's pace) */
{
    uint32_t top = ui.guide ? 44u : 0u, h;   /* (the page guide's panel stays over the top) */
    float dk;
    if (now - sw.drawn < 33u && sw.drawn)
        return;
    sw.drawn = now | 1u;
    sw_step(now);
    dk = bass_duck_now;
    for (; top < 240u; top += h) {
        h = 60u - top % 60u;
        cv_strip(h);
        cv_oy = -(int32_t)top;
        if (top < 188u)
            sw_tunnel(dk);
        sw_post(dk);
        sw_chrome((int32_t)top, now);
        cv_oy = 0;
        cv_blit(0, top);
    }
}
static void sw_off(void) { sw.on = 0u; sw.t = 0u; sw.drawn = 0u; }
