/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the black-key pads: their own settings (K1-K4 while held) and their animations. (Part of app.c's unity:
 * included there in order.) */

/* -------------------------------------------------- the pads' own settings --- */
/* what K1-K4 tune while a pad is held, by pad (brk.h PAD_*); 0: that knob does nothing for it */
static const char *const PAD_KNOB[BRK_NPADS][4] = {
    {"RATE", "DECAY", "PITCH", "LEVEL"}, {"RATE", "DECAY", "PITCH", "LEVEL"}, {"RATE", "DECAY", "PITCH", "LEVEL"},
    {"SPEED", 0, 0, 0}, {"MODE", "GRID", "AMOUNT", "PATTERN"}, {"MODE", "SPEED", 0, "PITCH"}, {"MODE", "STOP", "SPIN UP", 0},
    {"RATE", "LENGTH", 0, 0}, {"MODE", "AMOUNT", "PITCH", 0}, {"TARGET", "RESO", "SPEED", 0},
    {"PRESET", "FEEDBACK", "TONE", "MIX"}};
static const char *const PAD_TITLE[BRK_NPADS] = {"ROLL", "ROLL", "ROLL", "REVERSE", "GLITCH", "HALF SPEED",
                                                  "TAPE STOP", "GATE", "RANDOM", "FILTER", "DUB"};
/* The DUB preset is also shown beside its full name in the pad visual. Keep K1's value inside one knob column. */
static const char *const DUB_PAD_PRESET_SHORT[BRK_DUB_PRESETS] = {
    "CLASSIC", "TAPE", "SPRING", "AMEN", "JUNGLE", "SLAP", "TRIPLET", "DOTTED", "GHOST", "RIDE", "FROZEN", "BROKEN"};
static const char *const DBL_MODE_NAME[BRK_DBL_MODES] = {"CHOP", "SPEED"};   /* DOUBLE: the pitch kept, or higher */
static const char *const STOP_MODE_NAME[BRK_STOP_MODES] = {"TAPE", "SCRATCH", "CHOKE"};
static const char *const RND_MODE_NAME[BRK_RND_MODES] = {"SHUFFLE", "DRIFT", "TWIST"};
static const char *const RND_K4[BRK_RND_MODES] = {0, "RANGE", "TWIST"};   /* RANDOM's K4, by its MODE */
static const char *const RND_TWIST_TAG[BRK_RT] = {"-", "REV", "RPT", "X2"};
#define HALF_MODES 4u
static const char *const HALF_MODE_NAME[4] = {"HALF", "DOUBLE", "STRETCH", "S950"};
static const char *const CYC_KNOB[5] = {"MODE", "RATIO", "D-TIME", "AUTO-D", "TYPE"};   /* HALF SPEED in S950 (SEL + K4: TYPE) */
static const char *const STR_KNOB[4] = {"MODE", "RATE", "GRAIN", "TIME"};   /* HALF SPEED in STRETCH */
static const char *const DBL_KNOB[4] = {"MODE", "RATE", "STYLE", "PITCH"};   /* HALF SPEED in DOUBLE */
static const char *const GLT_GRID_NAME[BRK_GLT_GRIDS] = {"1/16", "1/8", "1/4"};
/* Knob order is slow to fast. Stored IDs keep their old meanings for settings and packs. */
static const uint8_t ROLL_DIV_ORDER[BRK_ROLL_DIVS] = {10u, 9u, 0u, 8u, 11u, 1u, 5u, 2u, 6u, 3u, 7u, 4u};
enum { GLT_CHROMATIC, GLT_MAJOR, GLT_MINOR, GLT_MAJOR_PENT, GLT_MINOR_PENT, GLT_BLUES, GLT_DORIAN, GLT_SCALES };
static const char *const GLT_SCALE_NAME[GLT_SCALES] = {"CHROMATIC", "MAJOR", "MINOR", "MAJ PENTA", "MIN PENTA", "BLUES", "DORIAN"};
static const uint16_t GLT_SCALE_MASK[GLT_SCALES] = {0xFFFu, 0xAB5u, 0x5ADu, 0x295u, 0x4A9u, 0x4E9u, 0x6ADu};
static const char *const GLT_ROOT_NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static int glt_chromatic_mark(uint32_t key, int *root)
{
    int32_t p = (int32_t)key - 7 - (int32_t)(set.glt_root % 12u) +
                clamp((int32_t)set.glt_octave, -1, 1) * 12;
    int32_t pc = p % 12;
    if (pc < 0) pc += 12;
    *root = pc == 0;
    return (GLT_SCALE_MASK[set.glt_scale % GLT_SCALES] & (uint16_t)(1u << pc)) != 0;
}
static int glt_chromatic_pitch(uint32_t key)
{
    int32_t root = (int32_t)(set.glt_root % 12u);
    int32_t oct = clamp((int32_t)set.glt_octave, -1, 1);
    /* Physical key IDs start at F3 (0); C4 (7) is the default sample root. */
    int32_t p = (int32_t)key - 7 - root + oct * 12, best = 7, best_d = 0, d;
    uint32_t scale = set.glt_scale % GLT_SCALES;
    uint16_t mask = GLT_SCALE_MASK[scale];
    if (scale == GLT_CHROMATIC)
        return p;
    for (d = -6; d <= 6; d++) {
        int32_t pc = (p + d) % 12;
        int32_t ad = d < 0 ? -d : d;
        if (pc < 0)
            pc += 12;
        if ((mask & (uint16_t)(1u << pc)) && ad < best)
            best = ad, best_d = d;     /* nearest in-scale pitch; a tie keeps the lower note */
    }
    return p + best_d;
}
static const char *const GLT_KIND_TAG[BRK_GK] = {"", "STUT", "BUZZ", "CRSH", "DOWN", "UP", "REV"};
static int scratching(void) { return set.pads.stop_mode == STOP_SCRATCH; }   /* TAPE STOP is the record */
static int choking(void) { return set.pads.stop_mode == STOP_CHOKE; }         /* TAPE STOP mutes the break and plays CHOKE's shots */
/* CHOKE as it is held (rec.c plays it, the pad's view shows it) */
static struct {
    uint32_t rng, hit_ms;
    int32_t sent, due;                   /* the step of the last hit; the tick of a repeat the engine waits with (0 none) */
    int8_t shot, key;                    /* the last one drawn; the one whose key is down: -1 none */
    uint8_t held, due_shot;              /* the pad; the repeat's shot */
#ifdef PLAT_HOST
    uint32_t hits, seen;
#endif
} cho = {.shot = -1, .key = -1};
static uint32_t cho_pool(void);          /* (rec.c) */
static const char *const CHO_KNOB[4] = {"MODE", "REPEAT", "NEW SHOT", "SHIFT"};
static const char *const CHO_REP[4] = {"OFF", "1/4", "1/8", "1/16"};
static int doubling(void) { return set.half_mode == 1u; }                    /* HALF SPEED is DOUBLE */
static int stretching(void) { return set.half_mode == 2u; }                   /* HALF SPEED is STRETCH */
static int cycling(void) { return set.half_mode == 3u; }        /* HALF SPEED is S950 */
static int key_tuned(void);               /* (keys.c) */
static int stretch_sel(void)              /* SEL with STRETCH held: K4 is its RELEASE (S950: its TYPE), the picture stays (no list of combinations) */
{
    return ui.pad_focus == PAD_HALF && (stretching() || cycling()) && key_tuned() < 0 && (plat_buttons() & 1u << B_SEL);
}
static const char *pad_knob_name(int pad, int k)   /* what K1-K4 tune (HALF SPEED's: by its MODE) */
{
    if (pad < 0 || pad >= BRK_NPADS || k < 0 || k > 3)
        return 0;
    if (pad == PAD_GLITCH && set.glt_mode && k > 0)
        return k == 1 ? "ROOT" : k == 2 ? "SCALE" : "OCTAVE";
    if (pad == PAD_RANDOM && k == 3)
        return RND_K4[set.rnd_mode % BRK_RND_MODES];
    if (pad == PAD_TAPESTOP && choking())
        return k == 3 && !set.cho_rep ? 0 : CHO_KNOB[k];   /* (SHIFT moves the repeats: none, nothing to move) */
    if (pad == PAD_HALF) {
        if (stretching()) return k == 3 && stretch_sel() ? "RELEASE" : STR_KNOB[k];
        if (doubling()) return DBL_KNOB[k];
        if (cycling()) return CYC_KNOB[k == 3 && stretch_sel() ? 4 : k];
    }
    return PAD_KNOB[pad][k];
}

/* -1..1 as the DJ filter's frequency: "LP 340HZ" / "HP 1.2K" */
static void dj_text(float dj, char *t)
{
    float hz;
    t[0] = 0;
    if (dj > -0.01f && dj < 0.01f) {
        text_cat(t, "OFF");
        return;
    }
    hz = dj > 0.0f ? 20.0f * brk_exp2f(dj * 8.2f) : 18000.0f * brk_exp2f(dj * 7.8f);
    text_cat(t, dj > 0.0f ? "HP " : "LP ");
    if (hz >= 1000.0f) {
        tenths_text((int32_t)(hz / 100.0f), t + 3);
        text_cat(t, "K");
    } else {
        int_text((int32_t)hz, t + 3);
        text_cat(t, "HZ");
    }
}

/* the roll's decay: "DOWN 20%" each repeat quieter, "UP 20%" a swell, "OFF" */
static void roll_decay_text(float dc, char *t)
{
    char v[8];
    t[0] = 0;
    if (dc > -0.01f && dc < 0.01f) {
        text_cat(t, "OFF");
        return;
    }
    text_cat(t, dc > 0.0f ? "DOWN " : "UP ");
    pct_text(dc > 0.0f ? dc : -dc, v);
    text_cat(t, v);
}

