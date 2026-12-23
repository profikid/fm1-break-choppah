/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the start screen, the header, the break's waveform and the slice blocks. (Part of app.c's unity:
 * included there in order.) */

#define INTRO_STEP 55u                   /* ms between two blocks dropping in */
#define INTRO_HOLD 900u                  /* ms the finished screen stays before the slicer opens */

#define HD_TOP 8                         /* play / stop mark within the 28 px header */
#define HD_H 11

/* the mark: sixteen bars like a break's hits, two of them chopped out of line */
static const uint8_t MARK_H[16] = {30, 12, 26, 10, 34, 14, 11, 20, 12, 22, 28, 24, 34, 10, 13, 22};
static void mark(int32_t y0, uint32_t shown, const uint8_t (*px)[BLK_W])
{
    uint32_t k, c;
    for (k = 0; k < 16u && k < shown; k++) {
        int32_t x = 8 + (int32_t)k * 14, lift = (k == 5u || k == 11u) ? -10 : 0;
        uint16_t col = (k == 5u || k == 11u) ? C_WHITE : C_BLOCK_HI;
        if (px) {                        /* the loaded break: each slice's own shape */
            for (c = 0; c < 12u; c++) {
                int32_t h = px[k][c * BLK_W / 12u] * 2 + 1;
                cv_rect(x + (int32_t)c, y0 + lift + 20 - h / 2, 1, h, col);
            }
        } else                           /* the splash, before any break is in: the drawn mark */
            cv_rect(x, y0 + lift + 20 - MARK_H[k] / 2, 12, MARK_H[k], col);
    }
}

/* the platform's own screens' faces (APP_SYS_TEXT, device/sys_text.c): the body FONT_XS, a heading FONT_B, the big
 * one FONT_B doubled (the device's: the simulator draws none of them) */
#ifndef PLAT_HOST
static int32_t app_sys_h(int face)
{
    return face == SYS_BIG ? 2 * (int32_t)FONT_B.h : face == SYS_B ? FONT_B.h : FONT_XS.h;
}
static int32_t app_sys_w(int face, const char *s)
{
    return face == SYS_BIG ? text2_w(&FONT_B, s) : text_w(face == SYS_B ? &FONT_B : &FONT_XS, s);
}
static void app_sys_text(int32_t x, int32_t y, int face, const char *s, uint16_t c)
{
    if (face == SYS_BIG)
        cv_text2(x, y, &FONT_B, s, c);
    else
        cv_text(x, y, face == SYS_B ? &FONT_B : &FONT_XS, s, c);
}
#endif

static void title(int32_t y)             /* the name and the tagline, centred, into the current strip */
{
    cv_text2((240 - text2_w(&FONT_B, APP_NAME)) / 2, y, &FONT_B, APP_NAME, C_WHITE);
    cv_text((240 - text_w(&FONT_XS, "AMEN CHOPPER  FOR THE FM-1")) / 2, y + 36, &FONT_XS,
            "AMEN CHOPPER  FOR THE FM-1", C_HI);
}

/* releases keep the compact V1.7 label; beta versions carry their full build label */
static void version_text(char *t)
{
    uint32_t i;
    int prerelease = 0;
    t[0] = 0;
    for (i = 0; CH_VERSION[i]; i++)
        if (CH_VERSION[i] == '-')
            prerelease = 1;
    if (!prerelease && CH_VERSION[0] >= '0' && CH_VERSION[0] <= '9')
        text_cat(t, "V");
    text_cat(t, CH_VERSION);
}

/* fm1-base's first screen at power-on, while the breaks are decoded (APP_SPLASH): the mark and the name */
void app_splash(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    cv_begin(240, 60, C_BLACK);
    mark(10, 16u, 0);
    cv_blit(0, 50);
    cv_begin(240, 56, C_BLACK);
    title(0);
    cv_blit(0, 118);
    {
        char t[40];
        version_text(t);
        cv_begin(240, 20, C_BLACK);
        cv_text((240 - text_w(&FONT_T, t)) / 2, 2, &FONT_T, t, C_GRAY);
        cv_blit(0, 210);
    }
}

