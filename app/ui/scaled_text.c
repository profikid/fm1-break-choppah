/* SPDX-License-Identifier: MPL-2.0 */
/* Scaled text drawing. Included after fm1-base's gfx.c in the app unity build. */

/* big text: a font at twice its size, each of its pixels a 2 x 2 block (blended as cv_text blends). It stands in for
 * a 31-pixel font: that one costs 20 KB of flash, which Bluetooth audio needed */
static int32_t text2_w(const felucca_font_t *f, const char *s) { return 2 * text_w(f, s); }
static int32_t cv_textn(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c, uint32_t n);
static int32_t cv_text2(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    return cv_textn(x, y, f, s, c, 2u);
}
/* a font at n times its size (TAP's tempo: 3) */
static int32_t cv_textn(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c, uint32_t n)
{
    uint32_t r = c >> 11, g = (c >> 5) & 63u, b = c & 31u;
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), gx, gy, w = f->bw[gi], bpr = (w + 1u) / 2u;
        const uint8_t *gd = f->data + f->off[gi] + 3u;   /* (font_trim: its lit box, after its left, top, rows) */
        int32_t gl = gd[-3], gt = gd[-2];
#ifdef FONT_PACK
        /* Packed alphas form a stream per glyph, using the previous alpha to select the code. */
#ifdef FONT_CACHED
        const uint8_t *alpha = font_cached(f, gd, w * gd[-1]);
#else
        uint32_t bit = 0, prev = 0;
#endif
        (void)bpr;
#endif
        for (gy = 0; gy < gd[-1]; gy++)
            for (gx = 0; gx < w; gx++) {
#ifdef FONT_PACK
#ifdef FONT_CACHED
                uint32_t a = alpha[gy * w + gx], k;
#else
                uint32_t a = font_alpha(f->data + FONT_HUF_SZ * (prev == 0u ? 0u : prev == 15u ? 1u : 2u), gd, &bit), k;
                prev = a;
#endif
#else
                uint32_t a = gd[gy * bpr + gx / 2u], k;
                a = (gx & 1u) ? (a & 15u) : (a >> 4);
#endif
                if (!a)
                    continue;
                for (k = 0; k < n * n; k++) {
                    int32_t px = x + (int32_t)n * ((int32_t)gx + gl - f->pad) + (int32_t)(k % n),
                            py = y + (int32_t)n * ((int32_t)gy + gt) + (int32_t)(k / n) + cv_oy;
                    uint32_t at, bg;
                    if ((uint32_t)px >= cv_w || py < cv_y0 || py >= cv_y1)
                        continue;
                    at = (uint32_t)py * cv_w + (uint32_t)px;
                    bg = swap16(cv_px[at]);
                    cv_px[at] = swap16((((r * a + (bg >> 11) * (15u - a)) / 15u) << 11) |
                                       (((g * a + ((bg >> 5) & 63u) * (15u - a)) / 15u) << 5) |
                                       ((b * a + (bg & 31u) * (15u - a)) / 15u));
                }
            }
        x += (int32_t)n * f->adv[gi];
    }
    return x;
}
