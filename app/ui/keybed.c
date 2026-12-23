/* SPDX-License-Identifier: MPL-2.0 */
/* ARP's screen (docs/PRD_LAYER.md 3.4b, CH_ARP_KEYS): the eleven black keys as they lie under the hand. What sounds is
 * open, the shown key too: an effect as its curve (settings as modulated now), a one-shot as its decay, a loop as its
 * bars. The others are slim: a loop has a ring (its place in its window; waiting: blinking), a one-shot an arrow, an
 * effect its MIX. A running loop comes out of the foot of its key into a lane under all the keys; the shots fired stand
 * on it. Rows 28..191 in three bands; the header (kb_head) and the parts (kb_parts) are the page's own too.
 * (Part of app.c's unity: included after ui/arp.c.) */
#define KB_LPK 80u                       /* a loop's peaks, a shot's */
#define KB_SPK 24u
#define KB_MARKS 5u
#define KB_Y 31                          /* the keys' top, and their height with no lane under them */
#define KB_H 149
#define KB_SLIM 10
#define KB_COLS 240u
typedef struct {
    uint8_t lpk[BRK_LY_LOOPS][KB_LPK], spk[BRK_LY_SHOTS][KB_SPK];
    float w[NPFX];                       /* each key's width as drawn */
    struct { uint32_t t; uint8_t ph[2], li[2]; } mark[KB_MARKS];   /* shots fired: when, where in the two lanes' loops */
} kb_t;
#if CH_BASS_SUBWAY
/* the peaks live where SUBWAY keeps its rings: EDIT makes those anew when it opens, ARP reads its peaks anew */
#define KBM (*(kb_t *)(void *)&swr)
typedef char kb_fits[sizeof(kb_t) <= sizeof swr ? 1 : -1];
#else
static kb_t KBM PLAT_POOL;
#endif
static struct {
    uint32_t t;                          /* the last frame (0: ARP just opened) */
    uintptr_t src;                       /* the pack the loops and shots read are of */
    uint32_t at;                         /* the sample the reading is at */
    adpcm_state_t st;
    uint16_t shots, starts;
    uint8_t item, nmark, ms[KB_MARKS];   /* the source being read (loops, then shots); marks made; each one's shot */
    uint8_t an[NPFX], lane[BRK_LY_LOOPS];   /* on (0..255), eased; a loop's lane out */
} kbs;

