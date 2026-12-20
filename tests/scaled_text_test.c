/* SPDX-License-Identifier: MPL-2.0 */
/* Compare scaled text with nearest-neighbour expansion of the platform's normal text renderer. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define PLAT_HOST 1
#include "plat.h"
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    (void)x; (void)y; (void)w; (void)h; (void)px;
}
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    (void)x; (void)y; (void)w; (void)h; (void)c;
}
static void lcd_sync(void) {}
#define __attribute__(x) /* the host has no firmware pool section */
#include "../base/device/gfx.c"
#include "../app/ui/scaled_text.c"

enum { WIDTH = 240, HEIGHT = 60 };
static uint16_t reference[WIDTH * HEIGHT];

static int check(const felucca_font_t *f, const char *s, uint32_t n, int32_t x, int32_t y)
{
    uint32_t rw = (WIDTH + n - 1u) / n, rh = (HEIGHT + n - 1u) / n;
    int32_t end, scaled_end;
    cv_begin(rw, rh, 0x29A5u);
    end = cv_text(x, y, f, s, 0xF81Fu);
    memcpy(reference, cv_px, rw * rh * sizeof(*reference));
    cv_begin(WIDTH, HEIGHT, 0x29A5u);
    scaled_end = n == 2u ? cv_text2(x * (int32_t)n, y * (int32_t)n, f, s, 0xF81Fu)
                          : cv_textn(x * (int32_t)n, y * (int32_t)n, f, s, 0xF81Fu, n);
    if (scaled_end != end * (int32_t)n) {
        fprintf(stderr, "scaled text advance differs at scale %u for \"%s\"\n", n, s);
        return 1;
    }
    for (uint32_t py = 0; py < HEIGHT; py++)
        for (uint32_t px = 0; px < WIDTH; px++)
            if (cv_px[py * WIDTH + px] != reference[(py / n) * rw + px / n]) {
                fprintf(stderr, "scaled text differs at %u,%u, scale %u, origin %d,%d, text \"%s\"\n",
                        px, py, n, x, y, s);
                return 1;
            }
    return 0;
}

static int face(const felucca_font_t *f)
{
    static const int32_t positions[][2] = {{4, 2}, {-3, -4}, {74, 12}, {236, 30}};
    for (uint32_t n = 1; n <= 3; n++)
        for (uint32_t p = 0; p < sizeof positions / sizeof positions[0]; p++) {
            int32_t x = positions[p][0], y = positions[p][1];
            for (uint32_t ch = f->first; ch <= f->last; ch++) {
                char one[] = {(char)ch, 0};
                if (check(f, one, n, x, y))
                    return 1;
            }
            if (check(f, "CHOPPAH 0123?!", n, x, y) || check(f, "lower case", n, x, y))
                return 1;
        }
    return 0;
}

int main(void)
{
    if (face(&FONT_T) || face(&FONT_XS) || face(&FONT_S) || face(&FONT_B) || face(&FONT_M) || face(&FONT_L))
        return 1;
    puts("scaled text matches normal text at scales 1, 2 and 3");
    return 0;
}