static void intro_draw(uint32_t now)
{
    uint32_t shown = (now - ui.intro_t0) / INTRO_STEP + 1u;
    char t[40];
    if (shown > 16u)
        shown = 16u;
    if (shown != ui.intro_drawn) {       /* the loaded break drops in, slice by slice */
        ui.intro_drawn = (uint8_t)shown;
        cv_begin(240, 60, C_BLACK);
        mark(10, shown, blk_n ? (const uint8_t (*)[BLK_W])blk_px : 0);
        cv_blit(0, 50);
    }
    if (ui.redraw & RG_HEAD) {
        const brk_break_t *b = brk_get_break_ctx(ch_engine);
        cv_begin(240, 20, C_BLACK);      /* the version, at the top */
        version_text(t);
        cv_text((240 - text_w(&FONT_T, t)) / 2, 2, &FONT_T, t, C_GRAY);
        cv_blit(0, 16);
        cv_begin(240, 56, C_BLACK);
        title(0);
        cv_blit(0, 118);
        cv_begin(240, 60, C_BLACK);
        t[0] = 0;
        text_cat(t, b ? b->name : "");
        cv_text((240 - text_w(&FONT_XS, t)) / 2, 0, &FONT_XS, t, C_GRAY);
        cv_rect(72, 18, 96, 1, C_BLOCK_HI);
        cv_text((240 - text_w(&FONT_T, "SEL + ENV: PAGE GUIDE")) / 2, 24, &FONT_T, "SEL + ENV: PAGE GUIDE", C_HI);
        cv_text((240 - text_w(&FONT_T, "PRESS PLAY")) / 2, 43, &FONT_T, "PRESS PLAY", C_AMB);
        cv_blit(0, 180);
        ui.redraw = 0u;
    }
}

/* TAP TEMPO (ENV): the whole screen between the tab bar and the pads. The tempo on an LED display (seven-segment
 * digits drawn as bevelled bars, the unlit ones a ghost), a metronome swinging in time (its bob lit on each beat,
 * white on the bar's first), a ripple from its pivot on each tap. The display redraws when the tempo or the taps
 * change; the metronome about 25 times a second */