static void pad_knob_value(int pad, int k, char *t)
{
    const brk_padset_t *p = &set.pads;
    const brk_roll_params_t *rp = &p->roll[pad <= PAD_ROLL32 ? pad : 0];
    const brk_fx_t *f = &set.fx;
    t[0] = 0;
    switch (pad <= PAD_ROLL32 ? 0 : pad) {
    case 0:
        if (k == 0) text_cat(t, BRK_ROLL_DIV_NAME[p->roll_div[pad] % BRK_ROLL_DIVS]);
        else if (k == 1) roll_decay_text(rp->decay, t);
        else if (k == 2) signed_tenths(rp->pitch, "ST", t);
        else pct_text((float)(rp->level ? rp->level : 100u) * 0.01f, t);
        break;
    case PAD_REVERSE: times_text(p->rev_speed, t); break;
    case PAD_GLITCH:
        if (k == 0) text_cat(t, set.glt_mode ? "CHROMATIC" : "GLITCH");
        else if (set.glt_mode && k == 1) text_cat(t, GLT_ROOT_NAME[set.glt_root % 12u]);
        else if (set.glt_mode && k == 2) text_cat(t, GLT_SCALE_NAME[set.glt_scale % GLT_SCALES]);
        else if (set.glt_mode && k == 3) {
            int_text((int32_t)set.glt_octave, t);
            text_cat(t, " OCT");
        } else if (k == 1) text_cat(t, GLT_GRID_NAME[set.glt_grid % BRK_GLT_GRIDS]);
        else if (k == 2) pct_text((float)set.glt_amount * 0.01f, t);
        else int_text((int32_t)(set.glt_var ? set.glt_var : 1u), t);
        break;
    case PAD_HALF:
        if (k == 0) text_cat(t, HALF_MODE_NAME[set.half_mode & 3u]);
        else if (stretching() && k == 1) { t[0] = 'x'; tenths_text((int32_t)(set.stretch_ratio * 10.0f + 0.5f), t + 1); }
        else if (stretching() && k == 2) { int_text(set.grain_ms ? set.grain_ms : 30, t); text_cat(t, " MS"); }
        else if (stretching()) text_cat(t, STRETCH_TIME_NAME[(stretch_sel() ? set.stretch_release : set.stretch_time) % STRETCH_TIMES]);
        else if (doubling() && k == 1) { t[0] = 'x'; int_text((int32_t)(2u + p->dbl_rate % BRK_DBL_RATES), t + 1); }
        else if (doubling() && k == 2) text_cat(t, DBL_MODE_NAME[p->dbl_mode % BRK_DBL_MODES]);
        else if (doubling() && k == 3) signed_tenths(p->dbl_pitch, "ST", t);
        else if (cycling() && k == 1) { int_text(set.cyc_ratio, t); text_cat(t, "%"); }
        else if (cycling() && k == 2) int_text((int32_t)cyc_time(), t);
        else if (cycling()) text_cat(t, stretch_sel() ? (set.cyc_poly ? "POLY" : "MONO") : set.cyc_auto ? "ON" : "OFF");
        else if (!doubling() && !stretching() && k == 1) times_text(p->half_speed, t);
        else if (!doubling() && !stretching() && k == 3) signed_tenths((float)set.half_pitch, "ST", t);
        break;
    case PAD_TAPESTOP:
        if (k == 0) {
            text_cat(t, STOP_MODE_NAME[p->stop_mode % BRK_STOP_MODES]);
            break;
        }
        if (choking()) {
            if (k == 3) {
                int_text(set.cho_shift, t);
                text_cat(t, "%");
            } else
                text_cat(t, k == 1 ? CHO_REP[set.cho_rep & 3u] : set.cho_same ? "PRESS" : "HIT");
            break;
        }
        if (k == 1)
            signed_tenths(p->stop_beats, " BT", t);
        else
            signed_tenths(p->spin_steps, " ST", t);
        if (t[0] == '+') {               /* (no sign: always positive) */
            uint32_t j = 0;
            do
                t[j] = t[j + 1];
            while (t[j++]);
        }
        break;
    case PAD_GATE:
        if (k == 0) text_cat(t, BRK_GATE_DIV_NAME[p->gate_div % BRK_GATE_DIVS]);
        else pct_text(p->gate_len, t);
        break;
    case PAD_RANDOM:
        if (k == 0) text_cat(t, RND_MODE_NAME[set.rnd_mode % BRK_RND_MODES]);
        else if (k == 1) pct_text(p->rnd_amount, t);
        else if (k == 2) { int_text((int32_t)p->rnd_pitch, t); text_cat(t, "ST"); }
        else if (set.rnd_mode % BRK_RND_MODES == RND_DRIFT) {
            int_text((int32_t)(set.rnd_range ? set.rnd_range : 1u), t);
            text_cat(t, " SLICES");
        } else pct_text((float)set.rnd_twist * 0.01f, t);
        break;
    case PAD_FILTER:
        if (k == 0) dj_text(f->flt_target, t);
        else if (k == 1) pct_text(f->flt_res, t);
        else pct_text(f->flt_speed, t);
        break;
    case PAD_DUB: {
        brk_dub_params_t dp;
        const brk_dub_params_t *d = dub_at(BRK_FX_SLOTS, &dp);
        if (k == 0) {
            text_cat(t, DUB_PAD_PRESET_SHORT[set.dub_preset[BRK_FX_SLOTS] % BRK_DUB_PRESETS]);
            if (dub_is_edited(BRK_FX_SLOTS)) text_cat(t, " *");
        } else
            pct_text(k == 1 ? d->feedback : k == 2 ? d->tone : d->mix, t);
        break;
    }
    default: break;
    }
}

static void pad_knob_turn(int pad, int k, int32_t d)
{
    brk_padset_t *p = &set.pads;
    brk_roll_params_t *rp = &p->roll[pad <= PAD_ROLL32 ? pad : 0];
    brk_fx_t *f = &set.fx;
    char t[16];
    if (!pad_knob_name(pad, k))
        return;
    switch (pad <= PAD_ROLL32 ? 0 : pad) {
    case 0:
        if (k == 0) {
            int32_t at = 0;
            uint32_t j;
            for (j = 0; j < BRK_ROLL_DIVS; j++)
                if (ROLL_DIV_ORDER[j] == p->roll_div[pad] % BRK_ROLL_DIVS) {
                    at = (int32_t)j;
                    break;
                }
            at = clamp(at + d, 0, BRK_ROLL_DIVS - 1);
            p->roll_div[pad] = ROLL_DIV_ORDER[at];
        }
        else if (k == 1) rp->decay = knob_f(rp->decay, d, 0.02f, -0.9f, 0.9f);
        else if (k == 2) {               /* 0.1 a detent, 0.5 turned fast (a run of detents < 40 ms apart) */
            static uint32_t last, run;
            uint32_t now = plat_ms();
            float v;
            run = now - last < 40u ? run + 1u : 0u;
            last = now;
            v = knob_f(rp->pitch, d, run >= 3u || d > 2 || d < -2 ? 0.5f : 0.1f, -12.0f, 12.0f);
            rp->pitch = (float)(int32_t)(v * 10.0f + (v < 0.0f ? -0.5f : 0.5f)) * 0.1f;   /* (on the tenth) */
        }
        else rp->level = (uint8_t)clamp((int32_t)(rp->level ? rp->level : 100u) + d * 5, 5, 100);
        break;
    case PAD_REVERSE: p->rev_speed = knob_f(p->rev_speed, d, 0.05f, 0.5f, 2.0f); break;
    case PAD_GLITCH:                     /* (the next part plays the new pattern) */
        if (k == 0) {
            set.glt_mode = (uint8_t)clamp((int32_t)(set.glt_mode ? 1u : 0u) + d, 0, 1);
        } else if (set.glt_mode) {
            if (k == 1) {
                int32_t root = ((int32_t)(set.glt_root % 12u) + d) % 12;
                set.glt_root = (uint8_t)(root < 0 ? root + 12 : root);
            } else if (k == 2)
                set.glt_scale = (uint8_t)clamp((int32_t)(set.glt_scale % GLT_SCALES) + d, 0, GLT_SCALES - 1);
            else
                set.glt_octave = (int8_t)clamp((int32_t)set.glt_octave + d, -1, 1);
        } else if (k == 1)
            set.glt_grid = (uint8_t)clamp((int32_t)(set.glt_grid % BRK_GLT_GRIDS) + d, 0, BRK_GLT_GRIDS - 1);
        else if (k == 2)
            set.glt_amount = (uint8_t)clamp((int32_t)set.glt_amount + d * 5, 0, 100);
        else
            set.glt_var = (uint8_t)clamp((int32_t)(set.glt_var ? set.glt_var : 1u) + d, 1, 99);
        break;
    case PAD_HALF:                       /* MODE cycles HALF, DOUBLE, STRETCH and S950 */
        if (k == 0) set.half_mode = (uint8_t)((set.half_mode + (d > 0 ? 1u : HALF_MODES - 1u)) % HALF_MODES);
        else if (stretching() && k == 1) set.stretch_ratio = brk_clampf(set.stretch_ratio + (float)d * 0.1f, 2.0f, 32.0f);
        else if (stretching() && k == 2) set.grain_ms = (uint8_t)clamp((int32_t)(set.grain_ms ? set.grain_ms : 30u) + d * 5, 10, 80);   /* (KEEP LENGTH's grains too) */
        else if (stretching()) {
            uint8_t *v = stretch_sel() ? &set.stretch_release : &set.stretch_time;
            *v = (uint8_t)clamp((int32_t)(*v % STRETCH_TIMES) + d, 0, (int32_t)STRETCH_TIMES - 1);
        }
        else if (cycling() && k == 1) {  /* RATIO: finer where it is small */
            int32_t v = set.cyc_ratio, by = v + (d < 0 ? -1 : 0) < 200 ? 5 : v + (d < 0 ? -1 : 0) < 1000 ? 10 : 50;
            set.cyc_ratio = (uint16_t)clamp(v + d * by, 25, 2000);
        } else if (cycling() && k == 2) {   /* D-TIME: by hand again, on from the one heard */
            int32_t v = (int32_t)cyc_time(), by = v + (d < 0 ? -1 : 0) < 100 ? 2 : v + (d < 0 ? -1 : 0) < 500 ? 10 : 25;
            set.cyc_auto = 0u;
            set.cyc_len = (uint16_t)clamp((v + d * by) / by * by, 20, 2000);
        } else if (cycling()) {
            if (stretch_sel())
                set.cyc_poly = (uint8_t)(d > 0);
            else {
                set.cyc_auto = (uint8_t)(d > 0);
                cyc_heard = 0u;
            }
        }
        else if (!doubling() && !stretching() && k == 1) p->half_speed = knob_f(p->half_speed, d, 0.05f, 0.25f, 0.75f);
        else if (!doubling() && !stretching() && k == 3) set.half_pitch = (int8_t)clamp((int32_t)set.half_pitch + d, -12, 12);
        else if (doubling() && k == 1) p->dbl_rate = (uint8_t)clamp((int32_t)(p->dbl_rate % BRK_DBL_RATES) + d, 0, BRK_DBL_RATES - 1);
        else if (doubling() && k == 2) p->dbl_mode = (uint8_t)clamp((int32_t)(p->dbl_mode % BRK_DBL_MODES) + d, 0, BRK_DBL_MODES - 1);
        else if (doubling() && k == 3) p->dbl_pitch = knob_f(p->dbl_pitch, d, 1.0f, -12.0f, 12.0f);
        break;
    case PAD_TAPESTOP:                   /* (MODE: the next press is the new mode's) */
        if (k == 0) p->stop_mode = (uint8_t)clamp((int32_t)(p->stop_mode % BRK_STOP_MODES) + d, 0, BRK_STOP_MODES - 1);
        else if (choking()) {
            if (k == 1) set.cho_rep = (uint8_t)clamp((int32_t)(set.cho_rep & 3u) + d, 0, 3);
            else if (k == 3) set.cho_shift = (int8_t)clamp((int32_t)set.cho_shift + d * 5, -50, 50);
            else set.cho_same = (uint8_t)(d < 0);   /* NEW SHOT: each PRESS, each HIT */
        }
        else if (k == 1) p->stop_beats = knob_f(p->stop_beats, d, 0.25f, 0.25f, 4.0f);
        else p->spin_steps = knob_f(p->spin_steps, d, 0.25f, 0.25f, 8.0f);
        break;
    case PAD_GATE:
        if (k == 0) p->gate_div = (uint8_t)clamp((int32_t)p->gate_div + d, 0, BRK_GATE_DIVS - 1);
        else p->gate_len = knob_f(p->gate_len, d, 0.05f, 0.1f, 0.9f);
        break;
    case PAD_RANDOM:
        if (k == 0) set.rnd_mode = (uint8_t)clamp((int32_t)(set.rnd_mode % BRK_RND_MODES) + d, 0, BRK_RND_MODES - 1);
        else if (k == 1) p->rnd_amount = knob_f(p->rnd_amount, d, 0.05f, 0.0f, 1.0f);
        else if (k == 2) p->rnd_pitch = knob_f(p->rnd_pitch, d, 1.0f, 0.0f, 12.0f);
        else if (set.rnd_mode % BRK_RND_MODES == RND_DRIFT)
            set.rnd_range = (uint8_t)clamp((int32_t)(set.rnd_range ? set.rnd_range : 1u) + d, 1, BRK_RND_RANGE);
        else set.rnd_twist = (uint8_t)clamp((int32_t)set.rnd_twist + d * 5, 0, 100);
        break;
    case PAD_FILTER:
        if (k == 0) f->flt_target = knob_f(f->flt_target, d, 0.04f, -1.0f, 1.0f);
        else if (k == 1) f->flt_res = knob_f(f->flt_res, d, 0.02f, 0.0f, 0.95f);
        else f->flt_speed = knob_f(f->flt_speed, d, 0.02f, 0.0f, 1.0f);
        break;
    case PAD_DUB: {
        brk_dub_params_t dp, *q = &dp;
        dub_get(BRK_FX_SLOTS, q);
        if (k == 0) {
            int32_t id = (int32_t)set.dub_preset[BRK_FX_SLOTS] + (d > 0 ? 1 : -1);
            if (id < 0) id = BRK_DUB_PRESETS - 1;
            if (id >= (int32_t)BRK_DUB_PRESETS) id = 0;
            dub_load_preset(BRK_FX_SLOTS, (uint32_t)id);
        } else if (k == 1)
            q->feedback = knob_f(q->feedback, d, 0.02f, 0.0f, 0.98f);
        else if (k == 2)
            q->tone = knob_f(q->tone, d, 0.02f, 0.0f, 1.0f);
        else
            q->mix = knob_f(q->mix, d, 0.02f, 0.0f, 1.0f);
        if (k)
            dub_put(BRK_FX_SLOTS, q);
        break;
    }
    default: break;
    }
    pad_knob_value(pad, k, t);
    app_say(pad == PAD_DUB && k == 0 ? "PRESET" : pad_knob_name(pad, k),
            pad == PAD_DUB && k == 0 ? BRK_DUB_PRESET_NAME[set.dub_preset[BRK_FX_SLOTS] % BRK_DUB_PRESETS] : t);
    changed();
}

