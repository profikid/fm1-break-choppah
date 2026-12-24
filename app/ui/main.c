/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the controls (knobs, keys, buttons), the lights, the foot and the frame. (Part of app.c's unity:
 * included there in order.) */

#define ENV_HOLD_MS 180u
static void tap_or_ext(uint32_t now)     /* a tap (ENV on TAP, a white key on TAP); an outside clock has the tempo */
{
    if (ext_active())
        app_say("TEMPO", "EXT CLOCK");
    else
        tap_tempo(now);
}
static void tap_knob(int k, int32_t d)   /* TAP: K1 the tempo, K2 finer, K3 half or double */
{
    char t[16];
    int32_t v = set.tempo_x10;
    if (k != EN_K4 && ext_active()) {
        app_say("TEMPO", "EXT CLOCK");
        return;
    }
    if (k == EN_K1)
        v += d * 10;
    else if (k == EN_K2)
        v += d;
    else if (k == EN_K3)
        v = d > 0 ? v * 2 : v / 2;
    else {                               /* K4: the metronome's click, its level: 0 off .. 100 % */
        set.click = (uint8_t)clamp((int32_t)set.click + d * 5, 0, 100);
        changed();
        if (set.click)
            say_int("CLICK", set.click, "%");
        else
            app_say("CLICK", "OFF");
        ui.redraw |= RG_BLOCKS;
        return;
    }
    set.tempo_x10 = (uint16_t)clamp(v, 400, 3000);
    changed();
    tenths_text(set.tempo_x10, t);
    app_say("BPM", t);
    ui.redraw |= RG_BLOCKS;
}

static void tempo_adjust(int32_t d, int fine) /* ENV held: SELECT whole BPM, ALGORITHM tenths */
{
    char t[16];
    int32_t v;
    if (ext_active()) {
        app_say("TEMPO", "EXT CLOCK");
        return;
    }
    v = (int32_t)set.tempo_x10 + d * (fine ? 1 : 10);
    set.tempo_x10 = (uint16_t)clamp(v, 400, 3000);
    changed();
    tenths_text(set.tempo_x10, t);
    app_say("BPM", t);
    ui.redraw |= RG_HEAD | RG_BLOCKS;
}

/* A temporary BPM view replaces the entire display while ENV is held; releasing it redraws the
 * selected page. Render in four 60-row strips, like the other full-screen views, so this needs no large canvas. */
static void draw_env_bpm(void)
{
    uint32_t v = set.tempo_x10, band;
    uint16_t on = ext_active() ? C_GRAY : C_HI;
    for (band = 0; band < 4u; band++) {
        int32_t top = (int32_t)band * 60;
        cv_strip(60);
        cv_oy = -top;
        cv_text((240 - text_w(&FONT_T, "TEMPO")) / 2, 42, &FONT_T, "TEMPO", C_GRAY);
        tp_digit(14, 88, v >= 1000u ? (int)(v / 1000u) : -1, on);
        tp_digit(52, 88, v >= 100u ? (int)(v / 100u % 10u) : -1, on);
        tp_digit(90, 88, (int)(v / 10u % 10u), on);
        cv_rect(126, 132, 6, 6, on);
        tp_digit(138, 88, (int)(v % 10u), on);
        cv_text(190, 122, &FONT_XS, ext_active() ? "EXT" : "BPM", ext_active() ? C_AMB : C_GRAY);
        cv_text((240 - text_w(&FONT_B, "SELECT: BPM")) / 2, 166, &FONT_B, "SELECT: BPM", C_HI);
        cv_text((240 - text_w(&FONT_T, "ALGORITHM: FINE")) / 2, 190, &FONT_T, "ALGORITHM: FINE", C_WHITE);
        cv_text((240 - text_w(&FONT_XS, "RELEASE ENV TO RETURN")) / 2, 222, &FONT_XS,
                "RELEASE ENV TO RETURN", C_GRAY);
        cv_oy = 0;
        cv_blit(0, (uint32_t)top);
    }
}

static void knob_value(int i, char *t); /* used by HOME voice feedback before its renderer definition */

static void knob_turn(int k, int32_t d)
{
    brk_fx_t *f = &set.fx;
    if (ui.page == PG_BASS) { bass_ui_turn(k - EN_K1, d); return; }
    if (ui.page == PG_ARP) {             /* the shown black key's effect (as the FX page's view), loop or shot */
        if (arp_kind != AK_PAD)
            ly_turn((uint32_t)(k - EN_K1), d);
        else
            fx_knob_turn(fxk(), k - EN_K1, d);
        return;
    }
    if (ui.page == PG_TAP) {
        tap_knob(k, d);
        return;
    }
    if (ui.page == PG_GLOBAL) {
        global_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_SPLIT) {
        split_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_LOOP) {
        loop_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_SEQ) {
        if (ed.road > 1u)
            gm_turn(k - EN_K1, d);
        else
            ed_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_MIX) {             /* mixer sections; SEL edits the selected route row */
        if (mix_routed())
            rt_turn(k - EN_K1, d);
        else if (ui.mpage == 2u) {
            if (k != EN_K1)
                return;
            set.swing = (uint8_t)clamp((int32_t)set.swing + d, 50, 75);
            say_int("SWING", set.swing, "%");
            changed();
        }
        else if ((k == EN_K4 && RT_NV < 4u) || (k == EN_K2 && !ly_nl) || (k == EN_K3 && !ly_ns))
            return;                      /* (K4: nothing without the bass; no loops, no shots in the pack) */
        else {                           /* a source's fader (ROUTE's LEVEL): K1 BREAK, K2 LOOPS, K3 SHOTS, K4 BASS */
            uint32_t r = RT_VIS[k - EN_K1];
            uint8_t *lv = rt_level(r);
            *lv = (uint8_t)clamp((int32_t)*lv + d * 2, 0, 100);
            say_int(RT_NAME[r], *lv, "%");
        }
        ui.redraw |= RG_BLOCKS;
    } else if (ui.page == PG_HOME) {
        if (k == EN_K1) {                /* the gate: how much of every slice sounds (complexity: GENERATOR) */
            set.gate = (uint8_t)clamp((int32_t)(set.gate ? set.gate : 100u) + d * 5, 5, 100);
            if (set.gate >= 100u)
                app_say("GATE", "OFF");
            else
                say_int("GATE", set.gate, "%");
        } else if (k == EN_K2) {         /* the break's DJ filter: left low-pass, right high-pass */
            f->dj = knob_f(f->dj, d, 0.02f, -1.0f, 1.0f);
            {
                char v[16];
                knob_value(k - EN_K1, v); /* speak the same LP / HP / OFF state the footer shows */
                app_say("DJ FILTER", v);
            }
        } else if (k == EN_K3) {         /* FX: the MIXER's, here to ride */
            f->wet = knob_f(f->wet, d, 0.02f, 0.0f, 1.0f);
            say_int("FX", (int32_t)(f->wet * 100.0f + 0.5f), "%");
        } else {                         /* COMPLEXITY: the GENERATOR's */
            set.gen.complexity = knob_f(set.gen.complexity, d, 0.02f, 0.0f, 1.0f);
            say_int("COMPLEXITY", (int32_t)(set.gen.complexity * 100.0f), "%");
        }
    } else if (ui.page == PG_GEN) {
        float *p = k == EN_K1 ? &set.gen.complexity : k == EN_K2 ? &set.gen.anchor : k == EN_K3 ? &set.gen.roll
                 : &set.gen.fill;
        static const char *const N[4] = {"COMPLEXITY", "ANCHOR", "ROLL", "FILL"};
        *p = knob_f(*p, d, 0.02f, 0.0f, 1.0f);
        {
            char v[16];
            knob_value(k - EN_K1, v); /* ROLL / FILL speak OFF at zero, like the footer */
            app_say(N[k - EN_K1], v);
        }
    } else {                             /* FX: the focused slot's three settings and its mix; CHAIN: each slot's
                                          * mix */
#if CH_BUSES
        if (ui.fx_chain || ui.btn >> B_SEL & 1u)   /* SEL: where the slot is and where it goes (PRD 8.5a) */
            fxs_turn(k - EN_K1, d);
        else
#else
        if (ui.fx_chain)                 /* (SEL + K1, K2: slots 5 and 6, A-49i) */
            fx_knob_turn(chain_k((uint32_t)(k - EN_K1) & 3u), 3, d);
        else
#endif
            fx_knob_turn(fxk(), k - EN_K1, d);
        return;
    }
    changed();
}

/* a break change (ALGORITHM): its name at once, the break itself at the next bar, without a gap. Playing,
 * break_poll decodes the new one beside the playing one when both fit pcm_a, else over what the playing one won't
 * read again (chg_*, app.c), and the render swaps it in on the bar's first step; a split or a pack loop's window
 * goes quiet just before the bar line instead (brk_change_lead), for as short as the load takes. Stopped: at once */
static void break_ask(uint32_t i)
{
    midi_send3(0xC0u, 16u + i, 0u, MO_PC);   /* (a program change out: 16 + the break) */
    set.brk = (uint8_t)i;                /* turning on fast just moves the target */
    if (ui.page == PG_LOOP && !home_loop_available()) {
        ui.page = PG_HOME;
        sp_part = 0u;
        page_say();
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
    }
    brk_next = (int32_t)i;
    set_dirty = 1u;
    app_say(playing_now() ? "NEXT BREAK" : "BREAK", break_name(i));
    ui.redraw |= RG_HEAD | RG_FOOT;      /* (its name at once: the header and HOME's tab; the rest when it's in) */
}

/* ALGORITHM's break where a page does not override it. A split's (PRD S-033): the break of the half looping
 * alone, B with bar 2 latched, else A; in at the next bar, as any break change */
static void break_turn(int32_t d)
{
    uint32_t step = d > 0 ? 1u : n_breaks - 1u;
    int half;
    if (!n_breaks)
        return;
    half = set.split ? brk_get_half_ctx(ch_engine) : -1;
    if (set.split && ui.page == PG_SPLIT && ui.home_hold) {
        /* HOME held in SPLIT is a momentary modifier: change the half that is NOT latched.
         * With A latched, change B; with B (or neither) latched, change A. */
        ui.home_combo = 1u;              /* consuming the hold must not advance HOME's page on release */
        if (half == 0) {
            set.split_b = split_b_step(d);
            break_ask(set.brk);
            app_say(playing_now() ? "NEXT BREAK B" : "BREAK B", break_name(split_b_of(set.brk)));
        } else {
            uint32_t next = (set.brk + step) % n_breaks;
            break_ask(next);
            app_say(playing_now() ? "NEXT BREAK A" : "BREAK A", break_name(next));
        }
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
    } else if (set.split && half == 1) {
        set.split_b = split_b_step(d);
        break_ask(set.brk);
        app_say(playing_now() ? "NEXT BREAK B" : "BREAK B", break_name(split_b_of(set.brk)));
    } else
        break_ask((set.brk + step) % n_breaks);
}

/* SELECT on HOME: d stops along its parts and their items (SPLIT: MAIN, B), top to bottom; the list stops at its
 * ends */
static uint8_t split_toggle_steps;

static void home_walk(int32_t d)
{
    int32_t n = d < 0 ? -d : d, dir = d < 0 ? -1 : 1;
    uint32_t s;
    if (n > 16)
        n = 16;
    if (ui.page == PG_HOME && dir < 0 && !sp_part) { /* three SELECT detents left toggle Splitbreak directly */
        split_toggle_steps = (uint8_t)clamp((int32_t)split_toggle_steps + n, 0, 3);
        if (split_toggle_steps >= 3u) {
            set.split = (uint8_t)!set.split;
            if (!set.split)
                brk_half_ctx(ch_engine, -1);
            split_phrase_apply();
            break_ask(set.brk);
            changed();
            app_say("SPLITBREAK", set.split ? "ON" : "OFF");
            split_toggle_steps = 0u;
        } else {
            char count[4];
            int_text(3 - split_toggle_steps, count);
            app_say("SPLIT IN", count);
        }
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
        return;
    }
    split_toggle_steps = 0u;
    while (n--) {
        s = home_sec();
        if (s == 1u && (dir > 0 ? sp_part + 1u < SP_PARTS : sp_part > 0u)) {   /* SPLIT's MAIN, B (and BASS) */
            sp_part = (uint8_t)((int32_t)sp_part + dir);
            continue;
        }
        if (dir > 0 ? s >= home_part_count() - 1u : !s)
            break;
        s = (uint32_t)((int32_t)s + dir);
        ui.page = HS_PG[s];
        sp_part = (uint8_t)(dir < 0 && s == 1u ? SP_PARTS - 1u : 0u);   /* (into SPLIT from below: its last) */
    }
    page_say();
    redraw_bf();
}

/* GLOBAL's RESET ALL: every setting and pattern to the start, saved (the Bluetooth pairings stay: OBJ_BLE) */
static void reset_all(void)
{
    uint8_t ble_was_off = set.ble_off;
    settings_defaults();                 /* (the bank's first break) */
    pat_defaults();
    mq_defaults();
    if (ble_was_off)
        plat_ble_enable(1);              /* (Bluetooth MIDI on again, as at the start) */
    break_ask(set.brk);
    settings_apply();
    pat_apply();
    pat_next = -1;
    (void)plat_store_save(OBJ_SETTINGS, &set, sizeof set);
    rc_dirty = 1u;
    (void)rc_store();
    mq_saved = 0u;                       /* (written whatever it was) */
    (void)mq_save();
    set_dirty = 0u;
    app_say("ALL CLEARED", "");
    ui.lobo_t = plat_ms() | 1u;          /* the lobotomy screen (app_frame) */
    draw_lobotomy(0u);
}

/* backup and restore over USB (app.h APP_BACKUP_OBJS; fm1-base device/backup.c; the hub's snapshots, PRD_PACKS §10.12):
 * a backup sends what is saved, so a stopped FM-1 first saves what isn't yet (SAVE's three objects); while it streams,
 * SAVE waits; a restore (stopped, checked whole, SEL on the FM-1's question) reloads everything as at power-on */
static uint8_t bu_held;
static int save_all(void)                /* SAVE's: 1 saved, 0 failed, -1 the layer busy */
{
    uint8_t resume = 0u;
    int quiet = layer_quiet_before_flash(&resume), saved;
    rc_yours(1);                         /* (a take playing back: your own settings are the ones saved) */
    saved = quiet && plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0;
    rc_yours(0);
    saved = saved && rc_store() == 0 && mq_save() == 0;
    if (quiet)
        layer_resume_after_flash(resume);
    if (saved)
        set_dirty = 0u;
    return saved ? 1 : quiet ? 0 : -1;
}
/* the bars played into the flash (app.c bars_count): a write stalls the sound, so only 3 s after the last of it, once a
 * stop (a failed write waits for the next bars). Playing on until the power goes loses what came since the last stop */
#define BARS_QUIET_MS 3000u
static void bars_keep(uint32_t now)
{
    brk_status_t st;
    brk_ly_status_t ly;
    if (bars.n == bars_saved)
        return;
    brk_status_ctx(ch_engine, &st);
    brk_ly_status_ctx(ch_engine, &ly);
    if (st.playing || st.read_lo < st.read_hi || ly.busy || ui.keys || bu_held || up.on || !bars_t)
        bars_t = now | 1u;
    else if ((int32_t)(now - bars_t) > (int32_t)BARS_QUIET_MS) {
        bars_saved = bars.n;
        bars_t = 0u;
#if CH_UNLOCKS
        ul_check();                      /* (what these bars opened: told soon, once) */
#endif
        (void)plat_store_save(OBJ_BARS, &bars, sizeof bars);
    }
}
int app_backup_playing(void) { return playing_now(); }
void app_backup_flush(void)
{
    if (!playing_now() && (set_dirty || mq_save_due()))
        (void)save_all();
}
void app_backup_hold(int on) { bu_held = (uint8_t)!!on; }
void app_backup_restored(void)
{
    uint8_t ble_was_off = set.ble_off;
    store_load();                        /* (the pack's banks as they are: the hub writes them before the restore) */
    if (ble_was_off != set.ble_off)
        plat_ble_enable(!set.ble_off);
    break_ask(set.brk);
    settings_apply();
    pat_apply();
    pat_next = -1;
    set_dirty = 0u;
    bu_held = 0u;
    ui.redraw = RG_ALL;
    app_say("RESTORED", "FROM USB");
}
/* A break change while playing, when the two breaks don't both fit the PCM buffer: the render mutes the old break
 * itself just before the bar line (brk_change_lead), and the main loop loads the next one in the silence, so it
 * lands on the bar with only that much quiet in front of it. The lead is learnt: how long the load really took,
 * from the silence to the swap, plus the fade and a block to spare (a load that overran makes the next lead longer) */
#define CHG_FADE   400u                  /* samples: the mute's fade to -60 dB (8 ms) */
static uint32_t chg_need = 2u * BRK_SR / 50u;   /* the lead, samples (40 ms to begin with) */
static void chg_learn(uint32_t silent_at)
{
    uint32_t took = (brk_renders_ctx(ch_engine) - silent_at + 1u) * 256u + CHG_FADE + 256u, bar;
    float bpm = brk_get_tempo_ctx(ch_engine);
    chg_need = took > chg_need ? took : chg_need - (chg_need - took) / 8u;   /* up at once, down slowly */
    bar = (uint32_t)((float)BRK_SR * 240.0f / (bpm > 40.0f ? bpm : 40.0f));
    if (chg_need > bar / 2u)
        chg_need = bar / 2u;             /* (never more than half a bar of quiet) */
}

/* later: the screen's picture and the Slice Map once the swap is in (the caller's), not in front of the bar line */
static void break_done(const brk_break_t *nb, int playing, int later)
{
    uint32_t f = set.transition_fill;
    brk_change_lead_ctx(ch_engine, 0u);
    if (nb && playing && f < BRK_LY_SHOTS && lyS[f].d && mq.sset[f].cut && brk_cut_swap_ctx(ch_engine, f, nb)) {
        /* The CUT shot bridges to the prepared destination: it starts at the next bar and swaps on its last sample. */
    } else if (nb)
        brk_swap_break_ctx(ch_engine, nb);              /* on the next step: the bar line */
    else
        brk_set_break_ctx(ch_engine, 0);                /* (no breaks at all: silence) */
    brk_next = -1;
    if (play_wait)
        transport(1, 0);                 /* PLAY waited for it (play_start): from its first step */
    if (nb && !later)
        break_heard(nb);                 /* (after the swap: none of it in the quiet) */
    ui.redraw |= RG_BREAK;
}

static int break_cut_set(void)           /* a CUT shot bridges break changes (it swaps on its last sample) */
{
    uint32_t f = set.transition_fill;
    return f < BRK_LY_SHOTS && lyS[f].d && mq.sset[f].cut;
}

/* evac's timing (learnt, ms): how long the next break takes to build, and the longest gap between two break_polls (a
 * frame drawing): the canvas is lent as late as both allow, the screen held for no more than that */
static uint32_t ev_build_ms = 30u, ev_gap_ms = 40u, ev_poll_at;
static uint32_t chg_ms = 45u;            /* and how long chg_commit's decoding takes: later than that is too late */
static uint8_t ev_fail;                  /* the canvas couldn't hold the span: the lead's quiet for this change */
static void ev_learn(uint32_t *v, uint32_t x)   /* up at once, down slowly */
{
    *v = x > *v ? x : *v - (*v - x) / 8u;
}
static void break_poll(void)
{
    static uint32_t mark, miss_at, ev_t0;
    static uint8_t muting;               /* 1: muted at once (stopped), 2: waiting for the bar's end (evac, or the
                                          * lead's quiet), 3: the playing break's window lent the canvas, 4: swapping,
                                          * 5: the next one built, waiting for the bar's last 16th */
    static const brk_break_t *ev_nb;     /* (5) the next break, built */
    static uint8_t miss;                 /* bars the last 16th was seen too late in (chg_commit) */
    brk_status_t st;
    uint32_t now = plat_ms();
    if (brk_hurry && now - ev_poll_at > ev_gap_ms)
        ev_gap_ms = now - ev_poll_at;    /* (the longest: down only from one change to the next, not with every short
                                          * pass between two frames, which had it forgotten by the bar line) */
    ev_poll_at = now;
    if (chg.state == 2u && !chg_finish())
        return;                          /* (the last change's back first) */
    if (muting == 3u) {                  /* the playing break's window in the canvas: the pool free once it reads it */
        if (brk_get_break_ctx(ch_engine) != &ev_b) {
            if (brk_renders_ctx(ch_engine) - mark > 4u) {
                evac_end();              /* (it didn't take: quiet before the bar after all) */
                ui.redraw |= RG_BREAK;
                ev_fail = 1u;
                brk_change_lead_ctx(ch_engine, chg_need);
                muting = 2u;
            }
            return;
        }
        wave_defer = 1u;
        ev_nb = break_load((uint32_t)brk_next);
        wave_defer = 0u;
        ev_learn(&ev_build_ms, plat_ms() - ev_t0);
        muting = 5u;
    }
    if (muting == 5u) {                  /* built: the render swaps on its next step, so not before the bar's last 16th
                                          * (a build quicker than learnt ends in the one before: the new break came in a
                                          * 16th early, and was quiet until the bar) */
        brk_status_ctx(ch_engine, &st);
        if (st.playing && st.bar16 == 14)
            return;
        break_done(ev_nb, st.playing, 1);
        muting = 4u;
        return;
    }
    if (muting == 4u) {                  /* swapped in: the canvas back */
        if (brk_get_break_ctx(ch_engine) == &ev_b)
            return;
        evac_end();
        if (brk_get_break_ctx(ch_engine))
            break_heard(brk_get_break_ctx(ch_engine));   /* (the bar line past, its hits sent ahead: rp_ahead) */
        ui.redraw |= RG_BREAK;
        muting = 0u;
        brk_hurry = 0u;
        return;
    }
    if (brk_next < 0 || brk_cut_busy_ctx(ch_engine)) {
        brk_hurry = 0u;
        if (brk_next < 0) {
            chg.state = 0u;
            if (muting == 2u) {
                brk_change_lead_ctx(ch_engine, 0u);     /* (nothing to change after all) */
                brk_mute_ctx(ch_engine, 0);
                muting = 0u;
            }
        }
        return;                         /* (a CUT shot bridging the last change: it lands first) */
    }
    brk_status_ctx(ch_engine, &st);
    if (!brk_hurry) {
        brk_hurry = 1u;
        ev_gap_ms -= ev_gap_ms / 8u;
        if (st.playing)
            return;                      /* (a pass first: a pattern's hits sent ahead over the work, rp_ahead) */
    }
    if (muting == 2u) {
        if (st.playing && !ev_fail && !break_cut_set()) {   /* evac: the canvas lent as late as it can be */
            float bpm = brk_get_tempo_ctx(ch_engine);
            uint32_t q = (uint32_t)(15000.0f / (bpm > 30.0f ? bpm : 30.0f));   /* a 16th, ms */
            uint32_t left = st.to_next * 10u / 441u + (st.bar16 == 14 ? q : 0u);   /* to the bar line, ms */
            if (st.bar16 < 14 || left > ev_build_ms + ev_gap_ms + 10u)
                return;                  /* (not yet: another poll comes before it's too late) */
            if (left * 10u < ev_build_ms * 7u)
                return;                  /* (too late to build in time: the next bar's) */
            if (evac(&st)) {
                brk_change_lead_ctx(ch_engine, 0u);     /* the window moved out of the pool's way: no quiet at all */
                brk_mute_ctx(ch_engine, 0);
                mark = brk_renders_ctx(ch_engine);
                ev_t0 = plat_ms();
                muting = 3u;
                return;
            }
            ev_fail = 1u;                /* (the canvas can't hold what it reads: quiet before the next bar) */
        }
        if (!st.silent_at) {
            if (!st.playing) {           /* stopped while waiting: as stopped */
                brk_change_lead_ctx(ch_engine, 0u);
                brk_mute_ctx(ch_engine, 1);
                mark = brk_renders_ctx(ch_engine);
                muting = 1u;
            } else
                brk_change_lead_ctx(ch_engine, chg_need);   /* (the lead as learnt: the render reads it each block) */
            return;
        }
        wave_defer = 1u;
        {
            const brk_break_t *nb = break_load((uint32_t)brk_next);
            brk_status_ctx(ch_engine, &st);
            break_done(nb, st.playing, 0);
        }
        wave_defer = 0u;
        chg_learn(st.silent_at);
        muting = 0u;
        ev_fail = 0u;
        return;
    }
    if (muting == 1u) {
        if (brk_renders_ctx(ch_engine) - mark < 2u)   /* the fade out done */
            return;
        wave_defer = 1u;
        break_done(break_load((uint32_t)brk_next), st.playing, 0);
        wave_defer = 0u;
        muting = 0u;
        return;
    }
    if (!st.playing || st.bar16 < 0) {   /* stopped: at once */
        chg.state = 0u;
        if (break_pcm_can_load_gapless((uint32_t)brk_next)) {
            wave_defer = 1u;
            break_done(break_load((uint32_t)brk_next), 0, 0);
            wave_defer = 0u;
            return;
        }
        brk_mute_ctx(ch_engine, 1);
        mark = brk_renders_ctx(ch_engine);
        muting = 1u;
        return;
    }
    if (break_pcm_can_load_gapless((uint32_t)brk_next)) {
        if (st.bar16 != 15)
            return;                      /* gapless: prepare at the bar's last 16th, the old break playing on */
        wave_defer = 1u;
        break_done(break_load((uint32_t)brk_next), 1, 0);
        wave_defer = 0u;
        return;
    }
    if (!break_cut_set() && chg_can((uint32_t)brk_next)) {   /* gapless over the playing break (chg_*) */
        brk_break_t *nb;
        if (chg.state != 1u || chg.slot != (uint8_t)brk_next) {
            int heard = chg_prepare((uint32_t)brk_next);
            ev_poll_at = plat_ms();      /* (its own time is no gap) */
            if (heard)
                return;                  /* (its Slice Map: a pass of its own) */
        } else if (st.bar16 != 15)
            return;
        else if (st.to_next * 10u / 441u < chg_ms + 6u && miss < 4u) {
            if (miss_at != st.steps) {   /* seen late in the 16th: the next bar's (it may not end in time) */
                miss_at = st.steps;
                miss++;
            }
            return;
        } else if (ev_t0 = plat_ms(), (nb = chg_commit(&st)) != 0) {
            ev_learn(&chg_ms, plat_ms() - ev_t0);
            brk_change_lead_ctx(ch_engine, 0u);
            brk_swap_break_ctx(ch_engine, nb);          /* on the bar line: its back follows (chg_finish) */
            brk_next = -1;
            miss = 0u;
            ui.redraw |= RG_BREAK;
            return;
        }
        chg.state = 0u;                  /* (no room in front of the playing break: evac, or quiet before the bar) */
    }
    ev_fail = 0u;
    if (break_cut_set())
        brk_change_lead_ctx(ch_engine, chg_need);       /* (a CUT shot: the render goes quiet just in time for the bar line) */
    muting = 2u;                         /* (evac at the bar's last 16th: no quiet, nothing armed before it) */
}

/* white keys held into a page where they don't play slices: let the engine's loops go */
static void slices_let_go(uint32_t keys)
{
    uint32_t i;
    if (!slices_page())
        return;
    for (i = 0; i < 16u; i++)
        if (keys >> WK[i] & 1u)
            brk_key_ctx(ch_engine, (int)i, 0);
}