#define TP_OFF RGB(44, 30, 10)            /* an unlit segment */
static void tp_seg(int32_t x, int32_t y, int32_t len, int horiz, uint16_t c)   /* a bevelled bar, 6 thick */
{
    int32_t i;
    for (i = 0; i < 6; i++) {
        int32_t in = i < 3 ? 2 - i : i - 3;       /* 2 1 0 0 1 2: the bevel */
        if (horiz)
            cv_rect(x + in, y + i, len - 2 * in, 1, c);
        else
            cv_rect(x + i, y + in, 1, len - 2 * in, c);
    }
}
static void tp_digit(int32_t x, int32_t y, int d, uint16_t on)   /* 30 wide, 50 tall; d < 0: all unlit */
{
    static const uint8_t SEG[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};   /* gfedcba */
    uint32_t m = d >= 0 && d <= 9 ? SEG[d] : 0u;
    tp_seg(x + 3, y, 24, 1, m & 1u ? on : TP_OFF);                /* a */
    tp_seg(x + 24, y + 3, 21, 0, m & 2u ? on : TP_OFF);           /* b */
    tp_seg(x + 24, y + 26, 21, 0, m & 4u ? on : TP_OFF);          /* c */
    tp_seg(x + 3, y + 44, 24, 1, m & 8u ? on : TP_OFF);           /* d */
    tp_seg(x, y + 26, 21, 0, m & 16u ? on : TP_OFF);              /* e */
    tp_seg(x, y + 3, 21, 0, m & 32u ? on : TP_OFF);               /* f */
    tp_seg(x + 3, y + 22, 24, 1, m & 64u ? on : TP_OFF);          /* g */
}
static void tp_circle(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    uint32_t i, n = (uint32_t)r * 6u + 24u;
    for (i = 0; i < n; i++) {
        float t = (float)i / (float)n;
        cv_rect(cx + (int32_t)((float)r * brk_sin_turns(t + 0.25f)), cy + (int32_t)((float)r * brk_sin_turns(t)), 2, 2, c);
    }
}
static void draw_tap(const brk_status_t *st, uint32_t now, int full)
{
    static uint32_t a_sig = 0xFFFFFFFFu;
    int ext = ext_active(), flash = ui.tap_last && now - ui.tap_last < 110u;
    uint32_t v = set.tempo_x10, sig = v | (uint32_t)flash << 16 | (uint32_t)ext << 17 | (ui.ntaps < 15u ? ui.ntaps : 15u) << 18 |
                                      (uint32_t)(set.click != 0u) << 22;
    uint32_t band;
    float beats, sw, fr;
    int32_t beat, px, py, bx, by, i;
    if (st->playing && st->bar16 >= 0)   /* where in the bar: the engine's, or (stopped) the clock's at the tempo */
        beats = ((float)st->bar16 + st->phase) * 0.25f;
    else
        beats = (float)(now % 600000u) * (float)v * (1.0f / 600000.0f);
    beat = (int32_t)beats;
    fr = beats - (float)beat;
    sw = 0.42f * brk_sin_turns(beats * 0.5f + 0.25f);   /* the swing: at an end on each beat (radians) */
    px = 120;
    py = 186;
    bx = px + (int32_t)(68.0f * brk_sin_turns(sw * 0.159155f));
    by = py - (int32_t)(68.0f * brk_sin_turns(sw * 0.159155f + 0.25f));
    for (band = full || sig != a_sig ? 0u : 1u; band < 3u; band++) {
        int32_t top = 44 + (int32_t)band * 60, h = band < 2u ? 60 : 28;
        cv_begin(240, (uint32_t)h, C_BLACK);
        cv_oy = -top;                    /* (screen rows: the canvas shows top..top + h - 1) */
        if (band == 0u) {                /* the display: TAP TEMPO, the taps, the tempo, BPM */
            uint16_t on = flash ? C_WHITE : ext ? C_GRAY : C_HI;
            int32_t x = 14;
            tp_digit(x, 50, v >= 1000u ? (int)(v / 1000u) : -1, on);
            tp_digit(x + 38, 50, v >= 100u ? (int)(v / 100u % 10u) : -1, on);
            tp_digit(x + 76, 50, (int)(v / 10u % 10u), on);
            cv_rect(x + 112, 94, 6, 6, on);                     /* the point */
            tp_digit(x + 124, 50, (int)(v % 10u), on);
            for (i = 0; i < 8; i++)      /* this run's taps, two rows of four */
                cv_rect(186 + (i & 3) * 11, 54 + (i >> 2) * 10, 8, 7, (uint32_t)i < ui.ntaps ? C_HI : C_LINE);
            cv_text(186, 84, &FONT_XS, ext ? "EXT" : "BPM", ext ? C_AMB : C_GRAY);
        }
        if (band >= 1u) {                /* the metronome */
            for (i = 106; i < 190; i++) { /* its body: a tall triangle, the apex up */
                int32_t w = (i - 106) * 52 / 84;
                cv_rect(px - w, i, 2 * w + 1, 1, RGB(30, 26, 20));
                cv_rect(px - w - 1, i, 2, 1, C_LINE);
                cv_rect(px + w, i, 2, 1, C_LINE);
            }
            for (i = 0; i < 5; i++)      /* its scale, down the middle */
                cv_rect(px - 6 + (i & 1) * 2, 126 + i * 10, 13 - (i & 1) * 4, 2, C_LINE);
            if (ui.tap_last && now - ui.tap_last < 320u) {   /* a tap: a ripple from the pivot */
                uint32_t age = now - ui.tap_last;
                tp_circle(px, py, 12 + (int32_t)age / 5, age < 160u ? C_HI : C_AMB);
            }
            for (i = 0; i <= 40; i++)    /* the arm */
                cv_rect(px + (bx - px) * i / 40 - 1, py + (by - py) * i / 40 - 1, 3, 3, C_GRAY);
            {
                uint16_t bob = fr < 0.18f ? ((beat & 3) == 0 && st->playing ? C_WHITE : C_HI) : RGB(150, 100, 30);
                int32_t r;
                for (r = -9; r <= 9; r++) {   /* the bob: a disc */
                    int32_t w = 0;
                    while ((w + 1) * (w + 1) + r * r <= 81)
                        w++;
                    cv_rect(bx - w, by + r, 2 * w + 1, 1, bob);
                }
            }
            cv_rect(px - 14, py, 29, 4, C_LINE);                /* the pivot */
            cv_rect(px - 3, py - 3, 7, 7, C_GRAY);
            {                            /* the click's level (K4): a bar, OFF at 0 */
                char cl[8];
                cl[0] = 0;
                if (set.click) {
                    int_text(set.click, cl);
                    text_cat(cl, "%");
                } else
                    text_cat(cl, "OFF");
                cv_text(8, 120, &FONT_XS, "CLICK", set.click ? C_HI : C_DIM);
                cv_text(8, 134, &FONT_XS, cl, set.click ? C_WHITE : C_DIM);
                cv_rect(48, 140, 30, 3, C_BLOCK);
                cv_rect(48, 140, (int32_t)set.click * 30 / 100, 3, C_HI);
            }
            cv_text(8, 162, &FONT_XS, ext ? "EXT CLOCK" : "TAP: ENV", C_DIM);
            cv_text(8, 176, &FONT_XS, ext ? "" : "OR ANY KEY", C_DIM);
            if (st->playing && !ext) {   /* the beat at the right: 1 (white) .. 4 */
                char t[2] = {(char)('1' + (beat & 3)), 0};
                cv_text(200, 140, &FONT_XS, "BEAT", C_GRAY);
                cv_text2(206, 156, &FONT_XS, t, (beat & 3) == 0 ? C_WHITE : C_HI);
            }
        }
        cv_oy = 0;
        cv_blit(0, (uint32_t)top);
    }
    a_sig = sig;
}

/* RESET ALL: a CHOPPAH-style signal strip is progressively cut to silence.
 * Brand palette, compact typography and the same strip-rendered canvas as the rest of the UI. */