/* ---------------------------------------------------------- pad animations --- */
#define C_ICE RGB(150, 220, 255)
#define C_DUB RGB(120, 230, 160)
#define FX_Y 90                          /* the animation's strip: 240 x 96 where the slice blocks are */
#define FX_MID 58                        /* its waveform's centre line, in the strip */
#define FX_BAND 48                       /* drawn in two bands of 48 rows (the canvas holds 60) */

/* The pictures are laid out in the strip's 96 rows. With no waveform on the screen (key_full: a split on HOME, ARP,
 * FX, the mixer, TAP) a held pad's picture takes the whole area, 148 rows from 44, like a held key's: its title row
 * (0..PV_TOP) stays as it is and everything under it is stretched to fill the rest (pv_num, Q8: 128 rows for 76).
 * Rectangles and the waveforms' columns stretch; a text keeps its size, its middle moved where it falls; the round
 * things (records, reels, the wheel) stay round, their centres moved and their radii pv_rs as big. Off (pv_num 256),
 * every call here is the canvas's own. */
#define PV_TOP 20
static int32_t pv_num = 256, pv_rs = 256, pv_raw;   /* (pv_raw: drawing in screen rows already) */
static int32_t pv_y(int32_t y)
{
    return pv_num == 256 || pv_raw || y <= PV_TOP ? y : PV_TOP + ((y - PV_TOP) * pv_num + 128) / 256;
}
static int32_t fx_r(int32_t r) { return pv_num == 256 ? r : (r * pv_rs + 128) / 256; }
static void pv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t y0 = pv_y(y), y1 = pv_y(y + h);
    if (h > 0)                           /* (an empty one stays empty) */
        cv_rect(x, y0, w, y1 > y0 ? y1 - y0 : 1, c);
}
static int32_t pv_text(int32_t x, int32_t y, const felucca_font_t *f, const char *t, uint16_t c)
{
    return cv_text(x, pv_y(y + f->h / 2) - f->h / 2, f, t, c);
}
static int32_t pv_text2(int32_t x, int32_t y, const felucca_font_t *f, const char *t, uint16_t c)
{
    return cv_text2(x, pv_y(y + f->h) - f->h, f, t, c);
}
static void pv_wave(int32_t x, int32_t cy, int32_t scale, uint32_t peak, uint32_t low, uint32_t mid, uint32_t high,
                    uint32_t maxv, int mode)
{
    if (pv_num != 256 && !pv_raw)
        scale = (scale * pv_num + 128) / 256;
    wave_draw_col(x, pv_y(cy), scale, peak, low, mid, high, maxv, mode);
}
#define cv_rect pv_rect                  /* (to the end of draw_fx) */
#define cv_text pv_text
#define cv_text2 pv_text2
#define wave_draw_col pv_wave

static uint32_t fx_hash(uint32_t x)      /* a stable pseudo-random number from x (the screen's dice) */
{
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    return x ^ (x >> 16);
}

static void fx_spoke(int32_t cx, int32_t cy, float a, int32_t r0, int32_t r1, uint16_t col);
static void fx_ring(int32_t cx, int32_t cy, int32_t r, uint16_t c)   /* a circle of dots */
{
    uint32_t a, n = fx_r(r) > 40 ? 96u : 64u;   /* (more dots round a bigger one) */
    for (a = 0; a < n; a++)
        fx_spoke(cx, cy, (float)a / (float)n, r, r, c);
}

static void fx_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    int32_t n = (x1 > x0 ? x1 - x0 : x0 - x1) > (y1 > y0 ? y1 - y0 : y0 - y1) ? (x1 > x0 ? x1 - x0 : x0 - x1)
                                                                            : (y1 > y0 ? y1 - y0 : y0 - y1), i;
    for (i = 0; i <= n; i++)
        cv_rect(x0 + (x1 - x0) * i / (n ? n : 1), y0 + (y1 - y0) * i / (n ? n : 1), 2, 2, c);
}

/* a spoke at angle a (turns, 0 to the right) from radius r0 out to r1 */
static void fx_spoke(int32_t cx, int32_t cy, float a, int32_t r0, int32_t r1, uint16_t col)
{
    float c = brk_sin_turns(a + 0.25f), sn = brk_sin_turns(a);
    int32_t raw = pv_raw;
    cy = pv_y(cy), r0 = fx_r(r0), r1 = fx_r(r1);   /* (round on the stretched picture too) */
    pv_raw = 1;
    fx_line(cx + (int32_t)((float)r0 * c), cy + (int32_t)((float)r0 * sn), cx + (int32_t)((float)r1 * c),
            cy + (int32_t)((float)r1 * sn), col);
    pv_raw = raw;
}

/* a slice's shape over w columns from x, about centre line cy, scale rows high at full, h times as tall */
static void fx_slice_at(int32_t s, int32_t x, int32_t w, int32_t cy, int32_t scale, float h, int mode)
{
    int32_t i;
    if (s < 0 || s >= (int32_t)blk_n || w < 1)
        return;
    for (i = 0; i < w; i++) {
        uint32_t wi = blk_wave_x(brk_get_break_ctx(ch_engine), (uint32_t)s, (uint32_t)i * BLK_W / (uint32_t)w);
        wave_draw_col(x + i, cy, scale, (uint32_t)((float)wave_px[wi] * h), (uint32_t)((float)wave_lo[wi] * h),
                      (uint32_t)((float)wave_mid[wi] * h), (uint32_t)((float)wave_hi[wi] * h), 24u, mode);
    }
}

static void fx_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t dy, raw = pv_raw;
    cy = pv_y(cy), r = fx_r(r);          /* (round on the stretched picture too) */
    pv_raw = 1;
    for (dy = -r; dy <= r; dy++) {
        int32_t w = r;
        while (w * w > r * r - dy * dy)
            w--;
        cv_rect(cx - w, cy + dy, 2 * w + 1, 1, c);
    }
    pv_raw = raw;
}

/* a slice's shape (blk_px) stretched over w columns from x, h times as tall, in colour c */
static void fx_slice(int32_t s, int32_t x, int32_t w, float h, uint16_t c)
{
    /* HOME gives a held roller the full content height (148 rows); this scale makes its wave twice as tall as before. */
    fx_slice_at(s, x, w, FX_MID, ui.page == PG_HOME ? 34 : 28, h, c == C_DIM || c == C_LINE);
}

/* one echo's waveform, tinted to its ping-pong side and dimmed with its feedback */
static void fx_echo_slice(int32_t s, int32_t x, int32_t w, int32_t cy, int32_t scale, float h, uint16_t c)
{
    int32_t i;
    int32_t raw = pv_raw;
    if (s < 0 || s >= (int32_t)blk_n || w < 1)
        return;
    if (pv_num != 256 && !pv_raw)
        scale = (scale * pv_num + 128) / 256;
    cy = pv_y(cy);
    pv_raw = 1;
    for (i = 0; i < w; i++) {
        uint32_t wi = blk_wave_x(brk_get_break_ctx(ch_engine), (uint32_t)s, (uint32_t)i * BLK_W / (uint32_t)w);
        uint32_t peak = (uint32_t)((float)wave_px[wi] * h);
        uint32_t low = (uint32_t)((float)wave_lo[wi] * h);
        uint32_t mid = (uint32_t)((float)wave_mid[wi] * h);
        uint32_t high = (uint32_t)((float)wave_hi[wi] * h);
        int32_t p;
        if (low > peak) peak = low;
        if (mid > peak) peak = mid;
        if (high > peak) peak = high;
        p = (int32_t)(peak * (uint32_t)scale / 24u);
        if (p < 1 && peak) p = 1;
        cv_rect(x + i, cy, 1, 1, C_LINE);
        if (p > 0)
            cv_rect(x + i, cy - p, 1, 2 * p + 1, c);
    }
    pv_raw = raw;
}

/* SCRATCH: the record from above. The break's waveform goes round it once (its spokes), turning as the record does,
 * the part under the needle lit; the amber label with its cue line on bar 1; the tonearm; the speed and the way
 * round; the fader, flicked shut on a cut */