/* the split (PRD S-030): a white key pressed latches its half, the loop rounding that bar alone from the next bar line;
 * SEL + a key, both halves again. A key pressed while one of the other half is held layers (PRD S-032) and leaves the
 * latch as it is */
static void split_key(uint32_t i, uint32_t keys, uint32_t btn)
{
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    uint32_t k;
    int h;
    if (!b || !b->split)
        return;
    h = i >= b->split;
    if (btn & 1u << B_SEL) {
        if (brk_get_half_ctx(ch_engine) >= 0) {
            rc_half(-1);
            app_say("LOOP", "A AND B");
        }
        return;
    }
    for (k = 0; k < 16u; k++)
        if (k != i && keys >> WK[k] & 1u && (int)(k >= b->split) != h)
            return;                      /* a layer: the latch stays */
    if (brk_get_half_ctx(ch_engine) != h) {
        rc_half(h);
        app_say("LOOP", h ? "B" : "A");
    }
}

static void ab_toggle(void)
{
    int rc = -1;
    if (ui.page == PG_FX)
        rc = ab_swap_fx(ui.fx_focus);
    if (rc < 0)
        app_warn("COMPARE", "USE FX");
    else if (!rc)
        app_say("COMPARE", "A STORED");
    else
        app_say("COMPARE", rc == 1 ? "A ACTIVE" : "B ACTIVE");
    ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
}

BRK_COLD static void draw_guide(void)
{
    static const char *const PAGE_TITLE[NPAGES] = {"PERFORM", "GENERATOR", "FX", "GLOBAL", "SEQUENCER",
                                                    "MIXER", "", "LOOP", "TAP TEMPO", "ARP / KEY MAP",
                                                    "SPLIT", "BASS"};
    char title[40] = "";
    const char *a = "", *b = "";
    uint32_t page = ui.page % NPAGES;
    text_cat(title, PAGE_TITLE[page]);

    switch (page) {
    case PG_BASS:
#if CH_BASS_SUBWAY
        a = "SUBWAY: white keys play the bass in its scale.";
        b = "SELECT / EDIT: sections; PRESETS: the engine.";
#else
        a = "Six compact bass engines: SUB to FOLD.";
        b = "White keys audition; ALGORITHM switches MAIN / MORE.";
#endif
        break;
    case PG_HOME:
        a = "White keys play break slices.";
        b = "Hold to loop; black keys trigger pads.";
        break;
    case PG_GEN:
        a = "Reorder slices into a live pattern.";
        b = "K1-K4 set complexity, anchor, roll, fill.";
        break;
    case PG_FX:
        if (ui.fx_chain) {
            text_cat(title, CH_BUSES ? " / BUS" : " / CHAIN");
            a = CH_BUSES ? "All six effects are on other buses." : "Order the effects and set their levels.";
            b = CH_BUSES ? "SELECT picks a bus." : "K1-K4 change visible slot mixes.";
        } else if ((*chs(ui.fx_focus)).type == FXT_EMPTY) {
            text_cat(title, " / SLOT ");
            int_text((int32_t)(ui.fx_focus % BRK_FX_SLOTS) + 1, title + text_len(title));
            a = "Load an effect into this empty slot.";
            b = "Turn PRESETS to load; SELECT picks slots.";
        } else {
            uint32_t type = (*chs(ui.fx_focus)).type;
            text_cat(title, " / SLOT ");
            int_text((int32_t)(ui.fx_focus % BRK_FX_SLOTS) + 1, title + text_len(title));
            text_cat(title, " ");
            text_cat(title, fx_type_name(type));
            if (FXPG) {
                text_cat(title, " ");
                text_cat(title, fx_part_name());
            }
            if (type == FXT_DELAY) {
                switch (FXPG) {
                case DUB_PRESET_PAGE:
                    a = "Choose one of twelve DUB starting sounds.";
                    b = "K1 selects a sound; PRESETS picks a slot.";
                    break;
                case DUB_CORE:
                    a = "Set echo time, feedback, tone and mix.";
                    b = "K1-K4 control the DUB core.";
                    break;
                case DUB_COLOR:
                    a = "Shape echo drive, width and filter.";
                    b = "K1-K4 set colour and cutoff.";
                    break;
                case DUB_MOTION:
                    a = "Add movement and stereo feedback.";
                    b = "K1-K3 shape motion; K4 freezes.";
                    break;
                default:
                    a = "Balance DUB input, output and ducking.";
                    b = "K1 safety; K4 sets the ducking.";
                    break;
                }
            } else if (type == FXT_MBCOMP) {
                switch (FXPG) {
                case MBP_AMOUNT:
                    a = "Set compression for the three bands.";
                    b = "K1-K3 set bands; K4 sets overall mix.";
                    break;
                case MBP_LOW:
                case MBP_MID:
                case MBP_HIGH:
                    a = "Shape this band's compressor.";
                    b = "K1-K4 set threshold, ratio, attack, release.";
                    break;
                case MBP_GAIN:
                    a = "Set each band's output level.";
                    b = "K1-K3 set gain; K4 solos a band.";
                    break;
                default:
                    a = "Set crossover frequencies, knee and output.";
                    b = "K1-K4 control the crossover.";
                    break;
                }
            } else if (!FXPG) {
                a = "Tune this effect's core controls.";
                b = "SELECT changes parts; SEL+FX bypasses.";
            } else if (FXPG == XP_MORE) {
                a = "Adjust this effect's extra parameters.";
                b = "SELECT changes parts; SEL+FX bypasses.";
            } else {
                a = "Set the effect's modulation shape.";
                b = "K1-K4 edit; SEL+FX bypasses this slot.";
            }
        }
        break;
    case PG_GLOBAL:
        text_cat(title, " / ");
        text_cat(title, GPART[ui.gpage % GPARTS]);
        switch (ui.gpage % GPARTS) {
        case GP_MIDI:
            a = "Set MIDI and clock connections.";
            b = "K1-K4 change the labeled options.";
            break;
        case GP_PITCH:
            a = "Set pitch, grain size and slice snap.";
            b = "Choose repitch or keep-length mode.";
            break;
        case GP_CHAN:
            a = "Set MIDI channel and output routing.";
            b = "K2-K4 enable notes, CC and PC.";
            break;
        case GP_VOICES:
            a = "Limit simultaneous loops and shots.";
            b = "Set voice counts and loop-key hold time.";
            break;
        case GP_SYS:
            a = "Review version and device identity.";
            b = sv_choice() ? "K3: split view. SEL + K3: USB AUDIO." : "SEL + K3: USB AUDIO. K4 twice: RESET ALL.";
            break;
        case GP_LINK:
            a = "Connect another CHOPPAH over USB or Bluetooth.";
            b = "ENV toggles USB host; SEL handles Bluetooth.";
            break;
        default: /* PACK's open section has its own sections and items. */
            text_cat(title, " / ");
            text_cat(title, PK_SECTION[pk_section % PS_N]);
            if (pk_section == PS_LOOPS || pk_section == PS_SHOTS || pk_section == PS_SLICES) {
                text_cat(title, " / ");
                int_text((int32_t)pk_item + 1, title + text_len(title));
                text_cat(title, ly_part ? " MORE" : " MAIN");
            } else if (pk_section == PS_PADS) {
                text_cat(title, " / ");
                int_text((int32_t)pfx_sel + 1, title + text_len(title));
            }
            switch (pk_section % PS_N) {
            case PS_PACK:
                a = "Enable a pack and review its contents.";
                b = "SELECT moves through pack sections.";
                break;
            case PS_THEME:
                a = "Preview and apply a pack colour theme.";
                b = "SELECT chooses; K1 applies the theme.";
                break;
            case PS_LOOPS:
                if (ly_part) {
                    a = "Set this loop's window and group.";
                    b = "K1 bars; K2 start; K3 group.";
                } else {
                    a = "Tune this pack loop's playback.";
                    b = "K1 level; K2 filter; K3 quant; K4 auto.";
                }
                break;
            case PS_SHOTS:
                if (ly_part) {
                    a = "Set this shot's trigger behavior.";
                    b = "K1 mode; K2 choke; K3 quant; K4 chroma.";
                } else {
                    a = "Tune this pack one-shot.";
                    b = "K1 level; K2 pitch; K3 decay; K4 break.";
                }
                break;
            case PS_PADS:
                if (pfx_at(pfx_sel)->type == FXT_EMPTY) {
                    a = "This black key has no effect loaded.";
                    b = "SEL+PRESETS loads one; hold to hear.";
                } else if (pfx_at(pfx_sel)->type == FXT_DELAY) {
                    switch (FXPG) {
                    case DUB_PRESET_PAGE:
                        a = "Choose one of twelve DUB starting sounds.";
                        b = "K1 selects; PRESETS picks the FX slot.";
                        break;
                    case DUB_CORE:
                        a = "Set echo time, feedback, tone and mix.";
                        b = "K1-K4 control the DUB core.";
                        break;
                    case DUB_COLOR:
                        a = "Shape echo drive, width and filter.";
                        b = "K1-K4 set colour and cutoff.";
                        break;
                    case DUB_MOTION:
                        a = "Add movement and stereo feedback.";
                        b = "K1-K3 shape motion; K4 freezes.";
                        break;
                    default:
                        a = "Balance DUB input, output and ducking.";
                        b = "K1 safety; K4 sets the ducking.";
                        break;
                    }
                } else if (FXPG == XP_MORE) {
                    a = "Adjust this pad effect's extra settings.";
                    b = "K1-K4 edit; ARP auditions the pad.";
                } else if (FXPG == XP_MOD) {
                    a = "Set the pad effect's modulation shape.";
                    b = "K1-K4 edit; ARP auditions the pad.";
                } else {
                    a = "Tune this black key's effect.";
                    b = "K1-K4 edit; ARP auditions the pad.";
                }
                break;
            case PS_SLICES:
                a = "Tune the selected break slice.";
                b = "K1-K4 edit its loop or slice effect.";
                break;
            case PS_PATS:
                a = "Choose the patterns supplied by this pack.";
                b = "SELECT moves through the patterns.";
                break;
            default:
                a = "Set the pack's MIDI track mapping.";
                b = "SELECT moves through the track options.";
                break;
            }
            break;
        }
        break;
    case PG_SEQ:
        text_cat(title, " / ");
        text_cat(title, ed.road ? ed_road_name() : ED_LVL[ed.lvl % ED_NLVL]);
        if (ed.road) {
            a = ed.road > 1u ? "Catch slices, miss the walls." : "The whole session as a road.";
            b = "SELECT zooms; SEQ goes back.";
            break;
        }
        switch (ed.lvl % ED_NLVL) {
        case ED_SESSION:
            a = "Browse sessions, patterns and takes.";
            b = "Hold a white key: its part loops.";
            break;
        case ED_PATTERN:
            a = "Arrange the selected pattern.";
            b = "SELECT and knobs edit its fields.";
            break;
        case ED_BAR:
            a = "Edit events inside the selected bar.";
            b = "White keys pick its 16ths.";
            break;
        default:
            a = "K1-K4 change this event.";
            b = "White keys add, pick or remove slices.";
            break;
        }
        if (ed.focus == EF_LAYER) {
            a = "Place the pack's one-shots and loops.";
            b = "Black keys play and pick; white keys place.";
        }
        break;
    case PG_MIX:
        if (ui.mpage == 1u) {
            text_cat(title, " / ROUTE / ");
            text_cat(title, rt_name(ui.rt_row));
            if (ui.rt_row == RT_MASTER) {
                a = "Set the final FX and pad levels.";
                b = "K1 FX; K2 pads; K3 click; K4 output.";
            }
#if CH_BUSES
            else if (ui.rt_row >= RT_BUS) {
                a = "A bus of effects: set them on FX.";
                b = "K1 level; K2 wet; K3 where it goes.";
            }
#endif
            else {
                a = CH_BUSES ? "Put this source on a bus of effects." : "Route this source into the FX chain.";
                b = CH_BUSES ? "K1 level; K2 bus; K3 send; K4 filter." : "K1 level; K2 wet; K3 send; K4 filter.";
            }
        } else if (ui.mpage == 2u) {
            text_cat(title, " / GROOVE");
            a = "Add swing to the pattern's timing.";
            b = "Turn K1 to set the swing amount.";
        } else {
            text_cat(title, " / LEVELS");
            a = "Balance sources and the master output.";
            b = "K1-K3 set the visible source levels.";
        }
        break;
    case PG_LOOP:
        a = "Shape loop length, start, pitch and gain.";
        b = "K1 length; K2 start; K3 pitch; K4 gain.";
        break;
    case PG_TAP:
        a = "Tap ENV or any white key for tempo.";
        b = "K1 tempo; K2 fine; K3 half/x2; K4 click.";
        break;
    case PG_ARP:
        text_cat(title, " / ");
        if (arp_kind == AK_OFF) {
            text_cat(title, "KEY ");
            int_text((int32_t)arp_key + 1, title + text_len(title));
            a = "This black key has no mapped sound.";
            b = "Set pack key maps under GLO / PACK.";
        } else if (arp_kind == AK_LOOP) {
            text_cat(title, "LOOP ");
            int_text((int32_t)arp_li + 1, title + text_len(title));
            text_cat(title, ly_part ? " MORE" : " MAIN");
            if (ly_part) {
                a = "Set the loop window and group.";
                b = "K1-K3 set bars, start and group.";
            } else {
                a = "Tune this pack loop's playback.";
                b = "K1-K4 set level, filter, quant, auto.";
            }
        } else if (arp_kind == AK_SHOT) {
            text_cat(title, "SHOT ");
            int_text((int32_t)arp_si + 1, title + text_len(title));
            text_cat(title, ly_part ? " MORE" : " MAIN");
            if (ly_part) {
                a = "Set this shot's trigger behavior.";
                b = "K1-K4 set mode, choke, quant, chroma.";
            } else {
                a = "Tune this pack one-shot.";
                b = "K1-K4 set level, pitch, decay, break.";
            }
        } else {
            text_cat(title, "PAD ");
            int_text((int32_t)pfx_sel + 1, title + text_len(title));
            text_cat(title, " ");
            if (pfx_at(pfx_sel)->type == FXT_EMPTY) {
                text_cat(title, "EMPTY");
                a = "This black key has no effect loaded.";
                b = "SEL+PRESETS loads one; hold to hear.";
            } else {
                uint32_t type = pfx_at(pfx_sel)->type;
                text_cat(title, fx_type_name(type));
                if (FXPG) {
                    text_cat(title, " ");
                    text_cat(title, fx_part_name());
                }
                if (type == FXT_DELAY) {
                    switch (FXPG) {
                    case DUB_PRESET_PAGE:
                        a = "Choose one of twelve DUB starting sounds.";
                        b = "K1 selects; PRESETS picks the FX slot.";
                        break;
                    case DUB_CORE:
                        a = "Set echo time, feedback, tone and mix.";
                        b = "K1-K4 control the DUB core.";
                        break;
                    case DUB_COLOR:
                        a = "Shape echo drive, width and filter.";
                        b = "K1-K4 set colour and cutoff.";
                        break;
                    case DUB_MOTION:
                        a = "Add movement and stereo feedback.";
                        b = "K1-K3 shape motion; K4 freezes.";
                        break;
                    default:
                        a = "Balance DUB input, output and ducking.";
                        b = "K1 safety; K4 sets the ducking.";
                        break;
                    }
                } else if (FXPG == XP_MORE) {
                    a = "Adjust this pad effect's extra settings.";
                    b = "K1-K4 edit; hold the key to hear it.";
                } else if (FXPG == XP_MOD) {
                    a = "Set the pad effect's modulation shape.";
                    b = "K1-K4 edit; hold the key to hear it.";
                } else {
                    a = "Tune this black key's effect.";
                    b = "K1-K4 edit; hold the key to hear it.";
                }
            }
        }
        break;
    case PG_SPLIT:
        text_cat(title, sp_part == 2u ? " / BASS" : sp_part ? " / B" : " / MAIN");
        if (sp_part == 2u) {
            a = "The bass plays under the break you pick.";
            b = "K1 follow; K2 plays; K3 note; K4 under.";
        } else if (sp_part) {
            a = "Tune break B to fit the selected mode.";
            b = "SEL+K2-K4 set tempo, pitch and level.";
        } else {
            a = "Combine two breaks in one pattern.";
            b = "K1 mode; K2 break B; K3-K4 set bars.";
        }
        break;
    default:
        a = "Use the labeled controls on this page.";
        b = "The guide follows each page and section.";
        break;
    }

    cv_strip(44);
    cv_rect(0, 0, 240, 44, C_BLOCK);
    cv_rect(0, 0, 240, 2, C_LINE);
    cv_text(8, 1, &FONT_T, title, C_HI);
    cv_text(232 - text_w(&FONT_T, "SEL+ENV CLOSE"), 1, &FONT_T, "SEL+ENV CLOSE", C_HI);
    cv_text(8, 15, &FONT_T, a, C_WHITE);
    cv_text(8, 29, &FONT_T, b, C_WHITE);
    cv_rect(0, 43, 240, 1, C_LINE);
    cv_blit(0, 0);
}
static uint8_t cpu_peak;                 /* the load's highest since the last STATUS (app_frame) */
static uint32_t pad_by_midi;             /* the black keys held by MIDI notes alone (REC's SOURCE) */
static int8_t active_key_sample = -1;    /* latest slice selection, ready for a CHROMATIC gesture */
static uint8_t chrom_was, chrom_count, chrom_order[27];

static int chrom_order_remove(uint8_t key)
{
    uint32_t i;
    for (i = 0; i < chrom_count; i++)
        if (chrom_order[i] == key) {
            int top = i + 1u == chrom_count;
            for (; i + 1u < chrom_count; i++)
                chrom_order[i] = chrom_order[i + 1u];
            chrom_count--;
            return top;
        }
    return 0;
}