static const uint8_t LB_LEVEL[16] = {18, 31, 24, 42, 28, 16, 36, 22, 40, 25, 34, 18, 44, 27, 20, 38};
#define LB_SWEEP_MS 70u
BRK_COLD static void draw_lobotomy(uint32_t elapsed)
{
    uint32_t band;
    uint32_t cut = elapsed / LB_SWEEP_MS;
    if (cut > 16u)
        cut = 16u;
    for (band = 0; band < 4u; band++) {
        int32_t top = (int32_t)band * 60, x, i;
        cv_begin(240, 60, C_BLACK);
        cv_oy = -top;

        cv_text((240 - text_w(&FONT_T, "CHOPPAH  /  GLOBAL RESET")) / 2, 28, &FONT_T,
                "CHOPPAH  /  GLOBAL RESET", C_AMB);
        cv_rect(24, 43, 192, 1, C_LINE);

        /* Sixteen break-like bars: the amber cut head advances left to right,
         * leaving each slice reduced to a quiet remnant behind it. */
        cv_rect(18, 122, 204, 1, C_DIM);
        for (i = 0; i < 16; i++) {
            int32_t bx = 20 + i * 13, h = (int32_t)LB_LEVEL[i];
            uint16_t col;
            if ((uint32_t)i < cut) {
                h = 3;
                col = C_DIM;
            } else if ((uint32_t)i == cut && cut < 16u) {
                h = 46;
                col = C_WHITE;
            } else {
                col = C_BLOCK_HI;
            }
            cv_rect(bx, 122 - h, 8, h, col);
            if ((uint32_t)i == cut && cut < 16u) {
                cv_rect(bx - 2, 70, 1, 64, C_AMB);
                cv_rect(bx + 9, 70, 1, 64, C_AMB);
            }
        }

        /* A restrained progress rail replaces the old medical illustration. */
        cv_rect(24, 151, 192, 2, C_LINE);
        cv_rect(24, 151, (int32_t)(192u * cut / 16u), 2, C_HI);
        cv_text(24, 164, &FONT_T, cut < 16u ? "SIGNAL CUT" : "SIGNAL: SILENT",
                cut < 16u ? C_AMB : C_GRAY);

        cv_text2((240 - text2_w(&FONT_B, "LOBOTOMIZED")) / 2, 190, &FONT_B,
                 "LOBOTOMIZED", C_HI);
        cv_text((240 - text_w(&FONT_XS, "ALL SETTINGS CLEARED")) / 2, 224, &FONT_XS,
                "ALL SETTINGS CLEARED", C_GRAY);
        cv_oy = 0;
        cv_blit(0, (uint32_t)top);
    }
}

/* the start screen's lights: a comet runs through the buttons as the break drops in (OCT- and OCT+, the top row left
 * to right, the bottom row back), a tail of mid-lit buttons behind it and the ones it passed glowing; then all flash
 * as the mark completes, and PLAY blinks green with PRESS PLAY. Returns 0 once the start screen is over */
/* the buttons' comet's way round: OCT- and OCT+, the top row left to right, the bottom row back (the demo's too) */
static const uint8_t PATH[NB] = {B_OCTDN, B_OCTUP, B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO,
                                 B_REC, B_PLAY, B_SEQ, B_ARP, B_SAVE, B_HOME};
static int intro_leds(uint32_t now)
{
    uint32_t t = now - ui.intro_t0, run = 16u * INTRO_STEP, b = 0u, mid = 0u, dim = 0u, i;
    if (!ui.intro)
        return 0;
    if (t < run) {                       /* the comet */
        uint32_t head = t * (NB + 2u) / run;   /* (+2: its tail runs out too) */
        for (i = 0; i < NB; i++)
            if (i == head)
                b |= 1u << PATH[i];
            else if (i + 2u >= head && i < head)
                mid |= 1u << PATH[i];
            else if (i < head)
                dim |= 1u << PATH[i];
    } else if (t < run + 160u)           /* the mark complete: all flash */
        b = ((1u << NB) - 1u) | LED_PLAY_GREEN;
    else {                               /* PRESS PLAY: PLAY blinks green, the rest glow */
        dim = ((1u << NB) - 1u) & ~(1u << B_PLAY);
        if ((t - run - 160u) % 500u < 250u)
            b = LED_PLAY_GREEN;
    }
    plat_lights(b, 0u, dim, 0u, 1);
    plat_lights_mid(mid, 0u);
    return 1;
}

static void intro_end(void)
{
    ui.intro = 0u;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.redraw = RG_ALL;
}

/* The header (28 rows, a line under it). Left: play, break, pattern and REC. Right: the tempo and its BPM/EXT
 * label, aligned to the screen edge. No battery or output meter is drawn. */
#define HD_TEMPO_R 232                   /* BPM/EXT and tempo share a right edge, 8 px screen inset */

/* name into t (the break's on-screen name), cut to its first word (word) and to at most w pixels of FONT_B */
static void head_name(char *t, uint32_t brk, int word, int32_t w)
{
    uint32_t k = 0u;
    t[0] = 0;
    text_cat(t, break_name(brk));
    if (word)
        while (t[k] && t[k] != ' ')
            k++;
    else
        k = 12u;
    t[k] = 0;
    while (k > 1u && text_w(&FONT_B, t) > w)
        t[--k] = 0;
}