static void draw_scratch(const brk_status_t *st, uint32_t held)
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    const int32_t cx = 76, cy = FX_MID + 2, R = 37;
    float rot = b && b->len ? -st->pos / (float)b->len : 0.0f, sp = st->scr ? st->scr_speed : 1.0f;
    int32_t j;
    char t[16];
    fx_disc(cx, cy, R, C_BLOCK);        /* the record */
    for (j = 0; j < 96; j++) {           /* the grooves: the break round it, a spoke a 96th */
        float a = (float)j / 96.0f + rot, d = a - (float)(int32_t)a;   /* (the needle at the record's right: 0) */
        fx_spoke(cx, cy, a, 18, 20 + (int32_t)wave_px[(uint32_t)j * 240u / 96u] * 16 / 24,
                 d < 0.03f || d > 0.97f ? C_WHITE : C_HI);
    }
    fx_disc(cx, cy, 13, C_HI);          /* the label */
    fx_spoke(cx, cy, rot, 4, 12, C_BLACK);   /* the cue line: bar 1, and the spindle */
    {                                    /* (these at the record's own size, in screen rows) */
        int32_t Rs = fx_r(R), cs = pv_y(cy), ty = pv_y(24);
        pv_raw = 1;
        cv_rect(cx - 1, cs - 1, 3, 3, C_BLACK);
        fx_ring(146, ty, 5, C_GRAY);     /* the tonearm, to the needle at the record's right */
        fx_line(146, ty, cx + Rs + 6, cs - 6, C_GRAY);
        cv_rect(cx + Rs - 2, cs - 3, 6, 4, C_WHITE);
    }
    pv_raw = 0;
    t[0] = 0;                            /* the speed, the way round */
    text_cat(t, sp < -0.01f ? "< " : sp > 0.01f ? "> " : "  ");
    times_text(sp < 0.0f ? -sp : sp, t + 2);
    cv_text(234 - text_w(&FONT_B, t), 24, &FONT_B, t, sp < -0.01f ? C_HI : C_WHITE);
    cv_text(234 - text_w(&FONT_XS, st->scr == 1u ? "ALGORITHM" : "LET GO"), 52, &FONT_XS,
            st->scr == 1u ? "ALGORITHM" : "LET GO", C_GRAY);
    cv_rect(170, 86, 64, 2, C_LINE);     /* the fader: open, or shut on a cut */
    cv_rect(st->scr_cut ? 170 : 222, 80, 12, 14, st->scr_cut ? C_WHITE : C_HI);
    if (st->scr_cut)
        cv_text(190, 70, &FONT_XS, "CUT", C_HI);
    (void)held;
}

/* DOUBLE (HALF SPEED's MODE): the loop folded R times into the width, the playhead at the loop's own pace, so the
 * break under it races by R times as fast; what it has played this pass lit */
static void draw_double(const brk_status_t *st, uint32_t held)
{
    const brk_padset_t *p = &set.pads;
    char t[40];
    int32_t i;
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    uint32_t r = st->dbl ? st->dbl : 2u + p->dbl_rate % BRK_DBL_RATES, n = b ? b->bars * 16u : 16u;
    float f = st->step < 0 ? 0.0f : ((float)((uint32_t)st->step % n) + st->phase) / (float)n;
    int32_t px = (int32_t)(f * 240.0f);
    for (i = 0; i < 240; i++) {
        uint32_t q = (uint32_t)i * r % 240u;
        wave_draw_col(i, FX_MID + 4, 26, wave_px[q], wave_lo[q], wave_mid[q], wave_hi[q], 24u,
                      i <= px ? WV_LIT : WV_DIM);
    }
    for (i = 1; i < (int32_t)r; i++)     /* the folds */
        cv_rect(i * 240 / (int32_t)r, 26, 1, 66, C_GRAY);
    for (i = 0; i < 3; i++)          /* speed lines behind the playhead */
        cv_rect(px - 10 - i * 14 - (int32_t)(held / 30u % 14u), 26 + i * 4, 9, 2, C_WHITE);
    cv_rect(px, 22, 2, 74, C_WHITE);
    t[0] = 'x';
    int_text((int32_t)r, t + 1);
    cv_text(234 - text_w(&FONT_B, t), 0, &FONT_B, t, C_WHITE);
    cv_text(234 - text_w(&FONT_B, t) - 6 - text_w(&FONT_XS, DBL_MODE_NAME[p->dbl_mode % BRK_DBL_MODES]), 6,
            &FONT_XS, DBL_MODE_NAME[p->dbl_mode % BRK_DBL_MODES], C_GRAY);
}

/* GLITCH: the bar's parts side by side, each its own piece of the break drawn as its treatment does it (a stutter
 * its first bit repeated, a crush in blocks, a bend leaning, a reverse mirrored), its tag on top; the part playing
 * lit and its progress; one bar is fixed so MODE can take K2. */
static void draw_glitch(const brk_status_t *st)
{
    uint32_t w = glt_word(), np = brk_glitch_parts(w), i, c;
    uint32_t per_bar = np;
    int32_t cw = 240 / (int32_t)np;
    char t[24];
    for (i = 0; i < np; i++) {
        uint32_t kind = brk_glitch_kind(w, i), span = 240u / per_bar, q0 = (i % per_bar) * span;
        int32_t x0 = (int32_t)i * cw, on = st->glt && st->glt_part == i;
        cv_rect(x0, 22, cw - 1, 4, on ? C_WHITE : kind ? C_HI : C_LINE);
        if (on)
            cv_rect(x0, 28, cw - 1, 66, C_BLOCK);
        for (c = 0; c + 1u < (uint32_t)cw; c++) {
            uint32_t f = c * span / (uint32_t)(cw - 1), q = q0 + f, pk;
            if (kind == GK_STUTTER || kind == GK_STUTTER2) /* the first bit, again and again */
                q = q0 + f % (span / (kind == GK_STUTTER ? 4u : 8u) + 1u);
            else if (kind == GK_REVERSE)
                q = q0 + span - 1u - f;
            else if (kind == GK_CRUSH)       /* in blocks */
                q = q0 + f / 4u * 4u;
            q %= 240u;
            pk = wave_px[q];
            if (kind == GK_CRUSH)
                pk = pk / 6u * 6u;
            else if (kind == GK_BEND_DOWN)   /* leaning: falling away, or rising */
                pk = pk * (uint32_t)(cw - (int32_t)c) / (uint32_t)cw;
            else if (kind == GK_BEND_UP)
                pk = pk * (uint32_t)(cw / 2 + (int32_t)c) / (uint32_t)cw;
            wave_draw_col(x0 + (int32_t)c, FX_MID + 4, 26, pk, kind == GK_CRUSH ? pk : wave_lo[q],
                          kind == GK_CRUSH ? 0u : wave_mid[q], kind == GK_CRUSH ? 0u : wave_hi[q], 24u,
                          on ? WV_LIT : kind ? WV_DIM : WV_GRAY);
        }
        if (cw >= 24 && kind)
            cv_text(x0 + 2, 30, &FONT_XS, GLT_KIND_TAG[kind], on ? C_WHITE : C_GRAY);
        if (on)
            cv_rect(x0 + (int32_t)(st->glt_phase * (float)(cw - 2)), 28, 2, 66, C_WHITE);
    }
    t[0] = 0;                            /* the grid and the length; waiting, when it begins */
    text_cat(t, st->glt ? GLT_GRID_NAME[set.glt_grid % BRK_GLT_GRIDS] : "NEXT PART");
    if (st->glt)
        text_cat(t, "  1 BAR");
    cv_text(234 - text_w(&FONT_XS, t), 2, &FONT_XS, t, st->glt ? C_GRAY : C_HI);
}

/* The held GLITCH key becomes the mode switch; the remaining 26 keys play the captured slice at its root/scale pitch. */
static void draw_chromatic(uint32_t now)
{
    int32_t pos, sample = ui.chrom_sample;
    char t[40];
    cv_text(6, 12, &FONT_XS, "HOLD GLT: MODE  ·  OTHER KEYS: NOTES", C_GRAY);
    cv_rect(4, 23, 232, 1, C_LINE);
    for (pos = 0; pos < 16; pos++) {
        int32_t id = WK[pos], x0 = 4 + pos * 232 / 16, x1 = 4 + (pos + 1) * 232 / 16;
        int32_t pressed = (ui.keys >> id) & 1u, root;
        int in_scale = glt_chromatic_mark((uint32_t)id, &root);
        uint16_t fill = pressed ? C_HI : C_WHITE;
        cv_rect(x0, 28, x1 - x0 - 1, 45, fill);
        cv_rect(x0, 72, x1 - x0 - 1, 2, root ? C_AMB : in_scale ? C_ICE : C_LINE);
        cv_rect(x0, 74, x1 - x0 - 1, 1, C_LINE);
        if (id == 7 || id == 19)
            cv_text(x0 + 2, 74, &FONT_XS, "C", C_GRAY);
    }
    for (pos = 0; pos < 11; pos++) {
        int32_t id = BK[pos], white_before = 0, j, root;
        int32_t center, x0, mode_key = id == BK[PAD_GLITCH];
        int in_scale = glt_chromatic_mark((uint32_t)id, &root);
        uint16_t fill = mode_key ? C_AMB : (ui.keys >> id) & 1u ? C_HI : C_BLOCK;
        for (j = 0; j < 16; j++)
            if (WK[j] < id)
                white_before++;
        center = 4 + white_before * 232 / 16;
        x0 = center - 4;
        cv_rect(x0, 24, 8, 34, fill);
        cv_rect(x0, 56, 8, 2, root ? C_AMB : in_scale ? C_ICE : C_LINE);
        cv_rect(x0, 58, 8, 1, mode_key ? C_AMB : C_LINE);
        if (mode_key)
            cv_text(x0 + 2, 59, &FONT_XS, "M", C_AMB);
    }
    {                                    /* a moving glint and cyan wake travel across the whole keyboard */
        uint32_t sweep = 4u + (now / 12u) % 232u, trail;
        for (trail = 0; trail < 11u; trail++) {
            uint32_t x = sweep >= 4u + trail ? sweep - trail : 4u;
            uint16_t c = trail ? rgb_mix(C_BLACK, C_ICE, 220u - trail * 18u) : C_WHITE;
            cv_rect((int32_t)x, 25, trail ? 1 : 2, 30, c);
        }
        cv_rect((int32_t)sweep - 1, 22, 4, 1, C_ICE);
    }
    t[0] = 0;
    text_cat(t, "ROOT ");
    text_cat(t, GLT_ROOT_NAME[set.glt_root % 12u]);
    text_cat(t, "  ");
    text_cat(t, GLT_SCALE_NAME[set.glt_scale % GLT_SCALES]);
    text_cat(t, "  ");
    text_cat(t, set.glt_octave > 0 ? "+1 OCT" : set.glt_octave < 0 ? "-1 OCT" : "0 OCT");
    cv_text(6, 81, &FONT_XS, t, C_WHITE);
    {                                    /* a second glint rides the keybed's lower rail */
        uint32_t x = 4u + (now / 12u) % 232u, d;
        cv_rect(4, 78, 232, 1, C_LINE);
        for (d = 0; d < 7u; d++) {
            uint32_t px = x >= 4u + d ? x - d : 4u;
            cv_rect((int32_t)px, 78, 2, 1, d ? rgb_mix(C_BLACK, C_ICE, 200u - d * 24u) : C_WHITE);
        }
    }
    t[0] = 0;
    if (sample >= 0) {
        int_cat(t, "SAMPLE ", sample + 1);
    } else
        text_cat(t, "NO SAMPLE");
    cv_text(6, 90, &FONT_XS, t, sample >= 0 ? C_HI : C_GRAY);
}