static void chrom_note(uint8_t key, uint32_t physical, int down)
{
    if (down) {
        (void)chrom_order_remove(key);
        if (chrom_count < 27u)
            chrom_order[chrom_count++] = key;
        brk_chromatic_key_ctx(ch_engine, key, glt_chromatic_pitch(physical), 1);
    } else {
        int was_top = chrom_order_remove(key);
        brk_chromatic_key_ctx(ch_engine, key, 0, 0);
        if (was_top && chrom_count) {
            uint8_t prior = chrom_order[chrom_count - 1u];
            uint32_t raw = prior < 16u ? WK[prior] : BK[prior - 16u];
            brk_chromatic_key_ctx(ch_engine, prior, glt_chromatic_pitch(raw), 1);
        }
    }
}
static void input(void)
{
    static uint32_t phys_was;
    static uint8_t bass_was_page;
    if (bass_was_page && ui.page != PG_BASS) bass_ui_release_all();
    bass_was_page = (uint8_t)(ui.page == PG_BASS);
    uint32_t keys = plat_keys(), btn = plat_buttons(), now = plat_ms(), i, pk = keys ^ phys_was;
    uint32_t kdn, kup, bdn = btn & ~ui.btn;
    uint8_t chrom_now, chrom_route, chrom_enter;
    int k;
    if (ed_asking()) {             /* SEQ's clear, asked or done (ui/edit.c): SEL let go, or anything else pressed,
                                          * ends it; until then no list of combinations over it */
        uint32_t other = bdn & ~(1u << B_LFO | 1u << B_SAVE);
        for (i = 0; i < 16u; i++)
            other |= (pk & keys) >> WK[i] & 1u;
        if (other || !(btn & 1u << B_SEL))
            ed_ask_off();
    }
    {
        uint8_t help = (uint8_t)((btn & 1u << B_SEL) && !ed_asking() && !stretch_sel());
        if (help != ui.help) {
            ui.help = help;
            ui.redraw |= RG_ALL;
        }
    }
    if (ui.page == PG_GLOBAL && ui.gpage == GP_LINK)
        bdn &= ~link_input(bdn);        /* LINK owns SEL (link/approve) and HOME (decline) here */
    for (i = 0; i < 27u; i++) {          /* NOTES OUT: the white keys (where they play slices) and the black keys */
        uint32_t b = i < 16u ? WK[i] : BK[i - 16u];
        if (pk >> b & 1u && (i >= 16u || (slices_page() && !ed_keys())))
            midi_send3(keys >> b & 1u ? 0x90u : 0x80u, i < 16u ? MIDI_SLICE0 + i : MIDI_PAD0 + i - 16u,
                       keys >> b & 1u ? 100u : 0u, MO_NOTES);
    }
    phys_was = keys;
    fx_cc_frame();
    for (i = 0; i < 11u; i++)            /* MIDI notes 64..74: the black keys, as if pressed on the panel */
        if ((midi_pad_held | midi_pad_down) >> i & 1u) {
            if (!(keys >> BK[i] & 1u))
                pad_by_midi |= 1u << i;  /* (REC's SOURCE: this pad is MIDI's) */
            keys |= 1u << BK[i];
        }
    midi_pad_down = 0u;
    kdn = keys & ~ui.keys;
    kup = ui.keys & ~keys;
    if (keys != ui.keys || btn != ui.btn)
        ui.touched = 1u;                 /* (read here too between frames: app_input_only) */
    if (ui.lobo_t || demo.on || (up.on && !up.done)) {   /* RESET ALL's screen, the demo or a pack arriving up: a
                                          * press only ends it (app_frame) */
        for (i = 0; i < 16u; i++)        /* (but what is let go is let go: no key loop or pad left on) */
            if (kup >> WK[i] & 1u)
                brk_key_ctx(ch_engine, (int)i, 0);
        for (i = 0; i < 11u; i++)
            if (kup >> BK[i] & 1u)
                brk_pad_ctx(ch_engine, (int)i, 0);
        for (k = 0; k < NE; k++)
            if (plat_enc(k))
                ui.touched = 1u;
        ui.home_hold = ui.fx_hold = 0u;
        ui.env_pending = ui.env_hold = 0u;
        ui.help = 0u;
        ui.keys = keys;
        ui.btn = btn;
        return;
    }
    arp_keys(&kdn, &kup, btn, now);      /* the ARP page's keys: its pads, loops and shots (ARP held: any page) */
    chrom_now = (uint8_t)(pads_page() && set.glt_mode && ((keys >> BK[PAD_GLITCH]) & 1u));
    chrom_route = (uint8_t)(chrom_now || chrom_was);
    chrom_enter = (uint8_t)(chrom_now && !chrom_was);
    if (chrom_enter) {
        ui.chrom_sample = ui.key_focus >= 0 ? ui.key_focus : active_key_sample >= 0 ? active_key_sample :
                          ui.last_slice >= 0 ? ui.last_slice : 0;
        brk_chromatic_sample_ctx(ch_engine, ui.chrom_sample);
        chrom_count = 0u;
        for (i = 0; i < 16u; i++)     /* release slice keys as the mode changes */
            if (keys >> WK[i] & 1u)
                rc_key((int)i, 0);
        for (i = 0; i < 11u; i++)
            if (i != PAD_GLITCH && (keys >> BK[i] & 1u))
                rc_pad((int)i, 0);
        ui.key_focus = -1;
        ui.key_turned = 0u;
    }
    if (chrom_route) {
        if (kdn >> BK[PAD_GLITCH] & 1u) {
            rc_from_midi = (uint8_t)(pad_by_midi >> PAD_GLITCH & 1u);
            rc_pad(PAD_GLITCH, 1);
            rc_from_midi = 0u;
            ui.pad_focus = PAD_GLITCH;
            ui.pad_since = now;
        }
        if (kup >> BK[PAD_GLITCH] & 1u) {
            rc_pad(PAD_GLITCH, 0);
            pad_by_midi &= ~(1u << PAD_GLITCH);
            if (ui.pad_focus == PAD_GLITCH)
                ui.pad_focus = -1;
        }
        for (i = 0; i < 16u; i++) {
            if ((chrom_enter ? (keys >> WK[i] & 1u) : (kdn >> WK[i] & 1u)))
                chrom_note((uint8_t)i, WK[i], 1);
            if (kup >> WK[i] & 1u)
                chrom_note((uint8_t)i, WK[i], 0);
        }
        for (i = 0; i < 11u; i++) {
            if (i == PAD_GLITCH)
                continue;
            if ((chrom_enter ? (keys >> BK[i] & 1u) : (kdn >> BK[i] & 1u)))
                chrom_note((uint8_t)(16u + i), BK[i], 1);
            if (kup >> BK[i] & 1u) {
                chrom_note((uint8_t)(16u + i), BK[i], 0);
                pad_by_midi &= ~(1u << i);
            }
        }
        if (!chrom_now) {
            chrom_count = 0u;
            ui.chrom_sample = -1;
        }
        chrom_was = chrom_now;
    } else {
        for (i = 0; i < 16u; i++) {          /* white keys: slices, or a page's own */
            if (ui.page == PG_BASS) {
                if (kdn >> WK[i] & 1u) bass_ui_key(i, 1);
                if (kup >> WK[i] & 1u) bass_ui_key(i, 0);
                continue;
            }
            if (ui.page == PG_TAP) {         /* the TAP page: every white key taps */
                if (kdn >> WK[i] & 1u)
                    tap_or_ext(now);
                continue;
            }
            if (ed_keys()) {                 /* SEQ: the view's sixteen parts (recording: the slices, as everywhere) */
                if (kdn >> WK[i] & 1u)
                    ed_key(i, 1, !!(btn & 1u << B_SEL));
                if (kup >> WK[i] & 1u)
                    ed_key(i, 0, !!(btn & 1u << B_SEL));
                continue;
            }
            if (kdn >> WK[i] & 1u) {
                split_key(i, keys, btn);     /* a split: the key's half latched (SEL + key: both again) */
                rc_key((int)i, 1);           /* (REC: recorded as played, ui/rec.c) */
                active_key_sample = (int8_t)i;
                ui.key_focus = (int8_t)i;    /* the engine loops the key pressed last */
                ui.key_since = now;
                ui.key_turned = 0u;
            }
            if (kup >> WK[i] & 1u)
                rc_key((int)i, 0);
        }
        if (ui.key_focus >= 0 && (!slices_page() || !(keys >> WK[ui.key_focus] & 1u))) {
            ui.key_focus = -1;               /* let go: the lowest key still held loops (as in the engine), or none */
            if (slices_page())
                for (i = 16u; i-- > 0u;)
                    if (keys >> WK[i] & 1u) {
                        ui.key_focus = (int8_t)i;
                        ui.key_since = now;
                    }
        }
        for (i = 0; i < 11u; i++) {          /* black keys: the pads, held; the last one pressed has the screen (ARP: its own) */
            rc_from_midi = (uint8_t)(pad_by_midi >> i & 1u);
            if (kdn >> BK[i] & 1u && pads_page()) {
                rc_pad((int)i, 1);           /* (SCRATCH held: the engine takes it as the fader; the record keeps the screen) */
                if (!(ui.pad_focus == PAD_TAPESTOP && set.pads.stop_mode == STOP_SCRATCH && i != PAD_TAPESTOP)) {
                    ui.pad_focus = (int8_t)i;
                    ui.pad_since = now;
                }
            }
            if (kup >> BK[i] & 1u) {
                rc_pad((int)i, 0);
                pad_by_midi &= ~(1u << i);
            }
            rc_from_midi = 0u;
        }
        if (ui.pad_focus >= 0 && !(keys >> BK[ui.pad_focus] & 1u)) {   /* let go: another pad still held, or none */
            ui.pad_focus = -1;
            for (i = 0; i < 11u; i++)
                if (keys >> BK[i] & 1u && pads_page())
                    ui.pad_focus = (int8_t)i;
        }
    }
    if (bdn & 1u << B_PLAY && btn & 1u << B_SEL) {   /* SEL + PLAY: SONG or PLAY (ui/rec.c), the transport as it is */
        play_mode_turn();
        bdn &= ~(1u << B_PLAY);
    }
    if (midi_play_ask) {                 /* PLAY from MIDI (CC 44, MMC play / stop): as the button */
        brk_status_t st;
        brk_status_ctx(ch_engine, &st);
        if (midi_play_ask == 1u || (midi_play_ask == 2u) != (st.playing != 0))
            bdn |= 1u << B_PLAY;
        midi_play_ask = 0u;
    }
    if (bdn & 1u << B_PLAY) {
        brk_status_t st;
        brk_status_ctx(ch_engine, &st);
        if (btn & 1u << B_HOME) {        /* HOME + PLAY: back to bar 1 */
            transport(st.playing, 1);
            app_say("RESET", "");
            ui.home_combo = 1u;          /* (not HOME's next part) */
        } else if (gm_on())              /* CHOPPERS: a ride begun, or over */
            gm_play();
        else {
            if (!st.playing) {
                if (set.play_mode != PM_PLAY)
                    ed_play_selected();  /* SEQ: play the selected pattern (the REC item keeps the current one) */
                play_start();            /* (a recording's take: its state and its break in place first) */
            } else
                transport(0, 0);
        }
        muted = 0u;
    }
    if (bdn & 1u << B_HOME) {            /* HOME: PERFORM; again, SPLIT, GENERATOR, and LOOP for a pack break */
        split_toggle_steps = 0u;
        if (home_page()) {
            ui.home_hold = 1u;
            ui.home_combo = 0u;
            if (ui.page == PG_SPLIT && set.split)
                ui.redraw |= RG_FOOT;   /* show the temporary opposite-break modifier immediately */
        } else {
            ui.page = PG_HOME;
            redraw_bf();
            page_say();
        }
    }
    if (ui.home_hold && !(btn & 1u << B_HOME)) {
        ui.home_hold = 0u;
        if (ui.home_combo)             /* restore the exact underlying SPLIT screen after the modifier */
            redraw_bf();
        if (!ui.home_combo && home_page()) {
            if (ui.page == PG_HOME)
                ui.page = PG_SPLIT;
            else if (ui.page == PG_SPLIT)
                ui.page = PG_GEN;
            else if (ui.page == PG_GEN)
                ui.page = home_loop_available() ? PG_LOOP : PG_HOME;
            else
                ui.page = PG_HOME;
            sp_part = 0u;
            redraw_bf();
            page_say();
        }
    }
    if (bdn & 1u << B_GLO)               /* GLOBAL: CONNECT, PLAY, SYSTEM, PACK (its accordion's sections) */
        global_button();
    if (bdn & 1u << B_EDIT) {
#if CH_BASS_SUBWAY
        if (ui.page == PG_BASS)          /* EDIT again: the next section (PRD_BASS 2) */
            bass_ui_edit();
        else { slices_let_go(keys); ui.page = PG_BASS; page_say(); }
        ui.redraw |= RG_ALL;
#else
        if (ui.page == PG_BASS) { bass_ui_release_all(); ui.page = PG_HOME; }
        else { slices_let_go(keys); ui.page = PG_BASS; }
        ui.redraw |= RG_ALL; page_say();
#endif
    }
    if (bdn & 1u << B_SEQ) {             /* SEQ: the session editor (ui/edit.c); again: zoom in, SEL + SEQ: out */
        if (ui.page == PG_SEQ) {
            ed_zoom(!!(btn & 1u << B_SEL));
        } else {
            slices_let_go(keys);
            ed_open();
            ui.redraw |= RG_ALL;
            page_say();
        }
    }
    if (bdn & 1u << B_LFO && btn & 1u << B_SEL) {   /* SEL + LFO: save A, then swap A/B in FX; SEQ: clear the view */
        if (ui.page == PG_SEQ)
            ed_clear_view();
        else
            ab_toggle();
    } else if (bdn & 1u << B_LFO) {    /* LFO opens the mixer, then walks its accordion sections */
        if (ui.page == PG_MIX)
            ui.mpage = (uint8_t)((ui.mpage + 1u) % 3u);
        else {
            ui.mpage = 0u;
            ui.page = PG_MIX;
        }
        redraw_bf();
        page_say();
    }
    if (bdn & 1u << B_ENV && btn & 1u << B_SEL) {   /* SEL + ENV: the current page's feature guide */
        if (ui.guide) {
            ui.guide = 0u;
            ui.guide_redraw = 0u;
            page_say();
            ui.redraw = RG_ALL;
            app_say("GUIDE", "CLOSED");
        } else {
            ui.guide = 1u;
            ui.guide_redraw = 1u;
            ui.redraw = RG_ALL | RG_FX;
            app_say("GUIDE", "PAGE FEATURES");
        }
    } else if (bdn & 1u << B_ENV) {    /* a short ENV press opens TAP; a hold temporarily edits BPM */
        ui.env_pending = 1u;
        ui.env_since = now;
        ui.env_return_page = ui.page;
    }
    if (ui.env_pending && (btn & 1u << B_ENV) && now - ui.env_since >= ENV_HOLD_MS) {
        ui.env_pending = 0u;
        ui.env_hold = 1u;
        ui.redraw |= RG_ALL;
        {
            char t[16];
            tenths_text(set.tempo_x10, t);
            app_say("BPM", t);
        }
    }
    if (ui.env_pending && !(btn & 1u << B_ENV)) {
        uint32_t held = now - ui.env_since;
        ui.env_pending = 0u;
        if (held < ENV_HOLD_MS && ui.page == ui.env_return_page) {
            if (ui.page == PG_TAP)
                tap_or_ext(now);
            else {
                slices_let_go(keys);
                ui.page = PG_TAP;
                redraw_bf();
                page_say();
            }
        }
    }
    if (ui.env_hold && !(btn & 1u << B_ENV)) {
        ui.env_hold = 0u;
        if (ui.page != ui.env_return_page) {
            ui.page = ui.env_return_page;
            page_say();
        }
        ui.redraw |= RG_ALL;
        if (ui.shown != -1)
            ui.redraw |= RG_FX;
    }
    if (bdn & 1u << B_REC && gm_on()) {
        bdn &= ~(1u << B_REC);
        app_warn("CHOPPERS", "NO RECORDING");
    }
    /* An unshifted REC press is deferred until release so a 500 ms hold can open setup
     * without also arming/stopping a take. SEL + REC keeps its existing immediate action. */
    {
        static uint32_t rec_down_at;
        static uint8_t rec_pending;
        if ((bdn & (1u << B_REC)) && !(btn & (1u << B_SEL))) {
            rec_pending = 1u;
            rec_down_at = now;
        }
        if (rec_pending && (btn & (1u << B_REC)) && !(btn & (1u << B_SEL)) &&
            (uint32_t)(now - rec_down_at) >= 500u) {
            rec_pending = 0u;
            slices_let_go(keys);
            ed_rec_setup();
            ui.redraw |= RG_ALL;
            page_say();
        }
        if (rec_pending && !(btn & (1u << B_REC))) {
            rec_pending = 0u;
            rc_rec_button();             /* short REC press: preserve the existing record action */
        }
    }
    if (bdn & 1u << B_REC && btn & 1u << B_SEL) {   /* SEL + REC: clear the pattern; on SEQ
                                          * a punch on what is framed (ui/edit.c) */
        if (ui.page == PG_SEQ)
            ed_punch();
        else if (set.play_mode == PM_PLAY)
            app_warn("CLEAR", "SONG MODE ONLY");   /* (a pattern that isn't heard: not wiped by a slip on stage) */
        else
            pat_clear();
    }
    if (bdn & 1u << B_ARP && btn & 1u << B_SEL) {   /* SEL + ARP: the loop's slices shuffled (the generator itself is
                                          * HOME's third part); not kept: the next pattern, or the break again, puts
                                          * the loop back as the break has it (record it to keep it) */
        brk_randomize_ctx(ch_engine);
        app_say("RANDOMIZE", "");
        ui.redraw |= RG_BLOCKS;
    } else if (bdn & 1u << B_ARP) {      /* ARP: the black keys' effects; again, the shown key's next part; held on
                                          * another page: its keys while held (LY-024), let go alone: the page */
        if (ui.page == PG_ARP)
            arp_next_part();
        else {
            arp_mom = 1u;
            arp_used = 0u;
        }
        redraw_bf();
    }
    if (arp_mom && !(btn & 1u << B_ARP)) {
        arp_mom = 0u;
        if (!arp_used) {
            ui.page = PG_ARP;
            /* ARP is always the live key-performance view; pack edits are in GLO > PACK. */
            page_say();
            redraw_bf();
        }
    }
    if (bdn & 1u << B_FX && key_tuned() >= 0) {   /* FX with a key held: its knobs, loop <-> slice effect */
        ui.key_layer ^= 1u;
        ui.key_turned = 1u;
        app_say("KEY", ui.key_layer ? "SLICE FX" : "LOOP");
        foot_dirty = 1u;
    } else if (bdn & 1u << B_FX && btn & 1u << B_SEL && ui.page == PG_ARP && arp_kind == AK_PAD) {
        pad_target_step();
    } else if (bdn & 1u << B_FX && btn & 1u << B_SEL && ui.page == PG_FX) {   /* SEL + FX: the slot on or bypassed:
                                          * it opens or folds with it (A-49c), the cursor on its head */
        brk_fxslot_t *sl = chs(ui.fx_focus);
        if (ui.fx_chain)
            app_say(CH_BUSES ? "ALL 6" : "FX", CH_BUSES ? "IN USE" : "CHAIN");
        else if (sl->type == FXT_EMPTY)
            app_say("EMPTY", "PRESETS");
        else {
            sl->on ^= 1u;
            ui.fx_page = 0u;
            app_say(fx_type_name(sl->type), sl->on ? "ON" : "BYPASS");
            changed();
        }
        redraw_bf();
    } else if (bdn & 1u << B_FX) {       /* FX: the chain's page; again (let go alone): the next slot's head */
        if (ui.page == PG_FX) {
            ui.fx_hold = 1u;
            ui.fx_turned = 0u;
        }
        ui.page = PG_FX;
        page_say();
        redraw_bf();
    }
    if (ui.fx_hold && !(btn & 1u << B_FX)) {   /* FX let go: alone, the next slot; with SELECT turned, a move */
        ui.fx_hold = 0u;
        if (!ui.fx_turned && ui.page == PG_FX)
            fx_next_slot();
    }
    if (bdn & 1u << B_SEL && key_tuned() >= 0) {   /* SEL while a key is held: its loop back to the defaults */
        if (ui.key_layer)
            brk_slicefx_defaults(&set.slx[key_tuned()]);
        else
            brk_keyset_defaults(&set.keys[key_tuned()]);
        ui.key_turned = 1u;
        changed();
        app_say(ui.key_layer ? "SLICE FX" : "KEY", "RESET");
    }
    if (bdn & 1u << B_SAVE && btn & 1u << B_SEL)   /* SEL + SAVE: undo (again: redo) */
        (void)((ui.page == PG_SEQ && ed_undo()) || (undo_swap(), 1));
    else if (bdn & 1u << B_SAVE) {
        int saved = bu_held ? -2 : save_all();   /* (a backup streaming: it sends what is saved; SAVE after it) */
        app_say("SAVE", saved == 1 ? "DONE" : saved == 0 ? "FAILED" : saved == -1 ? "LAYER BUSY" : "BACKUP BUSY");
    }
    /* OCT- / OCT+: pitch in semitones, repeating faster while held; both: back to 0 (EDIT: the bass's octave) */
#if CH_BASS_SUBWAY
    if (ui.page == PG_BASS) {
        if (bdn & (1u << B_OCTDN | 1u << B_OCTUP))
            bass_ui_oct(bdn & 1u << B_OCTUP ? 1 : -1);
    } else
#endif
    if ((btn & (1u << B_OCTDN | 1u << B_OCTUP)) == (1u << B_OCTDN | 1u << B_OCTUP)) {
        if (bdn & (1u << B_OCTDN | 1u << B_OCTUP) && set.pitch) {
            set.pitch = 0;
            changed();
            app_say("PITCH", "0");
        }
    } else if (btn & (1u << B_OCTDN | 1u << B_OCTUP)) {
        int32_t dir = btn & 1u << B_OCTUP ? 1 : -1;
        if (bdn & (1u << B_OCTDN | 1u << B_OCTUP)) {
            ui.oct_t = now + 400u;
            ui.oct_rep = 0u;
        } else if (now >= ui.oct_t) {
            ui.oct_rep++;
            ui.oct_t = now + (ui.oct_rep < 4u ? 150u : 50u);
        } else
            dir = 0;
        if (dir) {
            set.pitch = (int8_t)clamp(set.pitch + dir, -(int32_t)pitch_range_limit(), (int32_t)pitch_range_limit());
            changed();
            say_int("PITCH", set.pitch, " ST");
        }
    }
    for (k = 0; k < NE; k++) {
        int32_t dp = plat_enc(k), d = dp;   /* the panel's turn, and CC 20..23's (K1..K4) with it */
        if (k >= EN_K1 && k < EN_K1 + 4) {
            d += midi_enc[k - EN_K1];
            midi_enc[k - EN_K1] = 0;
        }
        if (!d)
            continue;
        mo_quiet = !dp;                  /* (a CC's turn goes nowhere out) */
        cc_sent = 0u;
        ui.touched = 1u;
        if (dp && (ed_asking()) && (!ed.ask_by || k != EN_K1 + 1 + ed.ask_by))
            ed_ask_off();                /* (a clear asked: another knob is a no) */
        if (ui.fx_hold)
            ui.fx_turned = 1u;           /* (FX + a knob: not the next slot) */
        if (ui.env_hold && k == EN_ALGO)
            tempo_adjust(d, 1);
#if !CH_BASS_SUBWAY
        else if (k == EN_ALGO && ui.page == PG_BASS)
            bass_ui_bank_turn(d);        /* EDIT: ALGORITHM switches the contextual MORE bank */
#endif
        else if (k == EN_ALGO && ui.page == PG_SEQ)
            ed_zoom_turn(d);             /* SEQ repurposes ALGORITHM as the horizontal timeline zoom */
        else if (k == EN_ALGO && ui.pad_focus == PAD_TAPESTOP && set.pads.stop_mode == STOP_SCRATCH)
            rc_jog(d);                   /* SCRATCH: ALGORITHM is the hand on the record */
        else if (k == EN_ALGO && ui.page == PG_FX) {
            fx_algo(d, 1u);               /* FX: move the focused slot up or down the chain */
        } else if (k == EN_ALGO) {
            break_turn(d);               /* other pages: the next / previous break, including under EXT clock */
        } else if (ui.env_hold && k == EN_SELECT)
            tempo_adjust(d, 0);
        else if (k == EN_SELECT) {       /* SELECT: the page's menu, what the page edits */
            if (ui.page == PG_FX && btn & 1u << B_FX)
                fx_algo(d, 1u);          /* FX held: the slot moves along the chain */
            else if (ui.page == PG_GLOBAL && ui.gpage == GP_PACK && btn & 1u << B_SEL)
                arp_pack_next_part();    /* PACK: SEL + SELECT changes the selected object's part */
            else if (ui.page == PG_GLOBAL)   /* GLOBAL: its parts; PACK: its sections and items */
                global_walk(d);
            else if (ui.page == PG_SEQ)
                ed_select(d, !!(btn & 1u << B_SEL));   /* SEQ: SELECT walks the timeline and its events, SEL + SELECT
                                          * the tracks (HIGHWAY, CHOPPERS: their own) */
            else if (ui.page == PG_FX)
                fx_walk(d);              /* the list: CHAIN, each slot and its parts (A-49c) */
            else if (ui.page == PG_MIX)
                mix_walk(d);             /* the list: LEVELS, each route row, GROOVE */
#if CH_BASS_SUBWAY
            else if (ui.page == PG_BASS)
                bass_ui_walk(d);         /* EDIT: the bass's sections */
#endif
            else if (ui.page == PG_ARP)  /* ARP: the black key shown (and edited) */
                arp_select(d);
            else if (home_page())        /* HOME: its parts and their items (SPLIT's MAIN, B) */
                home_walk(d);
            else if (ui.page == PG_TAP) { /* TAP has no SELECT menu; ALGORITHM selects the break */ }
#if CH_UNLOCKS
        } else if (k == EN_PRESET && ui.page == PG_SEQ && hw_game() && btn & 1u << B_SEL && ul_open(UL_RACER)) {
            gm_bikes(d);                 /* CHOPPERS: who is on the RACER (R-12) */
#endif
        } else if (k == EN_PRESET && ui.page == PG_SEQ && hw_game())
            gm_riders();                 /* CHOPPERS: alone, or against the machine (SEL's help up too: it says so) */
        else if (k == EN_PRESET && btn & 1u << B_SEL &&
                   ((ui.page == PG_ARP && arp_kind == AK_PAD) ||
                    (ui.page == PG_GLOBAL && ui.gpage == GP_PACK && pk_section == PS_PADS)))
            fx_type_turn(d, 1);          /* ARP pad or GLO > PACK pad: SEL + PRESETS chooses its effect */
        else if (k == EN_PRESET && btn & 1u << B_SEL && ui.page == PG_ARP && (arp_kind == AK_LOOP || arp_kind == AK_SHOT))
            ly_presets(d);               /* ARP, SEL held: which of the pack's loops or shots the key plays (LY-021) */
        else if (k == EN_PRESET && btn & 1u << B_SEL)
            pattern_pick(d);             /* SEL held: the pattern, on any other page */
        else if (k == EN_PRESET && ui.page == PG_FX)
            fx_type_turn(d, 0);          /* the focused slot's effect */
        else if (k == EN_PRESET && ui.page == PG_MIX)
            rt_in_at(d);                 /* ROUTE: IN AT, the slot the row's source goes in at */
#if CH_BASS_SUBWAY
        else if (k == EN_PRESET && ui.page == PG_BASS)
            bass_ui_engine_turn(d);      /* EDIT: the bass's engine */
#endif
        else if (k == EN_PRESET)
            pattern_pick(d);             /* elsewhere: the pattern */
        else if (key_tuned() >= 0)       /* a white key held: K1-K4 tune its loop */
            key_knob_turn(key_tuned(), k - EN_K1, d);
        else if (ui.pad_focus >= 0)      /* a pad held: K1-K4 tune it */
            pad_knob_turn(ui.pad_focus, k - EN_K1, d);
        else
            knob_turn(k, d);
        if (dp && k >= EN_K1 && k < EN_K1 + 4 && !cc_sent)
            midi_k_out((uint32_t)(k - EN_K1), dp);   /* CC OUT: K1..K4 as CC 20..23 */
        mo_quiet = 0u;
    }
    if (ui.pad_focus == PAD_HALF && (btn ^ ui.btn) & 1u << B_SEL)
        ui.redraw |= RG_FOOT;            /* (STRETCH held: K4 is its RELEASE with SEL) */
    if ((ui.page == PG_SPLIT || (ui.page == PG_FX && (CH_BUSES || ui.fx_chain)) || (CH_BUSES && ui.page == PG_MIX)) && (btn ^ ui.btn) & 1u << B_SEL)
        ui.redraw |= RG_FOOT | (ui.page == PG_SPLIT ? RG_BLOCKS : 0);            /* (the foot names SEL's knobs while it is held) */
    if (ui.page == PG_GLOBAL && ui.gpage == GP_SYS && (btn ^ ui.btn) & 1u << B_SEL)
        ui.redraw |= RG_FOOT;            /* (SEL: K3 is USB AUDIO) */
    ui.keys = keys;
    ui.btn = btn;
}

void app_input_only(void)
{
    input();
    if (brk_hurry || cv_lent)            /* a break change on its way: round as often as the loop comes, not each frame */
        break_poll();
}

static void leds(void)
{
    static uint8_t after_intro, min_dim_was;
    brk_status_t st;
    uint32_t b = 0u, k = 0u, i, white_dim = 0u;
    uint32_t slice_mode = (uint32_t)(slices_page() && !ed_keys()), mid = 0u;
    if (up.on) {                         /* a pack arriving (demo.c) */
        up_leds(plat_ms());
        after_intro = 1u;
        return;
    }
    if (demo.on) {                       /* the demo's own (demo.c) */
        demo_leds(plat_ms());
        after_intro = 1u;
        return;
    }
    if (intro_leds(plat_ms())) {         /* the start screen's own (screen.c) */
        after_intro = 1u;
        return;
    }
    if (after_intro) {                   /* (its mid-lit tail let go) */
        after_intro = 0u;
        plat_lights_mid(0u, 0u);
    }
    brk_status_ctx(ch_engine, &st);
    if (st.playing)
        b |= 1u << B_PLAY;
    static const uint8_t PAGE_BTN[NPAGES] = {B_HOME, B_HOME, B_FX, B_GLO, B_SEQ, B_LFO, B_SEQ, B_HOME, B_ENV, B_ARP,
                                                 B_HOME, B_EDIT};
    b |= 1u << PAGE_BTN[ui.page];
    if (ui.env_hold)
        b |= 1u << B_ENV;
    if (ui.rec)
        b |= 1u << B_REC;
    if (set_dirty)
        b |= 1u << B_SAVE;
    /* SEL's help screen is also a hardware control map: foreground-light every
     * button whose shifted action is available in this page/context. Keep this
     * overlay in the normal LED pass so transport, key and pad indicators remain
     * composed by the same renderer. */
    if (ui.help) {
        b |= 1u << B_SEL;
        if (set.play_mode != PM_PLAY)
            b |= 1u << B_REC;            /* clear / punch */
        b |= 1u << B_ARP;                /* random pattern */
        b |= 1u << B_SAVE;               /* undo / redo */
        if (ui.page == PG_FX || (ui.page == PG_SEQ && !ed.road))
            b |= 1u << B_LFO;            /* A/B compare on FX, clear the view on SEQ */
        if ((key_tuned() >= 0) || ui.page == PG_FX || ui.page == PG_ARP)
            b |= 1u << B_FX;             /* held-key FX / slot bypass / ARP FX target */
        if (ui.page == PG_SEQ)
            b |= 1u << B_SEQ;            /* SEL + SEQ zooms out */
        b |= 1u << B_ENV;                /* contextual page guide */
        b |= 1u << B_PLAY;               /* SONG / PLAY mode */
    }
    /* Live modifier targets: these gestures are useful outside the SEL help screen too.
     * ARP-held keys are already rendered from arp_lit(); FX+white-key toggles that
     * key's loop/slice-FX layer; HOME+PLAY returns the transport to bar one. */
    if (ui.page == PG_ARP || arp_mom)
        b |= 1u << B_ARP;
    if ((ui.btn & (1u << B_FX)) && key_tuned() >= 0)
        b |= 1u << B_FX;
    if (ui.home_hold)
        b |= 1u << B_PLAY;
    if (gm_on())                         /* CHOPPERS: the keys are the sixteen lanes */
        k |= 1u << WK[gm.r[0].lane & 15] | (uint32_t)gm.two << WK[gm.r[1].lane & 15];
    else if (ed_keys()) {                /* SEQ: the view's sixteen parts */
        uint32_t dm, m = ed_lit(&dm);
        for (i = 0; i < 16u; i++) {
            if (m >> i & 1u)
                k |= 1u << WK[i];
            if (dm >> i & 1u)
                white_dim |= 1u << WK[i];
        }
    } else if (!slices_page()) {         /* TAP: the beat */
        for (i = 0; i < 16u && st.playing && st.bar16 >= 0 && !(st.bar16 & 3); i++)
            k |= 1u << WK[i];
    } else if (st.slice >= 0 && st.slice < 16)
        k |= 1u << WK[st.slice];
    {                                    /* (ARP: what each key plays, sounding; elsewhere the pads) */
        uint32_t amid, lit = arp_here() ? arp_lit(&amid) : st.pads;
        for (i = 0; i < 11u; i++)
            if (lit >> i & 1u)
                k |= 1u << BK[i];
    }
    {                                    /* snare markers use the platform's dim layer at its absolute minimum pulse;
                                          * ARP: the keys with a loop or a shot glow */
        uint32_t amid = 0u;
        if (ui.page == PG_ARP || ed_layer_on()) {
            arp_lit(&amid);
            mid = amid;
            if (ui.help) {                 /* SEL + black key latches an FX pad or restarts a loop */
                uint32_t x;
                for (i = 0; i < 11u; i++) {
                    uint32_t kind = bk_kind(i, &x);
                    if (kind == BKK_FX || kind == BKK_LOOP)
                        mid |= 1u << BK[i];
                }
            }
        }
        if (slice_mode) {                /* reuse the break's existing Slice Map; no second classifier */
            for (i = 0; i < 16u; i++) {
                if (roles_now[i] & (1u << ROLE_SNARE))
                    white_dim |= 1u << WK[i];
            }
        }
        white_dim &= ~k;                  /* the sounding / selected slice keeps its normal foreground light */
        mid &= ~k;                        /* selected / sounding slices stay at foreground brightness, not mid */
    }
    plat_dim_ns(slice_mode ? 500u : 0u); /* minimum only while slice-role markers are shown */
    {
        uint32_t play = 1u << B_PLAY, db = ((1u << NB) - 1u) & ~b;
        uint32_t lb = (b & ~play) | (b & play ? LED_PLAY_GREEN : 0u);
        db = (db & ~play) | (db & play ? LED_PLAY_GREEN : 0u);
        if (!slice_mode && min_dim_was)
            plat_lights(lb, k, db, white_dim, 1); /* step through DIM LO so the platform restores DIM HI below */
        plat_lights(lb, k, db, white_dim, 2); /* keep the normal button glow; role keys use the minimum dim pulse */
    }
    min_dim_was = (uint8_t)slice_mode;
    plat_lights_mid(0u, mid);             /* preserve ARP's black-key mid indicators after base lights */
}

/* ------------------------------------------------------------ slicer view --- */
static void knob_value(int i, char *t)  /* the page's knob i (0..3), as shown under its name */
{
    t[0] = 0;
    if (ui.page == PG_BASS) { bass_ui_value(i, t); return; }
    if (ui.page == PG_ARP) {
        if (arp_kind != AK_PAD)
            ly_value((uint32_t)i, t);
        else
            fx_value(fxk(), i, t);
        return;
    }
    if (ui.page == PG_TAP) {
        if (i < 2)
            tenths_text(set.tempo_x10, t);
        else if (i == 2)
            text_cat(t, "L / R");
        else if (set.click) {
            int_text(set.click, t);
            text_cat(t, "%");
        } else
            text_cat(t, "OFF");
        return;
    }
    if (ui.page == PG_GLOBAL) {
        global_value(i, t);
        return;
    }
    if (ui.page == PG_SPLIT) {
        split_value(i, t);
        return;
    }
    if (ui.page == PG_LOOP) {
        loop_value((int)i, t);
        return;
    }
    if (ui.page == PG_SEQ) {
        ed_value(i, t);
        return;
    }
    if (ui.page == PG_MIX) {
        mix_value(0u, i, t);
        return;
    }
    if (ui.page == PG_HOME) {
        if (i == 0) {
            if (!set.gate || set.gate >= 100u)
                text_cat(t, "OFF");
            else {
                int_text(set.gate, t);
                text_cat(t, "%");
            }
        } else if (i == 1) {
            int32_t v = (int32_t)(set.fx.dj * 100.0f);
            if (v > -2 && v < 2)
                text_cat(t, "OFF");
            else {
                text_cat(t, v < 0 ? "LP " : "HP ");
                int_text(v < 0 ? -v : v, t + 3);
            }
        } else {
            int_text((int32_t)((i == 2 ? set.fx.wet : set.gen.complexity) * 100.0f + (i == 2 ? 0.5f : 0.0f)), t);
            text_cat(t, "%");
        }
    } else if (ui.page == PG_GEN) {
        float v = i == 0 ? set.gen.complexity : i == 1 ? set.gen.anchor : i == 2 ? set.gen.roll : set.gen.fill;
        /* ROLL and FILL at zero are inactive. Report OFF so the shared footer dims their label and value
         * together, while leaving the knobs editable to re-enable them. COMPLEXITY and ANCHOR have no OFF state. */
        if (i >= 2 && v < 0.005f)
            text_cat(t, "OFF");
        else {
            int_text((int32_t)(v * 100.0f), t);
            text_cat(t, "%");
        }
    } else
        fx_value(fxk(), i, t);
}

