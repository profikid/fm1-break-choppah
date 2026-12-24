/* SPDX-License-Identifier: MPL-2.0 */
/* EDIT: the bass. CH_BASS_SUBWAY (app.h, on): SUBWAY, docs/PRD_BASS.md v2 (sections, each engine's sound kept, the
 * scale on the white keys, the tunnel); off: v1's compact page. The SDK stays UI- and hardware-agnostic.
 * (Part of app.c's unity: after common.c.) */
#if CH_BASS_SUBWAY
enum { BSEC_ENGINE, BSEC_TONE, BSEC_ENV, BSEC_MOD, BSEC_MIX, BSEC_N };
static const char *const BSEC_NAME[BSEC_N] = {"ENGINE", "TONE", "ENV", "MOD", "MIX"};
static const char *const BASS_ENGINE_NAME[BASS_ENGINE_COUNT] = {"SUB", "808", "REESE", "ACID", "FM", "FOLD"};
static const char *const BASS_TONE_NAME[BASS_ENGINE_COUNT][3] = {
    {"SHAPE", "OCT SUB", "PUNCH"}, {"DROP", "DROP TIME", "CLICK"}, {"CUTOFF", "DETUNE", "RES"},
    {"CUTOFF", "RES", "ENV"}, {"RATIO", "INDEX", "OCT SUB"}, {"FOLD", "FOLD MOD", "OCT SUB"}};