/* ------------------------------------------------------------ RANDOM's three --- */
/* the rolls seen (the screen's own record, from the status): the last 16, newest at rnd_h[rnd_hn % 16] */
typedef struct {
    uint32_t at;                         /* the step's count (brk_status_t.steps) */
    int8_t grid, slice, pitch;
    uint8_t twist;
} rnd_roll_t;
static rnd_roll_t rnd_h[16];
static uint32_t rnd_hn;
static int32_t rnd_from = -1, rnd_cur = -1;   /* the wheel: the slice the last step ended on, and this step's */
static uint32_t rnd_step_seen;

static void rnd_track(const brk_status_t *st)
{
    if (st->rnd_at && (!rnd_hn || rnd_h[(rnd_hn - 1u) % 16u].at != st->rnd_at)) {
        rnd_roll_t *r = &rnd_h[rnd_hn++ % 16u];
        r->at = st->rnd_at;
        r->grid = st->rnd_grid;
        r->slice = st->rnd_slice;
        r->pitch = st->rnd_pitch;
        r->twist = st->rnd_twist;
    }
    if (st->steps != rnd_step_seen) {    /* a new step: the wheel's ball starts from where it was */
        rnd_step_seen = st->steps;
        rnd_from = rnd_cur;
        rnd_cur = st->slice;
    }
}
static int rnd_rolled(const brk_status_t *st) { return st->steps && st->rnd_at == st->steps; }

static void sign_text(int32_t p, char *t)   /* "+5", "-3" after what t holds */
{
    while (*t)
        t++;
    t[0] = p < 0 ? '-' : '+';
    int_text(p < 0 ? -p : p, t + 1);
}

/* SHUFFLE: the roulette. The slices round a wheel as spokes (the break's shape, like SCRATCH's record), turning
 * slowly; on a roll the ball spins once round from the last pocket and slows into the new one; the slice it landed
 * on big at the right, raised or lowered by its pitch */
static void draw_rnd_wheel(const brk_status_t *st)
{
    const int32_t cx = 60, cy = 57, R = 33;
    int32_t n = blk_n ? (int32_t)blk_n : 16, s = st->slice >= 0 ? st->slice : 0, j, rolled = rnd_rolled(st);
    float rot = -((float)st->steps + st->phase) / 64.0f, e, pa, pb, a, rr;
    char t[16];
    fx_ring(cx, cy, R + 3, C_LINE);
    for (j = 0; j < 96; j++) {           /* the spokes: the break round the wheel */
        int32_t sl = j * n / 96;
        fx_spoke(cx, cy, (float)j / 96.0f + rot, 15, 18 + (int32_t)wave_px[(uint32_t)j * 240u / 96u] * 13 / 24,
                 sl == s ? (rolled && st->phase < 0.35f ? C_WHITE : C_HI)
                 : sl == st->rnd_grid && rolled ? C_GRAY : (sl & 1) ? C_DIM : C_LINE);
    }
    e = st->phase / 0.45f;               /* the ball: eased in over the step's first half */
    e = e > 1.0f ? 1.0f : e;
    e = 1.0f - (1.0f - e) * (1.0f - e) * (1.0f - e);
    pa = (float)(rnd_from >= 0 ? rnd_from : s) + 0.5f;
    pb = (float)s + 0.5f + (rolled ? (float)n : 0.0f);
    while (pb < pa)
        pb += (float)n;
    rr = (float)fx_r(R + 6) - 4.0f * e;
    a = (pa + (pb - pa) * e) / (float)n + rot;
    {
        int32_t cs = pv_y(cy);           /* (the ball in screen rows: on the wheel's own circle) */
        pv_raw = 1;
        fx_disc(cx + (int32_t)(rr * brk_sin_turns(a + 0.25f)), cs + (int32_t)(rr * brk_sin_turns(a)), 3, C_WHITE);
        pv_raw = 0;
    }
    fx_disc(cx, cy, 11, rolled ? C_HI : C_LINE);   /* the hub: the slice's number */
    int_text(s + 1, t);
    cv_text(cx - text_w(&FONT_B, t) / 2, cy - 8, &FONT_B, t, rolled ? C_BLACK : C_GRAY);
    fx_slice_at(s, 112, 122, 62 - (rolled ? st->rnd_pitch * 3 / 2 : 0), 26, 1.0f, rolled ? WV_LIT : WV_DIM);
    if (rolled && st->rnd_pitch) {
        t[0] = 0;
        sign_text(st->rnd_pitch, t);
        text_cat(t, "ST");
        cv_text(234 - text_w(&FONT_B, t), 16, &FONT_B, t, C_WHITE);
    }
}

/* DRIFT: the jumps. The slices along the bottom, the grid's playhead where the loop would be; each roll an arc from
 * there to the slice it played, as high as it is far, the last few fading behind; its pitch at the arc's end */
static void draw_rnd_arcs(const brk_status_t *st)
{
    int32_t n = blk_n ? (int32_t)blk_n : 16, w = 240 / n, x0 = (240 - w * n) / 2, s = st->slice, i, rolled = rnd_rolled(st);
    int32_t g = rolled ? st->rnd_grid : s;
    char t[16];
    for (i = 0; i < n; i++) {            /* the slices */
        int32_t x = x0 + i * w;
        cv_rect(x, 76, w - 1, 20, C_BLOCK);
        if (i == s)
            cv_rect(x, 94, w - 1, 2, C_HI);
        fx_slice_at(i, x, w - 1, 86, 9, 1.0f, i == s ? WV_LIT : WV_DIM);
    }
    for (i = 7; i >= 0; i--) {           /* the last eight jumps, oldest first */
        const rnd_roll_t *r;
        int32_t xa, xb, h, k, dots, age;
        uint16_t col;
        if ((uint32_t)i >= rnd_hn)
            continue;
        r = &rnd_h[(rnd_hn - 1u - (uint32_t)i) % 16u];
        age = (int32_t)(st->steps - r->at);
        if (age > 7 || r->grid == r->slice)
            continue;
        col = age == 0 ? C_WHITE : age < 3 ? C_HI : age < 5 ? C_AMB : C_LINE;
        {                                /* the shorter way round: off one edge and in at the other */
            int32_t dj = r->slice - r->grid;
            dj = dj > n / 2 ? dj - n : dj < -n / 2 ? dj + n : dj;
            xa = x0 + r->grid * w + w / 2;
            xb = xa + dj * w;
        }
        h = 8 + (xb > xa ? xb - xa : xa - xb) * 3 / 10;
        h = h > 50 ? 50 : h;
        dots = 48;
        for (k = 0; k <= dots; k++) {
            int32_t x = xa + (xb - xa) * k / dots, y = 73 - h * 4 * k * (dots - k) / (dots * dots);
            x = x < 0 ? x + n * w : x >= n * w ? x - n * w : x;
            cv_rect(x0 + (x - x0 < 0 ? 0 : x - x0), y, age == 0 ? 2 : 1, age == 0 ? 2 : 1, col);
        }
    }
    if (g >= 0)                          /* the grid's playhead */
        cv_rect(x0 + g * w + w / 2 - 1, 72, 3, 24, C_GRAY);
    t[0] = 0;
    if (rolled) {
        int32_t dj = st->rnd_slice - st->rnd_grid;   /* (the shorter way round) */
        dj = dj > n / 2 ? dj - n : dj < -n / 2 ? dj + n : dj;
        text_cat(t, "JUMP ");
        sign_text(dj, t);
    } else
        text_cat(t, "ON GRID");
    cv_text(234 - text_w(&FONT_B, t), 16, &FONT_B, t, rolled ? C_WHITE : C_GRAY);
}

/* TWIST: the slot machine. Three reels, the SLICE, its PITCH and the TWIST; on a roll they spin and stop one after
 * another, each lit as it lands; off a roll they show the loop's own slice, 0 and nothing */
static void draw_rnd_reels(const brk_status_t *st, uint32_t held)
{
    static const int16_t RX[3] = {4, 112, 178}, RW[3] = {104, 62, 58};
    static const char *const HEAD[3] = {"SLICE", "PITCH", "TWIST"};
    int32_t s = st->slice >= 0 ? st->slice : 0, r, rolled = rnd_rolled(st), top = 20, bot = 95;
    char t[16];
    for (r = 0; r < 3; r++) {
        int32_t x = RX[r], w = RW[r], j;
        float stop = 0.18f + 0.14f * (float)r;
        cv_rect(x, top, w, bot - top, C_BLOCK);
        if (rolled && st->phase < stop) {   /* spinning: what's on the reel streaming down, slowing */
            float e = st->phase / stop;
            int32_t sc = (int32_t)((1.0f - (1.0f - e) * (1.0f - e)) * 60.0f) + (int32_t)(held / 9u % 38u);
            for (j = 0; j < 3; j++) {    /* what's on the reel streaming by */
                int32_t y = top + (j * 38 + sc) % 76 - 4;
                if (y >= top && y < bot - 10)
                    cv_rect(x + 8, y, w - 16, 10, r ? C_LINE : C_DIM);
            }
            for (j = top; j < bot; j += 3)   /* the blur */
                cv_rect(x, j, w, 1, C_BLOCK);
        } else {
            uint16_t col = rolled && st->phase < stop + 0.25f ? C_WHITE : rolled ? C_HI : C_GRAY;
            t[0] = 0;
            if (r == 0) {
                fx_slice_at(s, x + 6, w - 14, 60, 20, 1.0f, rolled ? WV_LIT : WV_DIM);
                int_text(s + 1, t);
                cv_text(x + 5, top + 2, &FONT_B, t, col);
            } else {
                if (r == 1) {
                    int32_t p = rolled ? st->rnd_pitch : 0;
                    if (p)
                        sign_text(p, t);
                    else
                        text_cat(t, "0");
                } else
                    text_cat(t, RND_TWIST_TAG[rolled ? st->rnd_twist % BRK_RT : RT_NONE]);
                cv_text2(x + w / 2 - text2_w(&FONT_B, t) / 2, 42, &FONT_B, t, col);
            }
        }
        cv_rect(x, 57, 4, 2, C_HI);      /* the payline */
        cv_rect(x + w - 4, 57, 4, 2, C_HI);
        cv_text(x + w - 4 - text_w(&FONT_XS, HEAD[r]), bot - 15, &FONT_XS, HEAD[r], C_GRAY);
    }
}