/* the tab bar under the header: the button's name, then the page's parts as tabs (the one you are on lit: the
 * button again, or SELECT, goes to the next); SEQ and FX also name the part edited, "< SUB FX >" */
static int32_t tab(int32_t x, const char *s, int on)
{
    int32_t w = text_w(&FONT_T, s) + 8;
    cv_rect(x, 0, w, 13, on ? C_HI : C_BLOCK);
    cv_text(x + 4, 1, &FONT_T, s, on ? C_BLACK : C_GRAY);
    return x + w + 3;
}
#if CH_MIX_TABS
static const char *const MIX_TAB[3] = {"LEVELS", "ROUTE", "GROOVE"};
static void tab_row(const char *const *name, uint32_t n, uint32_t open)   /* n tabs across the row */
{
    int32_t w = 240 / (int32_t)n, x = 1;
    uint32_t i;
    for (i = 0; i < n; i++, x += w) {
        cv_rect(x, 0, w - 2, 13, i == open ? C_HI : C_BLOCK);
        cv_text(x + (w - 2 - text_w(&FONT_T, name[i])) / 2, CH_BUSES && n > 3u ? 0 : 1, &FONT_T, name[i], i == open ? C_BLACK : C_GRAY);
    }
}
#endif
static int32_t crumb(int32_t x, const char *s, int active)
{
    cv_text(x, 1, &FONT_T, s, active ? C_HI : C_GRAY);
    return x + text_w(&FONT_T, s);
}
static int32_t crumb_sep(int32_t x)
{
    cv_text(x + 4, 1, &FONT_T, ">", C_DIM);
    return x + text_w(&FONT_T, ">") + 10;
}
/* the pages' buttons as printed (GLOBAL's parts: GPART, ui/global.c): for the tabs and the header (page_say) */
static const char *const BTN[NPAGES] = {"HOME", "HOME", "FX", "GLO", "SEQ", "LFO", "", "HOME", "ENV", "ARP", "HOME", "EDIT"};
BRK_COLD static void draw_tabs(void)
{
    uint32_t i;
    int32_t x, room, mode_w;
    char part[20];
    const char *select_mode;
    part[0] = 0;
    select_mode = ui.page == PG_SEQ ? ed_event_edit() ? "SEL EDIT" : "SEL NAV" : 0;
    mode_w = select_mode ? text_w(&FONT_T, select_mode) + 6 : 0;
    cv_strip(14);
    x = ui.page == PG_MIX || (CH_BUSES && ui.page == PG_FX) ? 4 : cv_text(4, 1, &FONT_T, BTN[ui.page % NPAGES], C_WHITE) + 6;
    if (ui.page == PG_SPLIT && ui.home_hold && set.split) {
        int half = brk_get_half_ctx(ch_engine);
        uint32_t target_b = half != 0;   /* A latched (or neither): target B; B latched: target A */
        x = tab(x, "HOME HOLD", 1);
        tab(x, target_b ? "BREAK B" : "BREAK A", 1);
        text_cat(part, break_name(target_b ? split_b_of(set.brk) : set.brk));
    } else if (home_page()) {            /* HOME: the part open; ALGORITHM turns the break */
        tab(x, HS_NAME[home_sec()], 1);
        text_cat(part, break_name(set.brk));
    }
    else if (ui.page == PG_TAP) {
        static const char hold_hint[] = "HOLD ENV: SELECT BPM";
        x = tab(x, "TAP TEMPO", 1);
        if (232 - text_w(&FONT_XS, hold_hint) > x)
            cv_text(232 - text_w(&FONT_XS, hold_hint), 3, &FONT_XS, hold_hint, C_AMB);
    }
    else if (ui.page == PG_ARP) {        /* the key shown, "< FILTER MORE >", "< BOMBACLOT MORE >" */
        char pn[8] = "PAD ";
        if (arp_kind == AK_OFF) {         /* "KEY 5" */
            char kn[8] = "KEY ";
            int_text((int32_t)arp_key + 1, kn + 4);
            tab(x, kn, 1);
            key_label(arp_key, part);
        } else if (arp_kind != AK_PAD) {
            pn[0] = arp_kind == AK_LOOP ? 'L' : 'S';
            pn[1] = 0;
            int_text((int32_t)(arp_kind == AK_LOOP ? arp_li : arp_si) + 1, pn + 1);
            x = tab(x, pn, 1);
            x = tab(x, "MAIN", !ly_part);
            tab(x, "MORE", ly_part);
            /* The focused sample name has its own large title in ARP's performance body. */
        } else {
            int_text((int32_t)pfx_sel + 1, pn + 4);
            tab(x, pn, 1);
            text_cat(part, fx_type_name(usl(fxk())->type));
            if (FXPG) {
                text_cat(part, " ");
                text_cat(part, fx_part_name());
            }
        }
    }
#if CH_GLO_TABS
    else if (ui.page == PG_GLOBAL)       /* GLOBAL's sections (the break's name is the header's, PACK's item its own page's) */
        glo_tabs(x);
#else
    else if (ui.page == PG_GLOBAL) {     /* the accordion names its section; PACK uses its own selected item */
        if (ui.gpage == GP_PACK) {
            tab(x, "PACK", 1);
            arp_pack_label(part);
        } else
            text_cat(part, break_name(set.brk));
    }
#endif
#if CH_MIX_TABS
    else if (ui.page == PG_MIX)
        tab_row(MIX_TAB, 3u, ui.mpage);
#else
    else if (ui.page == PG_MIX) {
        const char *section = ui.mpage == 1u ? "ROUTE" : ui.mpage == 2u ? "GROOVE" : "LEVELS";
        x = crumb(x, "LFO", 0);
        x = crumb_sep(x);
        x = crumb(x, "MIXER", 0);
        x = crumb_sep(x);
        x = crumb(x, section, ui.mpage != 1u);
        if (ui.mpage == 1u) {
            x = crumb_sep(x);
            crumb(x, RT_NAME[ui.rt_row], 1);
        }
    }
#endif
#if CH_BUSES
    else if (ui.page == PG_FX) {         /* the buses: a mark an effect, a line round the one the open effect sends to */
        uint8_t at[BUS_M + 1u] = {0};
        tab_row(BUS_NAME, BUS_M + 1u, ui.fx_bus);
        for (i = 0; i < BRK_FX_SLOTS; i++)
            if ((*chs(i)).type != FXT_EMPTY)
                cv_rect((int32_t)slot_bus(i) * 48 + 5 + 6 * at[slot_bus(i) % 5u]++, 11, 4, 2, slot_bus(i) == ui.fx_bus ? C_BLACK : C_AMB);
        i = slot_to(ui.fx_focus % BRK_FX_SLOTS);
        if (i && !ui.fx_chain)
            cv_frame((int32_t)i * 48 - 47, 0, 46, 13, C_HI);
    }
#else
    else if (ui.page == PG_FX) {        /* CHAIN, then the chain at a glance: a box a slot (amber: on; grey:
                                          * bypassed; an outline: empty), the cursor's underlined */
        x = tab(x, "CHAIN", ui.fx_chain);
        for (i = 0; i < BRK_FX_SLOTS; i++) {
            uint32_t ty = (*chs(i)).type, op = fx_open(i);
            if (ty == FXT_EMPTY)
                cv_frame(x, 1, 13, 11, C_LINE);
            else
                cv_rect(x, 1, 13, 11, op ? C_HI : C_LINE);
            cv_text(x + 4, 0, &FONT_T, SLOT_NUM[i], op ? C_BLACK : C_GRAY);
            if (!ui.fx_chain && i == (ui.fx_focus % BRK_FX_SLOTS))
                cv_rect(x, 13, 13, 1, C_WHITE);
            x += 15;                     /* (six of them: A-49i) */
        }
        if (!ui.fx_chain) {
            text_cat(part, fx_type_name((*chs(ui.fx_focus)).type));
            if (FXPG) {            /* "< MB COMP X-OVER >", "< FILTER MOD >" */
                text_cat(part, " ");
                text_cat(part, fx_part_name());
            }
        }
    }
#endif
    else {                             /* SEQ: where you are, with the framed item alongside its path */
        char c[48];
        uint32_t l;
        for (l = 0; l <= ed.lvl; l++) {
            c[0] = 0;
            if (l == 0u)
                text_cat(c, "SESSION");
            else if (l == 1u) {
                c[0] = 'P';
                int_text((int32_t)ed.pat + 1, c + 1);
            } else if (l == 2u) {
                text_cat(c, "BAR ");
                int_text((int32_t)ed.bar + 1, c + 4);
            } else {
                text_cat(c, "16TH ");
                int_text((int32_t)ed.step + 1, c + 5);
            }
            if (l)
                x = crumb_sep(x);
            x = crumb(x, c, l == ed.lvl);
        }
        c[0] = 0;
        if (ed.lvl == ED_SESSION) {
            if (ed.recit)
                text_cat(c, "REC SETUP");
            else if (ed_event_edit()) {
                c[0] = 'P';
                int_text((int32_t)ed.pat + 1, c + 1);
                text_cat(c, " / ");
                if (ed_ev_ok())
                    ed_name(ed.pat, c + text_len(c), ed_at(ed.pat, (uint32_t)ed.ev));
                else
                    text_cat(c, "EMPTY");
            }
            else if (!ed.zoom)
                text_cat(c, "TOTAL / 16 PATTERNS");
            else if (ed.zoom < 4u)
                ed_zoom_name(c);
            else {
                char z[24];
                c[0] = 'P';
                int_text((int32_t)ed.pat + 1, c + 1);
                text_cat(c, " / ");
                ed_zoom_name(z);
                text_cat(c, z);
            }
            x += 8;
        } else {
            if (ed_event_edit() && ed_ev_ok())
                ed_name(ed.pat, c, ed_at(ed.pat, (uint32_t)ed.ev));
            else if (ed.lvl == ED_PATTERN) {
                text_cat(c, "BAR ");
                int_text((int32_t)ed.bar + 1, c + 4);
            } else if (ed.lvl == ED_BAR) {
                text_cat(c, "16TH ");
                int_text((int32_t)ed.step + 1, c + 5);
            } else if (ed_ev_ok())
                ed_name(ed.pat, c, ed_at(ed.pat, (uint32_t)ed.ev));
            else
                text_cat(c, "EMPTY");
            x = crumb_sep(x);
        }
        room = 236 - x - mode_w;
        while (text_len(c) > 1u && text_w(&FONT_T, c) > room)
            c[text_len(c) - 1u] = 0;
        if (room > 0 && c[0])
            crumb(x, c, ed.lvl == ED_EVENT || ed_event_edit());
    }
    if (select_mode)
        cv_text(236 - text_w(&FONT_T, select_mode), 1, &FONT_T, select_mode, ed_event_edit() ? C_HI : C_GRAY);
    if (part[0]) {                       /* "< PART >": SELECT turns it */
        char t[24] = "< ";
        text_cat(t, part);
        text_cat(t, " >");
        cv_text(236 - text_w(&FONT_T, t), 1, &FONT_T, t, C_HI);
    }
    cv_blit(0, 30);                      /* (right under the header, on every page) */
}

/* the header, when a page opens or turns to another part: the button as printed and the part as its tab shows it
 * ("GLO PITCH", "SEQ SESSION", "FX SLOT 2 TREMOLO", "ENV TAP TEMPO") */
static void page_say(void)
{
    char t[24];
    t[0] = 0;
    switch (ui.page) {
    case PG_HOME: text_cat(t, "PERFORM"); break;
    case PG_BASS: text_cat(t, "BASS"); break;
    case PG_GEN: text_cat(t, "GENERATOR"); break;
    case PG_SPLIT: text_cat(t, sp_part == 2u ? "SPLIT BASS" : sp_part ? "SPLIT B" : "SPLIT"); break;
    case PG_LOOP: text_cat(t, "LOOP"); break;
    case PG_GLOBAL:
        if (ui.gpage == GP_PACK) {
            text_cat(t, "PACK ");
            arp_pack_label(t + text_len(t));
        } else
            text_cat(t, GPART[ui.gpage % GPARTS]);
        break;
    case PG_MIX:
        text_cat(t, ui.mpage == 1u ? CH_BUSES ? "ROUTE " : "MIXER ROUTE" : ui.mpage == 2u ? "MIXER GROOVE" : "MIXER LEVELS");
        if (CH_BUSES && ui.mpage == 1u)
            text_cat(t, rt_name(ui.rt_row));
        break;
    case PG_SEQ: text_cat(t, ed.road ? ed_road_name() : ED_LVL[ed.lvl % ED_NLVL]); break;
    case PG_TAP: text_cat(t, "TAP TEMPO"); break;
    case PG_ARP:
        if (arp_kind == AK_OFF) {        /* "KEY 6 NOTHING ON IT" */
            text_cat(t, "KEY ");
            int_text((int32_t)arp_key + 1, t + 4);
            text_cat(t, " NOTHING ON IT");
            break;
        }
        if (arp_kind != AK_PAD) {        /* "LOOP 1 BASS", "SHOT 3 BOMBACLOT MORE" */
            text_cat(t, arp_kind == AK_LOOP ? "LOOP " : "SHOT ");
            int_text((int32_t)(arp_kind == AK_LOOP ? arp_li : arp_si) + 1, t + 5);
            text_cat(t, " ");
            text_cat(t, arp_kind == AK_LOOP ? lyL[arp_li].name : lyS[arp_si].name);
            if (ly_part)
                text_cat(t, " MORE");
            break;
        }
        text_cat(t, "PAD ");
        int_text((int32_t)pfx_sel + 1, t + 4);
        text_cat(t, " ");
        text_cat(t, fx_type_name(usl(fxk())->type));
        if (FXPG) {
            text_cat(t, " ");
            text_cat(t, fx_part_name());
        }
        break;
    case PG_FX:
        if (ui.fx_chain) {
            text_cat(t, CH_BUSES ? "ALL 6 IN USE" : "CHAIN");
            break;
        }
#if CH_BUSES
        text_cat(t, BUS_NAME[ui.fx_bus]);
        text_cat(t, " ");
#else
        text_cat(t, "SLOT ");
        int_text((int32_t)(ui.fx_focus % BRK_FX_SLOTS) + 1, t + 5);
        text_cat(t, " ");
#endif
        text_cat(t, fx_type_name((*chs(ui.fx_focus)).type));
        if (FXPG) {
            text_cat(t, " ");
            text_cat(t, fx_part_name());
        }
        break;
    default: break;
    }
    app_say(BTN[ui.page % NPAGES], t);
    arp_quiet();                          /* (ARP's header says it itself) */
    if (ui.guide)
        ui.guide_redraw = 1u;             /* page and accordion changes update the contextual guide */
}

static const char *foot_knob(uint32_t i, char *t);

static void help_context(char *t)
{
    static const char *const PAGE_TITLE[] = {"HOME", "HOME", "FX", "GLOBAL", "SEQUENCER", "MIXER",
                                              "", "HOME", "TAP TEMPO", "ARP", "HOME", "BASS"};
    _Static_assert(sizeof PAGE_TITLE / sizeof PAGE_TITLE[0] == NPAGES, "a page without a name here crashes SEL's help");
    t[0] = 0;
    text_cat(t, ui.page == PG_SEQ && ed.road ? ed_road_name() : PAGE_TITLE[ui.page % NPAGES]);
    if (ui.page == PG_SPLIT && sp_part == 2u && !sp_b()) {
        text_cat(t, ", SPLIT BASS");
    } else if (ui.page == PG_SPLIT && sp_b()) {
        text_cat(t, ", SPLIT B");
    } else if (home_page()) {
        text_cat(t, ", ");
        text_cat(t, HS_NAME[home_sec()]);
    } else if (ui.page == PG_FX) {
        text_cat(t, ui.fx_chain ? CH_BUSES ? " BUS" : " CHAIN" : " SLOT ");
        if (!ui.fx_chain) {
            int_text((int32_t)(ui.fx_focus % BRK_FX_SLOTS) + 1, t + text_len(t));
            text_cat(t, " ");
            text_cat(t, fx_type_name((*chs(ui.fx_focus)).type));
            if (FXPG) {
                text_cat(t, " ");
                text_cat(t, fx_part_name());
            }
        }
    } else if (ui.page == PG_GLOBAL) {
        text_cat(t, ", ");
        text_cat(t, GPART[ui.gpage % GPARTS]);
    } else if (ui.page == PG_MIX) {
        text_cat(t, ", ");
        text_cat(t, ui.mpage == 1u ? "ROUTE" : ui.mpage == 2u ? "GROOVE" : "LEVELS");
    } else if (ui.page == PG_SEQ && !ed.road) {
        text_cat(t, ", ");
        text_cat(t, ed.lvl == ED_SESSION ? "SESSION" : ed.lvl == ED_PATTERN ? "PATTERN" :
                    ed.lvl == ED_BAR ? "BAR" : "EVENT");
    } else if (ui.page == PG_ARP) {
        text_cat(t, arp_kind == AK_PAD ? ", PAD" : arp_kind == AK_LOOP ? ", LOOP" :
                    arp_kind == AK_SHOT ? ", SHOT" : ", KEY");
    }
}

/* While SEL is held, replace the whole display with the current page's combinations and shifted knobs. */
BRK_COLD static void draw_help(void)
{
    const char *left[11] = {"+ ALGORITHM", "+ SELECT", "+ PRESETS", "+ REC", "+ ARP", "+ SAVE",
                            "+ LFO", "+ ENV", "KEY + SEL", "+ PLAY", ""};
    const char *right[11] = {"BREAK", "PAGE MENU", "PATTERN", "CLEAR PATTERN", "RANDOM PATTERN",
                            "UNDO / REDO", "FX ONLY", "PAGE GUIDE", "RESET KEY SETTINGS",
                             "", ""};
    char context[48], value[16];
    uint32_t i, band;
    help_context(context);
    if (ui.page == PG_SEQ)
        right[1] = ed.road > 1u ? gm_panel() ? "LIVES" : "ZOOM" : ed.road ? "MOVE BY BARS" : "CHANGE TRACK";
    else if (ui.page == PG_ARP)
        right[1] = "SELECT SHOWN KEY";
    else if (ui.page == PG_GLOBAL && ui.gpage == GP_PACK)
        right[1] = "PACK PART / ITEM";
    else if (ui.page == PG_GLOBAL && ui.gpage == GP_LINK)
        right[1] = "SELECT DEVICE";
    else if (ui.page == PG_GLOBAL)
        right[1] = "GLOBAL ITEM";
    else if (ui.page == PG_FX)
        right[1] = "FX SLOT / PART";
    else if (ui.page == PG_MIX)
        right[1] = "MIXER ITEM";
    else if (home_page())
        right[1] = "HOME PART";
    if (ui.pad_focus == PAD_TAPESTOP && set.pads.stop_mode == STOP_SCRATCH)
        right[0] = "JOG THE RECORD";
    if (ui.page == PG_SEQ) {
        right[0] = ed.road > 1u ? "BACK TO HIGHWAY" : ed.road ? "BACK TO SESSION" : "ZOOM TIMELINE";
        right[3] = ed.road > 1u ? "NOT HERE" : "PUNCH SELECTED ITEM";
        if (ed.road > 1u)
#if CH_UNLOCKS
            right[2] = ul_open(UL_RACER) ? "BIKES" : "RIDERS";
#else
            right[2] = "RIDERS";
#endif
    }
    if (ui.page == PG_TAP)
        right[1] = "NO PAGE MENU";
    if (ui.page == PG_ARP && arp_kind == AK_PAD)
        right[2] = "PAD EFFECT";
    else if (ui.page == PG_ARP && (arp_kind == AK_LOOP || arp_kind == AK_SHOT))
        right[2] = "KEY LOOP / SHOT";
    else if (ui.page == PG_GLOBAL && ui.gpage == GP_PACK && pk_section == PS_PADS)
        right[2] = "PAD EFFECT";
    if (ui.page == PG_FX)
        right[6] = "A/B COMPARE";
    else if (ui.page == PG_SEQ && !ed.road)
        right[6] = "CLEAR THE VIEW";
    right[9] = set.play_mode == PM_PLAY ? "TO SONG MODE" : "TO PLAY MODE";
    if (set.play_mode == PM_PLAY)
        right[3] = "SONG MODE ONLY";
    if (ui.page == PG_ARP && (arp_kind == AK_PAD || arp_kind == AK_LOOP)) {
        left[10] = "SEL + BLACK KEY";
        right[10] = arp_kind == AK_LOOP ? "RESTART LOOP" : "LATCH FX PAD";
    } else if (key_tuned() >= 0) {
        left[10] = "FX + KEY";
        right[10] = "LOOP / SLICE FX";
    } else if (ui.page == PG_SEQ && !ed.road) {
        left[10] = "SEL + SEQ";
        right[10] = ed.lvl == ED_SESSION && !ed.zoom && !ed.recit ? "HIGHWAY" : "ZOOM OUT";
    }
    if (key_tuned() >= 0) {
        left[8] = "+ FX";
        right[8] = "KEY LOOP / SLICE FX";
    } else if (ui.page == PG_FX) {
        left[8] = "+ FX";
        right[8] = "BYPASS SLOT";
    } else if (ui.page == PG_ARP && arp_kind == AK_PAD) {
        left[8] = "+ FX";
        right[8] = "SET PAD TARGET";
    } else if (ui.page == PG_ARP) {
        left[8] = "+ FX";
        right[8] = "OPEN FX PAGE";
    } else if (ui.page == PG_GLOBAL && ui.gpage == GP_LINK) {
        left[8] = "SEL";
        right[8] = "CONNECT / APPROVE";
    } else if (ui.page == PG_SEQ) {
        left[8] = "+ WHITE KEY";
        right[8] = ed.road > 1u ? "PLAYS A SLICE" : ed_overview() ? "ADD / REMOVE CHAIN" : "SELECT PLACE ONLY";
    } else if (ui.page == PG_TAP || ui.page == PG_BASS) {   /* (their white keys aren't slices) */
        left[8] = "";
        right[8] = "";
    }

    for (band = 0; band < 4u; band++) {
        int32_t top = (int32_t)band * 60;
        cv_strip(60);
        if (!band) {
            cv_text(8, 4, &FONT_B, "SEL COMBINATIONS", C_WHITE);
            cv_text(8, 27, &FONT_T, context, C_HI);
            cv_text(232 - text_w(&FONT_XS, "RELEASE TO RETURN"), 7, &FONT_XS, "RELEASE TO RETURN", C_GRAY);
            cv_rect(8, 42, 224, 1, C_LINE);
        }
        for (i = 0; i < 11u; i++) {
            int32_t y = 45 + (int32_t)i * (left[10][0] ? 14 : 15);   /* (eleven rows: closer, above the foot's line) */
            if (!left[i][0])
                continue;
            if (y + 14 <= top || y >= top + 60)
                continue;                /* (a row across two bands: drawn in both, each its part) */
            cv_rect(8, y - top, 224, 14, i & 1u ? C_BLACK : C_BLOCK);
            cv_text(13, y - top + 2, &FONT_XS, left[i], C_HI);
            cv_text(112, y - top + 2, &FONT_XS, right[i], C_WHITE);
        }
        if (band == 3u) {
            cv_rect(8, 203 - top, 224, 1, C_LINE);
            for (i = 0; i < 4u; i++) {
                value[0] = 0;
                const char *name = foot_knob(i, value);
                int32_t x = 4 + (int32_t)i * 60;
                cv_text(x + 2, 208 - top, &FONT_XS, name && name[0] ? name : "-", C_HI);
                cv_text(x + 2, 222 - top, &FONT_XS, value[0] ? value : "-", C_WHITE);
            }
        }
        cv_blit(0, (uint32_t)top);
    }
}

/* knob i's name, and its value into t, as the foot shows them (0: no knob there) */
static const char *foot_knob(uint32_t i, char *t)
{
    static const char *const KN[NPAGES][4] = {{"GATE", "FILTER", "FX", "CMPLX"},
                                              {"CMPLX", "ANCHOR", "ROLL", "FILL"},
                                              {"P1", "P2", "P3", "MIX"},
                                              {"CLOCK IN", "CLOCK OUT", "BLUETOOTH", "MIDI TO"},
                                              {"", "", "", ""},
                                              {"BREAK", "LOOPS", "SHOTS", CH_BASS_SUBWAY ? "BASS" : ""},
                                              {"", "", "", ""},
                                              {"LENGTH", "FROM", "PITCH", "GAIN"},
                                              {"TEMPO", "FINE", "HALF / X2", "CLICK"},
                                              {"P1", "P2", "P3", "MIX"},
                                              {"MODE", "BREAK B", "BAR A", "BAR B"}};
    static const char *const KN_PITCH[4] = {"PITCH", "", "SNAP", ""}   /* (the grains: STRETCH's GRAIN) */;
    static const char *const KN_SYS[4] = {"PITCH RANGE", "DEBUG", "SPLIT VIEW", "RESET ALL"};
    static const char *const KN_MIX_GROOVE[4] = {"SWING", "", "", ""};
    static const char *const KN_CHAN[4] = {"CHANNEL", "NOTES OUT", "CC OUT", "PC OUT"};
    static const char *const KN_LAYER[4] = {"LOOPS", "SHOTS", "HOLD", ""};
    if (ui.page == PG_GLOBAL && ui.gpage == GP_LINK)
        return 0;                       /* LINK is button-driven: SEL link/approve, HOME decline */
#if CH_BASS_SUBWAY
    if (ui.page == PG_BASS)
        return bass_ui_knob(i, t);      /* EDIT: the bass's section */
#endif
    const char *name = ui.page == PG_GLOBAL && ui.gpage == GP_PACK ? arp_pack_knob_name(i)
                       : ui.page == PG_MIX && ui.mpage == 2u && !mix_routed() ? KN_MIX_GROOVE[i]
                       : ui.page == PG_GLOBAL && ui.gpage == GP_SYS ? (i == 2u && sys_usb() ? "USB AUDIO" : i == 2u && !sv_choice() ? "" : KN_SYS[i])
                       : ui.page == PG_GLOBAL && ui.gpage == GP_VOICES ? KN_LAYER[i]
                       : ui.page == PG_GLOBAL && ui.gpage == GP_CHAN ? KN_CHAN[i]
                       : ui.page == PG_GLOBAL && ui.gpage == GP_PITCH ? KN_PITCH[i] : ui.page == PG_MIX && mix_routed()
                       ? rt_knob((int)i) : KN[ui.page][i];
    t[0] = 0;
    if (ui.shown >= 100 && key_tuned() >= 0) {   /* a white key held: its loop, or its slice's effect (the split view
                                                  * with none held: the page's knobs, as they turn) */
        if (ui.key_layer)
            slx_knob_value(ui.shown - 100, (int)i, t);
        else
            key_knob_value(ui.shown - 100, (int)i, t);
        return ui.key_layer ? SLX_KNOB[i] : KEY_KNOB[i];
    }
    if (ui.shown >= 0 && ui.shown < 100 && ui.pad_focus >= 0) {   /* a pad held: its own settings (STRETCH on its way
                                          * back: the page's, as they turn) */
        name = pad_knob_name(ui.shown, (int)i);
        if (!name)
            return 0;
        pad_knob_value(ui.shown, (int)i, t);
        return name;
    }
    if (ui.page == PG_ARP && arp_kind != AK_PAD)   /* a loop or a shot: its knobs */
        name = ly_knob_name(i);
#if CH_BUSES
    else if (ui.page == PG_FX && (ui.fx_chain || ui.btn >> B_SEL & 1u)) {   /* SEL: where the slot is, where it goes */
        fxs_value((int)i, t);
        return FXS_NAME[i];
    }
#else
    else if (ui.page == PG_FX && ui.fx_chain) {   /* CHAIN: each slot's MIX ("2 MIX", "4 SEND"; SEL: "5 MIX") */
        static char cn[16];
        uint32_t c = chain_k(i), ty = (*chs(c)).type % BRK_NFXT;
        cn[0] = 0;
        text_cat(cn, (*chs(c)).type == FXT_EMPTY ? "EMPTY" : fx_type_name(ty));
        if ((*chs(c)).type != FXT_EMPTY)
            mix_text(c, t);
        else
            t[0] = 0;
        return cn;
    }
#endif
    else if (ui.page == PG_FX || ui.page == PG_ARP)   /* the focused slot's effect: its settings, then MIX */
        name = fx_param_name(fxk(), (int)i);
    else if (ui.page == PG_SEQ)
        name = ed_knob(i);
#if CH_SPLIT_BASS
    else if (ui.page == PG_SPLIT && sp_bass()) {   /* BASS: what the bass follows and plays */
        sbass_value((int)i, t);
        return SB_KNOB[i];
    }
#endif
    else if (ui.page == PG_SPLIT && sp_b()) {   /* B (or SEL held): the mode's option, B's own */
        static const char *const KN_SPSEL[4] = {"OPTION", "B TEMPO", "B PITCH", "B LEVEL"};
        split_sel_value((int)i, t);
        return KN_SPSEL[i];
    }
    knob_value((int)i, t);
    return name;
}