/* the header: the break, pattern and REC at left; the current tempo at top right */
BRK_COLD static void draw_head(const brk_status_t *st, const brk_break_t *b, uint32_t now)
{
    char tempo[24];
    if (ui.page == PG_SEQ && ed_superzoom())
        return;                          /* SUPERZOOM's main view owns the header and tab rows too */
    cv_begin(240, 28, C_BLACK);
    if (set.play_rsv[0]) {               /* compact live telemetry; sampled by the UI, never by the audio callback */
        uint32_t cpu = plat_cpu_pct(), xruns = plat_xruns(), shed = brk_fx_shed_ctx(ch_fx);
        char load[32] = "AUD ", faults[40] = "XR ", v[16], bpm[16];
        int_text((int32_t)cpu, v); text_cat(load, v); text_cat(load, "%  PK ");
        int_text((int32_t)sys_cpu_peak, v); text_cat(load, v); text_cat(load, "%");
        int_text((int32_t)xruns, v); text_cat(faults, v); text_cat(faults, "  FX OVL ");
        int_text((int32_t)shed, v); text_cat(faults, v);
        cv_text(8, 1, &FONT_XS, load, cpu >= 85u ? C_HI : C_WHITE);
        cv_text(8, 14, &FONT_XS, faults, (xruns || shed) ? C_HI : C_GRAY);
        tenths_text(set.tempo_x10, bpm); text_cat(bpm, " BPM");
        cv_text(232 - text_w(&FONT_T, bpm), 8, &FONT_T, bpm, C_HI);
    } else if (now < ui.msg_until) {
        int32_t x = cv_text(8, 6, &FONT_B, ui.msg[0], C_WHITE);
        cv_text(x + 8, 6, &FONT_B, ui.msg[1], C_HI);
#if CH_ARP_KEYS
    } else if (ui.page == PG_ARP) {      /* ARP: the shown key */
        kb_head();
#endif
    } else {
        int32_t tx, lx, x, room, tail, wl, k;
        char pat[8], a[16], c[16];
        uint32_t bb = split_b_of(set.brk);
        int lab = 1, ext = ext_active();
        /* Keep the tempo flush right; its label changes to EXT when an outside clock owns it. */
        tenths_text(set.tempo_x10, tempo);
        tx = HD_TEMPO_R - text_w(&FONT_B, tempo);
        cv_text(tx, 6, &FONT_B, tempo, C_HI);
        wl = 3 + text_w(&FONT_T, ext ? "EXT" : "BPM");
        /* the left: a play triangle, or a stop square */
        if (st->playing) {
            int32_t r;
            for (r = 0; r < 6; r++)
                cv_rect(8 + r, HD_TOP + r, 1, HD_H - 2 * r, C_HI);
        } else
            cv_rect(8, HD_TOP + 1, 9, 9, C_DIM);
        /* Break, pattern and REC take the space left by the right-aligned tempo. */
        pat[0] = 0;
        if (set.play_mode == PM_PLAY)    /* (SEL + PLAY: no pattern plays) */
            text_cat(pat, "PLAY");
        else {
            pat[0] = 'P';
            int_text((int32_t)set.pattern + 1, pat + 1);
            if (pat_next >= 0 || rp.join)
                text_cat(pat, ">");
        }
        tail = 6 + text_w(&FONT_T, pat) + (ui.rec ? 4 + text_w(&FONT_T, "REC") : 0);
        room = tx - 8 - 22 - tail;
        c[0] = 0;
        for (k = 0; k < 4; k++) {        /* whole names first; the BPM label gives way before a name is cut */
            int32_t w;
            head_name(a, set.brk, k >= 2, 999);
            w = text_w(&FONT_B, a);
            if (set.split) {
                head_name(c, bb, k >= 2, 999);
                w += text_w(&FONT_B, " + ") + text_w(&FONT_B, c);
            }
            lab = !(k & 1) || ext;
            if (w <= room - (lab ? wl : 0))
                break;
        }
        if (k == 4) {
            int32_t r = room - (ext ? wl : 0), plus = text_w(&FONT_B, " + ");
            lab = ext;
            if (set.split) {
                int32_t half = (r - plus) / 2, wa = text_w(&FONT_B, a), wc = text_w(&FONT_B, c);
                head_name(a, set.brk, 1, wa <= half ? wa : wc <= half ? r - plus - wc : half);
                head_name(c, bb, 1, r - plus - text_w(&FONT_B, a));
            } else
                head_name(a, set.brk, 1, r);
        }
        if (lab) {
            lx = tx - wl;
            cv_text(lx, 9, &FONT_T, ext ? "EXT" : "BPM", ext ? C_AMB : C_GRAY);
        }
        x = 22;
        if (!b)
            x = cv_text(x, 6, &FONT_B, "NO BREAK", C_WHITE);
        else {
            x = cv_text(x, 6, &FONT_B, a, brk_next >= 0 ? C_AMB : C_WHITE);
            if (set.split) {
                x = cv_text(x, 6, &FONT_B, " + ", C_GRAY);
                x = cv_text(x, 6, &FONT_B, c, brk_next >= 0 || !b->split ? C_AMB : C_WHITE);
            }
        }
        x = cv_text(x + 6, 9, &FONT_T, pat, set.play_mode == PM_PLAY ? C_HI : pat_next >= 0 || rp.join ? C_AMB : C_GRAY);
        if (ui.rec)
            cv_text(x + 4, 9, &FONT_T, "REC", C_AMB);
    }
    if (lk.peer == 2u)
        cv_text(1, 1, &FONT_T, link_role() == LR_LEAD ? "L" : "F", C_HI);
    cv_rect(0, 27, 240, 1, C_LINE);
    cv_blit(0, 0);
}