/* the held pad's picture: what it does to the break, moving with it, and its settings */
/* STRETCH's picture (docs/design/STRETCHER_FX_PAD.md): the wave zooming out. In the middle the loop's bar round the
 * playhead as it was, in its white frame; from there outwards the wave it has become, every doubling of the stretch a
 * frame round the last. As the ratio sounding (status.stretch) grows the frames sink away down the corridor, and what
 * is near moves more than what is far. A column v frames out (v: 1 is the white one) shows the loop log2(v) on, so it
 * is the same picture at every depth. Past the frame the wave is made of its grains, as wide as GRAIN says. */
#define TN_CY 82                         /* the corridor's middle and half height, in the view's 148 rows */
#define TN_HH 60.0f
#define TN_BINS 1024u                    /* the loop's peaks are read that fine, straight from its samples */
static struct {
    uint32_t since, at;                  /* the press it belongs to; the last frame */
    float src, go, x;                    /* the loop's place in the middle (0..1); the grains' drift; the ratio */
    uint32_t peak;                       /* the loop's loudest, of 24 */
} tn;
static uint32_t tn_bin(const brk_break_t *b, uint32_t i)   /* the peak in bin i (round the loop) */
{
    uint32_t k = (i % TN_BINS) * b->len / TN_BINS, z = (i % TN_BINS + 1u) * b->len / TN_BINS, pk = 0u;
    for (; k < z; k += 3u) {
        int32_t v = b->pcm[k];
        uint32_t a = (uint32_t)(v < 0 ? -v : v);
        if (a > pk)
            pk = a;
    }
    return pk;
}
static float tn_env(const brk_break_t *b, float at, float w)   /* the loop's peak at `at` (1: once round), w wide */
{
    float p, f;
    uint32_t i, k, n = (uint32_t)(w * (float)TN_BINS), pk = 0u;
    at -= (float)(int32_t)at;
    if (at < 0.0f)
        at += 1.0f;
    p = at * (float)TN_BINS;
    i = (uint32_t)p;
    f = p - (float)i;
    if (n < 2u)
        return (float)tn_bin(b, i) * (1.0f - f) + (float)tn_bin(b, i + 1u) * f;
    for (k = 0; k < 6u; k++) {           /* (a column over many bins: some of them will do) */
        uint32_t v = tn_bin(b, i + k * n / 6u);
        pk = v > pk ? v : pk;
    }
    return (float)pk;
}
static void tunnel_build(const brk_status_t *st, uint32_t now)   /* a frame's columns (tn_h), once for its three bands */
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    float x = st->stretch > 1.0f ? st->stretch : 1.0f, lx = brk_log2f_c(x), k = (x - 1.0f) * 0.8f, gl, bars, scale;
    uint32_t i;
    if (!b || !b->len || !b->bars) {
        for (i = 0; i < 240u; i++)
            tn_h[i] = 0u;
        return;
    }
    if (tn.since != ui.pad_since || !tn.peak) {
        tn.since = ui.pad_since;
        tn.at = now;
        tn.src = st->pos / (float)b->len;
        tn.go = 0.0f;
        for (tn.peak = 1u, i = 0; i < 240u; i++)
            tn.peak = wave_px[i] > tn.peak ? wave_px[i] : tn.peak;
    }
    bars = st->slice < 0 ? 0.0f : (float)(now - tn.at > 100u ? 100u : now - tn.at) * (float)set.tempo_x10 * (1.0f / 2400000.0f);
    tn.at = now;
    tn.x = x;
    tn.src += bars / (x * (float)b->bars);   /* the loop goes by as slowly as it sounds, the grains at the tempo */
    if (tn.src >= 1.0f)
        tn.src -= (float)(int32_t)tn.src;
    tn.go += bars * 0.144f;
    k = (k > 1.0f ? 1.0f : k) * 0.72f;
    gl = 0.035f + (float)((int32_t)(set.grain_ms ? set.grain_ms : 30u) - 10) * 0.0034f;   /* a grain, in half doublings */
    scale = TN_HH * 0.92f * 24.0f / (32768.0f * (float)tn.peak);
    for (i = 0; i < 240u; i++) {
        float d = (float)i - 119.5f, ad = d < 0.0f ? -d : d, sg = d < 0.0f ? -1.0f : 1.0f, v = ad * x * (1.0f / 120.0f);
        float l = v * 0.5f, w = x * (1.0f / 240.0f), win = 1.0f, h;
        if (v >= 1.0f) {
            float g = sg * tn.go, p, f;
            int32_t c;
            l = 0.5f + 0.5f * (brk_log2f_c(ad) + lx - 6.90689f);
            w = 0.72f / ad;
            p = (l + g) / gl;
            c = (int32_t)p;
            if ((float)c > p)
                c--;
            f = p - (float)c;
            win = 2.0f * f - 1.0f;
            win = 1.0f - k * win * win;
            l = ((float)c + f * (x > 8.0f ? 0.12f : 1.0f / x)) * gl - g;   /* (inside a grain the sound hardly moves on) */
        }
        h = tn_env(b, tn.src + sg * l / (float)b->bars, w / (float)b->bars) * scale * (v > 1.0f ? ad * (1.0f / 120.0f) : 1.0f / x) * win;
        tn_h[i] = (uint8_t)(h > TN_HH ? TN_HH : h);
    }
}
static void draw_tunnel(void)            /* in the view's own rows: always the whole area (pad_full) */
{
    float x = tn.x < 1.0f ? 1.0f : tn.x;
    int32_t i, n, raw = pv_raw, in = (int32_t)(120.0f / x);
    char t[12];
    pv_raw = 1;
    if (x > 1.05f)
        for (i = 0; i < 120 - in; i++) { /* the corridor's four edges */
            int32_t h = (119 - i) / 2;
            cv_rect(i, TN_CY - h, 1, 1, C_LINE), cv_rect(i, TN_CY + h, 1, 1, C_LINE);
            cv_rect(239 - i, TN_CY - h, 1, 1, C_LINE), cv_rect(239 - i, TN_CY + h, 1, 1, C_LINE);
        }
    for (n = 0; n < 6; n++) {
        float v = (float)(1u << n) / x;
        int32_t w = (int32_t)(120.0f * v + 0.5f), h = (int32_t)(TN_HH * v + 0.5f);
        if (w < 3 || w >= 120)
            continue;
        cv_rect(120 - w, TN_CY - h, 2 * w, 1, !n ? C_WHITE : v > 0.4f ? C_DIM : C_LINE);
        cv_rect(120 - w, TN_CY + h, 2 * w, 1, !n ? C_WHITE : v > 0.4f ? C_DIM : C_LINE);
        cv_rect(120 - w, TN_CY - h, 1, 2 * h, !n ? C_WHITE : v > 0.4f ? C_DIM : C_LINE);
        cv_rect(119 + w, TN_CY - h, 1, 2 * h, !n ? C_WHITE : v > 0.4f ? C_DIM : C_LINE);
        if (n && w > 34 && w < 118) {
            t[0] = 'x';
            int_text(1 << n, t + 1);
            cv_text(123 - w, TN_CY - h + 2, &FONT_T, t, C_GRAY);
        }
    }
    for (i = 0; i < 240; i++)
        cv_rect(i, TN_CY - tn_h[i], 1, 2 * tn_h[i] + 1, x > 1.3f && i >= 120 - in && i < 120 + in ? C_WHITE : C_HI);
    t[0] = 'x';
    tenths_text((int32_t)(x * 10.0f + 0.5f), t + 1);
    cv_text(234 - text_w(&FONT_B, t), 0, &FONT_B, t, C_WHITE);
    pv_raw = raw;
}

/* S950's picture (docs/design/S950_CYCLIC.md): the tape as a ribbon, flying off the head and twisting on its way. Every
 * cycle that goes out is a piece of it: new sound white, a cycle played again amber, a line at every splice, wide where
 * TYPE's fade is; the tape's back is dark. The pieces go by at a pace an eye can follow, as many amber ones to a white one
 * as RATIO says; a piece is as long as D-TIME, and shows the break's own samples there. Beside the head, which time the
 * cycle is heard; under it all, where in the break it has got to */