/* A single state contract for the four contextual foot controls. OFF and NONE remain editable;
 * BYPASS remains editable too; only UNAVAILABLE is rejected by the owning input handler. */
enum { FOOT_ACTIVE, FOOT_OFF, FOOT_BYPASS, FOOT_NONE, FOOT_UNAVAILABLE };
static uint8_t foot_knob_state(uint32_t i, const char *value, int unavailable)
{
    if (unavailable)
        return FOOT_UNAVAILABLE;
    if (value[0] == 'N' && value[1] == 'O' && value[2] == 'N' && value[3] == 'E' && !value[4])
        return FOOT_NONE;
    if ((value[0] == 'O' && value[1] == 'F' && value[2] == 'F' && !value[3]) ||
        (value[0] == 'M' && value[1] == 'O' && value[2] == 'D' && value[3] == ' ' &&
         value[4] == 'O' && value[5] == 'F' && value[6] == 'F' && !value[7]))
        return FOOT_OFF;
    if (!CH_BUSES && ui.shown < 0 && ui.page == PG_FX && ui.fx_chain) {
        uint32_t k = chain_k(i);
        return (*chs(k)).type == FXT_EMPTY ? FOOT_NONE : fx_open(k) ? FOOT_ACTIVE : FOOT_BYPASS;
    }
    if (ui.shown < 0 && (ui.page == PG_FX || (ui.page == PG_ARP && arp_kind == AK_PAD) ||
                         (ui.page == PG_GLOBAL && ui.gpage == GP_PACK && pk_section == PS_PADS))) {
        if (usl(fxk())->type == FXT_EMPTY)
            return FOOT_NONE;
#if CH_ARP_KEYS
        if (ui.page == PG_ARP ? !(pfx_on() >> pfx_sel % NPFX & 1u) : !usl(fxk())->on)
#else
        if (!usl(fxk())->on)
#endif
            return FOOT_BYPASS;
    }
    return FOOT_ACTIVE;
}
static uint16_t foot_knob_name_color(uint8_t state)
{
    return state == FOOT_ACTIVE ? C_GRAY : state == FOOT_BYPASS || state == FOOT_OFF || state == FOOT_NONE ? C_DIM :
           state == FOOT_UNAVAILABLE ? C_AMB : C_GRAY;
}
static uint16_t foot_knob_value_color(uint8_t state)
{
    return state == FOOT_ACTIVE ? C_WHITE : state == FOOT_BYPASS ? C_GRAY :
           state == FOOT_UNAVAILABLE ? C_AMB : C_DIM;
}

/* the foot: the pads, then the page and its knobs with their values */
BRK_COLD static void draw_foot(const brk_status_t *st)
{
    uint32_t i, amid, arp = ui.page == PG_ARP || ed_layer_on(), alit = arp ? arp_lit(&amid) : 0u;
    int super = ui.page == PG_SEQ && ed_superzoom();
    int dub_preset = ui.shown < 0 && ui.page == PG_FX && !ui.fx_chain &&
                     (*chs(ui.fx_focus)).type == FXT_DELAY && FXPG == DUB_PRESET_PAGE;
    char t[16];
#if CH_ARP_KEYS
    if (!super && !kb_on())
#else
    if (!super)
#endif
        draw_tabs();
    if (ed_asking()) {             /* SEQ: a clear asked, or just done */
        ed_draw_ask();
        return;
    }
    cv_strip(super ? 28 : 48);
#if CH_ARP_KEYS
    if (kb_on())                         /* ARP: the keys are the page; here the shown one's parts */
        kb_parts();
    else
#endif
    if (!super) for (i = 0; i < 11u; i++) { /* the pads; on ARP (and SEQ's SHOTS / LOOPS) the keys' effects (latched: amber below, shown: white) */
        int on = arp ? (int)(alit >> i & 1u) : (int)(st->pads >> i & 1u);
        const char *nm = PAD_NAME[i];
        int32_t x = 2 + (int32_t)i * 21;
        if (arp) {                       /* ARP: each key as what it plays (KMAP): its effect, L1, S3; a loop or
                                          * shot marked above, the shown key white below */
            char kt[4];
            uint32_t kk;
            nm = key_short(i, kt, &kk);
            cv_rect(x, 0, 20, 14, on ? C_HI : kk == BKK_OFF ? C_BLACK : C_BLOCK);
            if (kk != BKK_FX && kk != BKK_OFF)
                cv_rect(x, 0, 20, 2, on ? C_WHITE : C_HI);
            cv_text(x + (20 - text_w(&FONT_T, nm)) / 2, 1, &FONT_T, nm, on ? C_BLACK : i == arp_key ? C_WHITE : C_GRAY);
            if (kk == BKK_FX && pfx_latched >> i & 1u)
                cv_rect(x, 12, 20, 2, C_AMB);
            else if (kk == BKK_LOOP && (bk_kind(i, &kk), ly_lat >> (kk % BRK_LY_LOOPS) & 1u))
                cv_rect(x, 12, 20, 2, C_AMB);
            else if (i == arp_key)
                cv_rect(x, 12, 20, 2, C_WHITE);
            continue;
        }
        cv_rect(x, 0, 20, 14, on ? C_HI : C_BLOCK);
        cv_text(x + (20 - text_w(&FONT_T, nm)) / 2, 1, &FONT_T, nm, on ? C_BLACK : C_GRAY);
    }
    for (i = 0; i < 4u; i++) {
        const char *name = foot_knob(i, t);
        int unavailable = ui.shown < 0 &&
            ((ui.page == PG_LOOP && !home_loop_available()) ||
             (ui.page == PG_TAP && i < 3u && ext_active()));
        uint8_t state;
        uint16_t nc, vc;
        if (!name || (dub_preset && !name[0]))
            continue;
        state = foot_knob_state(i, t, unavailable);
        nc = state == FOOT_ACTIVE && (ui.shown >= 0 || (ui.page == PG_ARP && arp_kind != AK_PAD) ||
                                       (ui.page == PG_GLOBAL && ui.gpage == GP_PACK)) ? C_HI :
             (ui.page == PG_FX || ui.page == PG_ARP || (ui.page == PG_GLOBAL && ui.gpage == GP_PACK)) &&
             state != FOOT_UNAVAILABLE ?
             (state == FOOT_ACTIVE ? C_HI : foot_knob_name_color(state)) : foot_knob_name_color(state);
        vc = foot_knob_value_color(state);
        cv_text(4 + (int32_t)i * 60, super ? 0 : 18, &FONT_T, name, nc);
        if (dub_preset && i == 0u)
            cv_text(4 + (int32_t)i * 60, super ? 12 : 30, &FONT_T, t, vc);
        else
            cv_text(4 + (int32_t)i * 60, super ? 12 : 30, &FONT_XS,
                    state == FOOT_UNAVAILABLE ? (ui.page == PG_TAP ? "EXT CLOCK" : "PACK ONLY") : t, vc);
    }
    cv_blit(0, super ? 212 : 192);
}

/* the screen reader (fm1-reader; fm1-base's announce.c sends it, the words file says it: words.tsv). Messages go
 * through app_say (a run of them, a knob turning, said once it settles); here, what the screen is: a new page,
 * part, key or pad held, or the SEL card (when it settles), everything on WHERE, and play / stop */
/* sp_buf: the text being built. Reuse the pool for screen-reader text; speak() never runs while the demo
 * does, and the text is copied away (sent, or into announce.c's ann_later) before speak() returns */
static char sp_buf_storage[ANN_MAX + 1u] PLAT_POOL;
#define sp_buf sp_buf_storage
typedef char sp_buf_fits[sizeof sp_buf_storage >= ANN_MAX + 1u ? 1 : -1];
static void sp_cat(const char *s)
{
    uint32_t n = 0;
    while (sp_buf[n])
        n++;
    while (*s && n < ANN_MAX)
        sp_buf[n++] = *s++;
    sp_buf[n] = 0;
}
static void screen_text(int all)         /* into sp_buf: the screen's name, its knobs; all: the transport too */
{
    uint32_t i;
    char t[48], k[8];
    brk_status_t ss;
    brk_status_ctx(ch_engine, &ss);
    sp_buf[0] = 0;
    if (ui.env_hold) {
        sp_cat("BPM CONTROL. SELECT CHANGES WHOLE BPM. ALGORITHM CHANGES TENTHS. RELEASE ENV TO RETURN.");
        return;
    }
    if (ui.help) {                       /* SEL held: this page's combinations and shifted knobs */
        if (home_page())
            sp_cat(HS_NAME[home_sec()]);
        else {
            help_context(t);
            sp_cat(t);
        }
        sp_cat(". ALGORITHM: ");
        sp_cat(ui.page == PG_SEQ ? ed.road > 1u ? "HIGHWAY" : ed.road ? "SESSION" : "ZOOMS TIMELINE" : ui.pad_focus == PAD_TAPESTOP && set.pads.stop_mode == STOP_SCRATCH
                ? "JOGS THE RECORD" : "BREAK");
        sp_cat(". SELECT ");
        if (ui.page == PG_SEQ)
            sp_cat(ed.road > 1u ? gm_panel() ? "LIVES" : "ZOOMS" : ed.road ? "MOVES BARS" : "CHANGES TRACK");
        else if (ui.page == PG_ARP)
            sp_cat("SELECTS SHOWN KEY");
        else if (ui.page == PG_GLOBAL && ui.gpage == GP_PACK)
            sp_cat("CHANGES PACK PART OR ITEM");
        else if (ui.page == PG_GLOBAL && ui.gpage == GP_LINK)
            sp_cat("SELECTS DEVICE");
        else if (ui.page == PG_GLOBAL)
            sp_cat("CHANGES GLOBAL ITEM");
        else if (ui.page == PG_FX)
            sp_cat("SLOT OR PART");
        else if (ui.page == PG_MIX)
            sp_cat("SELECTS MIXER ITEM");
        else if (ui.page == PG_TAP)
            sp_cat("HAS NO PAGE MENU");
        else
            sp_cat("MENU");
        sp_cat(". PRESETS: ");
        if (ui.page == PG_ARP && arp_kind == AK_PAD)
            sp_cat("PAD EFFECT");
        else if (ui.page == PG_ARP)
            sp_cat("LOOP OR SHOT");
        else if (ui.page == PG_GLOBAL && ui.gpage == GP_PACK && pk_section == PS_PADS)
            sp_cat("PAD EFFECT");
        else
            sp_cat(ui.page == PG_SEQ && ed.road > 1u ? "RIVAL" : "PATTERN");
        sp_cat(". REC ");
        sp_cat(set.play_mode == PM_PLAY || (ui.page == PG_SEQ && ed.road > 1u) ? "IS OFF" :
               ui.page == PG_SEQ ? "PUNCHES SELECTION" :
               home_page() || ui.page == PG_BASS || ui.page == PG_FX ? "CLEARS" : "CLEARS PATTERN");   /* (240 letters at most) */
        sp_cat(". ARP SHUFFLES. SAVE UNDOES. ENV GUIDE. PLAY: MODE.");
        if (ui.page == PG_FX)
            sp_cat(" LFO COMPARES.");
        else if (ui.page == PG_SEQ && !ed.road)
            sp_cat(" LFO CLEARS THE VIEW.");
        if (key_tuned() >= 0)
            sp_cat(" FX CHANGES KEY LOOP OR SLICE FX.");
        else if (ui.page == PG_FX)
            sp_cat(" FX BYPASSES");
        else if (ui.page == PG_ARP)
            sp_cat(arp_kind == AK_PAD ? " FX SETS PAD TARGET." : " FX OPENS FX PAGE.");
        else if (ui.page == PG_GLOBAL && ui.gpage == GP_LINK)
            sp_cat(" SELECT CONNECTS OR APPROVES.");
        else if (ui.page == PG_SEQ)
            sp_cat(ed.road > 1u ? "" : ed.road ? " WHITE KEY CHAINS." : ed_overview() ? " WHITE KEY ADDS OR REMOVES CHAIN." : " WHITE KEY SELECTS PLACE ONLY.");
        else if (ui.page != PG_BASS)     /* (EDIT's white keys play the bass) */
            sp_cat(" KEY RESET");
        for (i = 0; i < (CH_BUSES && ui.page == PG_FX ? 3u : 4u); i++) {   /* (FX: K4 is the MIX it always is) */
            const char *n = foot_knob(i, t);
            if (n && n[0]) {
                sp_cat(". K");
                int_text((int32_t)i + 1, k);
                sp_cat(k);
                sp_cat(" ");
                sp_cat(n);
                sp_cat(" ");
                sp_cat(t[0] ? t : "-");
            }
        }
        sp_cat(ui.page == PG_FX ? "." : ". RELEASE TO EXIT.");
        return;
    }
    if (ui.shown >= 100 && !ui.key_layer && duo_keys(&ss, brk_get_break_ctx(ch_engine))) {   /* the split view: both */
        const brk_break_t *b = brk_get_break_ctx(ch_engine);
        int32_t a = ss.slice < (int32_t)b->split ? ss.slice : ss.layer;
        sp_cat("BREAK A. KEY ");
        int_text(a + 1, t);
        sp_cat(t);
        sp_cat(" LOOP. BREAK B. KEY ");
        int_text((a == ss.slice ? ss.layer : ss.slice) + 1, t);
        sp_cat(t);
        sp_cat(" LOOP");
#if CH_SPLIT_BASS
    } else if (ui.shown == 100 + (int32_t)BRK_MAX_SLICES) {   /* the split's bass in the split view */
        sp_cat(set.sbass_follow == SBF_A ? "BREAK A. BASS " : "BREAK B. BASS ");
        note_text(sb_note, t);
        sp_cat(t);
#endif
    } else if (ui.shown >= 100) {
        sp_cat("KEY ");
        int_text(ui.shown - 99, t);
        sp_cat(t);
        sp_cat(ui.key_layer ? " SLICE EFFECT" : " LOOP");
    } else if (ui.shown >= 0) {
        sp_cat(PAD_NAME[ui.shown % BRK_NPADS]);
        sp_cat(" PAD");
    } else {
        page_say();                      /* (its header message: the button and the part) */
        sp_cat(ui.msg[0]);
        sp_cat(" ");
        sp_cat(ui.msg[1]);
        if (!all && ui.page == PG_SEQ && ed.road > 1u)   /* (the title's cards turn: the goal once, in short) */
            sp_cat(". CATCH THE SLICES, STAY ON THE ROAD. PLAY RIDES, SELECT SETS THE LIVES");
    }
    for (i = 0; i < 4u; i++) {
        const char *n = foot_knob(i, t);
        if (n && n[0]) {
            sp_cat(". ");
            sp_cat(n);
            sp_cat(" ");
            sp_cat(t[0] ? t : "-");
        }
    }
    if (ui.page == PG_GLOBAL && ui.gpage == GP_SYS && ui.shown < 0) {   /* (R-11: no knob has it) */
        sp_cat(". BARS PLAYED ");
        int_text((int32_t)bars.n, t);
        sp_cat(t);
#if CH_UNLOCKS
        if (ul_next() < UL_ROWS) {       /* (R-12) */
            sp_cat(". NEXT UNLOCK ");
            sp_cat(UL[ul_next()].name);
            sp_cat(" ");
            int_text((int32_t)(UL[ul_next()].bars + 1u - bars.n), t);
            sp_cat(t);
            sp_cat(bars.n == UL[ul_next()].bars ? " BAR" : " BARS");
        } else
            sp_cat(". ALL UNLOCKED");
#endif
    }
    if (all) {                           /* WHERE: the break, the pattern, the tempo, playing or not */
        const brk_break_t *b = brk_get_break_ctx(ch_engine);
        sp_cat(". ");
        sp_cat(b ? b->name : "");
        sp_cat(". PATTERN ");
        int_text(set.pattern + 1, t);
        sp_cat(t);
        sp_cat(". ");
        tenths_text(set.tempo_x10, t);
        sp_cat(t);
        sp_cat(" BPM. ");
        sp_cat(playing_now() ? "PLAYING" : "STOPPED");
        sp_cat(set.play_mode == PM_PLAY ? ". PLAY MODE" : ". SONG MODE");
    }
    sp_cat(".");
}
static void speak(uint32_t now)
{
    static uint32_t ctx_was, play_was;
    static uint8_t help_was;
    static int32_t shown_was = -1;
    uint32_t ctx, play = (uint32_t)playing_now();
    if (ann_on() && !ui.intro && !demo.on && !(up.on && !up.done)) {
        ctx = ui.page | ui.gpage << 4 | ui.mpage << 6 | (uint32_t)(ui.fx_focus & 3u) << 10 | (uint32_t)ui.fx_chain << 12 | (uint32_t)FXPG << 13 |
              pfx_sel << 15 | ui.help << 26 | ui.key_layer << 27;
        ctx ^= (uint32_t)((ui.fx_focus >> 2) + (ui.page == PG_MIX ? ui.rt_row : ui.fx_bus * 2u)) * 0x9E3779B9u;   /* (slots 5 and 6: told apart from 1 and 2) */
        ctx ^= ui.page == PG_SEQ ? (uint32_t)ed.road << 30 : 0u;
        ctx = ctx * 31u + (uint32_t)(ui.shown + 1);
        if (ann_where()) {
            screen_text(1);
            ann_say(sp_buf, 0, ANN_NOW);
        } else if (ctx != ctx_was && !(help_was && !ui.help) &&
                   !(ui.shown < 0 && shown_was >= 0 && ctx - (uint32_t)(ui.shown + 1) ==
                     ctx_was - (uint32_t)(shown_was + 1))) {   /* (a held overlay closes: keep its action announcement) */
            screen_text(0);
            ann_later(sp_buf, ANN_NOW, 200u, now);
        } else if (play != play_was)
            ann_say(play ? "PLAY" : "STOP", 0, ANN_NOW);
        ctx_was = ctx;
        play_was = play;
        help_was = ui.help;
        shown_was = ui.shown;
    }
    ann_tick(now);
}

static int shown_full;                  /* the pad's picture on the screen takes the waveform's rows too (pad_full) */

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.last_step = ui.last_slice = ui.last_layer = -2;
    ui.last_half = -2;
    ui.intro = 1u;                       /* the start screen first */
    ui.intro_t0 = plat_ms();
    ui.idle_t = ui.intro_t0;
    ui.intro_drawn = 0u;
    ui.touched = 0u;
    ui.pad_focus = ui.key_focus = -1;
    ui.chrom_sample = -1;
    active_key_sample = -1;
    chrom_was = chrom_count = 0u;
    ui.shown = -1;
    shown_full = 0;
    ui.redraw = RG_HEAD;
}

