/* SPDX-License-Identifier: MPL-2.0 */
/* EDIT: compact six-engine bass editor. The SDK stays UI- and hardware-agnostic. */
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
static const char *const BASS_NOTE_NAME[16] = {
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
    ui.redraw |= RG_FOOT | RG_BLOCKS;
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
    ui.redraw |= RG_FOOT | RG_BLOCKS;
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
    cv_begin(240, 148, C_BLACK);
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