enum { BSC_MINOR, BSC_PHRYGIAN, BSC_DORIAN, BSC_CHROMATIC, BSC_N };
static const char *const BASS_SCALE_NAME[BSC_N] = {"MINOR", "PHRYGIAN", "DORIAN", "CHROMATIC"};
static const uint8_t BASS_SCALE[3][7] = {{0, 2, 3, 5, 7, 8, 10}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 9, 10}};
#define BASS_RATES 8u
static const char *const BASS_RATE_NAME[BASS_RATES] = {"1/1", "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
static const float BASS_RATE_BEATS[BASS_RATES] = {4.0f, 2.0f, 1.0f, 0.5f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f};
static const char *const BASS_TARGET_NAME[3] = {"TONE", "PITCH", "AMP"};
static const char *const BASS_SHAPE_NAME[4] = {"SINE", "SAW", "SQUARE", "RANDOM"};
static const char NOTE_NAME[12][3] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

static struct {
    uint16_t held;                       /* the white keys down */
    uint8_t order[16], n;                /* the order they went down (the last held sounds) */
    int16_t note;                        /* the MIDI note sounding, -1 none */
    int16_t key;                         /* its key */
    uint8_t sent[1 + 8 + BASS_ENGINE_COUNT * 12];   /* what was sent last (bass_ui_poll sends again on a change) */
    uint16_t sent_tempo;
    uint8_t portal;                      /* (the screen: a new engine on its way) */
} bsu;

static uint8_t *bass_val(uint32_t sec, uint32_t k)   /* the byte knob k edits in section sec (0: none) */
{
    uint32_t e = set.bass_engine % BASS_ENGINE_COUNT;
    if (sec == BSEC_TONE) return &set.bass_p[e].tone[k];
    if (sec == BSEC_ENV) return &set.bass_p[e].env[k];
    if (sec == BSEC_MOD) return k == 0u ? &set.bass_p[e].rate : k == 1u ? &set.bass_p[e].depth
                              : k == 2u ? &set.bass_p[e].target : &set.bass_p[e].shape;
    if (sec == BSEC_MIX) return k == 0u ? &set.bass_level : k == 1u ?
#if CH_BUSES
                              &set.fxb.src[1]
#else
                              &set.rt_wet[1]
#endif
                              : k == 2u ? &set.rt_send[1] : &set.bass_duck;
    return k == 1u ? &set.bass_oct : k == 2u ? &set.bass_scale : k == 3u ? &set.bass_glide : &set.bass_engine;
}
static const char *bass_knob_name(uint32_t k)
{
    static const char *const N[BSEC_N][4] = {{"ENGINE", "OCTAVE", "SCALE", "GLIDE"}, {"", "", "", "DRIVE"},
                                             {"ATTACK", "DECAY", "SUSTAIN", "RELEASE"}, {"RATE", "DEPTH", "TARGET", "SHAPE"},
                                             {"LEVEL", CH_BUSES ? "BUS" : "WET", "SEND", "DUCK"}};
    uint32_t s = set.bass_sec % BSEC_N;
    if (s == BSEC_TONE && k < 3u)
        return BASS_TONE_NAME[set.bass_engine % BASS_ENGINE_COUNT][k];
    return N[s][k & 3u];
}
static int bass_knob_on(uint32_t k)       /* off-state (design system 3.1.2): the feature off, still editable */
{
    uint32_t s = set.bass_sec % BSEC_N, e = set.bass_engine % BASS_ENGINE_COUNT;
    if (s == BSEC_MOD && k != 1u)
        return set.bass_p[e].depth > 0u;
    if (s == BSEC_MIX && k == 2u)
        return set.rt_send[1] > 0u || set.rt_wet[1] > 0u;
    return 1;
}
static void bass_ms_text(float ms, char *t)    /* 12 MS, 0.45 S */
{
    if (ms < 1000.0f) {
        int_text((int32_t)(ms + 0.5f), t);
        text_cat(t, " MS");
    } else {
        int32_t c = (int32_t)(ms * 0.1f + 0.5f);   /* (hundredths of a second) */
        char d[8];
        int_text(c / 100, t);
        text_cat(t, ".");
        d[0] = (char)('0' + c / 10 % 10);
        d[1] = (char)('0' + c % 10);
        d[2] = 0;
        text_cat(t, d);
        text_cat(t, " S");
    }
}
static void bass_ui_value(int knob, char *t)
{
    uint32_t s = set.bass_sec % BSEC_N, k = (uint32_t)knob & 3u, e = set.bass_engine % BASS_ENGINE_COUNT, v;
    t[0] = 0;
    if (knob < 0 || knob > 3) return;
    v = *bass_val(s, k);
    if (s == BSEC_ENGINE) {
        if (k == 0u) text_cat(t, BASS_ENGINE_NAME[e]);
        else if (k == 1u) { text_cat(t, "C"); int_text((int32_t)v + 1, t + 1); }
        else if (k == 2u) text_cat(t, BASS_SCALE_NAME[v % BSC_N]);
        else if (!v) text_cat(t, "OFF");
        else bass_ms_text(4.0f + (float)v * 3.96f, t);
    } else if (s == BSEC_TONE && k == 0u && e == BASS_ENGINE_FM) {
        int32_t r = 10 + (int32_t)v * 30 / 100;   /* (x1.0 .. x4.0, tenths) */
        char d[4];
        text_cat(t, "X");
        int_text(r / 10, t + 1);
        text_cat(t, ".");
        d[0] = (char)('0' + r % 10);
        d[1] = 0;
        text_cat(t, d);
    } else if (s == BSEC_ENV && k == 0u)
        bass_ms_text(1.5f + (float)v * 4.985f, t);
    else if (s == BSEC_ENV && k == 1u)
        bass_ms_text(25.0f + (float)v * 13.5f, t);
    else if (s == BSEC_ENV && k == 3u)
        bass_ms_text(8.0f + (float)v * 11.0f, t);
    else if (s == BSEC_MOD && k != 1u)
        text_cat(t, k == 0u ? BASS_RATE_NAME[v % BASS_RATES] : k == 2u ? BASS_TARGET_NAME[v % 3u] : BASS_SHAPE_NAME[v & 3u]);
    else if ((s == BSEC_MOD && k == 1u) || (s == BSEC_MIX && k == 3u)) {
        if (!v) text_cat(t, "OFF");
        else { int_text((int32_t)v, t); text_cat(t, "%"); }
    }
#if CH_BUSES
    else if (s == BSEC_MIX && k == 1u)
        text_cat(t, src_bus_name(v));
#else
    else if (s == BSEC_MIX && k == 1u && !v)
        text_cat(t, "AROUND");
#endif
    else {
        int_text((int32_t)v, t);
        text_cat(t, "%");
    }
}

/* the sound into the voice: the engine's bytes as the SDK's fields (PRD_BASS 2.1) */
static void bass_ui_send(void)
{
    uint32_t e = set.bass_engine % BASS_ENGINE_COUNT;
    const uint8_t *t = set.bass_p[e].tone, *v = set.bass_p[e].env;
    bass_params_t p;
    bass_mod_t m;
    float f0 = (float)t[0] * 0.01f, f1 = (float)t[1] * 0.01f, f2 = (float)t[2] * 0.01f;
    memset(&m, 0, sizeof m);
    p.tone = 0.58f; p.resonance = 0.25f; p.modulation = 0.35f; p.detune = 0.24f;
    p.accent = 0.35f; p.fold = 0.35f; p.sub = 0.25f;
    p.decay = (float)v[1] * 0.01f;
    p.sustain = (float)v[2] * 0.01f;
    p.release = (float)v[3] * 0.01f;
    p.drive = (float)t[3] * 0.01f;
    p.glide = (float)set.bass_glide * 0.01f;
    if (e == BASS_ENGINE_SUB) { p.sub = f0; m.sub_octave = f1; p.tone = f2; }
    else if (e == BASS_ENGINE_808) { p.modulation = f0; p.tone = f1; p.accent = f2; }
    else if (e == BASS_ENGINE_REESE) { p.tone = f0; p.detune = f1; p.resonance = f2; }
    else if (e == BASS_ENGINE_ACID) { p.tone = f0; p.resonance = f1; p.modulation = f2; }
    else if (e == BASS_ENGINE_FM) { p.tone = f0; p.modulation = f1; m.sub_octave = f2; }
    else { p.fold = f0; p.modulation = f1; m.sub_octave = f2; }
    m.attack = (float)v[0] * 0.01f;
    m.lfo_depth = (float)set.bass_p[e].depth * 0.01f;
    m.lfo_target = (uint8_t)(set.bass_p[e].target % 3u);
    m.lfo_shape = (uint8_t)(set.bass_p[e].shape & 3u);
    m.lfo_hz = (float)set.tempo_x10 * (1.0f / 600.0f) / BASS_RATE_BEATS[set.bass_p[e].rate % BASS_RATES];
    m.legato = set.bass_glide > 0u;
    bass_command_cfg((bass_engine_t)e, &p, &m, BASS_RATE_BEATS[set.bass_p[e].rate % BASS_RATES]);
}
static void bass_ui_poll(void)           /* every frame: anything of the bass's settings changed (a knob, a load, RESET
                                          * ALL, a restore, the tempo) goes to the voice */
{
    const uint8_t *a = &set.bass_engine;
    if (!ch_bass)
        return;
    if (!memcmp(bsu.sent + 1, a, 8u) && !memcmp(bsu.sent + 9, set.bass_p, sizeof set.bass_p) && bsu.sent[0] &&
        bsu.sent_tempo == set.tempo_x10)
        return;
    if (bsu.sent[0] && bsu.sent[1] != set.bass_engine)
        bsu.portal = 1u;                  /* (SUBWAY: the new engine's gate) */
    bsu.sent[0] = 1u;
    memcpy(bsu.sent + 1, a, 8u);
    memcpy(bsu.sent + 9, set.bass_p, sizeof set.bass_p);
    bsu.sent_tempo = set.tempo_x10;
    bass_ui_send();
}
_Static_assert(offsetof(settings_t, bass_rsv) - offsetof(settings_t, bass_engine) == 7u &&
               sizeof(((settings_t *)0)->bass_p) == BASS_ENGINE_COUNT * 12u, "bass_ui_poll copies these as bytes");
static void bass_ui_init(void)
{
    bsu.held = 0u;
    bsu.n = 0u;
    bsu.note = bsu.key = -1;
    bsu.sent[0] = 0u;
}
static uint8_t bass_key_note(uint32_t k)  /* white key k's note in the scale, from C of the octave */
{
    uint32_t base = 24u + 12u * (set.bass_oct > 3u ? 3u : set.bass_oct), sc = set.bass_scale % BSC_N;
    if (sc == BSC_CHROMATIC)
        return (uint8_t)(base + k);
    return (uint8_t)(base + 12u * (k / 7u) + BASS_SCALE[sc][k % 7u]);
}
static void note_text(int32_t n, char *t)
{
    t[0] = 0;
    if (n < 0) { text_cat(t, "-"); return; }
    text_cat(t, NOTE_NAME[n % 12]);
    int_text(n / 12 - 1, t + (t[1] ? 2 : 1));
}
static void bass_sound(int32_t key)       /* the key held last sounds (legato in the voice when GLIDE is on) */
{
    char t[8];
    if (key < 0) {
        bsu.note = bsu.key = -1;
#if CH_BASS_SESSION
        bass_command_note_snap(0u, 0u, 1u);  /* (on the keys' SNAP while playing, as the break's keys) */
        rc_bass(-1, 0u);
#else
        bass_command_note(0u, 0u);
#endif
        return;
    }
    bsu.key = (int16_t)key;
    bsu.note = bass_key_note((uint32_t)key);
#if CH_BASS_SESSION
    bass_command_note_snap((uint8_t)bsu.note, 110u, 1u);
    rc_bass(bsu.note, 0u);
#else
    bass_command_note((uint8_t)bsu.note, 110u);
#endif
    note_text(bsu.note, t);
    app_say("NOTE", t);
}
static void bass_ui_release_all(void)
{
    if (bsu.held) {
        bsu.held = 0u;
        bsu.n = 0u;
        bass_sound(-1);
    }
}
static void bass_ui_key(uint32_t key, int down)
{
    uint16_t bit;
    uint32_t i, j;
    if (key >= 16u) return;
    bit = (uint16_t)(1u << key);
    if (down) {
        if (bsu.held & bit) return;
        bsu.held |= bit;
        if (bsu.n < 16u) bsu.order[bsu.n++] = (uint8_t)key;
        bass_sound((int32_t)key);
    } else if (bsu.held & bit) {
        bsu.held &= (uint16_t)~bit;
        for (i = 0; i < bsu.n; i++)
            if (bsu.order[i] == key) {
                for (j = i + 1u; j < bsu.n; j++)
                    bsu.order[j - 1u] = bsu.order[j];
                bsu.n--;
                break;
            }
        bass_sound(bsu.n ? (int32_t)bsu.order[bsu.n - 1u] : -1);
    }
}
static void bass_say_sec(void)
{
    app_say("BASS", BSEC_NAME[set.bass_sec % BSEC_N]);
}
static void bass_ui_walk(int32_t d)      /* SELECT: the sections, stopping at the ends */
{
    int32_t s = (int32_t)(set.bass_sec % BSEC_N) + (d > 0 ? 1 : -1);
    if (s < 0 || s >= (int32_t)BSEC_N)
        return;
    set.bass_sec = (uint8_t)s;
    bass_say_sec();
}
static void bass_ui_edit(void)           /* EDIT again: the next section, round */
{
    set.bass_sec = (uint8_t)((set.bass_sec + 1u) % BSEC_N);
    bass_say_sec();
}
static void bass_ui_engine_turn(int32_t d)   /* K1 on ENGINE, PRESETS anywhere: the engine, round (each its own sound) */
{
    int32_t e = ((int32_t)(set.bass_engine % BASS_ENGINE_COUNT) + (d > 0 ? 1 : (int32_t)BASS_ENGINE_COUNT - 1)) %
                (int32_t)BASS_ENGINE_COUNT;
    set.bass_engine = (uint8_t)e;
    app_say("ENGINE", BASS_ENGINE_NAME[e]);
    changed();
}
static void bass_ui_oct(int32_t d)       /* OCT- / OCT+ on EDIT: the scale's octave */
{
    char t[4] = "C";
    int32_t o = (int32_t)set.bass_oct + (d > 0 ? 1 : -1);
    if (o < 0 || o > 3)
        return;
    set.bass_oct = (uint8_t)o;
    int_text(o + 1, t + 1);
    app_say("OCTAVE", t);
    changed();
}
static void bass_ui_turn(int knob, int32_t d)
{
    uint32_t s = set.bass_sec % BSEC_N, k = (uint32_t)knob & 3u;
    uint8_t *v;
    char t[16];
    int32_t x;
    if (knob < 0 || knob > 3 || !d) return;
    if (s == BSEC_ENGINE && k == 0u) {
        bass_ui_engine_turn(d);
        return;
    }
    v = bass_val(s, k);
    x = (int32_t)*v;
    if (s == BSEC_ENGINE && k == 1u)
        x = clamp(x + (d > 0 ? 1 : -1), 0, 3);
    else if (s == BSEC_ENGINE && k == 2u)
        x = (x + (d > 0 ? 1 : (int32_t)BSC_N - 1)) % (int32_t)BSC_N;
    else if (s == BSEC_MOD && k == 0u)
        x = clamp(x + (d > 0 ? 1 : -1), 0, (int32_t)BASS_RATES - 1);
    else if (s == BSEC_MOD && k == 2u)
        x = (x + (d > 0 ? 1 : 2)) % 3;
    else if (s == BSEC_MOD && k == 3u)
        x = (x + (d > 0 ? 1 : 3)) % 4;
    else
        x = clamp(x + d * 2, 0, 100);
#if CH_BUSES
    if (s == BSEC_MIX && k == 1u)
        src_bus_turn(v, d);
    else
#endif
    *v = (uint8_t)x;
    bass_ui_value(knob, t);
    app_say(bass_knob_name(k), t);
    changed();
}
static const char *bass_ui_knob(uint32_t i, char *t)   /* the screen reader's foot: knob i's name and value */
{
    bass_ui_value((int)i, t);
    return bass_knob_name(i);
}
#include "subway.c"
#else
/* (CH_BASS_SUBWAY off: v1's compact bass page, PR #270) */
static bass_engine_t bass_ui_engine;
static bass_params_t bass_ui_params;
static uint16_t bass_ui_held;
static uint8_t bass_ui_order[16], bass_ui_order_count;
static uint8_t bass_ui_more;

static const char *const BASS_ENGINE_NAME[BASS_ENGINE_COUNT] = {
    "SUB", "808", "REESE", "ACID", "FM", "FOLD"
};
static const uint8_t BASS_PRIMARY[BASS_ENGINE_COUNT][3] = {
    {0, 1, 11}, {5, 1, 6}, {0, 7, 6}, {0, 4, 5}, {0, 5, 1}, {10, 5, 6}
};
static const uint8_t BASS_MORE[BASS_ENGINE_COUNT][3] = {
    {2, 3, 6}, {2, 3, 8}, {4, 8, 6}, {1, 9, 8}, {2, 3, 8}, {2, 3, 1}
};
static const char *const BASS_PARAM_NAME[BASS_PARAMETER_COUNT] = {
    "TONE", "DECAY", "SUSTAIN", "RELEASE", "RESONANCE", "MODULATION",
    "DRIVE", "DETUNE", "GLIDE", "ACCENT", "FOLD", "SUB MIX"
};
static const uint8_t BASS_KEY_NOTE[16] = {
    36, 38, 40, 41, 43, 45, 47, 48, 50, 52, 53, 55, 57, 59, 60, 62
};
static const char BASS_NOTE_NAME[16][3] = {
    "C2", "D2", "E2", "F2", "G2", "A2", "B2", "C3",
    "D3", "E3", "F3", "G3", "A3", "B3", "C4", "D4"
};
static const char *bass_ui_param_name(uint8_t index)
{
    if (bass_ui_engine == BASS_ENGINE_SUB && index == 0u) return "ATTACK";
    if (bass_ui_engine == BASS_ENGINE_808 && index == 5u) return "PITCH DROP";
    if ((bass_ui_engine == BASS_ENGINE_REESE || bass_ui_engine == BASS_ENGINE_ACID) && index == 0u) return "CUTOFF";
    if (bass_ui_engine == BASS_ENGINE_ACID && index == 5u) return "ENV DEPTH";
    if (bass_ui_engine == BASS_ENGINE_FM && index == 0u) return "RATIO";
    if (bass_ui_engine == BASS_ENGINE_FM && index == 5u) return "FM INDEX";
    if (bass_ui_engine == BASS_ENGINE_FOLD && index == 5u) return "FOLD MOD";
    return BASS_PARAM_NAME[index];
}

static float *bass_ui_param(uint8_t index)
{
    switch (index) {
    case 0: return &bass_ui_params.tone;
    case 1: return &bass_ui_params.decay;
    case 2: return &bass_ui_params.sustain;
    case 3: return &bass_ui_params.release;
    case 4: return &bass_ui_params.resonance;
    case 5: return &bass_ui_params.modulation;
    case 6: return &bass_ui_params.drive;
    case 7: return &bass_ui_params.detune;
    case 8: return &bass_ui_params.glide;
    case 9: return &bass_ui_params.accent;
    case 10: return &bass_ui_params.fold;
    default: return &bass_ui_params.sub;
    }
}
static void bass_ui_defaults(bass_engine_t engine)
{
    bass_ui_params.tone = 0.58f;
    bass_ui_params.decay = 0.48f;
    bass_ui_params.sustain = 0.0f;
    bass_ui_params.release = 0.18f;
    bass_ui_params.resonance = 0.25f;
    bass_ui_params.modulation = 0.35f;
    bass_ui_params.drive = 0.12f;
    bass_ui_params.detune = 0.24f;
    bass_ui_params.glide = 0.0f;
    bass_ui_params.accent = 0.35f;
    bass_ui_params.fold = 0.35f;
    bass_ui_params.sub = 0.25f;
    if (engine == BASS_ENGINE_SUB) {
        bass_ui_params.tone = 0.28f; bass_ui_params.decay = 0.72f; bass_ui_params.sub = 0.65f;
    } else if (engine == BASS_ENGINE_808) {
        bass_ui_params.tone = 0.18f; bass_ui_params.decay = 0.62f; bass_ui_params.sub = 0.0f;
    } else if (engine == BASS_ENGINE_REESE) {
        bass_ui_params.tone = 0.52f; bass_ui_params.detune = 0.42f; bass_ui_params.drive = 0.28f;
    } else if (engine == BASS_ENGINE_ACID) {
        bass_ui_params.tone = 0.42f; bass_ui_params.resonance = 0.72f; bass_ui_params.modulation = 0.68f;
    } else if (engine == BASS_ENGINE_FM) {
        bass_ui_params.tone = 0.5f; bass_ui_params.modulation = 0.48f; bass_ui_params.decay = 0.55f;
    } else if (engine == BASS_ENGINE_FOLD) {
        bass_ui_params.tone = 0.45f; bass_ui_params.fold = 0.62f; bass_ui_params.drive = 0.2f;
    }
}
static void bass_ui_send(void)
{
    bass_command_config(bass_ui_engine, &bass_ui_params);
}
static void bass_ui_init(void)
{
    bass_ui_engine = BASS_ENGINE_SUB;
    bass_ui_held = 0u;
    bass_ui_order_count = 0u;
    bass_ui_more = 0u;
    bass_ui_defaults(bass_ui_engine);
    bass_ui_send();
}
static void bass_ui_bank_turn(int32_t delta)
{
    if (!delta) return;
    bass_ui_more ^= 1u;
    app_say("PARAM BANK", bass_ui_more ? "MORE" : "MAIN");
    redraw_bf();
}
static void bass_ui_release_all(void)
{
    if (bass_ui_held) {
        bass_ui_held = 0u;
        bass_ui_order_count = 0u;
        bass_command_note(0u, 0u);
    }
}
static void bass_ui_key(uint32_t key, int down)
{
    uint16_t bit;
    uint32_t i, j;
    if (key >= 16u) return;
    bit = (uint16_t)(1u << key);
    if (down) {
        if (bass_ui_held & bit) return;
        bass_ui_held |= bit;
        if (bass_ui_order_count < 16u) bass_ui_order[bass_ui_order_count++] = (uint8_t)key;
        bass_command_note(BASS_KEY_NOTE[key], 110u);
        app_say("BASS NOTE", BASS_NOTE_NAME[key]);
    } else if (bass_ui_held & bit) {
        bass_ui_held &= (uint16_t)~bit;
        for (i = 0; i < bass_ui_order_count; i++) {
            if (bass_ui_order[i] == key) {
                for (j = i + 1u; j < bass_ui_order_count; j++)
                    bass_ui_order[j - 1u] = bass_ui_order[j];
                bass_ui_order_count--;
                break;
            }
        }
        if (bass_ui_order_count) {
            uint8_t last = bass_ui_order[bass_ui_order_count - 1u];
            bass_command_note(BASS_KEY_NOTE[last], 110u);
            app_say("BASS NOTE", BASS_NOTE_NAME[last]);
        } else
            bass_command_note(0u, 0u);
    }
}
static void bass_ui_turn(int knob, int32_t delta)
{
    uint8_t index;
    if (knob < 0 || knob > 3 || !delta) return;
    if (knob == 0) {
        int32_t next = ((int32_t)bass_ui_engine + delta) % BASS_ENGINE_COUNT;
        if (next < 0) next += BASS_ENGINE_COUNT;
        bass_ui_engine = (bass_engine_t)next;
        bass_ui_defaults(bass_ui_engine);
        bass_ui_send();
        app_say("BASS ENGINE", BASS_ENGINE_NAME[bass_ui_engine]);
    } else {
        const uint8_t *map = bass_ui_more ? BASS_MORE[bass_ui_engine] : BASS_PRIMARY[bass_ui_engine];
        index = map[knob - 1];
        {
            float *value = bass_ui_param(index);
            *value += (float)delta * 0.02f;
            if (*value < 0.0f) *value = 0.0f;
            if (*value > 1.0f) *value = 1.0f;
        }
        bass_ui_send();
        app_say(bass_ui_param_name(index), "UPDATED");
    }
    redraw_bf();
}
static void bass_ui_value(int knob, char *text)
{
    const uint8_t *map;
    uint8_t index;
    int32_t value;
    text[0] = 0;
    if (knob <= 0) {
        text_cat(text, BASS_ENGINE_NAME[bass_ui_engine]);
        return;
    }
    if (knob > 3) return;
    map = bass_ui_more ? BASS_MORE[bass_ui_engine] : BASS_PRIMARY[bass_ui_engine];
    index = map[knob - 1];
    value = (int32_t)(*bass_ui_param(index) * 100.0f + 0.5f);
    int_text(value, text);
    text_cat(text, "%");
}
static void bass_ui_draw(void)
{
    uint32_t i;
    const uint8_t *map = bass_ui_more ? BASS_MORE[bass_ui_engine] : BASS_PRIMARY[bass_ui_engine];
    cv_strip(148);
    cv_text(8, 8, &FONT_B, BASS_ENGINE_NAME[bass_ui_engine], C_HI);
    cv_text(8, 29, &FONT_T, "WHITE KEYS: AUDITION NOTES", C_GRAY);
    for (i = 0; i < 3u; i++) {
        uint8_t index = map[i];
        int32_t y = 54 + (int32_t)i * 27;
        int32_t width = (int32_t)(*bass_ui_param(index) * 224.0f);
        char value[12];
        int_text((int32_t)(*bass_ui_param(index) * 100.0f + 0.5f), value);
        text_cat(value, "%");
        cv_text(8, y, &FONT_T, bass_ui_param_name(index), C_WHITE);
        cv_text(190 - text_w(&FONT_T, value), y, &FONT_T, value, C_HI);
        cv_rect(8, y + 14, 224, 5, C_BLOCK);
        if (width > 0) cv_rect(8, y + 14, width, 5, C_HI);
    }
    cv_text(8, 137, &FONT_T, bass_ui_more ? "MORE BANK" : "MAIN BANK", C_HI);
    cv_text(104, 137, &FONT_T, "K1 ENGINE", C_GRAY);
    cv_blit(0, 44u);
}
#endif