void app_frame(void)
{
    static uint32_t wave_click_beat = 0xFFFFFFFFu, wave_click_at, wave_drawn, debug_head_at;
    static uint8_t wave_click_active;
    {                                    /* the audio's load, its highest between two STATUS (the hardware check) */
        uint32_t c = plat_cpu_pct();
        if (c > cpu_peak)
            cpu_peak = (uint8_t)(c > 255u ? 255u : c);
        if (c > sys_cpu_peak)
            sys_cpu_peak = (uint8_t)(c > 255u ? 255u : c);
    }
    brk_status_t st;
    const brk_break_t *b;
    uint32_t now = plat_ms(), hdr;
    input();
    break_poll();
    bars_keep(now);
    link_poll();                         /* GLOBAL's LINK: the scan, the link coming and going (ui/global.c) */
    split_roulette();                    /* (the split's ROULETTE: a new B every n bars) */
    brk_ly_gain_ctx(ch_engine, (float)set.lane_level * 0.01f, (float)set.shot_level * 0.01f);   /* the MIXER's LOOPS, SHOTS */
    route_push();                        /* ROUTE: where each source goes in, its share, the DJ filter, MASTER */
    speak(now);                          /* (the screen reader: what this frame's input changed) */
    if (cv_lent) {                       /* the canvas holds the playing break's window (a break change, the bar's last
                                          * few ms): no drawing */
        leds();
        return;
    }
    if (ui.touched)                      /* (the time itself: "now | 1" was a millisecond ahead half the time, and
                                          * now - idle_t then wrapped round to the demo at once) */
        ui.idle_t = now;
    if (up_frame(now)) {                 /* a pack arriving: its own screen (demo.c) */
        leds();
        return;
    }
    if (pk_fresh && !up.on) {            /* a pack came in: show GLO > PACK (its overlay is on from PLAY) */
        pk_fresh = 0u;
        if (n_user) {
            arp_pack_enter(1);
            global_part(GP_PACK);
            ui.redraw |= RG_ALL;
        }
    }
#if CH_UNLOCKS
    if (!up.on && ul_frame(now)) {       /* what the bars played have opened (demo.c) */
        leds();
        return;
    }
#endif
    if (demo.on) {                       /* the demo: until anything is touched (that touch does nothing else) */
        if (ui.touched) {
            ui.touched = 0u;
            demo_end();
        } else {
            leds();
            demo_frame(now);
            return;
        }
    } else if (!ui.intro && !ui.lobo_t && !up.on &&
               (int32_t)(now - ui.idle_t) > (int32_t)(playing_now() ? DEMO_IDLE_PLAY_MS : DEMO_IDLE_MS)) {
        slices_let_go(ui.keys);
        ui.help = 0u;
        demo_start(now);
        leds();
        demo_frame(now);
        return;
    }
    leds();
    if (ui.intro) {                      /* any key or button opens the slicer (PLAY also starts the break) */
        if (ui.touched || now - ui.intro_t0 > 16u * INTRO_STEP + INTRO_HOLD)
            intro_end();
        else {
            intro_draw(now);
            return;
        }
    }
    {                                    /* HIGHWAY has the whole screen: the page as it was when it goes */
        static uint8_t road_was;
        if (gm.mode == GM_RIDE && (ui.page != PG_SEQ || ed.road < 2u))
            gm_end(GM_TITLE, 0);         /* (CHOPPERS left: the session plays on) */
        if (road_was && !hw_on()) {
            lcd_fill(0, 0, 240, 240, C_BLACK);
            ui.redraw = ui.env_hold ? RG_BLOCKS : RG_ALL;   /* (the tempo's screen is whole too) */
            ui.shown = -1;
        }
        road_was = (uint8_t)hw_on();
    }
#if CH_BASS_SUBWAY
    {                                    /* SUBWAY left: the page as it was */
        static uint8_t sub_was;
        bass_ui_poll();                  /* (the bass's settings to the voice, on any page) */
        if (sub_was && !sw_on()) {
            sw_off();
            lcd_fill(0, 0, 240, 240, C_BLACK);
            ui.redraw = RG_ALL;
            ui.shown = -1;
        }
        sub_was = (uint8_t)sw_on();
    }
#endif
    if (th_dirty) {                      /* a pack's theme in or out: the whole screen in its colours */
        th_dirty = 0u;
        lcd_fill(0, 0, 240, 240, C_BLACK);
        ui.redraw = RG_ALL;
    }
    if (!ui.help && (ui.page == PG_TAP) != (ui.drawn_page == PG_TAP)) {   /* into or out of TAP: the whole screen again */
        lcd_fill(0, 44, 240, 148, C_BLACK);
        ui.redraw = RG_ALL;
    }
    if ((ui.page == PG_ARP) != (ui.drawn_page == PG_ARP)) {
        /* ARP has a different full-height content viewport (28..191). Clear
         * it on both entry and exit so the previous page can never bleed
         * through, including a stale waveform at rows 44..87. */
        lcd_fill(0, 28, 240, 164, C_BLACK);
        ui.redraw = RG_ALL;
#if CH_ARP_KEYS
        kb_open();
#endif
    }
    {                                    /* FX and the LFO mixer own rows 44..191; clear the previous page once
                                          * on entry/exit so no waveform, slicer blocks or old panel can show through. */
        static uint8_t drawn_nw;
        uint8_t nw = (uint8_t)nowave();
        if (nw != drawn_nw) {
            lcd_fill(0, 44, 240, 148, C_BLACK);
            ui.redraw = RG_ALL;
        }
        drawn_nw = nw;
    }
    ui.drawn_page = ui.page;
    if (!ui.help && ui.page == PG_TAP && now - ui.panel_drawn >= 40u)   /* TAP: the metronome swings, ~25 times a second */
        ui.redraw |= RG_BLOCKS;
    if (ui.ntaps && now - ui.taps[(ui.ntaps - 1u) % TAPS] > 2000u) {   /* a pause: the run is over */
        ui.ntaps = 0u;
        ui.redraw |= !ui.help && ui.page == PG_TAP ? RG_BLOCKS : 0;
    }
    {
        static uint32_t lobo_frame = UINT32_MAX;
        if (ui.lobo_t) {                 /* RESET ALL's animated screen: 3 s, or an early key/button dismissal */
            if (now - ui.lobo_t > 3000u || (ui.touched && now - ui.lobo_t > 500u)) {
                ui.lobo_t = 0u;
                lobo_frame = UINT32_MAX;
                lcd_fill(0, 0, 240, 240, C_BLACK);
                ui.redraw = RG_ALL;
            } else {
                uint32_t frame = (now - ui.lobo_t) / 70u;
                if (frame != lobo_frame) {
                    draw_lobotomy(now - ui.lobo_t);
                    lobo_frame = frame;
                }
                ui.touched = 0u;
                return;
            }
        }
    }
    ui.touched = 0u;
    brk_status_ctx(ch_engine, &st);
    b = brk_get_break_ctx(ch_engine);
    rc_frame();                          /* a take: the settings changed, the ARP keys' effects (ui/rec.c); the
                                          * patterns' turns are rc_poll's (every pass) */
    ed_frame(&st);                       /* SEQ follows the playhead and releases its temporary FX override */
    if (ui.page == PG_HOME && set.click && st.playing && st.bar16 >= 0) {
        uint32_t beat = st.bar * 4u + (uint32_t)st.bar16 / 4u;
        if ((st.bar16 & 3) == 0 && beat != wave_click_beat) {
            wave_click_beat = beat;
            wave_click_at = now;
            wave_click_active = 1u;
        }
        if (wave_click_active && now - wave_click_at < 180u && now - wave_drawn >= 33u)
            if (!ui.help)
                ui.redraw |= RG_WAVE;
    } else {
        wave_click_beat = 0xFFFFFFFFu;
        wave_click_at = 0u;
        wave_click_active = 0u;
    }
    if (st.step != ui.last_step || st.slice != ui.last_slice || st.layer != ui.last_layer ||
        st.half != ui.last_half) {       /* the playhead moved (or the layer's, or the split's half) */
        ui.last_step = st.step;
        ui.last_slice = st.slice;
        ui.last_layer = st.layer;
        ui.last_half = st.half;
        if (!ui.help)
            ui.redraw |= RG_WAVE | RG_BLOCKS;
    }
    if (ui.keys != ui.last_keys) {
        ui.last_keys = ui.keys;
        ui.redraw |= RG_BLOCKS;
    }
    if (!ui.help && (ui.page == PG_SPLIT || ui.page == PG_LOOP) &&
        now - ui.panel_drawn >= (ui.page == PG_SPLIT && !set.split ? 66u : 200u)) /* the off cue animates; other panels redraw at 5 Hz */
        ui.redraw |= RG_BLOCKS;
    if (!ui.help && ui.page == PG_GLOBAL && now - ui.panel_drawn >= 100u)   /* GLOBAL's lights, the clock's beats: 10 a second */
        ui.redraw |= RG_BLOCKS;
    if (!ui.help && ui.page == PG_MIX && now - ui.mix_drawn >= 33u)   /* the MIXER's meters: about 30 times a second */
        ui.redraw |= RG_BLOCKS;
    brk_fx_watch_ctx(ch_fx, ui.page == PG_FX || ui.page == PG_ARP ? eng_slot(fxk()) : BRK_FX_ALL);   /* (the engine meters it alone) */
    {                                    /* ARP: a key on or let go, a voice quiet: its view and the foot */
        static uint32_t pfx_seen;
        brk_ly_status_t ls;
        uint32_t pv;
        brk_ly_status_ctx(ch_engine, &ls);
        pv = (pfx_on() | brk_fx_pad_busy_ctx(ch_fx) << 16 | (uint32_t)(eng_slot(fxk()) < BRK_FX_ALL) << 24) ^
             (uint32_t)(ls.on | ls.pend << 4) << 25 ^ (uint32_t)ls.shots;
        if (!ui.help && pv != pfx_seen && (ui.page == PG_ARP || ed_layer_on()))
            ui.redraw |= RG_BLOCKS | RG_FOOT | (CH_ARP_KEYS && ui.page == PG_ARP ? RG_HEAD : 0);
        pfx_seen = pv;
    }
    {                                    /* the overload guard shed a slot: say so */
        static uint32_t shed_seen;
        uint32_t sh = brk_fx_shed_ctx(ch_fx);
        if (sh > shed_seen)
            app_warn("OVERLOAD", "FX SLOT BYPASSED");
        shed_seen = sh;
    }
    if (!ui.help && (ui.page == PG_FX || ui.page == PG_ARP) && (usl(fxk())->type != FXT_EMPTY || arp_kind != AK_PAD) &&
        now - ui.panel_drawn >= 66u)
        ui.redraw |= RG_BLOCKS;          /* an effect focused (or the layer): its picture, about 15 times a second */
#if CH_ARP_KEYS
    if (!ui.help && ui.page == PG_ARP && now - ui.panel_drawn >= 40u)
        ui.redraw |= RG_BLOCKS;          /* the keys move: 25 times a second */
#endif
    if (foot_dirty) {
        foot_dirty = 0u;
        ui.redraw |= RG_FOOT;
    }
    {                                    /* the strip: a held key's loop, a held pad's animation, or the blocks */
        static uint8_t back_on;          /* STRETCH let go: the page (+ 1) its picture stays on until it is back */
        int16_t want = -1;
        int kt = key_tuned();
        if (ui.pad_focus == PAD_HALF && stretching())
            back_on = (uint8_t)(ui.page + 1);
        else if (ui.pad_focus >= 0 || back_on != ui.page + 1 || !stretching() || st.stretch <= 1.0f)
            back_on = 0u;
        if (ui.help)                     /* SEL held: its combinations */
            want = -2;
        else if (hw_on() || ed_asking())
            ;                            /* (HIGHWAY shows a held pad itself) */
        else if (slices_page() && duo_keys(&st, b) && (ui.pad_focus < 0 || (kt >= 0 && ui.pad_since <= ui.key_since)))
            want = (int16_t)(100 + (kt >= 0 ? kt : st.slice));   /* a slice of each split break at once: the split view,
                                                                   * at once, anywhere the keys are slices (a pad held
                                                                   * after: its animation) */
#if CH_SPLIT_BASS
        else if (slices_page() && kt < 0 && ui.pad_focus < 0 && bduo_on(&st, now))
            want = (int16_t)(100 + BRK_MAX_SLICES);   /* the split's bass under its break: the split
                                                                         * view, the bass in it (PRD_BASS 10.5) */
#endif
        else if (sv_look() == SV_CLASSIC && home_full() && ui.pad_focus < 0 && !ui.key_turned && duo_both(&st, b))
            ;                            /* CLASSIC (S-044): HOME's two waveforms stay, both slices lit in them */
        else if (kt >= 0 && (ui.key_turned || now - ui.key_since >= KEY_SHOW_MS))
            want = (int16_t)(100 + kt);
        else if (ui.pad_focus >= 0)
            want = ui.pad_focus;
        else if (back_on)
            want = PAD_HALF;
        if (want != ui.shown || (want >= 0 && want < 100 && pad_full(want) != shown_full)) {   /* (HALF SPEED's MODE
                                          * turned while it is held: STRETCH's view is bigger) */
            int was_home_roller = ui.page == PG_HOME && ui.shown >= PAD_ROLL8 && ui.shown <= PAD_ROLL32;
            int will_home_roller = ui.page == PG_HOME && want >= PAD_ROLL8 && want <= PAD_ROLL32;
            int was_wave_dub = shown_full && ui.page != PG_TAP && ui.page != PG_ARP && !nowave();
            int will_full = want >= 0 && want < 100 && pad_full(want), will_wave_dub = will_full && ui.page != PG_TAP && ui.page != PG_ARP && !nowave();
            if (want == -2 || ui.shown == -2) {
                lcd_fill(0, 0, 240, 240, C_BLACK);
                ui.redraw |= RG_ALL;
            } else if ((want >= 0) != (ui.shown >= 0) || want < -1 || ui.shown < -1 || will_full != shown_full) {
                lcd_fill(0, key_full() ? 44 : 86, 240, key_full() ? 148 : 106, C_BLACK);   /* (no waveform: all of it) */
#if CH_ARP_KEYS
                if (ui.page == PG_ARP)
                    lcd_fill(0, 28, 240, 16, C_BLACK);   /* (the keys begin under the header) */
#endif
                if (ui.guide)
                    ui.guide_redraw = 1u;    /* the held-view clear also wipes the static tutorial panel */
            }
            ui.shown = want;
            shown_full = will_full;
            ui.redraw |= RG_FOOT | (want != -1 ? RG_FX : RG_BLOCKS);
            if (ui.env_hold)
                ui.redraw |= RG_BLOCKS;
            if (was_home_roller != will_home_roller || was_wave_dub != will_wave_dub)
                ui.redraw |= RG_WAVE;   /* restore the waveform under a HOME roller or after DUB covered it */
        }
    }
    if (!(ui.shown >= 100 && (duo_keys(&st, b)
#if CH_SPLIT_BASS
                              || bduo_on(&st, now)
#endif
                              )))
        ui.redraw |= (uint8_t)gt_off();  /* the split view over: its tears gone, the parts under them again */
    if (ui.shown != -1) {                /* the animation runs at about 30 frames a second (the held view stays) */
        if (ui.shown == PAD_TAPESTOP)
            ui.reel += 0.06f * st.tape;
        if (ui.shown >= 0 && !ui.env_hold && now - ui.fx_drawn >= (shown_full ? 16u : 33u))
            ui.redraw |= RG_FX;
        if (!ui.env_hold)
            ui.redraw &= ~(uint8_t)RG_BLOCKS;
    }
    if (st.pads != ui.last_pads) {
        ui.last_pads = st.pads;
        ui.redraw |= RG_FOOT;
    }
    if (ui.msg_until && now >= ui.msg_until) {
        ui.msg_until = 0u;
        ui.redraw |= RG_HEAD;
    }
    /* the header's own state: playing, the break, pattern and REC */
    hdr = (uint32_t)st.playing | (uint32_t)set.brk << 13 | (b ? 1u : 0u) << 20 |
          (uint32_t)set.pattern << 22 | (uint32_t)ui.rec << 26 |
          (uint32_t)(pat_next >= 0 || rp.join) << 27 | (uint32_t)set.play_mode << 28;
    if (hdr != ui.last_hdr) {
        ui.last_hdr = hdr;
        ui.redraw |= RG_HEAD | (ui.page == PG_TAP ? RG_BLOCKS : 0);
    }
    if (set.play_rsv[0] && now - debug_head_at >= 100u) {  /* UI-only refresh; no audio callback work */
        debug_head_at = now;
        ui.redraw |= RG_HEAD;
    }
    if (!ui.help)
        ui.redraw |= (uint8_t)gt_tick(now);  /* the split view's tears: where one moved or went, the parts under it again */
    if (ui.help) {
        if (ui.redraw || ui.guide_redraw)
            draw_help();
        ui.redraw = 0u;
        ui.guide_redraw = 0u;
        return;
    }
    if (hw_on()) {
        hw_draw(&st, now);
        if (ui.guide && (ui.guide_redraw || ui.redraw & RG_HEAD))
            draw_guide();
        ui.guide_redraw = ui.redraw = 0u;
        return;
    }
#if CH_BASS_SUBWAY
    if (sw_on()) {                       /* EDIT's SUBWAY: the whole screen too (PRD_BASS 3) */
        sw_draw(now);
        if (ui.guide && (ui.guide_redraw || ui.redraw & RG_HEAD))
            draw_guide();
        ui.guide_redraw = ui.redraw = 0u;
        return;
    }
#endif
    if (ui.redraw & RG_HEAD)
        draw_head(&st, b, now);
    /* The guide replaces the header and tabs while staying over the live page. */
    if (!ui.redraw && !ui.guide_redraw)
        return;
    if (!ui.env_hold && !shown_full && (ui.redraw & RG_WAVE) && ui.page != PG_TAP && ui.page != PG_ARP && !nowave()) {
        uint32_t orange = 0u;
        if (ui.page == PG_HOME && set.click && st.playing && wave_click_active && now - wave_click_at < 180u)
            orange = 72u * (180u - (now - wave_click_at)) / 180u;
        draw_wave(&st, b, orange);
        wave_drawn = now;
    }
    if (!ui.env_hold && (ui.redraw & RG_FX)) {
        if (ui.shown >= 100)
            draw_key(ui.shown - 100, &st, now);
        else if (ui.shown >= 0)
            draw_fx(ui.shown, &st, now);
        else
            draw_help();
        ui.fx_drawn = now;
    }
    if (ui.redraw & RG_WAVE && home_full() && ui.shown == -1)
        ui.redraw |= RG_BLOCKS;          /* (a split on HOME: its halves carry the playhead; never over a held view) */
    if (ui.redraw & RG_BLOCKS) {
        if (ui.env_hold) {
            draw_env_bpm();
            ui.panel_drawn = now;
        } else if (ui.page == PG_ARP) {
#if CH_ARP_KEYS
            kb_draw(now);
#else
            if (ui.redraw & RG_WAVE) {   /* no waveform on ARP: the rows above a key's view clear */
                cv_strip(44);
                cv_blit(0, 44u);
            }
            if (arp_kind != AK_PAD)
                draw_layer();            /* a loop, a shot, an empty key: the key map */
            else
                draw_chain();            /* the shown key's effect, as the FX page draws a slot */
#endif
            ui.panel_drawn = now;
        } else if (ui.page == PG_TAP) {
            draw_tap(&st, now, (ui.redraw & RG_ALL) == RG_ALL);
            ui.panel_drawn = now;
        } else if (ui.page == PG_SEQ) {
            draw_edit(&st);
            ui.panel_drawn = now;
#if !CH_BASS_SUBWAY
        } else if (ui.page == PG_BASS) {
            bass_ui_draw();
            ui.panel_drawn = now;
#endif
        } else if (ui.page == PG_GLOBAL) {
            draw_global(&st);
            ui.panel_drawn = now;
        } else if (ui.page == PG_FX) {
            draw_chain();
            ui.panel_drawn = now;
        } else if (ui.page == PG_MIX) {
            draw_mixer();
            ui.mix_drawn = now;
        } else {                         /* HOME: its parts, the one open under the cursor (88..191) */
            draw_home(&st, ui.keys);
            ui.panel_drawn = now;
        }
    }
    if (ui.redraw & RG_FOOT)
        draw_foot(&st);
    gt_paint();                          /* the split view's tears, over everything (S-041) */
    /* Repaint last after headers, tabs, or a held view redraw can touch the top guide area. */
    if (ui.guide && (ui.redraw || ui.guide_redraw)) {
        draw_guide();
        ui.guide_redraw = 0u;
    }
    ui.redraw = 0u;
}

/* the break manager (the site's breaks/ page; PRD S-003): the pack over USB SysEx, F0 7D 43 48 CMD DATA F7
 * (7D: non-commercial; "CH"), DATA 7-bit packed (each 7 bytes after a byte of their top bits). CMD: the command in bits
 * 0-3, the pack's bank in bits 4-5 (0: bank 1, where 1.4-1.5's custom break was, so their page still works). Answers:
 * F0 7D 43 48 0x40|CMD CODE DATA F7, CODE 0 done, 1 playing (stop first), 2 too big or out of place (bank 2: "AT" at a
 * sector's 0xF06), 3 flash, 4 the bank as written doesn't check. Commands: 1 INFO -> {version 2, playing, the pack's
 * breaks, bank 1's sectors, bank 1's capacity u32, its size u32 (0: empty), banks | bank 1's breaks << 8 | bank 2's
 * << 16 u32, bank 2's capacity u32, its size u32, 0 u32} (1.4-1.5 answered the first 12 bytes, version 1); 2 BEGIN
 * {size u32}: the bank's sectors erased, its breaks gone; 3 DATA {offset u32 (16 on: the header comes last), bytes}
 * -> {offset u32} (1.6 on: a frame sent again tells its answer from a late one); 4 COMMIT {the 16-byte header}:
 * written last, the bank checked, the pack's first break loaded; 5 READ {offset u32, count u32 (256 at most)} ->
 * {offset u32, bytes}; 6 DELETE: the bank's breaks gone; 7 GETSET {offset u32, count u32}: the pack's state as in RAM
 * (1.7; INFO says version 3 since: a v2 bank, with the pack's chunks, reads; since 12 its first GS_RSV bytes, MATHCORE's
 * scenes until 6 Dec 2026, read as zeros); 8 PUTSET {offset, bytes}: GETSET's layer written, live; 9 STATUS -> the
 * audio's load, its peak and the xruns (the hardware check; 44 bytes, MATHCORE's part zeros since 12); 10 (MCCTL,
 * MATHCORE's remote: answered with STATUS, nothing done since 12), but 10 {'I'} IDENTITY, 10 {'B'} BARS; 11 THEME {16 bytes: a THEM
 * record} a theme previewed, live, in RAM ({}: the pack's own again; INFO version 6, PT-004); the version is 7 since
 * CHOPPAH 2.0 (its fills, FILL, were removed 6 Dec 2026: a pack that carries one is read without it); 12 since MATHCORE was
 * removed (6 Dec 2026: no scenes, chain or groove; a pack's CHAN, SCNE, GRUV, EVNT are read without them). Writes only while stopped (they
 * stall the sound). The split's B goes back to "the break after A" when the pack changes. The SysEx scratch is
 * shared by the decoder and reply builder (neither runs concurrently). */
/* SysEx frames are at most 600 encoded bytes (525 decoded); replies need less. The old demo-star pool
 * doubled as this scratch, so keep its footprint while decoupling it from the demo scenes. */
static uint8_t sysex_buf[576] PLAT_POOL;
typedef char sysex_buf_fits[sizeof sysex_buf >= 525u ? 1 : -1];
/* Nonzero only while servicing a read-only request from the linked FM-1. */
static uint32_t cu_reply_to;
static uint32_t cu_size, cu_bank;        /* the bytes BEGIN made room for, in which bank */
static uint32_t pack7(const uint8_t *s, uint32_t n, uint8_t *d)
{
    uint32_t i, k = 0, j;
    for (i = 0; i < n; i += 7u) {
        uint32_t hi = k++;
        d[hi] = 0;
        for (j = 0; j < 7u && i + j < n; j++) {
            d[hi] |= (uint8_t)((s[i + j] >> 7) << j);
            d[k++] = s[i + j] & 0x7Fu;
        }
    }
    return k;
}
static uint32_t unpack7(const uint8_t *s, uint32_t n, uint8_t *d)
{
    uint32_t i, k = 0, j;
    for (i = 0; i < n; i += 8u)
        for (j = 1; j < 8u && i + j < n; j++)
            d[k++] = (uint8_t)(s[i + j] | ((s[i] >> (j - 1u)) & 1u) << 7);
    return k;
}
static void cu_reply(uint32_t cmd, uint32_t code, const uint8_t *d, uint32_t n)
{
    uint8_t *f = sysex_buf;
    uint32_t k;
    f[0] = 0xF0;
    f[1] = 0x7D;
    f[2] = 0x43;
    f[3] = 0x48;
    f[4] = (uint8_t)(0x40u | cmd);
    f[5] = (uint8_t)code;
    k = 6u + pack7(d, n, f + 6);
    f[k++] = 0xF7;
    if (cu_reply_to)
        link_reply_send(f, k, cu_reply_to);
    else
        (void)plat_sysex_send(f, k);
}
static uint32_t rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
/* STATUS (the hardware check, app/site/check.html): 44 bytes in the layout MATHCORE's status had (the hub reads it as
 * before): [0] its version 1, [1] playing, [25] the 16th of the bar, [31] the bar, [37] the sample (23 us), [38] the
 * audio's load %, [39] its peak since the last STATUS, [40..43] the xruns; the rest zeros (MATHCORE's, gone) */
#define DEV_STATUS_BYTES 44u
static void dev_status(uint8_t *v)
{
    brk_status_t st;
    uint32_t i, x = plat_xruns();
    brk_status_ctx(ch_engine, &st);
    for (i = 0; i < DEV_STATUS_BYTES; i++)
        v[i] = 0u;
    v[0] = 1u;
    v[1] = st.playing;
    v[25] = (uint8_t)st.bar16;
    v[31] = (uint8_t)st.bar;
    v[37] = 23u;
    v[38] = (uint8_t)(plat_cpu_pct() > 255u ? 255u : plat_cpu_pct());
    v[39] = cpu_peak > v[38] ? cpu_peak : v[38];
    cpu_peak = 0u;
    for (i = 0; i < 4u; i++)
        v[40u + i] = (uint8_t)(x >> (8u * i));
}
/* GETSET (PRD_PACKS PE-002): the edits the builder pulls back into the pack, as in RAM now: GS_RSV bytes of zeros (where
 * MATHCORE's scenes were until 6 Dec 2026: the layout kept for the hub), then the pack's state (OBJ_MQ) */
