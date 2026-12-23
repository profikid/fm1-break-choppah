/* SPDX-License-Identifier: MPL-2.0 */
/* The unlocks (docs/PRD.md R-12, CH_UNLOCKS): extras that open as this FM-1 plays more bars (R-11's total, for its life).
 * Only new things: nothing an FM-1 could do before is ever behind one. A row here, then ask ul_open(UL_..) where it is
 * drawn. Each is told once, on a screen of its own, when nothing has sounded or been touched for a while (ul_frame,
 * demo.c); bars.told is how far that has come, kept with the total. (Part of app.c's unity: after ui/common.c.) */
#if CH_UNLOCKS
enum { UL_NIGHT, UL_RACER, UL_CITY, UL_ROADS, UL_N };
static const struct { uint32_t bars; const char *name, *what; } UL[UL_N] = {   /* in order: more than this many bars */
    {500u, "NIGHT RIDE", "THE DEMO: WILD RIDE BY NIGHT"},
    {1000u, "RACER", "CHOPPERS: SEL + PRESETS"},
    {1500u, "NIGHT CITY", "SEQ: BESIDE THE HIGHWAY"},
    {SPLIT_ROADS_BARS, "INTERCHANGE", "HOLD A + B. PICK IT: GLO SYSTEM K3"}};
static struct { uint8_t ask, on, rides; uint32_t t0, drawn; } ul;   /* (RAM, so empty at power-on) to be told (bits), on the screen (+ 1);
                                          * the demo's rides so far: every other one by night */
#define UL_ROWS (CH_SPLIT_ROADS ? UL_N : UL_ROADS)   /* (INTERCHANGE's own flag off: not told of) */
static int ul_open(uint32_t i) { return bars.n > UL[i].bars; }
static void ul_check(void)               /* the total goes into the flash: what has opened since it last did */
{
    uint32_t i;
    for (i = 0; i < UL_ROWS; i++)
        if (bars.told <= UL[i].bars && ul_open(i))
            ul.ask |= (uint8_t)(1u << i);
    bars.told = bars.n;
}
static uint32_t ul_next(void)            /* the next to open, UL_ROWS: none */
{
    uint32_t i = 0u;
    while (i < UL_ROWS && ul_open(i))
        i++;
    return i;
}
#endif