#define TP_N 10u                         /* the pieces still in the air (206 columns, 26 or more each, and one going) */
#define TP_X 206                         /* the head's column */
#define TP_CY 76                         /* the ribbon's middle, in the view's 148 rows */
static struct {
    uint32_t since, last;                /* the press it belongs to; the last frame */
    float hop, fed;                      /* the piece going out, 0..1; the pieces since the last new one */
    uint32_t at[TP_N];                   /* where in the break each piece begins, the newest first; */
    uint8_t rep[TP_N];                   /* which time it is heard (0 the first) */
    float up[TP_N];                      /* how much its wave is drawn up (a quiet one still shows) */
    float sway, turn;                    /* the ribbon's two waves, in turns */
    struct { uint8_t y, h, a, z, c; } col[TP_X];   /* this frame's columns: the middle, half the width, the wave from a to z,
                                          * c: 1 a copy, 2 the back, 4 a splice */
} tp;
static uint32_t tape_len(const brk_break_t *b) { return cyc_time() * b->rate / 44100u; }   /* a cycle, in the break's samples */
static void tape_hop(const brk_break_t *b, uint32_t at, float x)   /* the next piece; at: where the slow break is */
{
    uint32_t i, fresh, n = tape_len(b);
    int32_t pk = 0;
    tp.fed += 1.0f;
    fresh = tp.fed >= x;
    for (i = TP_N - 1u; i; i--)
        tp.at[i] = tp.at[i - 1u], tp.rep[i] = tp.rep[i - 1u], tp.up[i] = tp.up[i - 1u];
    if (fresh) {
        tp.fed = x > 1.0f && tp.fed < x + 1.0f ? tp.fed - x : 0.0f;
        tp.at[0] = at % b->len;
        tp.rep[0] = 0u;
        for (i = 0; i < 48u; i++) {
            int32_t v = b->pcm[(tp.at[0] + i * n / 48u) % b->len];
            pk = v > pk ? v : -v > pk ? -v : pk;
        }
        tp.up[0] = 1.0f / (5000.0f + 0.7f * (float)pk);
    } else if (tp.rep[0] < 255u)
        tp.rep[0]++;
}
static float tape_cycle(void) { return brk_log2f_c((float)cyc_time() * 0.05f) * 0.1505f; }   /* D-TIME, 0..1, by its doublings */
static float tape_wave(float t) { return brk_sin_turns(t); }   /* (one copy of it) */
static void tape_cols(const brk_break_t *b)   /* the frame's columns, from the head to the left edge */
{
    float w = 26.0f + 62.0f * tape_cycle(), step = (float)tape_len(b), line = set.cyc_poly ? 5.0f : 2.0f;
    int32_t i, j;
    for (i = 0; i < TP_X; i++) {
        float u = (float)i / w - tp.hop, amp = i < 90 ? (float)i * (1.0f / 90.0f) : 1.0f, f, tw, h, y, up;
        int32_t k = u < 0.0f ? 0 : 1 + (int32_t)u, lo = 0, hi = 0, i0, a, z;
        uint32_t back;
        if (k >= (int32_t)TP_N)
            k = (int32_t)TP_N - 1;
        f = u < 0.0f ? -u : 1.0f - (u - (float)(int32_t)u);
        tw = 1.0f - amp + amp * tape_wave(0.25f + (float)i * 0.00334f - tp.turn);   /* (flat at the head, turning from there) */
        y = (float)TP_CY + 22.0f * amp * tape_wave((float)i * 0.0051f - tp.sway);
        back = tw < 0.0f;
        h = (back ? -tw : tw) * 30.0f + 2.0f;
        i0 = (int32_t)tp.at[k] + (int32_t)(f * step);
        for (j = 0; j < 6; j++) {        /* (a few of the column's samples will do) */
            int32_t v = b->pcm[(uint32_t)(i0 + (int32_t)((float)j * step * 0.003f)) % b->len];
            lo = v < lo ? v : lo;
            hi = v > hi ? v : hi;
        }
        up = h * tp.up[k] * (back ? -1.0f : 1.0f);   /* (from behind it is upside down) */
        a = (int32_t)(y - up * (float)(back ? lo : hi));
        z = (int32_t)(y - up * (float)(back ? hi : lo));
        tp.col[i].y = (uint8_t)y;
        tp.col[i].h = (uint8_t)h;
        tp.col[i].a = (uint8_t)clamp(a, (int32_t)(y - h), (int32_t)(y + h));
        tp.col[i].z = (uint8_t)clamp(z, (int32_t)(y - h), (int32_t)(y + h));
        tp.col[i].c = (uint8_t)((tp.rep[k] ? 1u : 0u) | back << 1 | (k && (u - (float)(int32_t)u) * w < line ? 4u : 0u));
    }
}
static void tape_build(const brk_status_t *st, uint32_t now)   /* a frame on */
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    float x = st->stretch;
    uint32_t i;
    if (!b || !b->len)
        return;
    if (tp.since != ui.pad_since) {
        tp.since = ui.pad_since;
        tp.last = now;
        tp.hop = 0.0f;
        for (i = TP_N; i--;) {           /* (what came before: the break as it was) */
            tp.fed = 99.0f;
            tape_hop(b, (uint32_t)st->pos + b->len - i * (b->len >> 5), 1.0f);
        }
        tp.fed = 99.0f;
    }
    if (st->slice >= 0) {
        float go = (float)(now - tp.last > 100u ? 100u : now - tp.last) * 0.001f *
                   (3.2f + (x > 1.0f ? 1.1f * brk_log2f_c(x) : 0.0f) + 2.2f * (1.0f - tape_cycle()));
        tp.hop += go;
        tp.sway += go * 0.0875f;
        tp.turn += go * 0.0525f;
        tp.sway -= (float)(int32_t)tp.sway;
        tp.turn -= (float)(int32_t)tp.turn;
    }
    tp.last = now;
    if (tp.hop >= 1.0f) {
        tp.hop -= 1.0f;
        tape_hop(b, (uint32_t)st->pos, x);
    }
    tape_cols(b);
}
static void draw_tape(const brk_status_t *st)   /* in the view's own rows: always the whole area (pad_full) */
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    int32_t raw = pv_raw, i;
    char t[12];
    if (!b || !b->len)
        return;
    pv_raw = 1;
    for (i = 0; i < TP_X; i++) {
        int32_t x = TP_X - 1 - i, y = tp.col[i].y, h = tp.col[i].h;
        uint32_t copy = tp.col[i].c & 1u, back = tp.col[i].c & 2u;
        cv_rect(x, y - h, 1, 2 * h, back ? rgb_mix(C_AMB, C_BLACK, 236u) : copy ? rgb_mix(C_HI, C_BLACK, 216u) : C_BLOCK);
        if (tp.col[i].c & 4u)
            cv_rect(x, y - h, 1, 2 * h, back ? C_GRAY : C_WHITE);
        else
            cv_rect(x, tp.col[i].a, 1, tp.col[i].z - tp.col[i].a + 1, back ? (copy ? rgb_mix(C_AMB, C_BLACK, 130u) : C_GRAY)
                    : !copy ? C_WHITE : i < 120 ? C_HI : C_AMB);
        cv_rect(x, y - h, 1, 1, back ? C_DIM : C_AMB);
        cv_rect(x, y + h, 1, 1, back ? C_DIM : C_AMB);
    }
    cv_rect(TP_X, TP_CY - 40, 3, 80, C_WHITE);
    int_text(tp.rep[0] + 1, t);          /* which time this cycle is heard */
    cv_text(TP_X + 7, TP_CY - 7, &FONT_B, t, tp.rep[0] ? C_HI : C_WHITE);
    for (i = 0; i < 228; i += 2) {       /* the break, and where in it */
        int32_t h = 1 + (int32_t)wave_px[i * 240 / 228] / 4;
        cv_rect(6 + i, 139 - h, 1, 2 * h, C_DIM);
    }
    cv_rect(6 + (int32_t)(st->pos * 226.0f / (float)b->len), 131, 2, 16, C_WHITE);
    pv_raw = raw;
}
static void draw_fx_band(int pad, const brk_status_t *st, uint32_t now, int32_t top)
{
    const brk_padset_t *p = &set.pads;
    const brk_roll_params_t *rp = &p->roll[pad <= PAD_ROLL32 ? pad : 0];
    const brk_fx_t *f = &set.fx;
    char t[24];
    int32_t i, s = st->slice >= 0 ? st->slice : 0;
    uint32_t held = now - ui.pad_since;
    cv_strip(pv_num == 256 ? FX_BAND : top < 100 ? 50u : 48u);
    cv_oy = -top;                        /* (this band's rows of the picture) */
    t[0] = 0;
    text_cat(t, pad == PAD_TAPESTOP && scratching() ? "SCRATCH" : pad == PAD_TAPESTOP && choking() ? "CHOKE" : pad == PAD_HALF && doubling() ? "DOUBLE"
                : pad == PAD_HALF && set.half_mode >= 2u ? HALF_MODE_NAME[set.half_mode & 3u] : pad == PAD_GLITCH && set.glt_mode ? "CHROMATIC" : PAD_TITLE[pad]);
    if (pad <= PAD_ROLL32) {
        text_cat(t, " ");
        text_cat(t, BRK_ROLL_DIV_NAME[p->roll_div[pad] % BRK_ROLL_DIVS]);
    }
    cv_text(6, 0, &FONT_B, t, C_HI);
    if (pad == PAD_DUB) {
        const char *preset = BRK_DUB_PRESET_NAME[set.dub_preset[BRK_FX_SLOTS] % BRK_DUB_PRESETS];
        int32_t x = 42 + text_w(&FONT_T, preset);
        cv_text(42, 2, &FONT_T, preset, C_AMB);
        if (dub_is_edited(BRK_FX_SLOTS)) cv_text(x, 2, &FONT_T, "*", C_AMB);
    }
    if (pad == PAD_RANDOM)
        cv_text(12 + text_w(&FONT_B, t), 3, &FONT_XS, RND_MODE_NAME[set.rnd_mode % BRK_RND_MODES], C_GRAY);
    if (pad == PAD_HALF && cycling()) {
        char v[8];
        cv_text(12 + text_w(&FONT_B, t), 3, &FONT_XS, set.cyc_poly ? "POLY" : "MONO", C_GRAY);
        int_text((int32_t)(st->stretch * 100.0f + 0.5f), v);
        text_cat(v, "%");
        cv_text(234 - text_w(&FONT_B, v), 0, &FONT_B, v, C_WHITE);
    }
    if (pad == PAD_HALF && stretching() && set.stretch_release) {
        int32_t x = 12 + text_w(&FONT_B, t);
        cv_text(x, 3, &FONT_XS, "RELEASE", C_GRAY);
        cv_text(x + 5 + text_w(&FONT_XS, "RELEASE"), 3, &FONT_XS, STRETCH_TIME_NAME[set.stretch_release % STRETCH_TIMES], C_AMB);
    }
    switch (pad <= PAD_ROLL32 ? 0 : pad) {
    case 0: {                            /* ROLL: the caught slice again and again at its level, fading or
                                          * swelling, the hit lit */
        int32_t rs = st->roll_slice >= 0 ? st->roll_slice : s, cur = (int32_t)(st->roll_n % 8u);
        float g = (float)(rp->level ? rp->level : 100u) * 0.01f;
        for (i = 0; i < 8; i++) {
            fx_slice(rs, 4 + i * 29, 27, g, i == cur ? C_HI : C_DIM);
            g = rp->decay >= 0.0f ? g * (1.0f - rp->decay) : g + (1.0f - g) * -rp->decay;
            if (g < 0.02f)
                g = 0.02f;
        }
        int_text((int32_t)st->roll_n, t);
        text_cat(t, " HITS");
        cv_text(234 - text_w(&FONT_XS, t), 2, &FONT_XS, t, C_GRAY);
        break;
    }
    case PAD_REVERSE: {                  /* REVERSE: the break running backwards past a fixed playhead, chevrons */
        int32_t off = (int32_t)((float)held * 0.12f * p->rev_speed) % 240;
        for (i = 0; i < 240; i++) {
            uint32_t q = (uint32_t)(240 + off - i) % 240u;
            wave_draw_col(i, FX_MID, 28, wave_px[q], wave_lo[q], wave_mid[q], wave_hi[q],
                          24u, i < 120);
        }
        cv_rect(120, 20, 2, 76, C_WHITE);
        for (i = 0; i < 2; i++) {        /* two chevrons pointing left, sliding */
            int32_t cx = 40 + i * 22 - (int32_t)(held / 40u % 22u), r;
            for (r = 0; r < 9; r++)      /* ringed in the ground first: they stay readable on the bright wave */
                cv_rect(cx + r - 1, FX_MID - r - 2, 5, 4, C_BLACK), cv_rect(cx + r - 1, FX_MID + r - 1, 5, 4, C_BLACK);
            for (r = 0; r < 9; r++)
                cv_rect(cx + r, FX_MID - r - 1, 3, 2, C_WHITE), cv_rect(cx + r, FX_MID + r, 3, 2, C_WHITE);
        }
        break;
    }
    case PAD_GLITCH:                     /* GLITCH: the pattern's parts and what each does */
        if (set.glt_mode)
            draw_chromatic(now);
        else
            draw_glitch(st);
        break;
    case PAD_HALF: {                     /* HALF SPEED: HALF, DOUBLE or pitch-preserving STRETCH */
        if (doubling()) {
            draw_double(st, held);
            break;
        }
        if (stretching()) {
            draw_tunnel();
            break;
        }
        if (cycling()) {
            draw_tape(st);
            break;
        }
        int32_t off = (int32_t)((float)held * 0.05f * p->half_speed);
        for (i = 0; i < 240; i++) {
            uint32_t q = (uint32_t)((i + off) / 2) % 240u;
            wave_draw_col(i, FX_MID, 28, wave_px[q], wave_lo[q], wave_mid[q], wave_hi[q],
                          24u, (i / 2) % 2u != 0u);
        }
        times_text(p->half_speed, t);
        cv_text(234 - text_w(&FONT_B, t), 0, &FONT_B, t, C_WHITE);
        break;
    }
    case PAD_TAPESTOP: {                 /* TAPE STOP: two reels slowing to a stop, the tape between them */
        int32_t k;
        if (scratching()) {
            draw_scratch(st, held);
            break;
        }
        if (choking()) {                 /* the clamp: two jaws shut on the break and hold it flat, each hit kicks them open */
            const brk_break_t *bk = brk_get_break_ctx(ch_engine);
            uint32_t m = cho_pool();
            int32_t since = (int32_t)(now - cho.hit_ms), shut = clamp((int32_t)held * 256 / 110, 0, 256);
            int32_t kick = m ? clamp(256 - since * 256 / 220, 0, 256) : 0, gap, x, at;
            const char *a = !m ? "NO CHOKE SHOTS" : cho.key >= 0 ? lyS[cho.key].name : "";   /* (the one that sounds, not a repeat on its way) */
            gap = text_w(&FONT_B, a) / 2 + 8;
            gap = gap < 46 ? 46 : gap;   /* (shut: as wide as the name) */
            kick = kick * kick / 256;
            gap = 120 - (120 - gap - 34 * kick / 256) * shut / 256;
            gap = gap > 120 ? 120 : gap;
            at = bk && bk->len ? (int32_t)(st->pos * 240.0f / (float)bk->len) : 0;
            for (x = -gap + 2; x < gap; x += 4) {   /* the break going by, under what plays */
                int32_t h = (int32_t)wave_px[(uint32_t)(at + x + 480) % 240u] * 3 * (256 - shut) / 512;
                cv_rect(120 + x, 58 - h, 2, 2 * h + 1, C_GRAY);
            }
            for (k = 0; k < 2; k++) {
                int32_t e = k ? 120 + gap : 120 - gap, j;
                cv_rect(k ? e : 0, 22, 120 - gap, 72, kick > 128 ? C_WHITE : C_HI);
                if (gap < 115)
                    for (j = 0; j < 6; j++)   /* its teeth */
                        cv_rect(k ? e : e - 5, 26 + j * 12, 5, 5, C_BLACK);
            }
            if (shut > 128) {
                int32_t w = text_w(&FONT_B, a);
                cv_rect(116 - w / 2, 22, w + 8, 72, C_BLACK);
                cv_text(120 - w / 2, 58 - FONT_B.h / 2, &FONT_B, a, !m ? C_GRAY : kick > 76 ? C_WHITE : C_HI);
                if (!m)
                    cv_text(120 - text_w(&FONT_T, "ARP: K4 BREAK") / 2, 72, &FONT_T, "ARP: K4 BREAK", C_AMB);
            }
            break;
        }
        for (k = 0; k < 2; k++) {
            int32_t cx = k ? 176 : 64, j;
            fx_ring(cx, FX_MID + 2, 30, C_GRAY);
            fx_ring(cx, FX_MID + 2, 6, C_HI);
            for (j = 0; j < 3; j++) {    /* the spokes, turning with the tape */
                fx_spoke(cx, FX_MID + 2, ui.reel + (float)j / 3.0f + (k ? 0.1f : 0.0f), 0, 27, C_HI);
            }
        }
        {
            int32_t ty = pv_y(FX_MID + 2) + fx_r(30);   /* the tape under the reels */
            pv_raw = 1;
            cv_rect(64, ty, 112, 2, C_GRAY);
            pv_raw = 0;
        }
        pct_text(st->tape, t);
        cv_text(120 - text_w(&FONT_XS, t) / 2, 22, &FONT_XS, t, C_WHITE);
        break;
    }
    case PAD_GATE: {                     /* GATE: the bar's gates, open part lit, the one playing bright */
        int32_t cells = 8 << (p->gate_div % BRK_GATE_DIVS), w = 236 / cells, curc;
        float pos = (float)(st->step < 0 ? 0 : st->step % 16) + st->phase;
        curc = (int32_t)(pos * (float)cells / 16.0f) % cells;
        for (i = 0; i < cells; i++) {
            int32_t open = (int32_t)((float)(w - 1) * p->gate_len);
            cv_rect(2 + i * w, 34, w - 1, 48, C_BLOCK);
            cv_rect(2 + i * w, 34, open < 1 ? 1 : open, 48, i == curc ? (st->gate > 0.5f ? C_WHITE : C_HI) : C_AMB);
        }
        break;
    }
    case PAD_RANDOM:                     /* RANDOM: by its MODE, the wheel, the jumps or the reels */
        rnd_track(st);
        if (set.rnd_mode % BRK_RND_MODES == RND_DRIFT)
            draw_rnd_arcs(st);
        else if (set.rnd_mode % BRK_RND_MODES == RND_TWIST)
            draw_rnd_reels(st, held);
        else
            draw_rnd_wheel(st);
        break;
    case PAD_FILTER: {                   /* FILTER: the response curve, its cutoff sliding to the target */
        float dj = brk_fx_dj_now_ctx(ch_fx), xc = dj > 0.0f ? dj * 220.0f + 10.0f : (1.0f + dj) * 220.0f + 10.0f;
        float res = f->flt_res;
        for (i = 0; i < 240; i++) {
            float x = (float)i, d = dj > 0.0f ? xc - x : x - xc, y;
            y = d < 0.0f ? 1.0f : 1.0f / (1.0f + d * d * 0.004f);   /* past the cutoff: falls away */
            if (d > -12.0f && d < 12.0f)
                y += res * 0.8f * (1.0f - brk_absf(d) / 12.0f);     /* the resonance's bump */
            {
                int32_t h = (int32_t)(y * 34.0f);
                cv_rect(i, 92 - h, 1, h, i % 2 ? C_AMB : C_HI);
            }
        }
        cv_rect((int32_t)xc, 22, 2, 72, C_WHITE);
        dj_text(dj, t);
        cv_text(234 - text_w(&FONT_XS, t), 2, &FONT_XS, t, C_WHITE);
        break;
    }
    case PAD_DUB: {                      /* blue source transient, amber repeats: pad-only duotone delay view */
        static const float SP[BRK_DLY_DIVS] = {1, 2, 3, 4, 6, 8, 4.0f / 3.0f, 8.0f / 3.0f};
        brk_dub_params_t dp;
        const brk_dub_params_t *d = dub_at(BRK_FX_SLOTS, &dp);
        float tempo = (float)set.tempo_x10 * 0.1f, step_ms = 60000.0f / (tempo * 4.0f);
        float cap = brk_fx_dub_capped_ms_ctx(ch_fx, BRK_DUB_PAD);
        float per = cap > 0.0f ? cap : step_ms * SP[d->division % BRK_DLY_DIVS];
        float fb = brk_clampf(d->feedback, 0.0f, 0.98f);
        float level = brk_clampf(brk_fx_dub_level_ctx(ch_fx, BRK_DUB_PAD), 0.0f, 1.0f);
        int32_t cy = 55, spacing = 34 + (int32_t)(brk_clampf(per / 344.0f, 0.0f, 1.0f) * 7.0f);
        uint32_t echoes = 4u;
        if (!brk_fx_dub_available_ctx(ch_fx, BRK_DUB_PAD)) {
            cv_text(5, 24, &FONT_XS, "DUB MEMORY UNAVAILABLE", th_warn);
            break;
        }
        cv_text(5, 24, &FONT_XS, d->freeze ? "FREEZE" : "SOURCE", d->freeze ? C_WHITE : C_ICE);
        cv_text(234 - text_w(&FONT_XS, d->freeze ? "HELD" : "ECHO"), 24, &FONT_XS,
                d->freeze ? "HELD" : "ECHO", d->freeze ? C_WHITE : C_AMB);
        t[0] = 0;
        text_cat(t, "TIME ");
        text_cat(t, BRK_DLY_DIV_NAME[d->division % BRK_DLY_DIVS]);
        cv_text(120 - text_w(&FONT_XS, t) / 2, 24, &FONT_XS, t, C_GRAY);
        if (cap > 0.0f) {
            t[0] = 0;
            text_cat(t, "CAP ");
            int_text((int32_t)(cap + 0.5f), t + 4);
            text_cat(t, "MS");
            cv_text(120 - text_w(&FONT_XS, t) / 2, 35, &FONT_XS, t, th_warn);
        }
        /* One clear source transient in blue; every repeat is the same hit in amber, quieter each time. */
        cv_rect(7, cy, 226, 1, C_LINE);
        fx_echo_slice(s, 8, 38, cy, 26, 1.0f, C_ICE);
        for (i = 0; i < (int32_t)echoes; i++) {
            float decay = 1.0f, brightness;
            int32_t j, x = 54 + i * spacing;
            uint16_t col;
            for (j = 0; j <= i; j++) decay *= fb;
            brightness = decay * brk_clampf(d->tone + (1.0f - d->tone) * (1.0f - (float)i / (float)echoes),
                                              0.12f, 1.0f);
            col = rgb_mix(C_BLACK, C_AMB, (uint32_t)(brightness * 220.0f));
            cv_rect(x + 12, 34, 1, 48, rgb_mix(C_BLACK, C_AMB, (uint32_t)(brightness * 100.0f)));
            fx_echo_slice(s, x, 25, cy, 21, brightness, col);
            cv_rect(x + 11, 90, 3, 3, col);
        }
        cv_rect(8, 90, 39, 3, C_ICE);
        cv_rect(8, 98, 224, 2, C_BLOCK);
        cv_rect(8, 98, (int32_t)(224.0f * level), 2, d->freeze ? C_WHITE : C_AMB);
        cv_text(8, 84, &FONT_XS, "DRY", C_ICE);
        cv_text(208, 84, &FONT_XS, "WET", C_AMB);
        break;
    }
    default: break;
    }
    cv_oy = 0;
    cv_blit(0, (uint32_t)((pv_num == 256 ? FX_Y : 44) + top));
}

/* (drawn in bands: the canvas is 60 rows; under the waveform two of FX_BAND, the whole area 50, 50 and 48) */
static int key_full(void);              /* (mixer.c: no waveform on the screen) */
static int pad_full(int pad) { return pad == PAD_DUB || (pad == PAD_HALF && set.half_mode >= 2u); }   /* these take the
                                          * whole area whatever the page, the waveform's rows with it */
static void draw_fx(int pad, const brk_status_t *st, uint32_t now)
{
    int32_t full = key_full() || pad_full(pad), k;
    if (pad == PAD_HALF && stretching())
        tunnel_build(st, now);
    if (pad == PAD_HALF && cycling())
        tape_build(st, now);
    pv_num = full ? (148 - PV_TOP) * 256 / (96 - PV_TOP) : 256;   /* (Q8: 431, 128 rows for 76) */
    pv_rs = full ? 358 : 256;            /* (the round things 1.4 times: the wheel keeps clear of its slice) */
    for (k = 0; k < (full ? 3 : 2); k++)
        draw_fx_band(pad, st, now, full ? k * 50 : k * FX_BAND);
    pv_num = pv_rs = 256;
}
#undef cv_rect
#undef cv_text
#undef cv_text2
#undef wave_draw_col