#define GS_RSV 1604u                     /* (MATHCORE's scenes: a magic and 16 x 100 bytes) */
#define GS_SIZE ((uint32_t)(GS_RSV + sizeof mq))
static uint8_t gs_byte(uint32_t i)
{
    return i < GS_RSV ? 0u : i < GS_SIZE ? ((const uint8_t *)&mq)[i - GS_RSV] : 0u;
}
/* bank 2 (PLAT_XDATA1): would writing d[0..n) at off put "AT" at a sector's 0xF06 (the update loader's record)? */
static int pk_at(uint32_t bank, uint32_t off, const uint8_t *d, uint32_t n)
{
    const uint8_t *f = plat_data(PK_BASE[bank]);
    uint32_t q;
    if (!bank)
        return 0;
    for (q = (off & ~4095u) + 0xF06u; q < off + n; q += 4096u) {
        uint8_t b0 = q >= off && q < off + n ? d[q - off] : f[q];
        uint8_t b1 = q + 1u >= off && q + 1u < off + n ? d[q + 1u - off] : f[q + 1u];
        if (b0 == 'A' && b1 == 'T')
            return 1;
    }
    return 0;
}
int app_sysex(const uint8_t *p, uint32_t n)
{
    uint8_t *u = sysex_buf, a[16];
    uint32_t cmd, bank, len, off, i, code = 0u;
    if (n >= 4u && p[0] == 0x7Fu && p[2] == 0x06u) {   /* MMC (any device id): STOP, PLAY, DEFERRED PLAY, PAUSE */
        if (p[3] == 0x02u || p[3] == 0x03u)
            midi_play_ask = 2u;
        else if (p[3] == 0x01u || p[3] == 0x09u)
            midi_play_ask = 3u;
        return 1;
    }
    if (n < 4u || p[0] != 0x7Du || p[1] != 0x43u || p[2] != 0x48u)
        return 0;
    cmd = p[3] & 15u;
    bank = p[3] >> 4 & 3u;
    if (bank >= PK_BANKS || !cmd)
        return 0;
    if (demo.on)
        demo_end();
    ui.idle_t = plat_ms();
    len = unpack7(p + 4, n - 4u > 600u ? 600u : n - 4u, u);
    if (cmd == 10u && len == 1u && u[0] == 0x49u) { /* IDENTITY: stable BLE address derived by fm1-base from this flash's factory UID.
                                          * Same six bytes the BLE peripheral advertises; read-only over USB or BLE MIDI. */
        const uint8_t *uid = plat_chip_uid();
        uint32_t g = 0x9E3779B9u, h = 2166136261u;
        uint8_t v[8], valid = uid != 0;
        if (valid) {
            for (i = 1u; i < 16u; i++) if (uid[i] != uid[0]) break;
            if (i >= 16u) valid = 0u;     /* plat_uid_hash16: all-equal factory ID bytes mean unavailable */
        }
        if (!valid) {
            cu_reply(p[3], 5u, 0, 0u);     /* this hardware has no stable factory identity */
            return 1;
        }
        for (i = 0; i < 16u; i++) {
            h = (h ^ uid[i]) * 16777619u; /* fm1-base plat_uid_hash16: FNV-1a */
            g = (g ^ uid[i]) * 2246822519u; /* fm1-base device/bt_own.c own_addr() */
        }
        h ^= h >> 16;
        h &= 0xFFFFu;
        v[0] = 1u;                         /* identity protocol version */
        v[1] = 6u;                         /* address byte count */
        v[2] = (uint8_t)h;
        v[3] = (uint8_t)(h >> 8);
        v[4] = (uint8_t)g;
        v[5] = (uint8_t)(g >> 8);
        v[6] = (uint8_t)(g >> 16);
        v[7] = (uint8_t)((g >> 24) | 0xC0u);
        cu_reply(p[3], 0u, v, sizeof v);
        return 1;
    }
    if (cmd == 10u && len == 1u && u[0] == 0x42u) { /* BARS: {version 1, 0, 0, 0, the bars this FM-1 has played u32}, any
                                          * time (a CHOPPAH before it answers STATUS's 44 bytes) */
        uint32_t v[2] = {1u, bars.n};
        cu_reply(p[3], 0u, (const uint8_t *)v, sizeof v);
        return 1;
    }
    if (cmd == 15u) {                    /* GETSND (INFO version 14, docs/PRD_PACKS.md §3.5) {offset, count <= 256} ->
                                          * {offset, bytes}: the sound a pack carries, FXCH's 852 bytes, SLCE, then
                                          * FXCH's DUB extension (INFO 13), as the user has
                                          * them (a take playing back: theirs, not the take's), any time */
        const settings_t *z = rp.aside ? &rc_shadow : &set;
        uint32_t k = rd32(u + 4), size = SND_FX_BYTES + SND_SL_BYTES;
        uint8_t v[4u + 256u];
        off = rd32(u);
        if (len < 8u || k > 256u || off > size || k > size - off) {
            cu_reply(p[3], 2u, 0, 0u);
            return 1;
        }
        for (i = 0; i < 4u; i++)
            v[i] = u[i];
        for (i = 0; i < k; i++) {
            uint32_t at = off + i;
            const uint8_t *src;
            if (at < sizeof(brk_fx_t))
                src = (const uint8_t *)&z->fx + at;
            else if ((at -= sizeof(brk_fx_t)) < sizeof z->mbc)
                src = (const uint8_t *)z->mbc + at;
            else if ((at -= sizeof z->mbc) < sizeof z->fxx)
                src = (const uint8_t *)z->fxx + at;
            else if ((at -= sizeof z->fxx) < sizeof z->fx_ext)   /* (slots 5 and 6) */
                src = (const uint8_t *)z->fx_ext + at;
            else if ((at -= sizeof z->fx_ext) < sizeof z->mbc_ext)
                src = (const uint8_t *)z->mbc_ext + at;
            else if ((at -= sizeof z->mbc_ext) < sizeof z->fxx_ext)
                src = (const uint8_t *)z->fxx_ext + at;
            else if ((at -= sizeof z->fxx_ext) < sizeof z->keys)
                src = (const uint8_t *)z->keys + at;
            else if ((at -= sizeof z->keys) < sizeof z->slx)
                src = (const uint8_t *)z->slx + at;
            else if ((at -= sizeof z->slx) < sizeof z->pads)
                src = (const uint8_t *)&z->pads + at;
            else if ((at -= sizeof z->pads) < 8u)   /* (INFO 13: FXCH's DUB extension after the 1.11 image) */
                src = &z->dub_schema + at;
            else {
                static brk_dub_params_t g;
                at -= 8u;
                dub_unq(&z->dub_snap[at / sizeof g], &g);
                src = (const uint8_t *)&g + at % sizeof g;
            }
            v[4u + i] = *src;
        }
        cu_reply(p[3], 0u, v, 4u + k);
        return 1;
    }
    if (cmd == 12u || cmd == 13u || cmd == 14u) {   /* the recordings (INFO version 9, docs/PRD.md 8.4): their image is
                                          * the patterns' table (OBJ_PAT, sizeof pats) then the events (nev x 4).
                                          * GETREC {offset, count <= 256} -> {offset, bytes}, any time; PUTREC
                                          * {offset, bytes} -> {offset} and RECDONE {} (checked, kept, saved: SAVE's
                                          * own two), stopped only */
        uint32_t size = (uint32_t)sizeof pats + RC_SLOTS * (uint32_t)sizeof(rc_ev_t);
        for (i = 0; i < 4u; i++)
            a[i] = u[i];
        off = rd32(u);
        if (cmd != 12u && (playing_now() || rc.on)) {
            cu_reply(p[3], 1u, 0, 0u);
            return 1;
        }
        if (cmd == 12u) {
            uint32_t k = rd32(u + 4);
            uint8_t v[4u + 256u];
            if (k > 256u || off > size || k > size - off) {
                cu_reply(p[3], 2u, 0, 0u);
                return 1;
            }
            for (i = 0; i < 4u; i++)
                v[i] = a[i];
            for (i = 0; i < k; i++)
                v[4u + i] = off + i < sizeof pats ? ((const uint8_t *)&pats)[off + i]
                                                  : ((const uint8_t *)rc_ev)[off + i - sizeof pats];
            cu_reply(p[3], 0u, v, 4u + k);
            return 1;
        }
        if (cmd == 13u) {
            if (len < 4u || off > size || len - 4u > size - off) {
                cu_reply(p[3], 2u, 0, 0u);
                return 1;
            }
            rp_release();
            for (i = 4u; i < len; i++) {
                uint32_t at = off + i - 4u;
                if (at < sizeof pats)
                    ((uint8_t *)&pats)[at] = u[i];
                else
                    ((uint8_t *)rc_ev)[at - sizeof pats] = u[i];
            }
            cu_reply(p[3], 0u, a, 4u);
            return 1;
        }
        {                                /* RECDONE: checked whole, else the saved ones back */
            rc_bin.on = 0u;
            int ok = pats.magic == PAT_MAGIC && pats.nev <= RC_SLOTS;
            for (i = 0; ok && i < NPAT; i++)
                ok = pats.p[i].first + pats.p[i].n <= pats.nev && pats.p[i].bars <= RC_BARS_MAX &&
                     (pats.p[i].next < NPAT || pats.p[i].next == RC_SELF);
            if (!ok) {
                pat_load();
                pat_apply();
                cu_reply(p[3], 4u, 0, 0u);
                return 1;
            }
            rc_dirty = 1u;
            code = rc_store() ? 3u : 0u;
            pat_apply();
            ui.redraw |= RG_ALL;
            cu_reply(p[3], code, 0, 0u);
            return 1;
        }
    }
    if (cmd == 1u || cmd == 5u || cmd == 7u) {   /* INFO, READ, GETSET: any time */
        if (cmd == 1u) {
            const bank_header_t *h0 = (const bank_header_t *)plat_data(PK_BASE[0]);
            const bank_header_t *h1 = (const bank_header_t *)plat_data(PK_BASE[1]);
            uint32_t v[6] = {14u | (uint32_t)playing_now() << 8 | n_user << 16 | PK_SECT[0] << 24, PK_CAP(0),
                             pk_n[0] ? 16u + h0->data_size : 0u, PK_BANKS | pk_n[0] << 8 | pk_n[1] << 16, PK_CAP(1),
                             pk_n[1] ? 16u + h1->data_size : 0u};
            cu_reply(p[3], 0u, (const uint8_t *)v, 24u);
            return 1;
        }
        off = rd32(u);
        len = rd32(u + 4);
        if (len > 256u || off > (cmd == 7u ? GS_SIZE : PK_CAP(bank)) || len > (cmd == 7u ? GS_SIZE : PK_CAP(bank)) - off) {
            cu_reply(p[3], 2u, 0, 0u);
            return 1;
        }
        for (i = 0; i < 4u; i++)
            a[i] = u[i];
        {                                /* {offset, bytes}: packed straight from the flash (a, then the bytes) */
            const uint8_t *src = cmd == 7u ? 0 : plat_data(PK_BASE[bank] + off);
            uint8_t *f = u;
            uint32_t k;
            f[0] = 0xF0; f[1] = 0x7D; f[2] = 0x43; f[3] = 0x48; f[4] = (uint8_t)(0x40u | p[3]); f[5] = 0u;
            k = 6u;
            for (i = 0; i < 4u + len; i += 7u) {   /* (the groups of 7 cross from the offset into the bytes) */
                uint8_t g[7];
                uint32_t j;
                for (j = 0; j < 7u; j++)
                    g[j] = i + j < 4u ? a[i + j] : i + j < 4u + len ? (src ? src[i + j - 4u] : gs_byte(off + i + j - 4u)) : 0u;
                k += pack7(g, 4u + len - i < 7u ? 4u + len - i : 7u, f + k);
            }
            f[k++] = 0xF7;
            if (cu_reply_to)
                link_reply_send(f, k, cu_reply_to);
            else
                (void)plat_sysex_send(f, k);
        }
        return 1;
    }
    if (cmd == 8u) {                     /* PUTSET {offset, bytes}: the scenes and the chain into RAM, in GETSET's layout,
                                          * playing or not (no flash: SAVE keeps them). The scenes' magic, the pack's
                                          * tag and the reserved bytes stay; each chain entry checked */
        off = rd32(u);
        if (len < 4u || off < 4u || off - 4u + len > GS_SIZE) {
            cu_reply(p[3], 2u, 0, 0u);
            return 1;
        }
        {
            uint32_t ly = 0u;                /* (1.9: the layer's settings, pads and keys too: LY-039, LY-063) */
            for (i = 4u; i < len; i++) {
                uint32_t at = off + i - 4u, m = at - GS_RSV;
                if (at < GS_RSV)
                    continue;            /* (MATHCORE's scenes and chain until 6 Dec 2026: ignored) */
                if (m >= MQ_SIZE_17 && m < sizeof mq && m != offsetof(mq_t, ly_rsv) &&
                         m != offsetof(mq_t, ly_rsv) + 1u && m != offsetof(mq_t, ly_rsv) + 2u) {
                    ((uint8_t *)&mq)[m] = u[i];   /* (the signature, the theme and ON stay the FM-1's) */
                    ly |= 1u;
                }
            }
            if (ly) {                        /* each in its range, then to the engine and the keys */
                ly_sane();
                ly_scan();
                ly_apply();
                arp_pads_changed();
            }
        }
        ui.redraw |= RG_ALL;
        for (i = 0; i < 4u; i++)         /* (its offset: a late answer told from the next; out of the scratch the */
            a[i] = u[i];                 /* reply is made in) */
        cu_reply(p[3], 0u, a, 4u);
        return 1;
    }
    if (cmd == 9u || cmd == 10u) {       /* STATUS (and 10's legacy MCCTL alias), any time; IDENTITY uses 10 + 'I', BARS 10 + 'B' */
        uint8_t v[DEV_STATUS_BYTES];
        dev_status(v);
        cu_reply(p[3], 0u, v, DEV_STATUS_BYTES);
        return 1;
    }
    if (cmd == 11u) {                    /* THEME {16 bytes}: a theme previewed, the screen in it at once (RAM only: until
                                          * THEME {}, a pack sent or deleted, a reboot); any time */
        th_prev_on = len >= 16u;
        for (i = 0; i < 16u && i < len; i++)
            th_prev[i] = u[i];
        theme_apply(pack_on());
        cu_reply(p[3], 0u, 0, 0u);
        return 1;
    }
    if (playing_now()) {                 /* the writes stall the sound: stopped only */
        app_warn("STOP FIRST", "TO LOAD A BREAK");
        cu_reply(p[3], 1u, 0, 0u);
        return 1;
    }
    if (cmd == 2u || cmd == 6u) {        /* BEGIN, DELETE: room made, the bank's breaks gone */
        uint8_t resume = 0u;
        th_prev_on = 0u;                 /* (a preview ends: the pack coming brings its own) */
        cu_size = cmd == 2u ? rd32(u) : 1u;
        cu_bank = bank;
        if (!layer_quiet_before_flash(&resume)) {
            app_warn("LAYER BUSY", "FLASH NOT WRITTEN");
            cu_reply(p[3], 1u, 0, 0u);
            return 1;
        }
        brk_ly_clear_ctx(ch_engine);                  /* sources are now quiet before their flash sectors are erased */
        if (cu_size < 16u + 168u && cmd == 2u)
            code = 2u;
        for (i = 0; !code && i < (cu_size + 4095u) / 4096u; i++)
            if (i >= PK_SECT[bank] || plat_data_erase(PK_BASE[bank] + i * 4096u))
                code = i >= PK_SECT[bank] ? 2u : 3u;
        if (cmd == 6u)
            cu_size = 0u;
        breaks_count();
        pk_take();
        set.split_b = 0u;
        break_ask(0u);
        if (cmd == 2u && !code) {        /* the pack's screen (demo.c): BEGIN's {size, the pack's bytes, those before
                                          * this bank, its name (16)}, when the page says them */
            up_begin(cu_size, len >= 12u ? rd32(u + 4) : 0u, len >= 12u ? rd32(u + 8) : 0u, len >= 28u ? u + 12 : 0,
                     plat_ms());
            app_say("RECEIVING", up.name);
        }
    } else if (cmd == 3u) {              /* DATA: after the header, into what BEGIN erased; answered with its offset (the
                                          * page sends a frame again when its answer is lost, and must tell a late answer
                                          * to an earlier try from this one's) */
        off = rd32(u);
        len -= 4u;
        if (bank != cu_bank || len > 600u || off < 16u || off > cu_size || len > cu_size - off ||
            pk_at(bank, off, u + 4, len))
            code = 2u;
        else if (plat_data_write(PK_BASE[bank] + off, u + 4, len))
            code = 3u;
        for (i = 0; i < 4u; i++)         /* (u is cu_reply's buffer too: the offset copied out first) */
            a[i] = u[i];
        if (code > 1u) {
            up_commit(0, 0u, 0u);
            app_warn("BREAK NOT LOADED", "FLASH OR SIZE");
        } else
            up_data(off + len, plat_ms());
        cu_reply(p[3], code, a, 4u);
        return 1;
    } else if (cmd == 4u) {              /* COMMIT: the header last, then the whole checked */
        if (bank != cu_bank || len < 16u || plat_data_write(PK_BASE[bank], u, 16u))
            code = 3u;
        breaks_count();
        pk_take();
        if (!code && !pk_n[bank] && !(pk_layer >> bank & 1u))   /* (a bank may hold the layer alone) */
            code = 4u;
        set.split_b = 0u;
        break_ask(0u);                   /* (the pack's first break, or the first of the bank) */
        up_commit(!code, cu_size, plat_ms());
        if (!code && up.done)
            app_say("PACK LOADED", up.name);
    } else
        return 0;
    if (code > 1u)
        app_warn("BREAK NOT LOADED", code == 4u ? "IT DOESN'T CHECK" : "FLASH OR SIZE");
    cu_reply(p[3], code, 0, 0u);
    return 1;
}

/* The linked peer may inspect packs, but destructive commands stay unavailable
 * until a receiver-side confirmation flow exists. */
int app_link_sysex(const uint8_t *p, uint32_t n, uint32_t from)
{
    uint32_t cmd;
    int handled;
    if (n < 4u || p[0] != 0x7Du || p[1] != 0x43u || p[2] != 0x48u)
        return 0;
    cmd = p[3] & 15u;
    if (cmd == 5u || cmd == 7u || cmd == 15u) {
        if (unpack7(p + 4u, n - 4u, sysex_buf) < 8u || rd32(sysex_buf + 4u) > 128u)
            return 1;                 /* keep one reply below the BLE MIDI queue limit */
    }
    if (cmd != 1u && cmd != 5u && cmd != 7u && cmd != 9u && cmd != 10u && cmd != 15u)
        return 1;
    cu_reply_to = from;
    handled = app_sysex(p, n);
    cu_reply_to = 0u;
    return handled;
}

#ifdef PLAT_HOST
/* the host simulator's commands: "splash" draws the power-on screen (the device draws it before app_init; the
 * simulator never does) */