static int kb_on(void) { return ui.page == PG_ARP && ui.shown == -1 && !ui.env_hold; }
static void kb_open(void)                /* ARP opens: its memory was another page's; a pack in or out may have put
                                          * something else on the shown key: its parts and knobs again */
{
    uint32_t i = (arp_kind == AK_PAD ? pfx_sel : arp_key) % NPFX, x, k = bk_kind(i, &x);
    kbs.t = 0u;
    if ((k == BKK_LOOP) != (arp_kind == AK_LOOP) || (k == BKK_SHOT) != (arp_kind == AK_SHOT) ||
        (k == BKK_OFF) != (arp_kind == AK_OFF))
        arp_show(i);
}
static uint8_t *kb_src(uint32_t i, const uint8_t **d, uint32_t *len, uint32_t *n)   /* source i: 0..3 loops, 4..19 shots */
{
    if (i < BRK_LY_LOOPS) {
        *d = lyL[i].d;
        *len = lyL[i].len;
        *n = KB_LPK;
        return KBM.lpk[i];
    }
    i -= BRK_LY_LOOPS;
    *d = lyS[i].d;
    *len = lyS[i].len;
    *n = KB_SPK;
    return KBM.spk[i];
}
/* the pack's waveforms, read a little each frame (8192 samples: an 8-bar loop is there in under a second) */
BRK_COLD static void kb_read(void)
{
    int16_t b[128];
    uint32_t left = 8192u;
    while (left && kbs.item < BRK_LY_LOOPS + BRK_LY_SHOTS) {
        const uint8_t *d;
        uint32_t len, n, k, i;
        uint8_t *p = kb_src(kbs.item, &d, &len, &n);
        if (!d || kbs.at >= len) {
            uint32_t mx = 1u;
            for (i = 0; d && i < n; i++)
                mx = p[i] > mx ? p[i] : mx;
            for (i = 0; d && i < n; i++)
                p[i] = (uint8_t)(p[i] * 255u / mx);   /* (each as tall as it can be) */
            kbs.item++;
            kbs.at = 0u;
            kbs.st = (adpcm_state_t){0, 0, 0};
            continue;
        }
        k = len - kbs.at < 128u ? len - kbs.at : 128u;
        adpcm_decode(&kbs.st, d + kbs.at / 2u, b, k);
        for (i = 0; i < k; i += 2u) {
            uint32_t v = (uint32_t)(b[i] < 0 ? -b[i] : b[i]) >> 7, q = (kbs.at + i) / (len / n + 1u);
            if (v > p[q])
                p[q] = (uint8_t)(v > 255u ? 255u : v);
        }
        kbs.at += k;
        left -= k < left ? k : left;
    }
}
static uint16_t kb_dim(uint16_t c, uint32_t t) { return rgb_mix(c, C_BLACK, t); }
static uint32_t kb_ms_bar(void) { return 2400000u / (set.tempo_x10 ? set.tempo_x10 : 1700u); }
static uint32_t kb_wbars(uint32_t li)
{
    uint32_t n = lyL[li].bars ? lyL[li].bars : 1u, w = mq.lset[li].wbars;
    return w && w < n ? w : n;
}
BRK_COLD static uint32_t kb_lpk(uint32_t li, uint32_t i, uint32_t n)   /* the loop's peak at i of n of its window, x its level */
{
    uint32_t bars = lyL[li].bars ? lyL[li].bars : 1u, q = (mq.lset[li].wstart * n + kb_wbars(li) * i) * KB_LPK / (bars * n);
    return KBM.lpk[li][q % KB_LPK] * (30u + mq.lset[li].level) / 130u;
}
BRK_COLD static int32_t kb_age(uint32_t si, uint32_t now)   /* ms since shot si was fired (-1: not seen) */
{
    uint32_t k, n = kbs.nmark < KB_MARKS ? kbs.nmark : KB_MARKS;
    for (k = 1; k <= n; k++)
        if (kbs.ms[(kbs.nmark - k) % KB_MARKS] == si)
            return (int32_t)(now - KBM.mark[(kbs.nmark - k) % KB_MARKS].t);
    return -1;
}
BRK_COLD static uint32_t kb_shot_at(uint32_t si, uint32_t now)   /* how far a sounding shot is, 0..255 */
{
    int32_t a = kb_age(si, now);
    float d = lyS[si].rate ? (float)lyS[si].len * 1000.0f / (float)lyS[si].rate *
                             brk_exp2f_c((float)-mq.sset[si].pitch * (1.0f / 12.0f)) : 1.0f, q;
    if (a < 0)
        return 0u;
    q = (float)a * 256.0f / (d > 1.0f ? d : 1.0f);
    return mq.sset[si].mode == SHM_LOOP ? (uint32_t)q & 255u : q > 255.0f ? 255u : (uint32_t)q;
}

/* a key as this frame draws it */
typedef struct {
    int32_t x, w, y;
    uint32_t k, n, on;                   /* its kind, which loop or shot, sounding */
    uint16_t c;
} kb_key_t;
typedef struct {
    kb_key_t key[NPFX];
    brk_ly_status_t ls;
    uint32_t now, nlane;
    int32_t h;                           /* the keys' height */
    uint8_t li[2];                       /* the loops with a lane */
    int8_t v[KB_COLS], in[KB_COLS];      /* the open effects' curves by screen column: out, in (-128: none) */
    int8_t base[NPFX];
} kb_view_t;