/* the whole break: its waveform, the slice markers, the slice sounding lit, the playhead (44 rows, under the tab
 * bar) */
static void draw_wave(const brk_status_t *st, const brk_break_t *b, uint32_t orange)
{
    uint32_t i;
    cv_begin(240, 44, C_BLACK);
    if (b && b->len) {
        int32_t lit_a = -1, lit_z = -1;
        if (st->slice >= 0) {
            lit_a = (int32_t)(b->slice[st->slice] * 240u / b->len);
            lit_z = (int32_t)(b->slice[st->slice + 1] * 240u / b->len);
            cv_rect(lit_a, 1, lit_z - lit_a, 42, C_BLOCK);
            if (set.gate && set.gate < 100u && st->key < 0)   /* gated: only the part that sounds lit */
                lit_z = lit_a + ((lit_z - lit_a) * (int32_t)set.gate + 99) / 100;
        }
        int32_t sx = b->split ? (int32_t)(b->slice[b->split] * 240u / b->len) : 240, la = -1, lz = -1;
        if (st->layer >= 0 && b->split) {   /* the layer's slice lit too (PRD S-032) */
            la = (int32_t)(b->slice[st->layer] * 240u / b->len);
            lz = (int32_t)(b->slice[st->layer + 1] * 240u / b->len);
            cv_rect(la, 1, lz - la, 42, C_BLOCK);
        }
        for (i = 0; i < 240u; i++) {
            int32_t x = (int32_t)i;
            int dim = !((x >= lit_a && x < lit_z) || (x >= la && x < lz));   /* what sounds lit, either half */
            wave_draw_col_tint(x, 22, 18, wave_px[i], wave_lo[i], wave_mid[i], wave_hi[i], 24u,
                               dim ? WV_GRAY : WV_LIT, dim ? 0u : orange);
        }
        for (i = 1; i < b->nslices; i++)
            cv_rect((int32_t)(b->slice[i] * 240u / b->len), 0, 1, 5, C_GRAY);
        if (b->split) {                  /* the split: where B begins, A and B named (the half asked for amber) */
            int ask = brk_get_half_ctx(ch_engine);
            cv_rect(sx, 0, 1, 44, C_AMB);
            cv_text(2, 32, &FONT_XS, "A", ask != 1 ? C_AMB : C_GRAY);
            cv_text(sx + 3, 32, &FONT_XS, "B", ask != 0 ? C_AMB : C_GRAY);
        }
        if (st->slice >= 0)
            cv_rect((int32_t)((uint32_t)st->pos * 240u / b->len), 0, 1, 44, C_WHITE);
        if (st->layer >= 0 && st->layer_pos >= 0.0f)
            cv_rect((int32_t)((uint32_t)st->layer_pos * 240u / b->len), 0, 1, 44, C_WHITE);
    }
    cv_blit(0, 44);
}

/* the slices' blocks, two rows of eight from row y of the strip, rh rows each: each its roles (K S H P) on top, its
 * slice's waveform in the middle (the top waveform's own look: grey, the one sounding dark on its lit block), its
 * number and its tags below; the one sounding a little bigger, a key held outlined (a split: split_halves) */