static int host_fails;
int app_host_fails(void) { return host_fails; }
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d)
{
    (void)a; (void)b; (void)c; (void)d;
    if (!strcmp(cmd, "splash")) {
        app_splash();
        return 1;
    }
    if (!strcmp(cmd, "expect_bpm")) {    /* expect_bpm LO HI (whole BPM): the tempo the engine plays at */
        int32_t x100 = (int32_t)(brk_get_tempo_ctx(ch_engine) * 100.0f + 0.5f), bad = x100 < atoi(a) * 100 || x100 > atoi(b) * 100;
        host_fails += bad ? 1 : 0;
        printf("%s tempo %d.%02d BPM (%s..%s)\n", bad ? "FAIL" : "  ok", (int)(x100 / 100), (int)(x100 % 100), a, b);
        return 1;
    }
    if (!strcmp(cmd, "expect_heard")) {  /* expect_heard SLICE TICK TOL: slice SLICE began within TOL ticks of the
                                          * pattern's tick TICK (heard_clear: from now on) */
        int32_t s = atoi(a), t = atoi(b), tol = atoi(c), best = 99999;
        uint32_t i;
        for (i = 0; i < heard.n; i++)
            if (heard.s[i] == s && abs(heard.t[i] - t) < abs(best))
                best = heard.t[i] - t;
        host_fails += abs(best) > tol;
        printf("%s slice %d heard at tick %d%+d (within %d)\n", abs(best) > tol ? "FAIL" : "  ok", (int)s, (int)t,
               (int)(best == 99999 ? 0 : best), (int)tol);
        return 1;
    }
    if (!strcmp(cmd, "seq_state")) {     /* where the session is: the pattern, its bar, the view's (route audits) */
        brk_status_t st;
        int32_t now;
        brk_status_ctx(ch_engine, &st);
        now = rc_tick(&st);
        {
            const brk_break_t *bb = brk_get_break_ctx(ch_engine);
            printf("brk shift=%d src=%d at=%d ", (int)ed.loop_shift, st.slice < 0 || !bb ? -1 : (int)((uint32_t)st.slice * bb->bars * 16u / bb->nslices),
                   now >= 0 && rp.run ? (int)((now - (int32_t)rp.t0) / (int32_t)RC_TPS % 32) : -1);
        }
        printf("seq t=%d pat=%d bar=%d on=%d run=%d step=%d view_pat=%d view_bar=%d lvl=%d zoom=%d route=%d queued=%d next=%d hold=%d\n",
               (int)now, (int)set.pattern, now >= 0 && rp.run ? (int)((now - (int32_t)rp.t0) / (int32_t)ED_BAR_T) : -1,
               (int)rp.on, (int)rp.run, (int)st.step, (int)ed.pat, (int)ed.session_bar, (int)ed.lvl, (int)ed.zoom,
               (int)set.seq_route, (int)ed.queued, (int)pats.p[set.pattern % NPAT].next, (int)ed.hold);
        return 1;
    }
    if (!strcmp(cmd, "heard_clear")) {
        heard.n = 0u;
        return 1;
    }
    if (!strcmp(cmd, "seq_now")) {       /* the step and the slice sounding, for a script to compare (tests/stretch.sh) */
        brk_status_t st;
        brk_status_ctx(ch_engine, &st);
        printf("seq %d %d\n", (int)st.steps, (int)st.slice);
        return 1;
    }
    if (!strcmp(cmd, "chopper_robots")) {    /* CHOPPERS: the machine on both bikes, for pictures and to let it play itself */
        gm.human = 0u;
        return 1;
    }
    if (!strcmp(cmd, "road_session")) {  /* a full session, made up, for HIGHWAY's pictures and its cost: chops, pads, moves */
        static const char *const P[NPAT] = {"a.b.c.cd", "abacabad", "abccabxd", "xyxyabcd", "a.a.a.ad", "xdab", "xyxdxyyd",
                                            "yxycxyxd", "", "abacabcd", "acbdxabd", "c.a.c.ad", "xyxyxyxd", "yxdxyxyd",
                                            "abc.a.b.", "a."};
        static const struct { char k; int8_t n[30]; } H[] = {
            {'a', {0, 2, 1, 2, 2, 2, 3, 2, 0, 1, 0, 1, 5, 2, 6, 2, 2, 2, -1}}, {'b', {8, 2, 9, 2, 10, 3, 2, 1, 8, 2, 8, 1, 10, 1, 2, 2, 14, 2, -1}},
            {'c', {0, 3, 0, 1, 2, 2, 4, 1, 4, 1, 3, 2, 2, 2, 6, 2, 5, 2, -1}}, {'d', {0, 2, 2, 2, 2, 1, 2, 1, 0, 2, 10, 1, 10, 1, 10, 1, 10, 1, 14, 2, 14, 2, -1}},
            {'x', {0, 1, 4, 1, 0, 1, 4, 1, 2, 2, 7, 1, 0, 1, 3, 1, 0, 2, 4, 1, 2, 1, 2, 1, 11, 2, -1}},
            {'y', {8, 2, 8, 1, 12, 1, 10, 2, 11, 1, 13, 1, 13, 2, 10, 2, 14, 1, 14, 1, 15, 2, -1}}};
        uint32_t p, i, j, n;
        pat_defaults();
        for (p = 0; p < NPAT; p++) {
            for (n = 0; P[p][n]; n++)
                ;
            if (!n)
                continue;
            pats.p[p].bars = (uint8_t)(n > 4u ? 8u : n > 2u ? 4u : n);
            for (i = 0; i < n; i++)
                for (j = 0; j < sizeof H / sizeof H[0]; j++)
                    if (H[j].k == P[p][i]) {
                        uint32_t t = i * ED_BAR_T, m;
                        for (m = 0; H[j].n[m] >= 0; t += (uint32_t)H[j].n[m + 1u] * RC_TPS, m += 2u)
                            ed_add(p, RC_KEY_DN, (uint32_t)H[j].n[m], t, (uint32_t)H[j].n[m + 1u] * RC_TPS * 7u / 8u);
                    }
            for (i = 1u; i < n; i += 2u)
                ed_add(p, RC_PAD_DN, (p * 5u + i * 3u) % BRK_NPADS, i * ED_BAR_T + 8u * RC_TPS, (i & 2u ? 7u : 4u) * RC_TPS);
            for (i = 0; i < n && pats.nev + 4u < RC_SLOTS; i++) {   /* the DJ filter's and the gate's moves */
                float f = brk_sin_turns((float)(i + p) * 0.12f);
                union { float f; uint32_t w; } v = {.f = p & 1u ? f : f * 0.5f + 0.5f};
                uint32_t o = p & 1u ? RC_OFF(fx) + offsetof(brk_fx_t, dj) : RC_OFF(fx) + offsetof(brk_fx_t, wet), at = pats.p[p].n, t = i * ED_BAR_T + 7u;
                rc_insert(p, at, (rc_ev_t){(uint16_t)t, (uint8_t)(RC_SET32 | o >> 8), (uint8_t)o});
                rc_insert(p, at + 1u, (rc_ev_t){(uint16_t)v.w, RC_CONT, 0u});
                rc_insert(p, at + 2u, (rc_ev_t){(uint16_t)(v.w >> 16), RC_CONT, 0u});
            }
            ed_sort(p);
        }
        printf("  ok road_session: %u events of %u\n", (unsigned)pats.nev, RC_SLOTS);
        return 1;
    }
    if (!strcmp(cmd, "roll_session")) {  /* road_session's with shots, loops and a bass line put in (TE-25), every other pattern empty for them */
        static const uint8_t S[] = {0u, 3u, 1u, 0u, 5u, 1u, 9u, 3u}, B[] = {36u, 36u, 39u, 34u, 43u, 41u, 48u, 31u};
        uint32_t p, i;
        for (p = 1u; p < NPAT; p += 2u)
            ed_rem(p, 0u, pats.p[p].n);
        for (p = 0; p < NPAT; p += 2u) {
            uint32_t n = pat_bars(p);
            if (!pats.p[p].bars)
                continue;
            for (i = 0; i < n; i++) {
                if (!(i & 1u))
                    ed_add(p, RC_LOOP, RC_PLACED | 4u | (p / 2u + i / 4u) % 3u, i * ED_BAR_T, ED_BAR_T * (n > 1u ? 2u : 1u));
                ed_add(p, RC_SHOT_DN, S[(p + i) % 8u], i * ED_BAR_T + 4u * RC_TPS, 2u * RC_TPS);
#if CH_BASS_SESSION
                ed_add(p, RC_BASS_DN, B[(p + i) % 8u], i * ED_BAR_T, 6u * RC_TPS);
                ed_add(p, RC_BASS_DN, B[(p + i * 3u + 1u) % 8u], i * ED_BAR_T + 8u * RC_TPS, 7u * RC_TPS);
#endif
            }
            ed_sort(p);
        }
        printf("  ok roll_session: %u events of %u\n", (unsigned)pats.nev, RC_SLOTS);
        return 1;
    }
    if (!strcmp(cmd, "rec_keep") || !strcmp(cmd, "expect_rec")) {   /* the recordings kept to compare; expect_rec same|other:
                                          * every pattern's table and events against them, and the store in order. Two
                                          * things on one tick may change places, not a key's (a pad's) own down and up */
        static pat_t tk[NPAT];
        static struct { rc_ev_t e[3]; } ek[NPAT][RC_SLOTS], now[RC_SLOTS];
        uint32_t p, i, j, k, used = 0u, same = 1u, sound = 1u;
        for (p = 0; p < NPAT; p++) {
            const pat_t *q = &pats.p[p];
            uint32_t t = 0u, n = 0u;
            memset(now, 0, sizeof now);
            for (i = 0; i < q->n; i += rc_len(ed_at(p, i)), n++) {
                const rc_ev_t *e = ed_at(p, i);
                sound &= e->op != RC_CONT && e->t >= t;
                t = e->t;
                for (k = 0; k < rc_len(e); k++)
                    now[n].e[k] = e[k];
                for (j = n; j && now[j - 1u].e[0].t == now[j].e[0].t &&
                     (ed_lane(&now[j - 1u].e[0]) << 8 | ed_k(&now[j - 1u].e[0])) > (ed_lane(&now[j].e[0]) << 8 | ed_k(&now[j].e[0])); j--) {
                    rc_ev_t x[3];
                    memcpy(x, &now[j], sizeof x);
                    now[j] = now[j - 1u];
                    memcpy(&now[j - 1u], x, sizeof x);
                }
            }
            sound &= i == q->n && q->first + q->n <= pats.nev;
            used += q->n;
            if (cmd[0] == 'r') {
                tk[p] = *q;
                memcpy(ek[p], now, sizeof now);
            }
            same &= !memcmp((const uint8_t *)&tk[p] + 2, (const uint8_t *)q + 2, sizeof *q - 2u) &&
                    !memcmp(ek[p], now, sizeof now);
        }
        sound &= used == pats.nev;
        if (cmd[0] == 'r')
            printf("  ok the recordings kept: %u slots%s\n", (unsigned)pats.nev, sound ? "" : ", NOT SOUND");
        else {
            int bad = !sound || same != (a[0] == 's');
            host_fails += bad ? 1 : 0;
            printf("%s the recordings: %s, %s (%s)\n", bad ? "FAIL" : "  ok", same ? "same" : "other", sound ? "sound" : "NOT SOUND", a);
        }
        return 1;
    }
    if (!strcmp(cmd, "clear_fuzz")) {    /* clear_fuzz N: N clears at random (what, where, which track), each against a plain
                                          * list of what has to stay, then undone, redone and undone */
        static rc_ev_t keep[NPAT][RC_SLOTS];
        static uint8_t gone[RC_SLOTS];
        static uint32_t seed = 1u;
        int n = atoi(a), bad = 0, slots = 0, r;
        uint8_t focus = ed.focus;
        app_host_cmd("rec_keep", "", "", "", "");
        for (r = 0; r < n; r++) {
            uint32_t kept[NPAT], p, i, j, w, span, full = pats.nev;
            for (i = 0; i < 4u; i++)
                seed = seed * 1664525u + 1013904223u;
            ed.ask.kind = (uint8_t)(EQ_VIEW + (seed >> 28) % EQ_ALL);
            ed.focus = (uint8_t)(seed >> 24 & 3u);
            span = ed.ask.kind == EQ_VIEW ? (NPAT * ED_SLOT_T) >> (seed >> 20 & 15u) % 11u : ed.ask.kind == EQ_ALL ? NPAT * ED_SLOT_T : ED_SLOT_T;
            ed.ask.lo = (seed >> 4) % (NPAT * ED_SLOT_T) / span * span;
            ed.ask.hi = ed.ask.lo + span;
            for (p = 0; p < NPAT; p++) {
                const pat_t *q = &pats.p[p];
                memset(gone, 0, sizeof gone);
                for (i = 0; i < q->n; i += rc_len(ed_at(p, i)))
                    if (ed_asked(p, ed_at(p, i))) {
                        int u = ed_up(p, i);
                        for (j = 0; j < rc_len(ed_at(p, i)); j++)
                            gone[i + j] = 1u;
                        if (u >= 0)
                            gone[u] = 1u;
                    }
                for (i = w = 0; i < q->n; i++)
                    if (!gone[i])
                        keep[p][w++] = *ed_at(p, i);
                kept[p] = w;
            }
            ed.ask.track = ed.focus;
            ed_wipe();
            for (j = 0; j < 2u; j++) {
                for (p = w = 0; p < NPAT; p++) {
                    bad += pats.p[p].n != kept[p] || pats.p[p].first + pats.p[p].n > pats.nev ||
                           memcmp(ed_at(p, 0), keep[p], kept[p] * sizeof(rc_ev_t));
                    w += kept[p];
                }
                bad += w != pats.nev;
                slots += (int)(full - w);
                if (!rc_bin.on) {        /* (no room for CLR PAT's table: as it was, by hand) */
                    printf("  ok clear_fuzz: no room to undo at %d\n", r);
                    bad++;
                    break;
                }
                bad += !ed_undo() || rc_bin.on != 2u;
                if (!j)
                    bad += !ed_undo() || rc_bin.on != 1u;
            }
            bad += pats.nev != full;
        }
        ed.focus = focus;
        ed_ask_off();
        host_fails += bad ? 1 : 0;
        printf("%s clear_fuzz: %d clears, %d slots out and back, %d wrong\n", bad ? "FAIL" : "  ok", n, slots, bad);
        return 1;
    }
    if (!strcmp(cmd, "set_bars")) {      /* set_bars N: the FM-1's bars played (R-11), as if it had */
        bars.n = (uint32_t)atoi(a);
        return 1;
    }
    if (!strcmp(cmd, "rec_room")) {      /* rec_room N: pattern 16's last events away until N slots are free (CLR PAT's undo) */
        while (RC_SLOTS - pats.nev < (uint32_t)atoi(a))
            for (uint32_t p = NPAT; p-- > 0u;)
                if (pats.p[p].n) {
                    uint32_t i = pats.p[p].n - 1u;
                    while (ed_at(p, i)->op == RC_CONT)
                        i--;
                    if (ed_is_up(ed_at(p, i)))
                        while (ed_up(p, i) < 0 && i)
                            i--;
                    ed_drop(p, i);
                    break;
                }
        printf("  ok rec_room: %u free\n", (unsigned)(RC_SLOTS - pats.nev));
        return 1;
    }
    if (!strcmp(cmd, "ly_from") || !strcmp(cmd, "expect_ly")) {   /* ly_from, then expect_ly LO HI (tenths): the same of
                                          * the pack's first loop */
        static uint8_t ph;
        static uint32_t t0;
        brk_ly_status_t ls;
        brk_ly_status_ctx(ch_engine, &ls);
        if (cmd[0] == 'e') {
            float own = (float)(plat_ms() - t0) * 0.001f * brk_get_tempo_ctx(ch_engine) / 240.0f / (float)(lyL[0].bars ? lyL[0].bars : 1u) * 256.0f;
            float d = (float)(uint8_t)(ls.ph[0] - ph), x = d > 0.0f ? own / d : 0.0f;
            int bad = x * 10.0f < (float)atoi(a) || x * 10.0f > (float)atoi(b);
            host_fails += bad ? 1 : 0;
            printf("%s the loop's stretch %.2fx (%s..%s tenths)\n", bad ? "FAIL" : "  ok", (double)x, a, b);
        }
        ph = ls.ph[0];
        t0 = plat_ms();
        return 1;
    }
    if (!strcmp(cmd, "stretch_from") || !strcmp(cmd, "expect_stretch")) {   /* stretch_from, then expect_stretch LO HI
                                          * (tenths): how much longer than at its own speed the break lasted in between */
        static float pos0;
        static uint32_t t0;
        const brk_break_t *k = brk_get_break_ctx(ch_engine);
        brk_status_t st;
        brk_status_ctx(ch_engine, &st);
        if (cmd[0] == 'e') {
            float own = (float)(plat_ms() - t0) * 0.001f * (float)k->rate * brk_get_tempo_ctx(ch_engine) * 100.0f / (float)k->bpm_x100;
            float x = st.pos > pos0 ? own / (st.pos - pos0) : 0.0f;
            int bad = x * 10.0f < (float)atoi(a) || x * 10.0f > (float)atoi(b);
            host_fails += bad ? 1 : 0;
            printf("%s stretch %.2fx (%s..%s tenths)\n", bad ? "FAIL" : "  ok", (double)x, a, b);
        }
        pos0 = st.pos;
        t0 = plat_ms();
        return 1;
    }
    return 0;
}
/* the scenarios' checks of the UI's state (expect WHAT VALUE) */
int app_expect(const char *what, int *got)
{
    static const char *const W[] = {"page", "gpage", "x2", "ly_offs", "fx_focus", "fx_on", "x6",
                                    "x7", "pattern", "brk", "brk_next", "help", "drums_chain", "lobo",
                                    "pfx_on", "pfx_sel", "pfx_latched", "roll_pitch_x10", "demo", "fx_page",
                                    "mb_solo", "mb_thr_low", "mb_slot2_thr_low", "pfx_type", "pfx_voices",
                                    "pfx_busy", "pads", "midi_ch", "midi_out", "fx1_mix", "fx1_type", "gate",
                                    "step", "pat_next", "key", "key_n", "klen0", "n_user", "n_breaks",
                                    "split", "split_at", "half", "half_ask", "layer", "split_b",
                                    "ed_lvl", "ed_pat", "ed_bar", "ed_step", "ed_focus", "role_kicks", "role_snares",
                                    "role_hats", "role_percs", "role_missing", "ed_ev", "ed_n", "ed_bars", "ed_next",
                                    "ed_on", "ed_rec", "rec_dub", "lane_level", "rec_count", "rec_punch", "ed_vel", "playing",
                                    "pk_tag", "mq_tag", "x69", "nslices", "brk_bpm", "slot_pitch", "tile",
                                    "role0", "slot_swing", "pal_hi", "th_bg", "ov_have", "ov_loud", "ss0_steps", "brk_wait",
                                    "ly_nl", "ly_ns", "ly_on", "ly_shots", "ly_cut", "ly_lat", "arp_kind", "ly_pads",
                                    "pfx0_type", "ly_s2_decay", "link", "link_rows", "link_role",
                                    "link_peer", "link_scan", "link_up", "pk_on", "pk_theme", "pk_themes", "th_pack",
                                    "arp_key", "kmap", "bk_kind4", "split_mode", "split_opt", "split_tempo",
                                    "split_pitch", "split_gain", "brk_len", "x111", "x112", "fx_mix", "x114", "guide_page",
                                    "ly_l0_group", "ly_l0_level", "ly_l1_level", "ly_s0_pitch", "ly_key0", "bk_x0",
                                    "pfx6_to", "ly_starts", "pat_evs", "pat_bars", "pat_next_pat", "pat_quant", "th_prev",
                                    "x129", "x130", "x131", "x132", "x133", "x134",
                                    "fx_chain", "fx_shape", "rec_on", "rp_on", "rec_nev", "rp_take", "rec_full",
                                    "fx_type", "fx5_mix", "fx6_mix", "bg_trig", "mpage", "rt_row", "rt_at", "rt_wet",
                                    "rt_send", "rt_dj", "x152", "out_db", "x154", "meter_sh",
                                    "midi_present", "midi_invalid", "midi_run", "midi_done", "midi_ev", "midi_recovered",
                                    "midi_dest", "midi_loop", "midi_bt_ready", "midi_tracks", "pk_section", "pk_item", "split_view", "split_glitch", "click", "dub_preset", "ed_session_bar", "ed_zoom", "ed_pat_bars", "usb_host", "usb_rx", "ed_lights", "ed_place", "ed_slice",
                                    "loop_pat", "loop_lo", "loop_len", "play_bar", "ed_queued", "play_16", "brk_step", "brk_off",
                                    "play_mode", "song_run", "ed_road", "road_zoom", "ed_ask", "ed_done", "ed_ask_n", "rec_bin",
                                    "gm_mode", "gm_two", "gm_p1", "gm_p2", "gm_lane1", "gm_lane2", "gm_gas1", "gm_duck",
                                    "gm_off2", "gm_rode", "gm_l1", "gm_l2", "gm_level", "gm_limit",
                                    "bars", "bars_saved", "bass_sec", "bass_engine", "bass_oct", "bass_scale",
                                    "bass_note", "bass_level", "bass_duck", "bass_ducking", "bass_tone0", "bass_depth",
                                    "bass_rt_wet", "bass_meter", "sw_rings", "sw_lit",
                                    "sb_follow", "sb_plays", "sb_note_set", "sb_under", "sb_in", "sb_note", "sb_hits",
                                    "sb_gain", "sb_from", "sb_view", "sp_part",
                                    "bass_evs", "bass_exact", "bass_pend", "sb_mute", "rp_bass", "ed_bnote",
                                    "seq_route", "seq_launch", "seq_hold", "seq_chain", "ed_hold", "brk_shift",
                                    "str_rel", "shown", "str_x10", "split_road", "ul_on", "ul_ask", "night_ride", "gm_bikes", "split_look",
                                    "kb_open", "kb_lanes", "kb_h", "kb_marks", "kb_read",
                                    "fx_bus", "fx_slot_bus", "fx_to", "fx_dry", "rt_bus", "rt_into", "rt_to", "ov_snds", "ov_notes"};
    int v[272];
    v[257] = (int)sv_look();             /* SV_*: the split's view (S-044) */
    uint8_t rl[BRK_MAX_SLICES];
    uint32_t i;
    for (i = 258; i < 272u; i++)
        v[i] = 0;
#if CH_SEQ_ROLLS
    {                                    /* SESSION's rows: SHOTS / LOOPS' sounds, BASS's semitones (TE-25) */
        uint32_t snds;
        int32_t n;
        (void)ed_ov_rolls(&snds, &n);
        v[270] = (int)ed_rank(snds, ED_SNDS);
        v[271] = (int)n;
    }
#endif
#if CH_BUSES
    v[263] = ui.fx_bus;                  /* the FX page's open bus; its slot's bus, FX TO (0 in line), DRY; ROUTE's row (PRD 8.5a) */
    v[264] = (int)slot_bus(ui.fx_focus);
    v[265] = (int)slot_to(ui.fx_focus);
    v[266] = !(set.fxb.nodry >> ui.fx_focus & 1u);
    v[267] = ui.rt_row < RT_MASTER ? set.fxb.src[ui.rt_row] : -1;
    v[268] = ui.rt_row >= RT_BUS ? set.fxb.into[ui.rt_row - RT_BUS] : -1;
    v[269] = ui.rt_row < RT_MASTER ? set.fxb.send_to[ui.rt_row] : -1;
#endif
#if CH_ARP_KEYS
    if (ui.page == PG_ARP) {             /* ARP's keys (ui/keybed.c): open, lanes out, their height, shots marked, read */
        v[260] = KB_H;
        for (i = 0; i < NPFX; i++)
            v[258] += KBM.w[i] >= 18.0f;
        for (i = 0; i < BRK_LY_LOOPS; i++) {
            v[259] += kbs.lane[i] > 200u;
            v[260] -= kbs.lane[i] * 25 / 255;
        }
        v[261] = kbs.nmark;
        v[262] = kbs.item;
    }
#endif
    brk_status_t st;
    v[0] = ui.page;
    v[1] = ui.gpage;
    v[2] = 0;                            /* (MATHCORE's part until 6 Dec 2026) */
    v[3] = rp_offs;                      /* loops put in on SEQ, turned off by the playback since the start */
    v[6] = v[7] = 0;                     /* (SEQ's drum lanes until 16 Dec 2026) */
    v[4] = ui.fx_focus;
    v[5] = (*chs(ui.fx_focus)).on;
    v[8] = set.pattern;
    v[9] = set.brk;
    v[10] = brk_next;
    v[11] = ui.help;
    v[12] = set.drums_chain;
    v[13] = ui.lobo_t != 0u;
    v[14] = (int)pfx_on();
    v[15] = pfx_sel;
    v[16] = pfx_latched;
    v[17] = (int)(set.pads.roll[0].pitch * 10.0f + (set.pads.roll[0].pitch < 0.0f ? -0.5f : 0.5f));
    v[18] = demo.on;
    v[19] = FXPG;
    v[20] = (*chm(ui.fx_focus)).solo;
    v[21] = (int)(brk_mb_thr_db((*chm(ui.fx_focus)).thr[MB_LOW]) - 0.5f);   /* whole dB */
    v[22] = (int)(brk_mb_thr_db((*chm(1)).thr[MB_LOW]) - 0.5f);
    v[23] = pfx_at(pfx_sel)->type;
    v[24] = 0;
    for (i = 0; i < BRK_PAD_V; i++)      /* the voices given to keys */
        v[24] += pfx_owner[i] != 0u;
    v[25] = (int)brk_fx_pad_busy_ctx(ch_fx);
    brk_status_ctx(ch_engine, &st);
    v[26] = (int)st.pads;                /* the HOME pads on (engine) */
    v[27] = set.midi_ch;
    v[28] = set.midi_out;
    v[29] = (int)((*chs(0)).mix * 127.0f + 0.5f);
    v[30] = (*chs(0)).type;
    v[31] = set.gate;
    v[32] = st.step;
    v[33] = pat_next;
    v[34] = st.key;                      /* the white key (slice) held, -1 none */
    v[35] = (int)st.key_n;               /* its repeats */
    v[36] = set.keys[0].len;             /* the first key's LENGTH (BRK_KEY_SLICES' index) */
    v[37] = (int)n_user;                 /* a custom break (break 1) */
    v[38] = (int)n_breaks;
    v[39] = set.split;
    v[40] = brk_get_break_ctx(ch_engine) ? (int)brk_get_break_ctx(ch_engine)->split : 0;   /* the break playing: its first half's slices */
    v[41] = st.half;                     /* the half in force, -1 both */
    v[42] = brk_get_half_ctx(ch_engine);              /* the half asked for */
    v[43] = st.layer;                    /* the layer's key, -1 none */
    v[44] = set.split_b;                 /* break B's number + 1 */
    v[45] = ed.lvl;                      /* SEQ, the session editor: where it is (45..49, 55, 56; MATHCORE's until 6 Dec) */
    v[46] = ed.pat;
    v[47] = ed.bar;
    v[48] = ed.step;
    v[49] = ed.focus;
    for (i = 0; i < 4u; i++) {           /* the Slice Map: each role's slices */
        const brk_break_t *b = brk_get_break_ctx(ch_engine);
        v[50 + i] = b ? (int)role_slices(roles_now, b->nslices, i, rl) : 0;
    }
    v[54] = st.role_missing;
    v[55] = ed.ev;
    v[56] = (int)pats.p[ed.pat % NPAT].n;
    v[57] = pats.p[ed.pat % NPAT].bars;
    v[58] = pats.p[ed.pat % NPAT].next >= NPAT ? -1 : pats.p[ed.pat % NPAT].next;
    v[59] = ed_ev_ok();
    v[60] = ed.lvl == ED_SESSION && ed.recit;
    v[61] = rc.on && rc.dub;
    v[62] = set.lane_level;
    v[63] = rc.count;
    v[64] = rc.punch;
    v[65] = ed_ev_ok() ? (int)ed_vel(ed_at(ed.pat, (uint32_t)ed.ev)) : 0;
    v[66] = st.playing;
    v[67] = pk_tag != 0u;                /* a pack of v2 (PRD_PACKS) */
    v[68] = (mq.tag[0] | mq.tag[1] | mq.tag[2]) != 0u;   /* the loop settings are a pack's */
    v[69] = 0;
    v[70] = brk_get_break_ctx(ch_engine) ? (int)brk_get_break_ctx(ch_engine)->nslices : 0;
    v[71] = brk_get_break_ctx(ch_engine) ? (int)brk_get_break_ctx(ch_engine)->bpm_x100 : 0;
    v[72] = slot_pitch;
    v[73] = 32;                          /* the loop's window: the shortest repeat of 4, 8 or 16 steps, else 32 */
    {
        const brk_break_t *b = brk_get_break_ctx(ch_engine);
        uint32_t w;
        for (w = 4u; b && w < 32u; w *= 2u) {
            uint32_t p = b->len * w / 32u, j, same = 1u;
            for (j = 0; j + p < b->len && same; j += 97u)
                same = b->pcm[j] == b->pcm[j + p];
            if (same && p) {
                v[73] = (int)w;
                break;
            }
        }
    }
    v[74] = roles_now[0];
    v[75] = slot_swing;
    v[76] = pal[4];
    v[77] = th_bg;
    v[78] = pk_ovly != 0;
    v[79] = meter_ov > 0.05f;            /* the overlay heard (over -26 dBFS) */
    v[80] = mq.ss[0].loop_steps;         /* break 1's window as LOOP has it */
    v[81] = brk_next;                    /* a break asked for, not in yet (-1 none) */
    {                                    /* the layer (docs/PRD_LAYER.md) */
        brk_ly_status_t ls;
        brk_ly_status_ctx(ch_engine, &ls);
        v[82] = (int)ly_nl;
        v[83] = (int)ly_ns;
        v[84] = ls.on;
        v[85] = ls.shots;
        v[86] = ls.cut;
        v[87] = ly_lat;
        v[88] = arp_kind;
        v[89] = pfx_pack();
        v[90] = pfx_at(0)->type;
        v[91] = mq.sset[2].decay;
    }
    v[92] = plat_ble_device();           /* GLOBAL's LINK: BLE_DEV_*, the devices heard, the ROLE */
    v[93] = (int)link_found();
    v[94] = (int)link_role();
    v[95] = lk.peer;                     /* the other's a CHOPPAH: 1 our hello waits, 2 agreed */
    v[96] = lk.scanning;                 /* the radio's turn: scanning */
    v[97] = link_up();                   /* linked (either side) */
    v[98] = pack_on();                    /* the pack on (GLO > PACK, K1) */
    v[99] = (int)pk_theme();              /* its theme shown (K2), of */
    v[100] = (int)pk_them_n;              /* the themes it brought */
    v[101] = th_pack;                     /* its colours on the screen */
    v[102] = arp_key;                     /* the black key ARP shows (0 = key 1) */
    v[103] = pk_kmap != 0;                /* the pack brought a key map (KMAP) */
    {
        uint32_t x;
        v[104] = (int)bk_kind(4u, &x);    /* what black key 5 plays (BKK_*) */
    }
    v[105] = set.split_mode;             /* the split's MODE (SPM_*) */
    v[106] = set.split_opt;
    v[107] = set.split_tempo;
    v[108] = set.split_pitch;
    v[109] = set.split_gain;
    v[110] = brk_get_break_ctx(ch_engine) ? (int)brk_get_break_ctx(ch_engine)->len : 0;   /* the break playing: its samples */
    v[111] = v[112] = 0;                 /* (MATHCORE's until 6 Dec 2026) */
    v[113] = (int)((*chs(ui.fx_focus)).mix * 100.0f + 0.5f);
    v[114] = 0;
    v[115] = ui.guide ? ui.page : -1;
    v[116] = mq.lset[0].rsv[0];          /* loop 1's group (LY-004: 0 A .. 3 D) */
    v[117] = mq.lset[0].level;
    v[118] = mq.lset[1].level;
    v[119] = mq.sset[0].pitch;
    v[120] = mq.ly_key[0];               /* black key 1's loop or shot as PRESETS set it (LY-021: index + 1, 0 the map's) */
    {
        uint32_t x;
        (void)bk_kind(0u, &x);
        v[121] = (int)x;                 /* and what it plays */
    }
    v[122] = pfx_at(6u)->rsv[0];         /* pad 7's TARGET (LY-035) */
    {
        brk_ly_status_t ls;
        brk_ly_status_ctx(ch_engine, &ls);
        v[123] = ls.starts;              /* the shots begun so far */
    }
    v[124] = pat_now()->n;               /* the pattern's recording: its event slots, its bars, the next, its QUANT */
    v[125] = pat_now()->bars;
    v[126] = pat_now()->next >= NPAT ? -1 : pat_now()->next;
    v[127] = pat_now()->quant;
    v[128] = th_prev_on;                 /* a theme previewed (PT-004) */
    /* (v[129..134]: 2.0's fills until 6 Dec 2026, gone) */
    v[135] = ui.fx_chain;                /* the FX page's cursor on CHAIN (A-49c) */
    v[136] = (int)brk_idx((*chx(ui.fx_focus)).x[FXX_SHAPE], BRK_MOD_SHAPES);   /* the focused slot's MOD shape */
    v[137] = rc.on;                      /* the recorder (ui/rec.c): a take recording, one playing back, the events in */
    v[138] = rp.on;                      /* use, the take whose STATE is in force (its first pattern; -1 none), full */
    v[139] = (int)pats.nev;
    v[140] = rp.take >= NPAT ? -1 : rp.take;
    v[141] = rc.full;
    v[142] = (*chs(ui.fx_focus)).type;   /* the focused slot's effect; slots 5 and 6's mixes (A-49i); its BAND GATE's
                                          * trigger (A-49j) */
    v[143] = (int)((*chs(4u)).mix * 127.0f + 0.5f);
    v[144] = (int)((*chs(5u)).mix * 127.0f + 0.5f);
    v[145] = (int)brk_idx((*chx(ui.fx_focus)).x[2], BG_TRIGS);
    v[146] = ui.mpage;                   /* ROUTE (PRD 8.5): the MIXER's part, the row, its source's slot, WET, SEND, DJ */
    v[147] = ui.rt_row;
    v[148] = ui.rt_row < RT_MASTER ? set.rt_at[ui.rt_row] : -1;
    v[149] = ui.rt_row < RT_MASTER ? set.rt_wet[ui.rt_row] : -1;
    v[150] = ui.rt_row < RT_MASTER ? set.rt_send[ui.rt_row] : -1;
    v[151] = set.rt_dj;
    v[153] = set.out_db;
    /* (v[154]: the FILLS' bus until 6 Dec 2026) */
    v[155] = meter_sh > 0.02f;
    v[156] = pk_midi != 0;
    v[157] = pk_midi_invalid;
    v[158] = midi_run;
    v[159] = midi_done;
    v[160] = (int)midi_ev;
    v[161] = midi_recovered;
    v[162] = (int)midi_dest();
    v[163] = pk_midi && (rd16le(pk_midi + 2u) & 1u) != 0u;
    v[164] = !set.ble_off && plat_ble_connected();
    v[165] = pk_midi_tracks;
    v[166] = pk_section;
    v[167] = pk_item;
    v[168] = ui.shown >= 100 && duo_keys(&st, brk_get_break_ctx(ch_engine));   /* the split view on screen (PRD S-041) */
    v[169] = gt_next > 0u;               /* tears thrown in this split view (S-041) */
    v[170] = set.click;                   /* TAP metronome click level */
    v[171] = set.dub_preset[ui.fx_focus % BRK_FX_SLOTS];
    v[172] = ed.session_bar;
    v[173] = ed.zoom;
    v[174] = (int)pat_bars(ed.pat);
    v[175] = plat_usb_host_state();
    v[176] = (int)usb_midi_rx_count;
    {                                    /* SEQ's white keys, lit or dim (a blink is one or the other) */
        uint32_t dm, m = ed_lit(&dm);
        v[177] = (int)(m | dm);
    }
    v[178] = (int)ed_place();
    v[179] = ed.slice;
    v[180] = ed.loop_pat;                /* SEQ's nudge: its pattern (-1 none), first 16th, 16ths; the bar playing */
    v[181] = (int)(ed.loop_lo / RC_TPS);
    v[182] = ed.loop_pat < 0 ? 0 : (int)(ed.loop_len / RC_TPS);
    v[183] = ed_play_at() < 0 ? -1 : ed_play_at() / (int32_t)ED_BAR_T;
    v[184] = ed.queued;
    v[185] = ed_play_at() < 0 ? -1 : ed_play_at() / (int32_t)RC_TPS;
    {                                    /* the break's slice sounding, as the 16th it starts on */
        brk_status_t bs;
        const brk_break_t *bb = brk_get_break_ctx(ch_engine);
        brk_status_ctx(ch_engine, &bs);
        v[186] = bs.slice < 0 || !bb ? -1 : (int)((uint32_t)bs.slice * bb->bars * 16u / bb->nslices);
        v[187] = v[186] < 0 || v[185] < 0 ? -1 : ((v[185] - v[186]) & 31) & ~1;   /* (0: the pattern's own place in the break) */
    }
    v[188] = set.play_mode;              /* SONG 0, PLAY 1; the patterns' clock runs */
    v[189] = rp.run;
    v[190] = hw_on() ? ed.road : 0;                 /* HIGHWAY on the screen, its zoom (128 bars >> it) */
    v[191] = ed.road_zoom;
    v[192] = ed.ask.kind;                    /* SEQ's clear: asked (EQ_*), shown done, its events; what SEL + SAVE does */
    v[193] = ed.done;
    v[194] = ed.ask.n;
    v[195] = rc_bin.on;
    v[196] = gm.mode;                    /* CHOPPERS: title, ride, over; two riders; their points, lanes ... */
    v[197] = gm.two;
    v[198] = gm.r[0].score;
    v[199] = gm.r[1].score;
    v[200] = gm.r[0].lane;
    v[201] = gm.r[1].lane;
    v[202] = (int)(gm.r[0].gas + 0.5f);
    v[203] = gm_duck;
    v[204] = gm.r[1].off;
    v[205] = gm.rode;
    v[206] = gm.r[0].lives;
    v[207] = gm.r[1].lives;
    v[208] = (int)gm_level(hw.t);
    v[209] = GM_LIVES[gm.limit];
    v[210] = (int)bars.n;                /* the bars played (R-11), and those in the flash */
    v[211] = (int)bars_saved;
#if CH_BASS_SUBWAY                       /* EDIT's bass (PRD_BASS v2) */
    v[212] = set.bass_sec;
    v[213] = set.bass_engine;
    v[214] = set.bass_oct;
    v[215] = set.bass_scale;
    v[216] = bsu.note;
    v[217] = set.bass_level;
    v[218] = set.bass_duck;
    v[219] = (int)(bass_duck_peak * 100.0f + 0.5f);   /* how far the duck held it down at most since asked, % */
    if (!strcmp(what, "bass_ducking"))
        bass_duck_peak = 0.0f;
    v[220] = set.bass_p[set.bass_engine % BASS_ENGINE_COUNT].tone[0];
    v[221] = set.bass_p[set.bass_engine % BASS_ENGINE_COUNT].depth;
    v[222] = set.rt_wet[1];
    v[223] = (int)(meter_bass * 1000.0f);
    v[224] = sw.nr;
    {
        uint32_t k, n = 0u;
        for (k = 0; k < sw.nr; k++)
            n += swr.has[k] && swr.lit[k] > 12u;
        v[225] = (int)n;                  /* the rings born from a sound */
    }
#else
    for (i = 212; i < 226u; i++)
        v[i] = 0;
#endif
#if CH_SPLIT_BASS
    {                                    /* the split's bass (PRD_BASS 10) */
        const brk_break_t *sbb = brk_get_break_ctx(ch_engine);
        v[226] = set.sbass_follow;
        v[227] = set.sbass_plays;
        v[228] = set.sbass_note;
        v[229] = set.sbass_under;
        v[230] = sb_in;
        v[231] = sb_note;
        v[232] = (int)sb_hits;
        v[233] = (int)(sb_gain * 100.0f + 0.5f);
        v[234] = sbb && sbb->split ? (int)sb_from(sbb) : 0;
        v[235] = ui.shown == 100 + (int32_t)BRK_MAX_SLICES;   /* the bass in the split view, on screen */
    }
#else
    for (i = 226; i < 236u; i++)
        v[i] = 0;
#endif
    v[236] = sp_part;
#if CH_BASS_SESSION
    {                                    /* the bass in the session (PRD_BASS 11): the pattern's notes, the split's among
                                          * them, what waits for the SNAP, the split held quiet, the playback's note */
        uint32_t k, nb = 0u, ne = 0u, p2;     /* (the whole session's) */
        for (p2 = 0; p2 < NPAT; p2++)
            for (k = 0; k < pats.p[p2].n; k += rc_len(&rc_ev[pats.p[p2].first + k]))
                if ((rc_ev[pats.p[p2].first + k].op & (uint8_t)~RC_FRESH) == RC_BASS_DN) {
                    nb++;
                    ne += (rc_ev[pats.p[p2].first + k].a & RC_BASS_EXACT) != 0u;
                }
        v[237] = (int)nb;
        v[238] = (int)ne;
        v[239] = bass_pend_n;
        v[240] = sb_mute;
        v[241] = rp.bass;
        v[242] = ed.bnote;
    }
#else
    for (i = 237; i < 243u; i++)
        v[i] = 0;
#endif
    v[243] = set.seq_route;              /* SEQ's SESSION knobs, kept (ED_ROUTE_*, ED_LAUNCH_*, ED_LOOP_*) */
    v[244] = set.seq_launch;
    v[245] = set.seq_hold;
    v[246] = set.seq_chain_len;
    v[247] = ed.hold;                    /* the view held where it was walked to (not following the playhead) */
    v[248] = ed.loop_shift;              /* the break's steps on from the transport's: its pattern's bar 1 */
    v[249] = set.stretch_release;
    v[250] = ui.shown;                   /* the held view: a pad's picture (0..10), -1 none */
    v[251] = (int)(st.stretch * 10.0f + 0.5f);   /* STRETCH's ratio sounding, in tenths */
#if CH_UNLOCKS
    v[253] = ul.on;                      /* the UNLOCKED screen (R-12): its row + 1; those still to be told (bits) */
    v[254] = ul.ask;
    v[255] = demo.night;
    v[256] = gm.bikes;
#else
    v[253] = v[254] = v[255] = v[256] = 0;
#endif
#if CH_SPLIT_ROADS
    v[252] = rd_on;                      /* the split view is INTERCHANGE (S-043) */
#else
    v[252] = 0;
#endif
    for (i = 0; i < sizeof W / sizeof W[0]; i++)
        if (!strcmp(what, W[i])) {
            *got = v[i];
            return 1;
        }
    return 0;
}
#endif