BRK_COLD static void kb_step(kb_view_t *v, uint32_t now)
{
    uint32_t i, x, on = pfx_on(), dt, e, rise, any = 0u, sum = 0u, shown = (arp_kind == AK_PAD ? pfx_sel : arp_key) % NPFX;
    uint8_t want[NPFX];
    float px = 2.0f;
    int32_t under = 0;
    brk_ly_status_ctx(ch_engine, &v->ls);
    v->now = now;
    if (!kbs.t || kbs.src != (uintptr_t)lyL[0].d + lyS[0].len) {   /* ARP opens, or another pack: all of it anew */
        uint8_t *p = (uint8_t *)&KBM;
        for (i = 0; i < sizeof(kb_t); i++)
            p[i] = 0u;
        for (i = 0; i < NPFX; i++)
            KBM.w[i] = 200.0f / (float)NPFX;
        kbs.src = (uintptr_t)lyL[0].d + lyS[0].len;
        kbs.at = 0u;
        kbs.st = (adpcm_state_t){0, 0, 0};
        kbs.item = kbs.nmark = 0u;
        kbs.shots = v->ls.shots;
        kbs.starts = v->ls.starts;
        kbs.t = now - 40u;
    }
    kb_read();
    dt = now - kbs.t;
    kbs.t = now ? now : 1u;
    e = dt > 60u ? 256u : dt * 4u;       /* the ease: most of the way in 80 ms */
    /* the lanes: two at most (two loops sound at most), those on before those waiting */
    v->nlane = 0u;
    for (x = 0; x < 2u; x++)
        for (i = 0; i < BRK_LY_LOOPS && v->nlane < 2u; i++)
            if ((x ? v->ls.pend & ~v->ls.on : v->ls.on) >> i & 1u)
                v->li[v->nlane++] = (uint8_t)i;
    if (v->nlane == 2u && v->li[0] > v->li[1]) {
        i = v->li[0];
        v->li[0] = v->li[1];
        v->li[1] = (uint8_t)i;
    }
    for (i = 0; i < BRK_LY_LOOPS; i++) {
        uint32_t t = (v->nlane && v->li[0] == i) || (v->nlane > 1u && v->li[1] == i) ? 255u : 0u;
        kbs.lane[i] = (uint8_t)((int32_t)kbs.lane[i] + ((int32_t)t - kbs.lane[i]) * (int32_t)e / 256);
        if (t && kbs.lane[i] > 245u)
            kbs.lane[i] = 255u;
        under += kbs.lane[i] * 25 / 255;
    }
    v->h = KB_H - (under > 50 ? 50 : under);
    rise = v->ls.shots & ~(uint32_t)kbs.shots;   /* shots begun since: marked where they stand in the lanes' loops */
    if (!rise && v->ls.starts != kbs.starts && v->ls.shots >> arp_si & 1u)
        rise = 1u << arp_si;
    kbs.shots = v->ls.shots;
    kbs.starts = v->ls.starts;
    for (i = 0; i < BRK_LY_SHOTS; i++)
        if (rise >> i & 1u) {
            uint32_t m = kbs.nmark % KB_MARKS;
            KBM.mark[m].t = now;
            kbs.ms[m] = (uint8_t)i;
            for (x = 0; x < 2u; x++) {
                KBM.mark[m].li[x] = x < v->nlane ? v->li[x] : 255u;
                KBM.mark[m].ph[x] = x < v->nlane ? v->ls.ph[v->li[x]] : 0u;
            }
            if (++kbs.nmark >= 2u * KB_MARKS)
                kbs.nmark = (uint8_t)(kbs.nmark - KB_MARKS);
        }
    for (i = 0; i < NPFX; i++) {         /* who is open: what sounds under a hand, the shown key */
        kb_key_t *k = &v->key[i];
        k->k = bk_kind(i, &x);
        k->n = x;
        k->on = k->k == BKK_LOOP ? v->ls.on >> x & 1u : k->k == BKK_SHOT ? v->ls.shots >> x & 1u
                : k->k == BKK_OFF ? 0u : on >> i & 1u;
        k->c = k->k == BKK_LOOP ? C_AMB : k->k == BKK_SHOT ? C_WHITE : C_HI;
        want[i] = (k->k == BKK_LOOP ? lk_mode[x] != 0u : k->on) ? 10u : 0u;
        any |= want[i];
    }
    if (!want[shown])
        want[shown] = any ? 6u : 10u;
    for (i = 0; i < NPFX; i++)
        sum += want[i];
    for (i = 0; i < NPFX; i++) {
        kb_key_t *k = &v->key[i];
        int32_t push = 0;
        KBM.w[i] += ((float)KB_SLIM + (200.0f - (float)(KB_SLIM * NPFX)) * (float)want[i] / (float)sum - KBM.w[i]) *
                   (float)e * (1.0f / 256.0f);
        kbs.an[i] = (uint8_t)((int32_t)kbs.an[i] + ((k->on ? 255 : 0) - kbs.an[i]) * (int32_t)e / 256);
        k->x = (int32_t)(px + 0.5f);
        px += KBM.w[i];
        k->w = (int32_t)(px + 0.5f) - k->x;
        px += 2.0f + (0x294u >> i & 1u ? 4.0f : 0.0f);   /* (as they lie: 3 2 3 2 1) */
        for (x = 0; x < NPFX; x++)       /* a shot hits the whole keyboard: a push runs out from its key */
            if (v->key[x].k == BKK_SHOT && v->key[x].on) {
                int32_t a = kb_age(v->key[x].n, now), d = (int32_t)(x > i ? x - i : i - x);
                a = a < 0 ? 0 : a * 26 / 100 - d * 10;   /* (tenths of a key) */
                if (a > 0 && a < 30)
                    push += (15 - (a > 15 ? a - 15 : 15 - a)) * (12 - d) / 26;
            }
        k->y = KB_Y + (k->k == BKK_LOOP ? k->on * 3 : kbs.an[i] * 5 / 255) + (push > 7 ? 7 : push);
    }
    for (i = 0; i < NPFX; i++) {         /* the open effects' curves, once for the three bands */
        const kb_key_t *k = &v->key[i];
        const brk_fxslot_t *f = pfx_at(i);
        uint32_t s = eng_slot(BRK_FX_SLOTS + i);
        brk_fx_meter_t m;
        float p[4], in, base = 0.0f;
        int32_t c, w = k->w - 6;
        if (k->k == BKK_LOOP || k->k == BKK_SHOT || k->k == BKK_OFF || k->w < 18 || f->type == FXT_EMPTY)
            continue;
        if (s < BRK_FX_ALL)
            brk_fx_meter_ctx(ch_fx, s, &m);
        for (c = 0; c < 4; c++)          /* (as the modulator leaves them; as set while it is off) */
            p[c] = s < BRK_FX_ALL ? m.p[c] : c < 3 ? f->p[c] : f->mix;
        for (c = 0; c < w && k->x + 3 + c < (int32_t)KB_COLS; c++) {
            float o = x_plot(f->type, c * 240 / w, p, fxx_of(BRK_FX_SLOTS + i)->x, now, &in, &base);
            v->v[k->x + 3 + c] = (int8_t)(brk_clampf(o, -1.0f, 1.0f) * 120.0f);
            v->in[k->x + 3 + c] = in > -1.5f ? (int8_t)(brk_clampf(in, -1.0f, 1.0f) * 120.0f) : -128;
        }
        v->base[i] = (int8_t)(base * 120.0f);
    }
}
/* a loop's ring (ph: how far round, 0..255), a shot's arrow */
BRK_COLD static void kb_mark(uint32_t kind, int32_t x, int32_t y, uint32_t ph, uint16_t c)
{
    static const int8_t R[16][2] = {{0, -4}, {1, -3}, {3, -3}, {3, -1}, {4, 0}, {3, 1}, {3, 3}, {1, 3},
                                    {0, 4}, {-1, 3}, {-3, 3}, {-3, 1}, {-4, 0}, {-3, -1}, {-3, -3}, {-1, -3}};
    int32_t j;
    if (kind == BKK_LOOP)
        for (j = 0; j < 16; j++) {
            int32_t s = (uint32_t)j * 16u < ph ? 2 : 1;
            cv_rect(x + R[j][0] - 1, y + R[j][1], s, s, c);
        }
    else
        for (j = 0; j < 5; j++)
            cv_rect(x - 2 + j, y - 4 + j, 1, 9 - 2 * j, c);
}
/* a loop or shot in a box: n bars across (or down, a slim key), what has played lit */
BRK_COLD static void kb_wave(const kb_view_t *v, const kb_key_t *k, int32_t x, int32_t y, int32_t w, int32_t h, int down)
{
    int32_t n = down ? h / 3 : w / 5, i, at = -1;
    int lp = k->k == BKK_LOOP;
    if (n < 1)
        return;
    if (k->on)
        at = (int32_t)(lp ? v->ls.ph[k->n] : kb_shot_at(k->n, v->now)) * (down ? h : w) / 256;
    for (i = 0; i < n; i++) {
        uint32_t q = lp ? kb_lpk(k->n, (uint32_t)i, (uint32_t)n) : KBM.spk[k->n][(uint32_t)i * KB_SPK / (uint32_t)n];
        int32_t s = 1 + (int32_t)q * ((down ? w : h) - 1) / 255, o = i * (down ? 3 : w) / (down ? 1 : n);
        uint16_t c = at < 0 ? kb_dim(k->c, 150u) : (o <= at) == lp ? k->c : kb_dim(k->c, 150u);   /* (a shot drains) */
        if (down)
            cv_rect(x + (w - s) / 2, y + o, s, 2, c);
        else
            cv_rect(x + o, y + (h - s) / 2, 3, s, c);
    }
    if (at >= 0)
        cv_rect(down ? x - 1 : x + at, down ? y + at : y, down ? w + 2 : 1, down ? 2 : h, C_WHITE);
}
BRK_COLD static void kb_key(const kb_view_t *v, uint32_t i, int32_t oy, uint32_t shown)
{
    const kb_key_t *k = &v->key[i];
    int32_t x = k->x, w = k->w, y = k->y - oy, h = v->h, j;
    uint32_t snd = k->k == BKK_LOOP || k->k == BKK_SHOT, off = k->k == BKK_OFF, kk;
    uint32_t pend = k->k == BKK_LOOP && v->ls.pend >> k->n & 1u, ph = k->k == BKK_LOOP && k->on ? v->ls.ph[k->n] + 1u : 0u;
    char t[16], *s = t;
    const char *nm;
    nm = key_short(i, t, &kk);
    if (w < 18) {                        /* slim: its mark, its letters down, what is in it */
        uint16_t ink = k->on ? (k->k == BKK_LOOP ? C_WHITE : C_BLACK) : C_GRAY;
        cv_rect(x, y, w, h, off ? C_BLACK : !k->on ? C_BLOCK : k->k == BKK_LOOP ? kb_dim(C_AMB, 180u) : k->c);
        if (off) {
            cv_frame(x, y, w, h, C_LINE);
            return;
        }
        if (snd)
            kb_mark(k->k, x + w / 2, y + 8, ph, k->k == BKK_LOOP ? C_AMB : ink);
        for (j = 0; nm[j]; j++) {
            char c[2] = {nm[j], 0};
            cv_text(x + (w - text_w(&FONT_T, c)) / 2, y + (snd ? 15 : 3) + j * 13, &FONT_T, c, ink);
        }
        if (snd)
            kb_wave(v, k, x + 1, y + 46, w - 2, h - 50, 1);
        else {
            j = (int32_t)(pfx_at(i)->mix * (float)(h - 54));
            cv_rect(x + 2, y + h - 4 - j, w - 4, j, k->on ? C_AMB : kb_dim(C_AMB, 170u));
        }
    } else {                             /* open: its name on its colour, its picture */
        int32_t m = snd ? 11 : 0, ph0 = h - 25, ym = y + 20 + ph0 / 2, tw;
        uint16_t c = k->on ? k->c : C_DIM;
        char full[24];
        full[0] = 0;
        if (snd)
            text_cat(full, k->k == BKK_LOOP ? lyL[k->n].name : lyS[k->n].name);
        else if (!off) {
            if (pfx_at(i)->type == FXT_FILTER) {
                text_cat(full, nm);
                text_cat(full, " ");
            }
            text_cat(full, BRK_FXT_NAME[pfx_at(i)->type % BRK_NFXT]);
        }
        tw = text_w(&FONT_T, full);
        if (full[0] && tw + m < w - 4)
            nm = full;
        cv_rect(x, y, w, h, C_BLOCK);
        cv_rect(x, y, w, 16, c);
        tw = text_w(&FONT_T, nm) + m;
        if (snd)
            kb_mark(k->k, x + (w - tw) / 2 + 4, y + 8, ph, k->on ? C_BLACK : k->c);
        cv_text(x + (w - tw) / 2 + m, y + 2, &FONT_T, nm, k->on ? C_BLACK : C_WHITE);
        if (snd)
            kb_wave(v, k, x + 5, y + 20, w - 10, ph0, 0);
        else if (off || pfx_at(i)->type == FXT_EMPTY) {
            s = off ? "NOTHING ON IT" : "SEL + PRESETS";
            if (text_w(&FONT_T, s) < w - 4)
                cv_text(x + (w - text_w(&FONT_T, s)) / 2, ym - 7, &FONT_T, s, C_GRAY);
        } else {
            int32_t py = 0, q, amp = ph0 / 2 - 2, yb = ym - v->base[i] * amp / 120;
            uint16_t lc = k->on ? C_HI : kb_dim(C_AMB, 90u), fc = kb_dim(lc, 185u);
            for (j = x + 3; j < x + w - 3 && j < (int32_t)KB_COLS; j++) {
                q = ym - v->v[j] * amp / 120;
                cv_rect(j, q < yb ? q : yb, 1, q < yb ? yb - q : q - yb, fc);
                if (v->in[j] != -128 && !(j & 1))
                    cv_rect(j, ym - v->in[j] * amp / 120, 1, 1, C_GRAY);
                if (j > x + 3) {
                    cv_line(j - 1, py, j, q, lc);
                    cv_line(j - 1, py + 1, j, q + 1, lc);
                }
                py = q;
            }
        }
        cv_frame(x, y, w, h, k->on ? k->c : i == shown ? C_WHITE : C_DIM);
        if (i == shown)
            cv_frame(x + 1, y + 1, w - 2, h - 2, k->on ? k->c : C_WHITE);
    }
    if (!snd && !off && pfx_latched >> i & 1u)
        cv_rect(x, y + h - 3, w, 3, C_AMB);
    if (pend && v->now >> 8 & 1u)
        cv_frame(x - 1, y - 1, w + 2, h + 2, C_WHITE);
}
BRK_COLD static void kb_lanes(const kb_view_t *v, int32_t oy)
{
    uint32_t l, i, b;
    int32_t y = KB_Y + v->h + 8 - oy, j;
    for (l = 0; l < v->nlane; l++)       /* each out of the foot of its key (the second behind the first) */
        for (i = 0; i < NPFX; i++)
            if (v->key[i].k == BKK_LOOP && v->key[i].n == v->li[l])
                cv_rect(v->key[i].x + v->key[i].w / 2 - 2, KB_Y + v->h - oy, 4, 10 + (int32_t)l * 25,
                        v->key[i].on ? C_AMB : C_DIM);
    for (l = 0; l < v->nlane; l++) {
        uint32_t li = v->li[l], live = v->ls.on >> li & 1u, wb = kb_wbars(li), ph = v->ls.ph[li];
        int32_t h = 21 * kbs.lane[li] / 255, px = 23 + (int32_t)(ph * 213u / 256u);
        uint16_t c = live ? C_AMB : C_DIM;
        char t[4] = "L1";
        t[1] = (char)('1' + li);
        cv_rect(2, y, 236, h, C_BLOCK);
        cv_rect(2, y, 18, h, c);
        if (h > 16)
            cv_text(2 + (18 - text_w(&FONT_T, t)) / 2, y + 4, &FONT_T, t, live ? C_BLACK : C_WHITE);
        for (j = 0; j < 71; j++) {
            int32_t x = 23 + j * 3, s = 1 + (int32_t)kb_lpk(li, (uint32_t)j, 71u) * (h - 3) / 255;
            cv_rect(x, y + (h - s) / 2, 2, s, live && x <= px ? C_AMB : kb_dim(C_AMB, 165u));
        }
        for (b = 1; b < wb; b++)
            cv_rect(23 + (int32_t)(b * 213u / wb), y, 1, b * 2u == wb ? h : 4, C_GRAY);
        for (i = 0; live && i < KB_MARKS && i < kbs.nmark; i++)
            for (b = 0; b < 2u; b++)
                if (KBM.mark[i].li[b] == li && v->now - KBM.mark[i].t < wb * kb_ms_bar()) {
                    int32_t x = 23 + (int32_t)(KBM.mark[i].ph[b] * 213u / 256u);
                    char n[4] = "S";
                    int_text(kbs.ms[i] + 1, n + 1);
                    cv_rect(x, y, 2, h, C_WHITE);
                    if (!l) {
                        cv_rect(x + 2, y, text_w(&FONT_T, n) + 3, 12, C_BLOCK);
                        cv_text(x + 4, y - 1, &FONT_T, n, C_WHITE);
                    }
                }
        if (live)
            cv_rect(px, y - 1, 2, h + 2, C_WHITE);
        y += h + 4;
    }
}
BRK_COLD static void kb_draw(uint32_t now)
{
    kb_view_t v;
    uint32_t b, i, shown = (arp_kind == AK_PAD ? pfx_sel : arp_key) % NPFX;
    kb_step(&v, now);
    for (b = 0; b < 3u; b++) {
        int32_t oy = 28 + (int32_t)b * 55;
        cv_begin(240, b == 2u ? 54u : 55u, C_BLACK);
        for (i = 0; i < NPFX; i++)
            kb_key(&v, i, oy, shown);
        kb_lanes(&v, oy);
        cv_blit(0, (uint32_t)oy);
    }
}
/* the header: the shown key's number (lit while it sounds), its name once, what it does now; the tempo */
BRK_COLD static void kb_head(void)
{
    brk_ly_status_t ls;
    uint32_t i = (arp_kind == AK_PAD ? pfx_sel : arp_key) % NPFX, x, k = bk_kind(i, &x), on, ext = (uint32_t)ext_active();
    const char *s = "", *n = "NOTHING";
    char t[16], st[16];
    int32_t cx, tx, w;
    uint16_t c;
    brk_ly_status_ctx(ch_engine, &ls);
    st[0] = 0;
    if (k == BKK_LOOP) {
        on = ls.on >> x & 1u;
        n = lyL[x].name;
        if (ls.pend >> x & 1u) {
            text_cat(st, "NEXT ");
            text_cat(st, LYQ_NAME[mq.lset[x].quant % LYQ_N]);
        } else
            s = !on ? "OFF" : ly_lat >> x & 1u ? "LATCHED" : "HELD";
    } else if (k == BKK_SHOT) {
        on = ls.shots >> x & 1u;
        n = lyS[x].name;
        s = !on ? "" : mq.sset[x].cut ? "CUT" : "ON";
    } else if (k == BKK_OFF)
        on = 0u;
    else {
        const brk_fxslot_t *f = pfx_at(i);
        on = pfx_on() >> i & 1u;
        n = BRK_FXT_NAME[f->type % BRK_NFXT];
        text_cat(st, pfx_latched >> i & 1u ? "HOLD" : on ? "ON" : "OFF");
        if (f->rsv[0] && f->rsv[0] < PAD_TO_N) {   /* its TARGET, when not the whole mix (LY-035) */
            text_cat(st, " > ");
            text_cat(st, PAD_TO_NAME[f->rsv[0]]);
        }
    }
    int_text((int32_t)i + 1, t);
    w = i > 8u ? 20 : 14;
    c = k == BKK_LOOP ? C_AMB : k == BKK_SHOT ? C_WHITE : C_HI;
    cv_rect(6, 6, w, 16, on ? c : C_DIM);
    cv_text(6 + (w - text_w(&FONT_T, t)) / 2, 8, &FONT_T, t, on ? C_BLACK : C_WHITE);
    cx = w + 12;
    if (k == BKK_FX && pfx_at(i)->type == FXT_FILTER)
        cx = cv_text(cx, 6, &FONT_B, pfx_short(i), C_HI) + 5;
    cx = cv_text(cx, 6, &FONT_B, n, C_WHITE) + 7;
    tenths_text(set.tempo_x10, t);
    tx = 232 - text_w(&FONT_B, t);
    cv_text(tx, 6, &FONT_B, t, C_HI);
    if (ui.rec || ext) {                 /* (REC and an outside clock are said on every page) */
        const char *r = ui.rec ? "REC" : "EXT";
        tx -= text_w(&FONT_T, r) + 4;
        cv_text(tx, 9, &FONT_T, r, ui.rec ? th_warn : C_AMB);
    }
    if (st[0])
        s = st;
    if (cx + text_w(&FONT_T, s) < tx - 2)
        cv_text(cx, 9, &FONT_T, s, on || st[0] == 'N' ? C_HI : C_GRAY);
}
/* the shown key's parts, in the foot's first rows (where other pages have the pads) */
BRK_COLD static void kb_parts(void)
{
    static const char *const PN[2] = {"MAIN", "MORE"};
    uint32_t pad = arp_kind == AK_PAD, n = pad ? fx_npages(pfx_at(pfx_sel)->type) : arp_kind == AK_OFF ? 0u : 2u, i;
    uint32_t sel = pad ? pfx_part : ly_part;
    for (i = 0; n > 1u && i < n; i++) {
        const char *nm = pad ? XP_NAME[i % NXP] : PN[i & 1u];
        int32_t w = (232 - (int32_t)(n - 1u) * 4) / (int32_t)n, x = 4 + (int32_t)i * (w + 4);
        cv_rect(x, 0, w, 13, i == sel ? C_HI : C_BLOCK);
        cv_text(x + (w - text_w(&FONT_T, nm)) / 2, 0, &FONT_T, nm, i == sel ? C_BLACK : C_GRAY);
    }
}