#define BLK_EASE(v) ((uint32_t)(v) * (48u - (v)) / 24u)   /* (1 - (1 - v)^2: a quiet hat still shows) */
static void blk_rows(const brk_status_t *st, uint32_t keys, int32_t y, int32_t rh)
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    uint32_t row, k, c, pass;
    int32_t yy, bh = rh, nb = bh - 13, cy = 11 + (nb - 11) / 2 + 1, half = (nb - 11) / 2 - 1;
    char t[24];
    for (row = 0; row < 2u; row++)
        for (pass = 0; pass < 2u; pass++)   /* the blocks, then the one sounding on top of them */
        for (k = row * 8u; k < row * 8u + 8u; k++) {
            int32_t x = 1 + (int32_t)(k % 8u) * 30, held = (keys >> WK[k]) & 1u, bx, bw;
            int on = st->slice == (int32_t)k || st->layer == (int32_t)k, have = k < blk_n;
            uint16_t ground = on ? C_BLOCK_HI : C_BLOCK;
            yy = y + (int32_t)row * rh;
            if ((uint32_t)on != pass)
                continue;
            bx = on ? x - 1 : x;         /* sounding: a pixel over each side, the row's full height */
            bw = on ? 30 : 28;
            cv_rect(bx, yy, bw, on ? bh : bh - 2, held ? C_WHITE : ground);
            if (held)
                cv_rect(bx + 2, yy + 2, bw - 4, (on ? bh : bh - 2) - 4, ground);
            if (have) {
                uint32_t r, nr = 0u, cols = (uint32_t)bw - 6u;
                for (c = 0; c < cols; c++) {  /* (eased up, 1 - (1 - v)^2: a quiet hat still shows next to a kick) */
                    uint32_t wi = blk_wave_x(b, k, c * BLK_W / cols);
                    wave_draw_col(bx + 3 + (int32_t)c, yy + cy, half + on, BLK_EASE(wave_px[wi]), BLK_EASE(wave_lo[wi]),
                                  BLK_EASE(wave_mid[wi]), BLK_EASE(wave_hi[wi]), 24u,
                                  on ? WV_INK : WV_GRAY);
                }
                for (r = 0; r < N_ROLES; r++)   /* the Slice Map: what the slice was heard as, K S H P */
                    if (roles_now[k] >> r & 1u) {
                        t[0] = "KSHP"[r];
                        t[1] = 0;
                        cv_text(x + 3 + (int32_t)nr++ * 6, yy, &FONT_T, t, on ? C_BLACK
                                : r == ROLE_KICK ? C_WHITE : r == ROLE_SNARE ? C_AMB : C_GRAY);
                    }
            }
            int_text((int32_t)k + 1, t);
            cv_text(x + 3, yy + nb, &FONT_T, t, on ? C_BLACK : have ? C_DIM : C_LINE);   /* (a quiet label) */
            if (have && key_custom((int)k))  /* a loop of its own: a dot */
                cv_rect(x + 22, yy + nb + 4, 3, 3, on ? C_BLACK : C_HI);
            if (have && (set.slx[k].type || set.slx[k].level < 100u))   /* an effect of its own: its tag */
                cv_text(x + 13, yy + nb, &FONT_T, set.slx[k].type ? SLX_TAG[set.slx[k].type] : "LV",
                        on ? C_BLACK : C_HI);
        }
}

/* a split on PERFORM / GENERATOR (home_full): no waveform on top; the parts' row, then each half one waveform as big as
 * the screen allows (y0: its top in the strip, h its rows), in the top waveform's look on black: each column read
 * between the cache's columns (smooth, not stepped), the slices ticked, each its roles (K S H P), the slice sounding
 * lit on its ground, a key held framed, the playhead; on its left a small label, "A AMEN", lit while that half is
 * latched (the other half a quiet silhouette) */
static uint32_t sh_lerp(const uint8_t *v, uint32_t i, uint32_t f)   /* the cache between columns i and i + 1 */
{
    uint32_t j = i < 239u ? i + 1u : 239u;
    return ((uint32_t)v[i] * (256u - f) + (uint32_t)v[j] * f + 128u) >> 8;
}
static void split_half(const brk_status_t *st, uint32_t keys, uint32_t row, int32_t y0, int32_t h)
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    uint32_t k0 = row ? b->split : 0u, k1 = row ? b->nslices : b->split, a0, span, k, r, nr;
    int lat = st->half == (int32_t)row, dim = st->half >= 0 && !lat;
    int32_t x0, x1, xc, cy = y0 + h / 2, sc = h / 2 - 3;
    char t[24];
    if (k1 > k0 + 8u)
        k1 = k0 + 8u;
    if (k0 >= k1)
        return;
    a0 = b->slice[k0];
    span = (k1 < b->nslices ? b->slice[k1] : b->len) - a0;
    for (k = k0; k < k1 && span; k++) {
        uint32_t z = k + 1u < b->nslices ? b->slice[k + 1u] : b->len, key = row * 8u + (k - k0);
        int on = st->slice == (int32_t)key || st->layer == (int32_t)key;
        x0 = (int32_t)((b->slice[k] - a0) * 240u / span);
        x1 = (int32_t)((z - a0) * 240u / span);
        if (on)                          /* sounding: its ground lit, as the top waveform's */
            cv_rect(x0, y0, x1 - x0, h, C_BLOCK);
        if (k > k0) {                    /* the slice's start: ticks, top and bottom */
            cv_rect(x0, y0, 1, 5, C_GRAY);
            cv_rect(x0, y0 + h - 5, 1, 5, C_GRAY);
        }
        for (xc = x0; xc < x1; xc++) {
            uint32_t p = (b->slice[k] + (uint32_t)(xc - x0) * (z - b->slice[k]) / (uint32_t)(x1 - x0)) * 240u,
                     wi = p / b->len, f = (p % b->len) * 256u / b->len;
            if (wi > 239u)
                wi = 239u;
            if (dim)                     /* the half not latched: a quiet silhouette, what sounds in it still lit */
                wave_draw_col(xc, cy, sc, sh_lerp(wave_px, wi, f), 0u, 0u, 0u, 24u, on ? WV_LIT : WV_GRAY);
            else
                wave_draw_col(xc, cy, sc, sh_lerp(wave_px, wi, f), sh_lerp(wave_lo, wi, f), sh_lerp(wave_mid, wi, f),
                              sh_lerp(wave_hi, wi, f), 24u, on ? WV_LIT : WV_GRAY);
        }
        if ((keys >> WK[key]) & 1u)      /* a key held: its slice framed */
            cv_frame(x0, y0, x1 - x0 + 1, h, C_WHITE);
        for (r = 0, nr = 0; r < N_ROLES; r++)   /* the Slice Map: K S H P */
            if (roles_now[key] >> r & 1u) {
                t[0] = "KSHP"[r];
                t[1] = 0;
                cv_text(x0 + 3 + (int32_t)nr++ * 7, y0 + 1, &FONT_T, t, on ? C_HI : dim ? C_LINE
                        : r == ROLE_KICK ? C_WHITE : r == ROLE_SNARE ? C_AMB : C_GRAY);
            }
    }
    if (st->playing && st->pos >= (float)a0 && st->pos < (float)(a0 + span))   /* the playhead */
        cv_rect((int32_t)((st->pos - (float)a0) * 240.0f / (float)span), y0, 1, h, C_WHITE);
    t[0] = row ? 'B' : 'A';              /* its label, small, on the left */
    t[1] = ' ';
    t[2] = 0;
    text_cat(t, break_name(row ? split_b_of(set.brk) : set.brk));
    cv_rect(0, y0 + h - 12, text_w(&FONT_T, t) + 6, 12, lat ? C_HI : C_BLACK);
    cv_text(3, y0 + h - 13, &FONT_T, t, lat ? C_BLACK : dim ? C_DIM : C_HI);
}

/* ------------------------------------------------- HOME's parts (88..191) --- */
/* HOME is the main screen: under the waveform a slim row of available parts (LOOP only for a pack break), the open
 * one lit and the active split or pack loop named amber; SPLIT's B is named too. The open part takes the rest of the
 * screen: PERFORM and GENERATOR show the 16 slice blocks. SELECT walks parts and items (SPLIT's MAIN and B); HOME
 * opens the next part; ALGORITHM changes the break. */
#define HS_N 4u                          /* HOME's maximum parts */
static const uint8_t HS_PG[HS_N] = {PG_HOME, PG_SPLIT, PG_GEN, PG_LOOP};
static const char *const HS_NAME[HS_N] = {"PERFORM", "SPLIT", "GENERATOR", "LOOP"};
static const char *const HS_SHORT[HS_N] = {"PERFORM", "SPLIT", "GEN", "LOOP"};
static uint32_t home_part_count(void) { return home_loop_available() ? HS_N : HS_N - 1u; }
static uint32_t home_sec(void)
{
    uint32_t s, n = home_part_count();
    for (s = 0; s < n && HS_PG[s] != ui.page; s++)
        ;
    return s < n ? s : 0u;
}
#define HM_BODY 15                       /* the part's own rows start under the parts' row */
static void home_chips(int32_t y)        /* the parts' row: the one open lit, a part in use its name amber */
{
    uint32_t s, n = home_part_count(), o = home_sec();
    int32_t step = 240 / (int32_t)n;
    for (s = 0; s < n; s++) {
        const char *nm = s == 1u && sp_part ? (sp_part == 2u ? "BASS" : "SPLIT B") : HS_SHORT[s];
        int32_t x = 1 + (int32_t)s * step, w = step - 2, here = s == o;
        uint32_t used = s == 1u ? set.split : s == 3u ? home_loop_available() : 0u;
        cv_rect(x, y, w, 12, here ? C_HI : C_BLOCK);
        cv_text(x + (w - text_w(&FONT_T, nm)) / 2, y, &FONT_T, nm, here ? C_BLACK : used ? C_HI : C_GRAY);
    }
}
static void draw_home(const brk_status_t *st, uint32_t keys)
{
    uint32_t o = home_sec(), k;
    int32_t oy;
    if (home_full()) {                   /* a split: the parts' row at the top (44), the two halves under it */
        for (k = 0; k < 3u; k++) {
            oy = (int32_t)k * 50;
            cv_begin(240, k == 2u ? 48u : 50u, C_BLACK);
            home_chips(-oy);
            split_half(st, keys, 0u, 14 - oy, 66);
            split_half(st, keys, 1u, 82 - oy, 66);
            cv_rect(0, 81 - oy, 240, 1, C_LINE);   /* (between the halves) */
            cv_blit(0, 44u + (uint32_t)oy);
        }
        return;
    }
    for (k = 0; k < 2u; k++) {
        oy = (int32_t)k * 52;
        cv_begin(240, 52, C_BLACK);
        if (!k)
            home_chips(0);
        if (o == 0u || o == 2u)
            blk_rows(st, keys, HM_BODY - oy, (104 - HM_BODY) / 2);
        else if (o == 1u)
            split_body(HM_BODY + 4 - oy);
        else
            loop_body(HM_BODY + 4 - oy);
        cv_blit(0, 88u + (uint32_t)oy);
    }
}
