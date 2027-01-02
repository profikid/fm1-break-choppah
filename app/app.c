/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH on fm1-base: the app's unity build (compiled into fm1-base's device/unity.c after the platform, so gfx.c's
 * cv_* drawing and the plat_* calls are in scope) and the glue between the contract (app.h) and the engine
 * (the pinned CHOPPAH SDK engine and FX units: separate -O2 units).
 *
 * M1 scope (PRD 13): the built-in break, 16 slices on the white keys, the 11 pads on the black keys, play / reset,
 * tempo and tap tempo, pitch on OCT-/OCT+, the generator, the four FX and the DJ filter, settings kept by SAVE.
 * Breaks: the bank built into the image (app/bank_data.h, which ./build.sh generates from breaks/breaks.txt), chosen
 * on ALGORITHM. Every sound is the break's: the drum lanes play its slices (the Slice Map);
 * nothing is synthesised (a build with no bank is silent). */
#include <stddef.h>
#ifdef PLAT_HOST
#define BASS_QUEUE_BARRIER() __atomic_thread_fence(__ATOMIC_SEQ_CST)
#else
#include "fm1_flash.h" /* BSP fl_csync(): memory-order barrier for the SPSC queue */
#define BASS_QUEUE_BARRIER() fl_csync()
#endif
#include "choppah/engine/adpcm.h"
#include "brk_bank.h"
#include "choppah/engine/brk_math.h"
#include "choppah/engine/brk_context.h"
#include "choppah/engine/brk_fx.h"
#include "choppah/synth/bass.h"

static brk_engine_context_t *ch_engine;
static brk_fx_context_t *ch_fx;
static bass_context_t *ch_bass;
static union { uint64_t align; uint8_t bytes[256]; } ch_bass_storage PLAT_POOL __attribute__((aligned(8)));
typedef struct { uint8_t type, note, velocity, snap; } bass_command_t;   /* notes, in order (snap: on the keys' SNAP
                                          * grid while playing) */
#define BASS_COMMAND_CAP 16u             /* (a chord from MIDI, all of it in one pass) */
static bass_command_t bass_commands[BASS_COMMAND_CAP];
static volatile uint8_t bass_command_write, bass_command_read;
enum { BASS_CMD_NOTE_ON = 1, BASS_CMD_NOTE_OFF };
/* the sound: one slot, the main loop's last word (a seqlock: odd while it is written; the render takes it whole or
 * waits a block). The engine is set again only when it changes, so a knob never resets the voice's filter */
typedef struct { uint8_t engine, has_mod, rsv[2]; float lfo_beats; bass_params_t params; bass_mod_t mod; } bass_cfg_t;
static bass_cfg_t bass_cfg PLAT_POOL;
static volatile uint16_t bass_cfg_seq;
static uint16_t bass_cfg_seen;
static uint8_t bass_engine_now = 0xFFu;
static float bass_lfo_beats;             /* (the render's: beats a cycle of the LFO, 0 off) */
static void bass_ui_init(void);
static void bass_command_cfg(bass_engine_t engine, const bass_params_t *params, const bass_mod_t *mod, float beats)
{
    bass_cfg_seq++;                      /* (odd: being written) */
    BASS_QUEUE_BARRIER();
    bass_cfg.engine = (uint8_t)engine;
    bass_cfg.params = *params;
    bass_cfg.has_mod = mod ? 1u : 0u;
    if (mod) bass_cfg.mod = *mod;
    bass_cfg.lfo_beats = beats;
    BASS_QUEUE_BARRIER();
    bass_cfg_seq++;
}
static void bass_command_config(bass_engine_t engine, const bass_params_t *params)   /* (v1's page) */
{
    bass_command_cfg(engine, params, 0, 0.0f);
}
static void bass_command_note_snap(uint8_t note, uint8_t velocity, uint8_t snap)
{
    uint8_t next = (uint8_t)((bass_command_write + 1u) & (BASS_COMMAND_CAP - 1u));
    bass_command_t *cmd;
    if (next == bass_command_read) return;
    cmd = &bass_commands[bass_command_write];
    cmd->type = velocity ? BASS_CMD_NOTE_ON : BASS_CMD_NOTE_OFF;
    cmd->note = note; cmd->velocity = velocity; cmd->snap = snap;
    BASS_QUEUE_BARRIER(); bass_command_write = next;
}
static void bass_command_note(uint8_t note, uint8_t velocity) { bass_command_note_snap(note, velocity, 0u); }
static volatile uint8_t bass_hand;       /* a bass key held on EDIT (by the queue's notes) */
/* the keys' SNAP for the bass (PRD_BASS 11.1): a note on or off asked with snap waits here for the next grid point
 * (bass_block: the 16th that is one; bass_snap_g the grid in 16ths, 0 at once: stopped, OFF, finer than a 16th) */
#define BASS_PEND 4u
static bass_command_t bass_pend[BASS_PEND];
static uint8_t bass_pend_n;
static uint32_t bass_snap_g;
static void bass_apply_one(const bass_command_t *c)
{
    if (c->type == BASS_CMD_NOTE_ON) bass_note_on(ch_bass, c->note, c->velocity);
    else if (c->type == BASS_CMD_NOTE_OFF) bass_note_off(ch_bass);
    bass_hand = c->type == BASS_CMD_NOTE_ON;
}
static void bass_pend_fire(void)         /* a grid point: what waits, in order; an off after an on waits for the next */
{
    uint32_t k = 0u, on = 0u;
    while (k < bass_pend_n && !(on && bass_pend[k].type == BASS_CMD_NOTE_OFF)) {
        on = bass_pend[k].type == BASS_CMD_NOTE_ON;
        bass_apply_one(&bass_pend[k++]);
    }
    for (on = 0u; k < bass_pend_n; k++)
        bass_pend[on++] = bass_pend[k];
    bass_pend_n = (uint8_t)on;
}
static void bass_commands_apply(void)   /* (the render) */
{
    uint16_t sq = bass_cfg_seq;
    if (sq != bass_cfg_seen && !(sq & 1u)) {
        static bass_cfg_t c;             /* (a copy, so a write that comes in meanwhile is seen and dropped) */
        BASS_QUEUE_BARRIER();
        c = bass_cfg;
        BASS_QUEUE_BARRIER();
        if (bass_cfg_seq == sq) {
            bass_cfg_seen = sq;
            if (c.engine != bass_engine_now) {
                bass_set_engine(ch_bass, (bass_engine_t)c.engine);
                bass_engine_now = c.engine;
            }
            bass_set_params(ch_bass, &c.params);
            if (c.has_mod)
                bass_set_mod(ch_bass, &c.mod);
            bass_lfo_beats = c.has_mod && c.mod.lfo_depth > 0.0005f ? c.lfo_beats : 0.0f;
        }
    }
    while (bass_command_read != bass_command_write) {
        bass_command_t cmd;
        BASS_QUEUE_BARRIER(); cmd = bass_commands[bass_command_read];
        bass_command_read = (uint8_t)((bass_command_read + 1u) & (BASS_COMMAND_CAP - 1u));
        if ((cmd.type == BASS_CMD_NOTE_ON || cmd.type == BASS_CMD_NOTE_OFF) && cmd.snap && bass_snap_g) {
            if (bass_pend_n >= BASS_PEND) {      /* (full: the oldest goes now) */
                bass_apply_one(&bass_pend[0]);
                bass_pend[0] = bass_pend[1], bass_pend[1] = bass_pend[2], bass_pend[2] = bass_pend[3];
                bass_pend_n--;
            }
            bass_pend[bass_pend_n++] = cmd;
            continue;
        }
        if (cmd.type == BASS_CMD_NOTE_ON) bass_note_on(ch_bass, cmd.note, cmd.velocity);
        else if (cmd.type == BASS_CMD_NOTE_OFF) bass_note_off(ch_bass);
        if (cmd.type == BASS_CMD_NOTE_ON || cmd.type == BASS_CMD_NOTE_OFF)
            bass_hand = cmd.type == BASS_CMD_NOTE_ON;   /* (EDIT's keys: the split's bass waits while one is held) */
    }
}
#include "choppah/engine/brk_split.h"
#if defined(__has_include)
#if __has_include("bank_data.h")
#include "bank_data.h"
#define CH_HAVE_BANK 1
#endif
#endif
#ifndef CH_HAVE_BANK
#define CH_HAVE_BANK 0
#endif

/* the theme (PRD_PACKS PT-001, PT-002): a pack break's screen in its pack's colours (THEM), any other break's in the
 * factory's amber. fm1-base keeps its five steps in RAM (gfx.c pal[]); the ground and the slice blocks are CHOPPAH's */
static uint16_t th_bg, th_block = RGB(24, 24, 30), th_block_hi = RGB(255, 184, 70);
static uint16_t th_warn = RGB(255, 104, 72);   /* the theme's warn (CHOPPAH's red-orange): MB COMP's LOW band too */
static uint8_t th_dirty, th_pack;        /* th_dirty: the whole screen again */
static uint8_t th_prev[16], th_prev_on; /* a theme the builder previews (SysEx THEME, PT-004): RAM only, over the pack's */
#undef C_BLACK
#define C_BLACK th_bg

/* ------------------------------------------------------------------ settings --- */
#define NPFX 11u                         /* the ARP page's black keys: an effect slot each (PRD B-55) */
#define SET_MAGIC 0x37504843u            /* "CHP7" (the soundboard gone, the drums and patterns in): another magic
                                          * loads defaults */
#define BRK_BANK_SCHEMA 1u               /* built-in bank indices after THE WORM left the firmware */
typedef struct {                         /* a DUB snapshot as kept: brk_dub_params_t, its twelve floats in 255ths */
    uint8_t division, filter_mode, freeze, safe;
    uint8_t v[12];
} dub_q_t;
/* From CHP7 on the settings only grow at the end: a shorter save (an older firmware's) loads into the front and the
 * fields after it keep their defaults (SET_SIZE_MIN: CHP7's size; an append keeps it). A change that isn't an append
 * needs a new magic (and loses the saves). */
typedef struct {
    uint32_t magic;
    uint16_t tempo_x10;                  /* 400..3000 */
    int8_t pitch;                        /* semitones */
    uint8_t swing;                       /* 50..75 % */
    brk_gen_t gen;
    brk_fx_t fx;
    uint8_t brk;                         /* the break: 0 the synthesised one, 1.. the bank's slots */
    uint8_t clk_in;                      /* MIDI clock in: 0 off, 1 follow (the tempo, start / stop) */
    uint8_t clk_out;                     /* MIDI clock out: 0 off, 1 on (24 a beat while playing, start / stop) */
    uint8_t ble_off;                     /* Bluetooth MIDI: 0 on (the default), 1 off */
    uint8_t midi_to;                     /* where MIDI goes: 0 USB and Bluetooth, 1 USB, 2 Bluetooth */
    uint8_t pitch_keep;                  /* pitch: 1 KEEP LENGTH (granular; the default), 2 SPEED (repitch), 3 RESAMPLE (tempo keeps pitch) */
    uint8_t grain_ms;                    /* its grains, 10..80 ms */
    uint8_t gate;                        /* how much of each slice sounds: 5..95 %, 100 off (0 too: older saves),
                                          * GATE_SHUT 0 %, a silent break (gate_pct) */
    uint8_t snap;                        /* where a key lands while playing: SNAP_SL index + 1 */
    uint8_t brk_level;                   /* the MIXER's BREAK fader, 0..100 % */
    uint8_t drums_chain;                 /* (the drums' route through the FX chain or around it: gone with them, the
                                          * lanes playing the break itself; unused) */
    uint8_t pattern;                     /* the pattern playing, 0..NPAT-1 (patterns: their own store object) */
    uint8_t bta_on;                      /* (Bluetooth audio out's on byte, PRD A-72: gone 21 Nov 2026, kept so older
                                          * saves keep their size; unused) */
    uint8_t bta_rsv;                     /* (the SBC coding's byte: it was a knob once, but the knob is gone; the byte
                                          * stays, so older saves keep their size) */
    uint8_t click;                       /* the metronome's click (TAP K4): its level, 0 (off) .. 100 %, on each beat
                                          * while playing (was a spare byte: older saves have it off) */
    uint8_t rsv;
    brk_padset_t pads;                   /* the pads' own settings (K1-K4 while a pad is held) */
    brk_keyset_t keys[BRK_KEYS];         /* each white key's loop: length, pitch, start, mode (K1-K4 while held) */
    brk_slicefx_t slx[BRK_KEYS];         /* each slice's own effect and level (a key held, FX: its other layer) */
    uint8_t rsv_kick[136];               /* (the synthesised kick's settings, PRD K-*: gone with MATHCORE M0, 22 Nov
                                          * 2026; their bytes kept, older saves still load, never read) */
    uint8_t rsv_perc[52];                /* (the synthesised snare's and hat's, PRD K-10: the same) */
    uint8_t rsv2[8];                     /* (v0.52's fills, gone; their bytes kept: older saves still load) */
    uint8_t rsv3[20];                    /* (3 Nov 2026's overlay effects, PRD B-52, gone 8 Nov 2026: their bytes kept) */
    /* (appended 4 Nov 2026: MB COMP's detail per FX slot, PRD A-49a; it moves with its slot) */
    brk_mbc_t mbc[BRK_FX_SAVED];
    /* (appended 4 Nov 2026: every slot's extras, its MORE and MOD pages, PRD A-49b; they move with their slot) */
    brk_fxx_t fxx[BRK_FX_SAVED];
    /* (appended 8 Nov 2026: the ARP page's black keys, each an effect slot, PRD B-55) */
    brk_fxslot_t pfx[NPFX];
    brk_fxx_t pfxx[NPFX];
    /* (appended 13 Nov 2026: GLOBAL's CHANNEL part, PRD A-72..A-74, A-77; 0 = OMNI, nothing out: older saves too) */
    uint8_t midi_ch;                     /* the channel notes, CC and program changes come in on (and go out on):
                                          * 0 any (out: 1), 1..16 that one */
    uint8_t midi_out;                    /* MO_*: what goes out besides the clock */
    uint8_t midi_in_off;                 /* MO_*: what is ignored coming in (29 Dec 2026, M-009; was reserved: 0, all of
                                          * it in, in older saves) */
    uint8_t bass_ch;                     /* the bass's own channel in (1 Jan 2027, M-011; was reserved: 0 in older saves):
                                          * 0 OFF, 1..16: its notes play the bass, not the slices */
    /* (appended 21 Nov 2026: the split, PRD S-030, GLOBAL's SPLIT part; 0 = off, older saves too) */
    uint8_t split;                       /* 1: the break is two: bar 1 of break A (brk), bar 2 of break B */
    uint8_t split_b;                     /* break B: its number + 1 (0: the break after A) */
    uint8_t split_bars;                  /* bit 0: A's second bar, bit 1: B's second bar (0: their first) */
    uint8_t rsv5;
    /* (appended 22 Nov 2026) */
    uint8_t lane_level;                  /* the MIXER's OVERLAY fader, 0..100 % (24 Nov 2026, PRD_PACKS PO-003; the LANES
                                          * fader of the first MATHCORE build before: its byte, its default 100) */
    uint8_t ov_route;                    /* the overlay through the FX chain (0) or around it (1) (PO-005) */
    uint8_t rsv_mc[2];
    uint8_t rsv_mc2[4];                  /* (MATHCORE's macros until 6 Dec 2026; reserved) */
    /* (appended 26 Nov 2026: the layer, docs/PRD_LAYER.md; older saves get the defaults) */
    uint8_t ly_lv;                       /* GLOBAL's LAYER: loop voices, 1..2 (LY-053: 1, the fallback) */
    uint8_t ly_sv;                       /* shot voices, 1..4 (3) */
    uint8_t shot_level;                  /* the MIXER's SEL + K2: the shots' level, 0..100 % */
    uint8_t ly_hold;                     /* a loop key held this long (x 10 ms) plays while held; shorter: a tap */
    /* (appended 30 Nov 2026: the split's MODE and break B's own settings, PRD S-035..S-040; older saves: BAR, B
     * fitted as before, at 0 st and 0 dB) */
    uint8_t split_mode;                  /* SPM_*: how A and B share the loop, with the split on (0 BAR: as 1.5) */
    uint8_t split_opt;                   /* the mode's option (SEL + K1): BEAT's grid, ROLES' roles, PHRASE's bars,
                                          * ROULETTE's every n bars */
    uint8_t split_tempo;                 /* SPT_*: B fitted to A's bar (0), keeping its pitch, the middle, B leading */
    int8_t split_pitch;                  /* B's pitch, -12..12 semitones */
    int8_t split_gain;                   /* B's level, -12..6 dB; SPG_AUTO: matched to A's */
    uint8_t split_rsv[3];
    uint8_t transition_fill;             /* the one-shot shown on ARP: set to CHOKE, it bridges a break change; 0xFF: none */
    /* (appended 1 Dec 2026 for 2.0's fills, removed 6 Dec 2026: their bytes kept, as they were laid out, so older
     * saves still load) */
    uint32_t rsv_fill_id;
    uint8_t rsv_fills[4];
    /* (appended 1 Dec 2026, 1.10: HALF SPEED's MODE and the GLITCH pad, PRD 8.1a; older saves: HALF, GLITCH at 1/8
     * over a bar, 60 %, pattern 1) */
    uint8_t half_mode;                    /* HALF SPEED: 0 HALF, 1 DOUBLE (the pads' dbl_ settings) */
    uint8_t glt_grid;                     /* GLITCH's parts: 0 1/16, 1 1/8, 2 1/4 */
    uint8_t glt_bars;                     /* legacy GLITCH length, retained for saved settings; now fixed at one bar */
    uint8_t glt_amount;                   /* the parts treated, 0..100 % */
    uint8_t glt_var;                      /* the pattern, 1..99 */
    int8_t half_pitch;                    /* HALF SPEED's HALF-mode pitch, -12..+12 semitones (was reserved) */
    uint8_t glt_rsv[2];                    /* the remaining reserved GLITCH bytes */
    /* (appended 2 Dec 2026: the chain's slots 5 and 6, PRD A-49i, each with its MB COMP detail and its extras; older
     * saves: both empty) */
    brk_fxslot_t fx_ext[BRK_FX_SLOTS - BRK_FX_SAVED];
    brk_mbc_t mbc_ext[BRK_FX_SLOTS - BRK_FX_SAVED];
    brk_fxx_t fxx_ext[BRK_FX_SLOTS - BRK_FX_SAVED];
    /* (appended 2 Dec 2026: RANDOM's MODE, PRD 8.1a; older saves: SHUFFLE, DRIFT +-2, TWIST 50 %) */
    uint8_t rnd_mode;                    /* RND_*: SHUFFLE, DRIFT, TWIST */
    uint8_t rnd_range;                   /* DRIFT's RANGE: +-1 .. +-BRK_RND_RANGE slices */
    uint8_t rnd_twist;                   /* TWIST's chance a rolled step is twisted, 0..100 % */
    uint8_t rnd_rsv;
    /* (appended 2 Dec 2026: ROUTE, PRD 8.5, LFO's second part; older saves: everything in at slot 1, LOOPS and SHOTS
     * at WET 100 % or 0 % as GROOVE's OVL ROUTE had them, no sends, the DJ filter on BREAK) */
    uint8_t rt_at[BRK_SRC];              /* each source's slot, 0..5: BREAK, (FILLS: unused), LOOPS, SHOTS */
    uint8_t rt_wet[BRK_SRC];             /* its share through the chain, 0..100 % (0: AROUND) */
    uint8_t rt_send[BRK_SRC];            /* its throw into the chain's DELAY and REVERB, 0..100 % */
    uint8_t rt_dj;                       /* bit s: source s through the DJ filter */
    uint8_t rsv_fill_level;              /* (the MIXER's FILLS fader until 6 Dec 2026: the fills are gone) */
    uint8_t pads_level;                  /* MASTER's PADS: the black keys' effects, 0..100 % */
    int8_t out_db;                       /* MASTER's OUT: a trim into the limiter, -12 .. +6 dB */
    /* (appended 7 Dec 2026: SEQ's REC item, docs/PRD_TAKE_EDITOR.md 5.1; older saves: what was recorded before, the
     * panel and MIDI, a new take, every lane, no count-in) */
    uint8_t rec_src;                     /* RS_*: what is recorded: BOTH, the PANEL, MIDI (the rest still plays) */
    uint8_t rec_mode;                    /* RM_*: NEW (a take), MERGE (overdub adds), REPLACE (overdub replaces) */
    uint8_t rec_lanes;                   /* RL_ALL, RL_FOCUS (SEQ's track), or one legacy lane; AUTO combines LAYER + MOVES */
    uint8_t rec_count;                   /* the count-in: 0 none, 1 or 2 bars of clicks */
    /* (appended 7 Dec 2026 for GLOBAL's LINK, gone 29 Dec 2026: kept for older saves, never read) */
    uint8_t link_auto;                   /* reconnect to link_name at power-on and when the link is lost */
    char link_name[15];                  /* the device last linked to, as it advertises (cut to 14) */
    /* (appended 7 Dec 2026: CLOCK IN x2, PRD M-008; older saves: the clock as it comes) */
    uint8_t clk_x2;                      /* an outside clock followed twice as fast */
    /* (appended for DUB v1: one complete parameter snapshot and factory preset ID per FX slot, plus the pad) */
    uint8_t dub_schema;                  /* 1: dub_preset and dub_snap below are valid */
    uint8_t dub_preset[BRK_DUB_PARAM_INSTANCES];
    dub_q_t dub_snap[BRK_DUB_PARAM_INSTANCES];
    /* (appended 12 Dec 2026: GLITCH's CHROMATIC mode; older saves default to GLITCH / C / chromatic / octave 0) */
    uint8_t glt_mode;                     /* 0 GLITCH, 1 CHROMATIC */
    uint8_t glt_root;                     /* CHROMATIC: root pitch class, C = 0 .. B = 11 */
    uint8_t glt_scale;                    /* CHROMATIC: GLT_SCALE_* */
    int8_t glt_octave;                    /* CHROMATIC: -1 .. +1 octaves */
    uint8_t pitch_range;                  /* GLOBAL > SYSTEM: 0..3 selects +/-12, 24, 36 or 48 semitones */
    uint8_t stretch_rsv[3];                /* consume the old struct's tail padding: keep the new field truly append-only */
    float stretch_ratio;                   /* appended: HALF SPEED > STRETCH, pitch-preserving 2.0x..32.0x */
    /* (appended 15 Dec 2026: SEL + PLAY, PRD R-10; older saves: SONG, as it always was) */
    uint8_t play_mode;                    /* PM_*: SONG follows the patterns and the session, PLAY the break and your hands alone */
    uint8_t play_rsv[3];                  /* byte 0: GLOBAL > SYSTEM's persistent DEBUG MODE preference */
    /* (appended 15 Dec 2026: STRETCH's TIME; older saves: OFF, at its RATE at once, as it was) */
    uint8_t stretch_time;                 /* STRETCH_TIME's index: OFF, 1/16 .. 4 BARS */
    uint8_t stretch_time_rsv[3];          /* R, L, 1 marks the expanded settings layout */
    /* (appended 19 Dec 2026: EDIT's bass, docs/PRD_BASS.md v2; older saves: each engine's v1 sound, the bass around
     * the chain at 80 %, no duck) */
    uint8_t bass_engine;                  /* BASS_ENGINE_*: SUB, 808, REESE, ACID, FM, FOLD */
    uint8_t bass_oct;                     /* the white keys' octave: 0..3, C1..C4 */
    uint8_t bass_scale;                   /* BSC_*: MINOR, PHRYGIAN, DORIAN, CHROMATIC */
    uint8_t bass_glide;                   /* 0..100 %: 0 OFF, else legato with glide */
    uint8_t bass_level;                   /* the MIXER's BASS fader (ROUTE's source 1), 0..100 % */
    uint8_t bass_duck;                    /* the duck on the break's kick slices, 0..100 % */
    uint8_t bass_sec;                     /* EDIT's open section (BSEC_*) */
    uint8_t bass_rsv;
    struct {                              /* each engine's own sound, kept as it was left (bytes 0..100, or indexes) */
        uint8_t tone[4];                  /* TONE's three (by engine, PRD_BASS 2.1) and DRIVE */
        uint8_t env[4];                   /* ATTACK, DECAY, SUSTAIN, RELEASE */
        uint8_t rate, depth, target, shape;   /* MOD: RATE (BASS_RATES' index), DEPTH, TARGET, SHAPE */
    } bass_p[BASS_ENGINE_COUNT];
    /* (appended 20 Dec 2026: the bass in HOME's SPLIT, docs/PRD_BASS.md 10; older saves: OFF, the bass as it was) */
    uint8_t sbass_follow;                 /* SBF_*: OFF, B, A: the break whose slices the bass plays under */
    uint8_t sbass_plays;                  /* SBP_*: KICKS, HITS, HOLD, LINE */
    uint8_t sbass_note;                   /* the root, 0..11 semitones from C on EDIT's OCTAVE */
    uint8_t sbass_under;                  /* SBU_*: what that break does while the bass plays: FULL, DUCK, OUT */
    /* (appended 20 Dec 2026: SEQ's SESSION knobs kept, the session walks ORDER from power-on; older saves: BAR, ORDER,
     * PATTERN, no chain) */
    uint8_t seq_launch;                   /* ED_LAUNCH_*: NOW, BEAT, BAR */
    uint8_t seq_route;                    /* ED_ROUTE_*: ORDER, LINKS, CHAIN */
    uint8_t seq_hold;                     /* ED_LOOP_*: what a held pattern key loops at 128 bars (K3 HOLD) */
    uint8_t seq_chain_len;                /* CHAIN: how many of seq_chain, in tap order */
    uint8_t seq_chain[16];                /* (NPAT) */
    /* (appended 22 Dec 2026: STRETCH's RELEASE; older saves: OFF, off at once as it was) */
    uint8_t stretch_release;              /* STRETCH_TIME's index: OFF, 1/16 .. 4 BARS */
    uint8_t split_look;                   /* SV_*: the split's view, once INTERCHANGE is unlocked (S-044; appended 23 Dec
                                           * 2026, older saves: 0, INTERCHANGE) */
    uint8_t stretch_release_rsv[2];
    uint8_t usb_audio_fixed;              /* pre-MASTER USB capture (#278); older saves follow MASTER */
    uint8_t usb_audio_rsv[3];
    /* (appended 24 Dec 2026: the FX buses, PRD 8.5a; older saves: made from rt_at, buses_from_at. The settings
     * are one layout) */
    brk_fx_buses_t fxb;                   /* each source's and slot's bus, where each bus and each slot's own sound goes */
    /* (appended 29 Dec 2026: S950, HALF SPEED's fourth MODE; older saves: these defaults, the MODE they had.) */
    uint16_t cyc_ratio;                   /* RATIO, 25..2000 % */
    uint16_t cyc_len;                     /* D-TIME, 20..2000 samples at 44.1 kHz */
    uint8_t cyc_auto;                     /* AUTO-D: D-TIME from the break */
    uint8_t cyc_poly;                     /* TYPE: 0 MONO (a hard splice), 1 POLY (a wide one) */
    uint8_t cyc_rsv[2];
    /* (appended 1 Jan 2027: CHOKE's shots, PRD PD-003a; older saves: no repeat, another shot each hit) */
    uint8_t cho_rep;                      /* CHO_REP's index: OFF, 1/4, 1/8, 1/16: held, it hits again */
    uint8_t cho_same;                     /* 1: a press's repeats all play the shot it drew */
    int8_t cho_shift;                     /* its repeats early (-) or late, -50..50 % of a 16th */
    uint8_t cho_rsv;
    /* (appended 2 Jan 2027: GLOBAL > MAP, PRD M-014, M-015, M-017; older saves: OFF, OFF, nothing learnt) */
    uint8_t ly_ch;                        /* the pack layer's own channel in (and a take's out): 0 OFF, 1..16 */
    uint8_t seq_out;                      /* 1: what a pattern plays goes out as notes */
    uint8_t map_rsv[2];
    struct { uint8_t from, to; } learn[8];   /* a controller's CC and the map's CC it does (CC_NONE: nothing); a 0: free */
    /* (appended 2 Jan 2027: GLOBAL > MIDI IN, PRD M-018, M-019; older saves: the whole range, the learnt knobs wait) */
    struct { uint8_t lo, cut; } learn_r[8];  /* its range, %: FROM, and what TO is short of 100 */
    uint8_t cc_catch;                     /* TAKEOVER: CATCH_* */
    uint8_t mi_rsv[3];
} settings_t;
enum { PM_SONG, PM_PLAY };
enum { CATCH_LEARNT, CATCH_ALL, CATCH_OFF, CATCH_N };   /* whose knobs wait until they reach the value */
enum { SV_ROADS, SV_TORN, SV_CLASSIC, SV_N };   /* INTERCHANGE, SPLIT, CLASSIC */
enum { SBF_OFF, SBF_B, SBF_A, SBF_N };     /* the split's bass (PRD_BASS 10): the break it follows */
enum { SBP_KICKS, SBP_HITS, SBP_HOLD, SBP_LINE, SBP_N };   /* what it plays there */
enum { SBU_FULL, SBU_DUCK, SBU_OUT, SBU_N };   /* that break under it */
#define SET_SIZE_MIN 524u                 /* the legacy CHP7 minimum; store_load migrates the expanded pad layout */
_Static_assert(offsetof(settings_t, rsv2) == 560u && offsetof(settings_t, mbc) == 588u,
               "the drums' bytes keep their room: older saves load into the same places");
_Static_assert(sizeof(settings_t) <= 3840u, "a store object holds 3840 bytes");
static settings_t set;
#define GATE_SHUT 101u                   /* the GATE knob at 0 %: 0 itself is "off" in saves from before the knob */
static int32_t gate_pct(void)            /* the gate as it sounds: 0 (a silent break) .. 100 (off) */
{
    return set.gate == GATE_SHUT ? 0 : !set.gate || set.gate > 100u ? 100 : (int32_t)set.gate;
}
/* chain slot k (0..BRK_FX_SLOTS-1) in the settings, its MB COMP detail and its extras: the first four where they
 * always were, 5 and 6 at the settings' end (A-49i) */
static brk_fxslot_t *chs(uint32_t k)
{
    k %= BRK_FX_SLOTS;
    return k < BRK_FX_SAVED ? &set.fx.slot[k] : &set.fx_ext[k - BRK_FX_SAVED];
}
static brk_mbc_t *chm(uint32_t k)
{
    k %= BRK_FX_SLOTS;
    return k < BRK_FX_SAVED ? &set.mbc[k] : &set.mbc_ext[k - BRK_FX_SAVED];
}
static brk_fxx_t *chx(uint32_t k)
{
    k %= BRK_FX_SLOTS;
    return k < BRK_FX_SAVED ? &set.fxx[k] : &set.fxx_ext[k - BRK_FX_SAVED];
}
static float dub_f(float v, float lo, float hi) { return v >= lo && v <= hi ? v : v > hi ? hi : lo; }   /* (NaN: lo) */
/* 1.11's feedback was once a left / right pair (its right side unscaled), the DUB's is every echo: a 1.11 value f is
 * the DUB's root of f (on its 1/255 grid), the DUB's fb 1.11's fb^2; a DELAY slot's p[1] also 95 % at the top */
static float dub_root(float f)
{
    float t = dub_f(f, 0.0f, 1.0f) * 65025.0f;
    uint32_t v = 0u;
    while (v < 255u && (float)(v * v + v) < t)
        v++;
    return (float)v * (1.0f / 255.0f);
}
static float dub_slot_fb(float fb) { return dub_f(fb * fb / 0.95f, 0.0f, 1.0f); }
static uint8_t dub_note_div(uint32_t division) { return (uint8_t)(division < BRK_DLY_DIVS ? division : 0u); }
static uint8_t dub_pad_div(uint32_t division)
{
    division = dub_note_div(division);
    return (uint8_t)(division <= 1u ? 0u : division >= 4u ? 3u : division - 1u);
}
static void dub_quant(const brk_dub_params_t *p, dub_q_t *q)
{
    const float *f = &p->feedback;
    uint32_t i;
    q->division = (uint8_t)(p->division < BRK_DUB_DIV_CHOICES ? p->division : 0u);
    q->filter_mode = (uint8_t)(p->filter_mode <= 2u ? p->filter_mode : 0u);
    q->freeze = (uint8_t)(p->freeze ? 1u : 0u);
    q->safe = (uint8_t)(p->safe ? 1u : 0u);
    for (i = 0; i < 12u; i++)            /* (feedback first: 98 % at most) */
        q->v[i] = (uint8_t)(dub_f(f[i], 0.0f, i ? 1.0f : 0.98f) * 255.0f + 0.5f);
}
static void dub_unq(const dub_q_t *q, brk_dub_params_t *p)
{
    float *f = &p->feedback;
    uint32_t i;
    p->division = q->division;
    p->filter_mode = q->filter_mode;
    p->freeze = q->freeze;
    p->safe = q->safe;
    for (i = 0; i < 12u; i++)
        f[i] = (float)q->v[i] * (1.0f / 255.0f);
}
static void dub_get(uint32_t slot, brk_dub_params_t *p) { dub_unq(&set.dub_snap[slot % BRK_DUB_PARAM_INSTANCES], p); }
static const brk_dub_params_t *dub_at(uint32_t slot, brk_dub_params_t *buf)   /* slot's snapshot, in buf */
{
    dub_get(slot, buf);
    return buf;
}
static void dub_mirror_legacy(uint32_t slot)   /* its CORE into the legacy fields older packs and takes know */
{
    brk_dub_params_t p;
    dub_get(slot, &p);
    if (slot < BRK_FX_SLOTS) {
        brk_fxslot_t *s = chs(slot);
        if (s->type != FXT_DELAY)
            return;
        s->p[0] = (float)dub_note_div(p.division) / (float)(BRK_DLY_DIVS - 1u);
        s->p[1] = dub_slot_fb(p.feedback);
        s->p[2] = p.tone;
        s->mix = p.mix;
    } else {
        set.fx.dub_div = dub_pad_div(p.division);
        set.fx.dub_fb = p.feedback * p.feedback;
        set.fx.dub_tone = p.tone;
        set.fx.dub_mix = p.mix;
    }
}
static void dub_put(uint32_t slot, const brk_dub_params_t *p)
{
    slot %= BRK_DUB_PARAM_INSTANCES;
    dub_quant(p, &set.dub_snap[slot]);
    dub_mirror_legacy(slot);
}
static void dub_slot_from_legacy(uint32_t slot)
{
    brk_dub_params_t p;
    brk_fx_dub_preset(0u, &p);
    if (slot >= BRK_FX_SLOTS || chs(slot)->type == FXT_DELAY) {   /* 1.11's delay: no colour it didn't have */
        p.drive = 0.0f;
        p.width = 1.0f;
        p.input = p.output = 0.5f;
        p.mod_rate = p.mod_depth = 0.0f;
        p.feedback_pan = 0.5f;
        p.filter_mode = 0u;
        p.duck = 0.0f;
    }
    if (slot < BRK_FX_SLOTS) {
        const brk_fxslot_t *s = chs(slot);
        const brk_fxx_t *x = chx(slot);
        if (s->type == FXT_DELAY) {
            p.division = (uint8_t)(dub_f(s->p[0], 0.0f, 1.0f) * (float)(BRK_DLY_DIVS - 1u) + 0.5f);
            p.feedback = dub_root(dub_f(s->p[1], 0.0f, 1.0f) * 0.95f);
            p.tone = s->p[2];
            p.mix = s->mix;
            p.width = x->x[0];
            p.cutoff = dub_f((x->x[1] * 5.644f - 1.0f) / 7.6439f, 0.0f, 1.0f);   /* 20 * 2^(x1 * 5.644) Hz */
            p.filter_mode = x->x[1] > 0.005f ? 2u : 0u; /* old DELAY low cut */
            p.duck = x->x[2];
            p.mod_rate = x->x[FXX_RATE];
            p.mod_depth = x->x[FXX_DEPTH] > 0.5f ? 2.0f * (x->x[FXX_DEPTH] - 0.5f) : 0.0f;
        }
    } else {
        static const uint8_t PAD_DIV[BRK_DUB_DIVS] = {1u, 2u, 3u, 4u};
        p.division = PAD_DIV[set.fx.dub_div < BRK_DUB_DIVS ? set.fx.dub_div : 0u];
        p.feedback = dub_root(set.fx.dub_fb);
        p.tone = set.fx.dub_tone;
        p.mix = set.fx.dub_mix;
    }
    if (p.feedback > 0.95f)              /* (1.11 had no SAFE: its tail as long) */
        p.safe = 0u;
    set.dub_preset[slot] = 0u;          /* preserve old sound; it will show EDITED when it differs from CLASSIC DUB */
    dub_put(slot, &p);
}
static int dub_live_slot(void)           /* the chain's DUB: its first DELAY slot (the one that plays), -1 none */
{
    uint32_t k;
    for (k = 0; k < BRK_FX_SLOTS; k++)
        if (chs(k)->type == FXT_DELAY)
            return (int)k;
    return -1;
}
static void dub_adopt_legacy(uint32_t slot)   /* a legacy CORE value changed (UNDO, MIDI, an older take): it's the DUB's */
{
    static const uint8_t PAD_DIV[BRK_DUB_DIVS] = {1u, 2u, 3u, 4u};
    brk_dub_params_t p, q;
    dub_get(slot, &p);
    q = p;
    if (slot < BRK_FX_SLOTS) {
        const brk_fxslot_t *s = chs(slot);
        if (s->type != FXT_DELAY)
            return;
        if (s->p[0] != (float)dub_note_div(p.division) / (float)(BRK_DLY_DIVS - 1u))
            q.division = (uint8_t)(dub_f(s->p[0], 0.0f, 1.0f) * (float)(BRK_DLY_DIVS - 1u) + 0.5f);
        if (s->p[1] != dub_slot_fb(p.feedback))
            q.feedback = dub_root(dub_f(s->p[1], 0.0f, 1.0f) * 0.95f);
        if (s->p[2] != p.tone)
            q.tone = s->p[2];
        if (s->mix != p.mix)
            q.mix = s->mix;
    } else {
        if (set.fx.dub_div != dub_pad_div(p.division))
            q.division = PAD_DIV[set.fx.dub_div < BRK_DUB_DIVS ? set.fx.dub_div : 0u];
        if (set.fx.dub_fb != p.feedback * p.feedback)
            q.feedback = dub_root(set.fx.dub_fb);
        if (set.fx.dub_tone != p.tone)
            q.tone = set.fx.dub_tone;
        if (set.fx.dub_mix != p.mix)
            q.mix = set.fx.dub_mix;
    }
    if (q.feedback != p.feedback && q.feedback > 0.95f)
        q.safe = 0u;
    if (q.division != p.division || q.feedback != p.feedback || q.tone != p.tone || q.mix != p.mix)
        dub_put(slot, &q);
}
static void dub_defaults(void)
{
    brk_dub_params_t p;
    uint32_t k;
    set.dub_schema = 1u;
    brk_fx_dub_preset(0u, &p);
    for (k = 0; k < BRK_DUB_PARAM_INSTANCES; k++) {
        set.dub_preset[k] = 0u;
        dub_put(k, &p);
    }
}
static void dub_sanitize(int adopt)      /* adopt: legacy CORE values that differ win (settings_apply) */
{
    brk_dub_params_t p;
    uint32_t k;
    set.dub_schema = 1u;
    for (k = 0; k < BRK_DUB_PARAM_INSTANCES; k++) {
        if (adopt)
            dub_adopt_legacy(k);
        if (set.dub_preset[k] >= BRK_DUB_PRESETS)
            set.dub_preset[k] = 0u;
        dub_get(k, &p);
        dub_put(k, &p);
    }
}
static int dub_is_edited(uint32_t slot)
{
    brk_dub_params_t base;
    dub_q_t q;
    const uint8_t *a = (const uint8_t *)&q, *b;
    uint32_t i;
    if (slot >= BRK_DUB_PARAM_INSTANCES)
        return 0;
    brk_fx_dub_preset(set.dub_preset[slot], &base);
    dub_quant(&base, &q);
    b = (const uint8_t *)&set.dub_snap[slot];
    for (i = 0; i < sizeof q; i++)
        if (a[i] != b[i])
            return 1;
    return 0;
}
static void dub_load_preset(uint32_t slot, uint32_t preset)
{
    brk_dub_params_t p;
    if (slot >= BRK_DUB_PARAM_INSTANCES)
        return;
    preset %= BRK_DUB_PRESETS;
    set.dub_preset[slot] = (uint8_t)preset;
    brk_fx_dub_preset(preset, &p);
    dub_put(slot, &p);
}
static uint8_t set_dirty;
static uint8_t foot_dirty;               /* a setting changed: the slicer's foot shows the new value */

static uint32_t glt_word(void)           /* GLITCH's settings as the engine's word (brk_glitch) */
{
    return (uint32_t)(set.glt_grid % BRK_GLT_GRIDS) |
           (uint32_t)(set.glt_amount > 100u ? 100u : set.glt_amount) << 16 |
           (uint32_t)(set.glt_var ? set.glt_var : 1u) << 24 | (set.glt_mode ? BRK_GLT_MODE_CHROMATIC : 0u);
}

static uint32_t rnd_word(void)           /* RANDOM's MODE as the engine's word (brk_random) */
{
    uint32_t r = set.rnd_range;
    return (uint32_t)(set.rnd_mode % BRK_RND_MODES) | (r < 1u ? 1u : r > BRK_RND_RANGE ? BRK_RND_RANGE : r) << 8 |
           (uint32_t)(set.rnd_twist > 100u ? 100u : set.rnd_twist) << 16;
}

/* the bass's starting sounds (PRD_BASS 5): v1's for each engine, with an envelope that holds where a bass wants it */
static void bass_defaults(void)
{
    static const uint8_t TONE[BASS_ENGINE_COUNT][4] = {
        {65u, 0u, 25u, 12u},             /* SUB: SHAPE, OCT SUB, PUNCH; DRIVE */
        {35u, 75u, 20u, 12u},            /* 808: DROP, DROP TIME, CLICK */
        {52u, 42u, 25u, 28u},            /* REESE: CUTOFF, DETUNE, RES */
        {42u, 72u, 68u, 12u},            /* ACID: CUTOFF, RES, ENV */
        {50u, 48u, 0u, 12u},             /* FM: RATIO, INDEX, OCT SUB */
        {62u, 35u, 0u, 20u}};            /* FOLD: FOLD, FOLD MOD, OCT SUB */
    static const uint8_t ENV[BASS_ENGINE_COUNT][4] = {
        {2u, 72u, 70u, 18u}, {0u, 62u, 0u, 30u}, {2u, 48u, 80u, 18u},
        {0u, 35u, 0u, 12u}, {0u, 55u, 30u, 18u}, {1u, 48u, 60u, 18u}};
    uint32_t e, k;
    set.bass_engine = BASS_ENGINE_SUB;
    set.bass_oct = 1u;                   /* C2 */
    set.bass_scale = 0u;                 /* MINOR */
    set.bass_glide = 0u;
    set.bass_level = 80u;
    set.bass_duck = 0u;
    set.bass_sec = 1u;                   /* TONE */
    set.bass_rsv = 0u;
    for (e = 0; e < BASS_ENGINE_COUNT; e++) {
        for (k = 0; k < 4u; k++) {
            set.bass_p[e].tone[k] = TONE[e][k];
            set.bass_p[e].env[k] = ENV[e][k];
        }
        set.bass_p[e].rate = 3u;         /* 1/8 */
        set.bass_p[e].depth = 0u;
        set.bass_p[e].target = 0u;       /* TONE */
        set.bass_p[e].shape = 0u;        /* SINE */
    }
    set.rt_at[1] = 0u;                   /* ROUTE's source 1, the bass: around the chain (as v1 sounded), no send, */
    set.rt_wet[1] = 0u;                  /* no DJ filter */
    set.rt_send[1] = 0u;
    set.rt_dj &= (uint8_t)~2u;
}

/* the buses that sound as ROUTE's IN AT did (rt_at, rt_wet): a source all the way around the chain is on MASTER, no bus */
static void buses_from_at(void)
{
    uint32_t s;
    for (s = 0; s < BRK_SRC; s++)
        if (!set.rt_wet[s])
            set.rt_at[s] = 0u;
    brk_fx_buses_from_route(&set.fxb, set.rt_at);
    for (s = 0; s < BRK_SRC; s++)
        if (!set.rt_wet[s]) {
            set.fxb.src[s] = BRK_BUSES;
            set.rt_wet[s] = 100u;
        }
}
static void settings_defaults(void)
{
    uint32_t k;
    uint8_t *z = (uint8_t *)&set;
    for (k = 0; k < sizeof set; k++)     /* (every field: no leftovers from a save that didn't load) */
        z[k] = 0u;
    set.magic = SET_MAGIC;
    set.rsv = BRK_BANK_SCHEMA;            /* reserved byte: old saves have zero and need break-index migration */
    set.tempo_x10 = APP_DEFAULT_TEMPO_X10;
    set.swing = 50u;
    set.stretch_ratio = 8.0f;              /* legacy STRETCH's former maximum */
    set.stretch_time_rsv[0] = 0x52u;       /* settings layout marker: R L 1 */
    set.stretch_time_rsv[1] = 0x4Cu;
    set.stretch_time_rsv[2] = 0x31u;
    set.gen.anchor = 0.7f;
    set.gen.roll = 0.3f;
    set.gen.fill = 0.5f;
    set.gen.phrase_bars = 4u;
    brk_fx_defaults(&set.fx);
    dub_defaults();
    set.pitch_keep = 1u;
    set.grain_ms = 30u;
    set.gate = 100u;
    set.snap = 5u;                       /* 1 slice */
    set.brk_level = 100u;
    set.drums_chain = 1u;
    set.lane_level = 100u;
    set.ly_lv = 1u;
    set.ly_sv = 3u;
    set.shot_level = 100u;
    set.ly_hold = 25u;
    set.transition_fill = 0xFFu;
    set.half_mode = 0u;
    set.glt_grid = 1u;
    set.glt_bars = 0u;
    set.glt_amount = 60u;
    set.glt_var = 1u;
    set.glt_mode = 0u;
    set.glt_root = 0u;
    set.glt_scale = 0u;
    set.glt_octave = 0;
    set.rnd_mode = RND_SHUFFLE;
    set.rnd_range = 2u;
    set.rnd_twist = 50u;
    for (k = 0; k < BRK_SRC; k++)        /* ROUTE: all in at slot 1, all through (as before ROUTE) */
        set.rt_wet[k] = 100u;
    set.rt_dj = 1u;                      /* (the DJ filter on the break; source 1, the bass's since PRD_BASS v2: off) */
    bass_defaults();
    buses_from_at();
    set.cyc_ratio = 400u;
    set.cyc_len = 500u;
    set.sbass_follow = SBF_OFF;          /* (the split's bass: off; turned on, under B's kicks with B ducked) */
    set.sbass_plays = SBP_KICKS;
    set.sbass_note = 0u;
    set.seq_launch = 2u;                 /* (ED_LAUNCH_BAR, ui/edit.c) */
    set.seq_hold = 3u;                   /* (ED_LOOP_PATTERN) */
    set.sbass_under = SBU_DUCK;
    set.pads_level = 100u;
    brk_padset_defaults(&set.pads);
    for (k = 0; k < BRK_KEYS; k++) {
        brk_keyset_defaults(&set.keys[k]);
        brk_slicefx_defaults(&set.slx[k]);
    }
    for (k = BRK_FX_SAVED; k < BRK_FX_SLOTS; k++)   /* 5 and 6: empty */
        brk_fx_slot_defaults(chs(k), FXT_EMPTY);
    for (k = 0; k < BRK_FX_SLOTS; k++) {
        brk_mbc_defaults(chm(k));
        brk_fxx_defaults(chx(k), chs(k)->type);
    }
    {   /* the ARP page's keys: three filters (low, band, high), crunch, drive, ring mod, flanger, a gate, EQ,
         * a delay and a reverb throw */
        static const uint8_t T[NPFX] = {FXT_FILTER, FXT_FILTER, FXT_FILTER, FXT_CRUNCH, FXT_DRIVE, FXT_RING,
                                        FXT_FLANGER, FXT_TREMOLO, FXT_EQ, FXT_DELAY, FXT_REVERB};
        static const float P[NPFX][4] = {{0.40f, 0.55f, 0.0f, 1.0f}, {0.62f, 0.40f, 1.0f, 1.0f},
                                         {0.60f, 0.70f, 0.5f, 1.0f}, {0.75f, 0.60f, 0.3f, 1.0f},
                                         {0.60f, 0.50f, 0.6f, 1.0f}, {0.45f, 0.30f, 0.0f, 1.0f},
                                         {0.45f, 0.80f, 0.85f, 1.0f}, {0.60f, 1.00f, 0.0f, 1.0f},
                                         {0.5f, 0.5f, 0.5f, 1.0f}, {2.0f / 7.0f, 0.60f, 0.5f, 0.8f},
                                         {0.75f, 0.40f, 0.25f, 0.6f}};
        for (k = 0; k < NPFX; k++) {
            brk_fx_slot_defaults(&set.pfx[k], T[k]);
            set.pfx[k].on = 1u;
            set.pfx[k].p[0] = P[k][0];
            set.pfx[k].p[1] = P[k][1];
            set.pfx[k].p[2] = P[k][2];
            set.pfx[k].mix = P[k][3];
            brk_fxx_defaults(&set.pfxx[k], T[k]);
        }
    }
}

static int pitch_keeps(void) { return set.pitch_keep != 2u; }   /* granular (KEEP LENGTH or RESAMPLE), not SPEED */
static int pitch_resamples(void) { return set.pitch_keep == 3u; }   /* RESAMPLE: the tempo keeps the break's pitch */
static int pitch_mode(void) { return set.pitch_keep == 2u ? 0 : pitch_resamples() ? 2 : 1; }
static const char *pitch_mode_short(void) { return set.pitch_keep == 2u ? "SPEED" : pitch_resamples() ? "RESAMPLE" : "KEEP LEN"; }
static const char *pitch_mode_name(void) { return set.pitch_keep == 2u ? "SPEED" : pitch_resamples() ? "RESAMPLE" : "KEEP LENGTH"; }

/* the snap: where a white key pressed while playing lands, in slices (GLOBAL, second half, K3) */
#define SNAPS 7u
static const float SNAP_SL[SNAPS] = {0.0f, 0.125f, 0.25f, 0.5f, 1.0f, 2.0f, 4.0f};
static const char *const SNAP_NAME[SNAPS] = {"OFF", "1/8 SLICE", "1/4 SLICE", "1/2 SLICE", "1 SLICE", "2 SLICES",
                                             "4 SLICES"};
static const char *const SNAP_SHORT[SNAPS] = {"OFF", "1/8 SL", "1/4 SL", "1/2 SL", "1 SL", "2 SL", "4 SL"};
#define STRETCH_TIMES 8u                 /* STRETCH's TIME, from the press to its RATE, and its RELEASE, back again: in 16ths */
static const uint8_t STRETCH_TIME[STRETCH_TIMES] = {0u, 1u, 2u, 4u, 8u, 16u, 32u, 64u};
static const char *const STRETCH_TIME_NAME[STRETCH_TIMES] = {"OFF", "1/16", "1/8", "1/4", "1/2", "1 BAR", "2 BARS", "4 BARS"};
static uint32_t snap_index(void) { return set.snap && set.snap <= SNAPS ? set.snap - 1u : 4u; }

static int8_t slot_pitch;                /* the break playing's own pitch and swing (its pack's), on top of the global ones */
static uint8_t slot_swing;
/* S950's D-TIME as it sounds: the one set, or with AUTO-D the break's own (heard once a break, a few ms of the main loop;
 * it follows the tempo by itself) */
static uint32_t cyc_heard;               /* the break AUTO-D heard (its slot + 1; 0 none), */
static float cyc_d, cyc_t;               /* what it found, at which tempo */
static uint32_t cyc_time(void)
{
    return set.cyc_auto && cyc_heard ? (uint32_t)brk_clampf(cyc_d * cyc_t / brk_get_tempo_ctx(ch_engine), 20.0f, 2000.0f) : set.cyc_len;
}
static void cyc_send(void)
{
    brk_cyclic_ctx(ch_engine, (float)set.cyc_ratio * 0.01f, cyc_time(), set.cyc_poly ? 60u : 12u);
}
static void cyc_poll(void)               /* every pass: AUTO-D on, and another break sounds */
{
    static const brk_break_t *was;
    static uint32_t len, rate, sent;
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    if (!set.cyc_auto || set.half_mode != 3u || !b)
        return;
    if (!cyc_heard || b != was || b->len != len || b->bpm_x100 != rate || cyc_heard != 1u + set.brk) {
        was = b, len = b->len, rate = b->bpm_x100;
        cyc_t = brk_get_tempo_ctx(ch_engine);
        cyc_d = (float)brk_cyclic_auto_ctx(ch_engine);
        cyc_heard = 1u + set.brk;
        foot_dirty = 1u;
    }
    if (sent != cyc_time()) {
        sent = cyc_time();
        cyc_send();
    }
}
static float bend_st;                    /* the pitch wheel on the break, semitones (M-016): no setting, never recorded */
static void pitch_push(void) { brk_pitch_ctx(ch_engine, (float)(set.pitch + slot_pitch) + bend_st); }
static void settings_apply(void)
{
    plat_usb_audio_full(set.usb_audio_fixed == 1u);
    dub_sanitize(1);                   /* the DUB snapshots, with what changed in their legacy CORE fields */
    set.glt_mode = set.glt_mode ? 1u : 0u;
    set.glt_root %= 12u;
    set.glt_scale %= 7u;                /* kept in step with ui/pads.c's GLT_SCALE_NAME */
    set.glt_octave = (int8_t)clamp((int32_t)set.glt_octave, -1, 1);
    brk_tempo_ctx(ch_engine, (float)set.tempo_x10 * 0.1f);
    pitch_push();
    brk_swing_ctx(ch_engine, (float)(slot_swing ? slot_swing : set.swing) * 0.01f);
    brk_gen_ctx(ch_engine, &set.gen);
    brk_fx_set_ctx(ch_fx, &set.fx);
    {
        uint32_t k;
        for (k = 0; k < BRK_FX_SLOTS; k++) {
            if (k >= BRK_FX_SAVED)
                brk_fx_set_ext_ctx(ch_fx, k, chs(k));
            brk_fx_set_mbc_ctx(ch_fx, k, chm(k));
            brk_fx_set_fxx_ctx(ch_fx, k, chx(k));
        }
        if (dub_live_slot() >= 0) {
            brk_dub_params_t p;
            dub_get((uint32_t)dub_live_slot(), &p);
            brk_fx_set_dub_ctx(ch_fx, BRK_DUB_CHAIN, &p);
        }
    }
    {
        brk_dub_params_t p;
        dub_get(BRK_FX_SLOTS, &p);
        brk_fx_set_dub_ctx(ch_fx, BRK_DUB_PAD, &p);
    }
    brk_fx_tempo_ctx(ch_fx, (float)set.tempo_x10 * 0.1f);
    brk_padset_ctx(ch_engine, &set.pads);
    brk_half_mode_ctx(ch_engine, set.half_mode);
    if (!(set.stretch_ratio >= 2.0f && set.stretch_ratio <= 32.0f))
        set.stretch_ratio = 8.0f;
    brk_stretch_ctx(ch_engine, set.stretch_ratio);   /* (heard only while HALF SPEED is held in STRETCH: the engine's doing) */
    if (set.stretch_time >= STRETCH_TIMES)
        set.stretch_time = 0u;
    brk_stretch_time_ctx(ch_engine, (float)STRETCH_TIME[set.stretch_time]);
    if (set.stretch_release >= STRETCH_TIMES)
        set.stretch_release = 0u;
    if (set.split_look >= SV_N)
        set.split_look = SV_ROADS;
    brk_stretch_release_ctx(ch_engine, (float)STRETCH_TIME[set.stretch_release]);
    if (set.cyc_ratio < 25u || set.cyc_ratio > 2000u)
        set.cyc_ratio = 400u;
    if (set.cyc_len < 20u || set.cyc_len > 2000u)
        set.cyc_len = 500u;
    cyc_send();
    if (set.half_pitch < -12 || set.half_pitch > 12)
        set.half_pitch = 0;
    brk_half_pitch_ctx(ch_engine, set.half_pitch);
    brk_glitch_ctx(ch_engine, glt_word());
    brk_random_ctx(ch_engine, rnd_word());
    brk_pitch_mode_ctx(ch_engine, pitch_mode(), (float)(set.grain_ms ? set.grain_ms : 30u));
    brk_gate_ctx(ch_engine, (float)gate_pct() * 0.01f);
    brk_snap_ctx(ch_engine, SNAP_SL[snap_index()]);
    {
        uint32_t k;
        for (k = 0; k < BRK_KEYS; k++) {
            brk_keyset_ctx(ch_engine, k, &set.keys[k]);
            brk_slicefx_ctx(ch_engine, k, &set.slx[k]);
        }
    }
}

static void changed(void)
{
    set_dirty = 1u;
    foot_dirty = 1u;
    settings_apply();
}

/* ------------------------------------------------------------------ patterns --- */
/* the patterns (PRD B-20..B-22, rewritten 2 Dec 2026 as the recorder: docs/PRD.md 8.4): 16 patterns, each a recording
 * of what was played over it (every slice key down and up, the pads, the layer, the knobs: ui/
 * rec.c) at the 16th's 1/120 (RC_TPS), and 16-step lanes for the kick, the snare and the hat. A take runs on from one
 * pattern into the next; its first pattern also holds how the FM-1 was set when it began (its STATE), so it plays back
 * as it was played. The patterns' table is a store object (OBJ_PAT, magic PAT2); their events live in XDATA0 (an A/B
 * pair of copies: rc_save / rc_load), in the pool while the FM-1 runs. PRESETS picks a pattern: while playing it takes
 * over at the end of the one playing. (PAT1's 32 steps of slice, pitch and ratchet are gone with it: its lanes stay) */
#define NPAT 16u
#define PAT_STEPS 32u                    /* (the break's grid: 2 bars of 16ths) */
#define PAT_MAGIC 0x32544150u            /* "PAT2" */
#define RC_TPS 120u                      /* ticks a 16th */
#define RC_SELF 0xFFu                    /* a pattern's next: itself */
#define PF_TAKE 1u                       /* a take begins in this pattern: its STATE at tick 0 */
#define PF_EXACT 2u                      /* its keys play at their ticks (rp_key_at), not again at the SNAP: each down at
                                          * the tick it sounds on (rc_exact). Without it (the takes before 20 Dec 2026)
                                          * a down is where the hand pressed, and the playback snaps it as a hand's */
#define RC_BARS_MAX 8u
typedef struct {
    uint16_t first, n;                   /* its events: rc_ev[first .. first + n), in time order */
    uint8_t bars;                        /* its length, 1..8 bars (0: nothing recorded: the break plays as it is) */
    uint8_t next;                        /* the pattern after it, 0..15, or RC_SELF (round again) */
    uint8_t flags;                       /* PF_TAKE, PF_EXACT */
    uint8_t quant;                       /* QUANT: 0..100 % of the way to the 16th, as it plays (the times stay) */
    uint16_t rsv[4];                     /* ([0..2]: SEQ's KICK, SNARE and HAT lanes until 16 Dec 2026: kept, not played) */
} pat_t;                                 /* 16 bytes */
static struct {
    uint32_t magic;
    uint32_t nev;                        /* the events in use (all patterns') */
    uint32_t ev_crc;                     /* their CRC-32 (the XDATA0 copy that goes with this table) */
    uint32_t rsv;
    pat_t p[NPAT];
} pats;
_Static_assert(sizeof pats <= 3840u, "a store object holds 3840 bytes");
static int8_t pat_next = -1;             /* a pattern picked while playing: it starts at the end of the one playing */

/* an event: its tick in its pattern, what (RC_*), and its byte. A setting's change takes two or three slots (RC_SET8 /
 * RC_SET32, the offset's high bits in the op; then RC_CONT slots carrying the value in their tick field) */
typedef struct { uint16_t t; uint8_t op, a; } rc_ev_t;
enum { RC_CONT, RC_KEY_DN, RC_KEY_UP, RC_PAD_DN, RC_PAD_UP, RC_SHOT_DN, RC_SHOT_UP, RC_LOOP, RC_HALF, RC_JOG, RC_MC1,
       RC_MC2, RC_PFX, RC_ROLE, RC_CHROM_DN, RC_CHROM_UP, RC_BASS_DN, RC_BASS_UP, RC_NOPS,
       RC_SET8 = 0x80u, RC_SET32 = 0x90u };   /* (| the offset's bits 8..10) */
#define RC_BASS_EXACT 0x80u              /* a bass down's a: | the note: at its tick, not the SNAP's (the split's); an
                                          * up's: legato, the next note follows, no off (PRD_BASS 11.2) */
_Static_assert(RC_NOPS <= 0x20u, "the ops stay under RC_PLACED / RC_FRESH");
#define RC_SLOTS 1916u                   /* 7,664 B: one XDATA0 copy, two sectors less their 0xF00..0xFFF */
static rc_ev_t rc_ev[RC_SLOTS] __attribute__((aligned(4))) PLAT_POOL;
_Static_assert(sizeof(rc_ev_t) == 4u, "an event is four bytes (the XDATA0 copy's layout)");
/* SEQ's last clear (ui/edit.c ed_wipe, TE-15), for its undo: the events taken out wait in the room they freed, at the
 * end of rc_ev (pattern by pattern, n[p] slots each; then the table's entries of the patterns CLR PAT and CLR SESSION
 * emptied: tab of them, from pattern tab0), until a recording writes over them (their CRC says so) */
typedef struct {                         /* what a clear takes: */
    uint32_t lo, hi;                     /* its part of the session, in ticks of the 128 bars */
    uint16_t n;                          /* its events, as the screen counts them */
    uint8_t kind, track;                 /* EQ_* (ui/edit.c; 0 none), the track in focus */
} ed_ask_t;
static struct {
    uint32_t crc;                        /* (taken back, for the redo: the CRC of the events as they were then) */
    ed_ask_t a;
    uint16_t n[NPAT], total;             /* total: the slots waiting */
    uint8_t on, tab0, tab;               /* on: 0 nothing, 1 to undo, 2 to redo */
} rc_bin;
static void rc_bin_drop(uint32_t p)      /* pattern p begins anew: what was cleared from it doesn't go into that */
{
    if (rc_bin.n[p] || p - rc_bin.tab0 < rc_bin.tab)
        rc_bin.on = 0u;
}

static uint32_t crc32_of(const uint8_t *p, uint32_t n);
static void pat_blank(pat_t *p)          /* nothing recorded, no links (where its events are: the caller's) */
{
    p->bars = p->flags = p->quant = 0u;
    p->next = RC_SELF;
    p->rsv[0] = p->rsv[1] = p->rsv[2] = 0u;
}
static void pat_defaults(void)
{
    uint32_t i;
    rc_bin.on = 0u;
    pats.magic = PAT_MAGIC;
    pats.nev = 0u;
    pats.rsv = 0u;
    for (i = 0; i < NPAT; i++) {
        pat_t *p = &pats.p[i];
        p->first = p->n = 0u;
        pat_blank(p);
        p->rsv[3] = 0u;
    }
    pats.ev_crc = crc32_of((const uint8_t *)rc_ev, 0u);
}
static void rc_load(void);
static uint32_t rc_seq;                  /* the events' XDATA0 copy in use: its sequence number */
static void pat_load(void)               /* the table and its events (anything else, 1.9's PAT1 too: empty patterns) */
{
    int sz = plat_store_size(OBJ_PAT);
    uint32_t i;
    rc_bin.on = 0u;
    if (sz == (int)sizeof pats && plat_store_load(OBJ_PAT, &pats, sizeof pats) == sz && pats.magic == PAT_MAGIC &&
        pats.nev <= RC_SLOTS) {
        for (i = 0; i < NPAT; i++)       /* (each in range, or empty) */
            if (pats.p[i].first + pats.p[i].n > pats.nev || pats.p[i].bars > RC_BARS_MAX ||
                (pats.p[i].next >= NPAT && pats.p[i].next != RC_SELF))
                pats.p[i].first = pats.p[i].n = pats.p[i].bars = 0u, pats.p[i].next = RC_SELF;
        rc_load();
        return;
    }
    pat_defaults();
    rc_seq = 0u;
}
static void ed_brk_step(uint32_t k, brk_step_t *s);   /* (ui/edit.c) */
static void pat_step(uint32_t k)         /* step k of the loop to the engine: the break's own, or SEQ's (its pattern's
                                          * bar 1 on, a nudge) */
{
    brk_step_t e;
    e.slice = BRK_NO_SLICE;
    e.on = 1u;
    e.pitch = 0;
    e.flags = 0u;
    e.ratchet = 1u;
    e.prob = 100u;
    e.rsv[0] = e.rsv[1] = 0u;
    ed_brk_step(k, &e);
    brk_step_set_ctx(ch_engine, k, &e);
}
static void pat_apply(void)              /* the pattern playing to the engine: the loop follows the break (or SEQ's
                                          * nudge of it) */
{
    uint32_t k;
    for (k = 0; k < PAT_STEPS; k++)
        pat_step(k);
}

/* the events in XDATA0: copy c (0, 1) is two sectors from 0x93000 + 0x2000 c, their bytes 0x000..0xEFF (0xF00..0xFFF
 * kept erased: the update loader's record, plat.h); the first sector's first 16 bytes its head: "REC1", a sequence
 * number, the bytes, their CRC-32. The newer copy whose CRC checks is the one; a save writes the other, its head last */
#define RC_MAGIC 0x31434552u             /* "REC1" */
#define RC_SEC_DATA 0xF00u
#define RC_COPY(c) (PLAT_XDATA0_LO + 0x2000u * (c))
static uint32_t rc_at_byte(uint32_t c, uint32_t i)   /* byte i of copy c's events: its offset in the flash */
{
    i += 16u;
    return RC_COPY(c) + (i < RC_SEC_DATA ? i : 0x1000u + (i - RC_SEC_DATA));
}
static int rc_copy_ok(uint32_t c, uint32_t *seq, uint32_t *n)
{
    const uint8_t *h = plat_data(RC_COPY(c));
    uint32_t w[4], i, crc = ~0u;
    if (!h)
        return 0;
    for (i = 0; i < 16u; i++)
        ((uint8_t *)w)[i] = h[i];
    if (w[0] != RC_MAGIC || w[2] > sizeof rc_ev || (w[2] & 3u))
        return 0;
    for (i = 0; i < w[2]; i++) {         /* (crc32_of's, a byte at a time across the gap) */
        uint32_t k;
        crc ^= *plat_data(rc_at_byte(c, i));
        for (k = 0; k < 8u; k++)
            crc = crc & 1u ? 0xEDB88320u ^ (crc >> 1) : crc >> 1;
    }
    if (~crc != w[3])
        return 0;
    *seq = w[1];
    *n = w[2];
    return 1;
}
static void rc_load(void)                /* boot: the events of the newer good copy, and they must be the table's */
{
    uint32_t s[2], n[2], ok[2], c, i;
    for (c = 0; c < 2u; c++)
        ok[c] = (uint32_t)rc_copy_ok(c, &s[c], &n[c]);
    c = ok[0] && ok[1] ? (s[1] - s[0] < 0x80000000u ? 1u : 0u) : ok[1] ? 1u : 0u;
    if (!ok[c] || n[c] / sizeof(rc_ev_t) != pats.nev) {
        pats.nev = 0u;
        for (i = 0; i < NPAT; i++)       /* (no events that go with the table: the recordings gone, the lanes kept) */
            pats.p[i].first = pats.p[i].n = pats.p[i].bars = 0u;
        rc_seq = ok[0] || ok[1] ? s[c] : 0u;
        return;
    }
    rc_seq = s[c];
    for (i = 0; i < n[c]; i++)
        ((uint8_t *)rc_ev)[i] = *plat_data(rc_at_byte(c, i));
    if (crc32_of((const uint8_t *)rc_ev, n[c]) != pats.ev_crc) {
        pats.nev = 0u;
        for (i = 0; i < NPAT; i++)
            pats.p[i].first = pats.p[i].n = pats.p[i].bars = 0u;
    }
}
static uint8_t rc_dirty;                 /* the events changed since they were saved */
static int rc_save(void)                 /* SAVE: the events into the older copy, its head last (0: done). Stopped
                                          * or quiet only: an erase stalls the flash */
{
    uint32_t n = pats.nev * sizeof(rc_ev_t), c, k, w[4], a, b;
    if (!rc_dirty)
        return 0;
    c = rc_copy_ok(0u, &a, &b) && a == rc_seq ? 1u : 0u;   /* the one not in use */
    if (plat_data_erase(RC_COPY(c)) || plat_data_erase(RC_COPY(c) + 0x1000u))
        return -1;
    for (k = 0; k < n;) {                /* the events, up to each sector's 0xF00 */
        uint32_t at = rc_at_byte(c, k), room = RC_SEC_DATA - (at & 0xFFFu), m = n - k < room ? n - k : room;
        if (plat_data_write(at, (const uint8_t *)rc_ev + k, m))
            return -1;
        k += m;
    }
    w[0] = RC_MAGIC;
    w[1] = rc_seq + 1u;
    w[2] = n;
    w[3] = crc32_of((const uint8_t *)rc_ev, n);
    if (plat_data_write(RC_COPY(c), w, 16u) || !rc_copy_ok(c, &a, &b) || a != w[1])
        return -1;
    rc_seq = w[1];
    pats.ev_crc = w[3];
    rc_dirty = 0u;
    return 0;
}

/* ------------------------------------------------------- the pack's own state --- */
/* OBJ_MQ: each pack break's LOOP settings, the layer as ARP edits it, the pack's effect pads and keys (the pack's own
 * when it came). Its first 84 bytes after the magic were MATHCORE's chain and black keys (removed 6 Dec 2026): kept
 * as reserved so every save before still loads. (OBJ_MC, MATHCORE's scenes, is no longer read or written.) */
#define MQ_MAGIC 0x3151434Du             /* "MCQ1" */
typedef struct {
    uint8_t level;                       /* 0..100 */
    int8_t filter;                       /* -50 .. +50 */
    uint8_t quant, wstart, wbars, au;    /* LYQ_*; the window (wbars 0: all); on when PLAY starts */
    uint8_t rsv[2];                    /* rsv[0]: clip-launcher group A-D (0..3) */
} ly_lset_t;
typedef struct {
    uint8_t level, mode, choke, quant;   /* 0..100, SHM_*, 0..4, SHQ_* */
    int8_t pitch;                        /* -24..24 */
    uint8_t decay, cut, rsv;             /* 0..31; the break silent under it */
} ly_sset_t;
typedef struct {
    uint32_t magic;
    uint8_t rsv_mc0;                     /* (MATHCORE's chain until 6 Dec 2026, as rsv_mc: reserved) */
    uint8_t tag[3];                      /* the pack these were made with: its id, hashed (pk_core) */
    uint8_t rsv_mc[80];
    bank_sset_t ss[BANK_SLOTS];          /* (1.7, PRD_PACKS PS-003, PE-001) each pack break's settings as edited on
                                          * HOME's LOOP: the pack's own (its SSET) when it came, saved with SAVE */
    /* (1.8, docs/PRD_LAYER.md) the layer as ARP edits it, and the pack's effect pads (PADS, D5), the pack's own when
     * it came (ly_from_pack); a 1.7 save loads into the front (MQ_SIZE_17) */
    uint8_t ly_pads;                     /* 1: ARP plays the pack's pads below (while the pack is on), 0: the FM-1's */
    uint8_t ly_rsv[3];                   /* [0] the layer's signature (pk_take), [1] the pack's theme, [2] PK_OFF */
    ly_lset_t lset[BRK_LY_LOOPS];
    ly_sset_t sset[BRK_LY_SHOTS];
    brk_fxslot_t pfx[NPFX];              /* (rsv[0]: the pad's TARGET, PAD_TO_*: LY-035) */
    brk_fxx_t pfxx[NPFX];
    /* (1.9, LY-021) the black keys' loop or shot as PRESETS set it on the FM-1: its index + 1 (0: the pack's map) */
    uint8_t ly_key[NPFX];
    uint8_t ly_rsv2;
} mq_t;
static mq_t mq;
#define MQ_SIZE_16 88u                   /* the queue as 1.5.5 - 1.6 saved it: it loads into the front */
#define MQ_SIZE_17 offsetof(mq_t, ly_pads)   /* as 1.7 saved it (728 B): the layer from the pack */
#define MQ_SIZE_18 offsetof(mq_t, ly_key)    /* as 1.8 saved it (1508 B): the keys the pack's */
enum { PAD_TO_MIX, PAD_TO_LAYER, PAD_TO_BREAK, PAD_TO_N };   /* an effect pad's TARGET (LY-035, slot rsv[0]) */
_Static_assert(offsetof(mq_t, ly_pads) == 728u, "1.7's queue keeps its size");
/* GETSET / PUTSET read and write the layer where these say (chpk.js layerFromSet, fm1link.js layer: keep them equal) */
_Static_assert(offsetof(mq_t, lset) == 732u && offsetof(mq_t, sset) == 764u && offsetof(mq_t, pfx) == 892u &&
               offsetof(mq_t, pfxx) == 1112u && offsetof(mq_t, ly_key) == 1508u && sizeof(mq_t) == 1520u,
               "the layer's place in GETSET");
static uint8_t ly_init;                  /* the layer's settings not loaded: the pack's (pk_take) */
_Static_assert(sizeof mq <= 3840u, "a store object holds 3840 bytes");
static uint8_t roles_now[BRK_MAX_SLICES];   /* the Slice Map of the break playing (heard: roles_hear) */

static void ss_defaults(bank_sset_t *s)   /* a break as it is: the whole loop, no change */
{
    uint32_t k;
    uint8_t *z = (uint8_t *)s;
    for (k = 0; k < sizeof *s; k++)
        z[k] = 0u;
    s->loop_steps = 32u;
    for (k = 0; k < 32u; k++)
        s->roles[k] = 0xFFu;
}
static void mq_defaults(void)
{
    uint32_t i;
    uint8_t *z = (uint8_t *)&mq;
    for (i = 0; i < sizeof mq; i++)
        z[i] = 0u;
    mq.magic = MQ_MAGIC;
    for (i = 0; i < BANK_SLOTS; i++)
        ss_defaults(&mq.ss[i]);
}
static uint32_t crc32_of(const uint8_t *p, uint32_t n);
static uint32_t mq_saved;                /* the CRC of the pack's state as saved: SAVE writes it when changed */
static int mq_save(void)                 /* SAVE: the pack's state, only if it changed (0: done) */
{
    uint32_t b = crc32_of((const uint8_t *)&mq, sizeof mq);
    int rc = 0;
    if (b != mq_saved) {
        rc = plat_store_save(OBJ_MQ, &mq, sizeof mq);
        if (!rc)
            mq_saved = b;
    }
    return rc;
}
static int mq_save_due(void) { return crc32_of((const uint8_t *)&mq, sizeof mq) != mq_saved; }
static void mq_load(void)                /* boot: the pack's state as saved, checked (else the defaults) */
{
    uint32_t i;
    mq_defaults();                       /* (a 1.6 save fills the front: the settings after it stay as they are) */
    {
        int got = plat_store_load(OBJ_MQ, &mq, sizeof mq);
        if ((got != (int)sizeof mq && got != (int)MQ_SIZE_16 && got != (int)MQ_SIZE_17 && got != (int)MQ_SIZE_18) ||
            mq.magic != MQ_MAGIC)
            mq_defaults();
        else if (got == (int)MQ_SIZE_16)
            for (i = 0; i < BANK_SLOTS; i++)
                ss_defaults(&mq.ss[i]);
        ly_init = got != (int)sizeof mq && got != (int)MQ_SIZE_18;   /* (1.8's: its layer kept, the keys the map's) */
    }
    mq_saved = crc32_of((const uint8_t *)&mq, sizeof mq);
}

/* The bars this FM-1 has played (docs/PRD.md R-11): one total for its life, shown by the hub under My FM1s (SysEx
 * IDENTITY's neighbour, 10 + 'B'). A bar counts as its last 16th begins, so a STOP on the bar line has it and a bar broken
 * off doesn't. Counted from the engine's 16ths, so a jump of the clock (a song position, HOME + PLAY's reset) adds none.
 * Not a setting: RESET ALL and a snapshot's restore leave it. Kept in the flash once stopped (bars_keep, ui/main.c). */
#define BARS_MAGIC 0x53524142u           /* "BARS" */
static struct { uint32_t magic, n, told; } bars PLAT_POOL;   /* as in the flash (OBJ_BARS); told: the unlocks have been
                                          * shown to here (R-12; a total saved before them has no such word: 0) */
static uint32_t bars_saved PLAT_POOL, bars_at PLAT_POOL, bars_t PLAT_POOL;   /* the total in the flash; the 16ths seen;
                                          * the last moment something sounded, ms */
static void bars_load(void)              /* power-on (the pool isn't cleared) */
{
    bars.told = 0u;
    if (plat_store_load(OBJ_BARS, &bars, sizeof bars) < 8 || bars.magic != BARS_MAGIC) {
        bars.magic = BARS_MAGIC;
        bars.n = 0u;
    }
    bars_saved = bars.n;
    bars_at = bars_t = 0u;
}
static void bars_count(const brk_status_t *st)   /* every pass of the main loop */
{
    int32_t d = (int32_t)(st->steps - bars_at);
    if (!st->playing || (d <= 0 && d >= -8))   /* (a few back: the clock's follower pulled in, not a bar twice) */
        return;
    if (d > 0 && d < 16 && bars.n != 0xFFFFFFFFu)
        bars.n += (st->steps >> 4) - (bars_at >> 4);
    bars_at = st->steps;
}

/* ------------------------------------------------------------------- engine --- */
/* Caller-owned SDK state replaces the legacy SDK singleton storage. init checks the actual target ABI sizes before
 * accepting them (too small: no sound at all), tools/check_context_alignment.py at the device build. */
#ifdef PLAT_HOST
#define CH_ENGINE_CONTEXT_BYTES 6256u
#define CH_FX_CONTEXT_BYTES 48864u       /* (64-bit pointers) */
#else
#define CH_ENGINE_CONTEXT_BYTES 6112u
#define CH_FX_CONTEXT_BYTES 48800u
#endif
#define CH_CONTEXT_ALIGN 8               /* said outright: PI32V2 aligns a uint64_t to 4, so the union alone left the FX
                                          * context at 4 mod 8; the SDK refuses that and app_init stops half-way
                                          * (tools/check_context_alignment.py checks the linked addresses) */
static union { uint64_t align; uint8_t bytes[CH_ENGINE_CONTEXT_BYTES]; } ch_engine_storage __attribute__((aligned(CH_CONTEXT_ALIGN)));
static union { uint64_t align; uint8_t bytes[CH_FX_CONTEXT_BYTES]; } ch_fx_storage __attribute__((aligned(CH_CONTEXT_ALIGN)));
static int16_t pcm_a[CH_PCM_MAX] PLAT_POOL;
#define CH_DUB_LEN 30720u                /* the dub delay's line: 0.70 s a side, 3/8 down to 97 BPM, 1/2 to 172 */
static int16_t dub_line[CH_DUB_LEN] PLAT_POOL;
static uint32_t pfx_mem[BRK_FX_POOL_ST * BRK_PAD_ST_BYTES / 4u] PLAT_POOL;   /* the state of the chain's slots 5
                                          * and 6 and the ARP keys' four voices (13 KB) */
static brk_break_t brk_cur[2];           /* the bank's break playing (pcm_a holds it), and the next one's: the render
                                          * keeps its own while the next is written */
static uint32_t sp_from[2];              /* each descriptor's split: bit k, slice k's audio is break B's (split_load:
                                          * by half, BEAT's parts, ROLES' swaps); the bass follows these (PRD_BASS 10) */
static uint32_t n_breaks;                /* the pack's breaks, then the bank's valid slots */
static int32_t brk_next = -1;            /* a break chosen, waiting for the next bar (break_ask), or -1 */
static uint8_t brk_hurry;                /* a break change on its way: break_poll from app_input_only too (between
                                          * frames), so it doesn't wait for the next one */
/* the display's waveform caches live in the pool: main RAM has no room left for them (1 Dec 2026) */
static uint8_t wave_px[240] PLAT_POOL;   /* peak envelope, 0..24 */
static uint8_t wave_lo[240];             /* (this and tn_h in RAM: the pool is full with str_layer) */
static uint8_t wave_mid[240] PLAT_POOL, wave_hi[240] PLAT_POOL; /* frequency bands, 0..24 */
#define BLK_N 16u                        /* the slicer view's blocks: one per white key */
#define BLK_W 26u                        /* columns of waveform in a block */
static uint32_t str_layer[BRK_STRETCH_LAYER_BYTES / 4u] PLAT_POOL;   /* STRETCH's grains of the pack's loops and shots */
static uint8_t tn_h[240];                   /* STRETCH's tunnel: the wave's height in each column of this frame */
static uint8_t blk_px[BLK_N][BLK_W];   /* each slice's peak envelope, 0..19 */
static uint8_t blk_n;                    /* blocks with a slice behind them */
static volatile uint8_t muted;
static volatile float meter_brk;         /* the MIXER's channel: the break, before the chain */
static volatile float meter_ov;          /* the overlay's (the loops'), after its fader */
static volatile float meter_sh;          /* the SHOTS', after their fader */
static float rt_shots[APP_BLOCK] PLAT_POOL;   /* ROUTE's bus beside the break and the loops (PRD 8.5): the shots (the
                                          * render's, in the pool: no RAM) */
static uint16_t click_at[4];             /* the render: this block's metronome clicks (their samples, the bar's first) */
static uint8_t click_hi[4];
static uint32_t nclick;
static float click_env, click_ph, click_inc;

static uint8_t wave_band_level(float v, uint32_t maxval)
{
    uint32_t n = (uint32_t)(v < 0.0f ? -v : v);
    n = n * maxval / 32768u;
    return (uint8_t)(n > maxval ? maxval : n);
}

/* Build all display summaries off the audio path. Two inexpensive one-pole low-pass followers split each
 * column into low (<~180 Hz), mid (~180 Hz..2.5 kHz) and high (>~2.5 kHz) energy. Peak envelopes keep
 * transients visible; no FFT, allocation or filtering is performed by the audio interrupt. */
static void wave_build(const brk_break_t *b)
{
    uint32_t x, i;
    float lp_lo = 0.0f, lp_hi = 0.0f;
    float rate = b->rate ? (float)b->rate : 44100.0f;
    float a_lo = 6.2831853f * 180.0f / rate, a_hi = 6.2831853f * 2500.0f / rate;
    if (a_lo > 0.25f) a_lo = 0.25f;
    if (a_hi > 0.80f) a_hi = 0.80f;
    if (a_lo < 0.005f) a_lo = 0.005f;
    if (a_hi < a_lo) a_hi = a_lo;
    for (x = 0; x < 240u; x++) {
        uint32_t a = b->len * x / 240u, z = b->len * (x + 1u) / 240u;
        uint32_t pk = 0u;
        float pl = 0.0f, pm = 0.0f, ph = 0.0f;
        for (i = a; i < z; i++) {
            float v = (float)b->pcm[i], lo, mid, hi;
            uint32_t av = (uint32_t)(v < 0.0f ? -v : v);
            if (av > pk) pk = av;
            lp_lo += a_lo * (v - lp_lo);
            lp_hi += a_hi * (v - lp_hi);
            lo = lp_lo; mid = lp_hi - lp_lo; hi = v - lp_hi;
            if ((lo < 0.0f ? -lo : lo) > pl) pl = lo < 0.0f ? -lo : lo;
            if ((mid < 0.0f ? -mid : mid) > pm) pm = mid < 0.0f ? -mid : mid;
            if ((hi < 0.0f ? -hi : hi) > ph) ph = hi < 0.0f ? -hi : hi;
        }
        wave_px[x] = (uint8_t)(pk * 24u / 32768u);
        wave_lo[x] = wave_band_level(pl, 24u);
        wave_mid[x] = wave_band_level(pm, 24u);
        wave_hi[x] = wave_band_level(ph, 24u);
    }
    blk_n = (uint8_t)(b->nslices < BLK_N ? b->nslices : BLK_N);
    /* each slice's peak shape (the splash draws it); its colour bands come from the full-break cache
     * (blk_wave_x): a second 16 x 26 x 3 band set costs more RAM than the device can spare */
    for (x = 0; x < BLK_N; x++) {
        uint32_t a = x < blk_n ? b->slice[x] : 0u, z = x < blk_n ? b->slice[x + 1u] : 0u, c;
        for (c = 0; c < BLK_W; c++) {
            uint32_t i0 = a + (z - a) * c / BLK_W, i1 = a + (z - a) * (c + 1u) / BLK_W, pk = 0u;
            for (i = i0; i < i1; i++) {
                int32_t v = b->pcm[i];
                uint32_t av = (uint32_t)(v < 0 ? -v : v);
                if (av > pk) pk = av;
            }
            blk_px[x][c] = (uint8_t)(pk * 19u / 32768u);
        }
    }
}
/* the column of the 240-column cache (wave_px / wave_lo / wave_mid / wave_hi) under column q (of BLK_W) of slice s */
static uint32_t blk_wave_x(const brk_break_t *b, uint32_t s, uint32_t q)
{
    uint32_t a, z, x;
    if (!b || !b->len || s >= b->nslices)
        return 0u;
    a = b->slice[s];
    z = b->slice[s + 1u];
    x = (a + (z - a) * q / BLK_W) * 240u / b->len;
    return x > 239u ? 239u : x;
}
/* a bank's slot i (0..), or 0 when absent or not sane (size: the bytes the bank may span) */
static const bank_slot_t *bank_check(const uint8_t *bank, uint32_t size, uint32_t i)
{
    const bank_header_t *h = (const bank_header_t *)bank;
    const bank_slot_t *s;
    if (!bank || h->magic != BANK_MAGIC || (h->version != BANK_VERSION && h->version != BANK_VERSION2) ||
        i >= h->nslots || i >= BANK_SLOTS ||
        16u + 168u * (i + 1u) > size)
        return 0;
    s = (const bank_slot_t *)(bank + 16u + 168u * i);
    if (s->data_off + s->data_len > size || s->len > CH_PCM_MAX || s->data_len < (s->len + 1u) / 2u ||
        !s->nslices || s->nslices > BANK_SLICES || !s->bars || s->slice[s->nslices] != s->len || !s->bpm_x100)
        return 0;
    return s;
}

/* the pack (PRD S-003, v1.6; the custom break of 1.4-1.5 was a pack of one): breaks of the player's in two banks of the built-in
 * bank's format, written over USB from the site's break manager (app_sysex, ui/main.c). Bank 1 is the data area below
 * the store objects (0xD6000 on), where the custom break lived (a 1.4-1.5 custom break reads as a pack of one); bank 2
 * is PLAT_XDATA1, where the update loader looks for a record at bytes 0xF00..0xF07 of each sector: "AT" never stands at
 * 0xF06 there (app_sysex refuses a write that would put it there; the page nudges such a byte). The pack's breaks come
 * first, bank 1's then bank 2's, then the built-in ones; the first is the break at power-on */
#define PK_BANKS 2u
static const uint32_t PK_BASE[PK_BANKS] = {0x97000u, PLAT_XDATA1_LO};
static const uint32_t PK_SECT[PK_BANKS] = {63u, 23u};      /* 252 KB, 92 KB */
#define PK_CAP(k) (PK_SECT[k] * 4096u)
static uint32_t pk_n[PK_BANKS];          /* each bank's breaks (checked whole: pk_scan) */
static uint32_t n_user;                  /* the pack's breaks, both banks: breaks 0 .. n_user - 1 */

static uint32_t rd32le(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint32_t rd16le(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8; }
static uint32_t crc32_of(const uint8_t *p, uint32_t n)   /* zlib's */
{
    uint32_t c = ~0u, k;
    while (n--) {
        c ^= *p++;
        for (k = 0; k < 8u; k++)
            c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}
/* the pack's v2 chunks (PRD_PACKS 3.2): its name and id, each slot's settings, its theme, its overlay; 0
 * when the pack has none (a v1 pack: the factory's) */
static const bank_pack_t *pk_pack;
static const bank_sset_t *pk_sset;
static uint32_t pk_nsset;
static const uint8_t *pk_them;
static uint32_t pk_them_n;               /* the themes THEM carries, 1..8 (a 1.8 FM-1 reads the first) */
static const bank_ovly_t *pk_ovly;
static const uint8_t *pk_loop, *pk_shot, *pk_shex, *pk_pads;   /* the layer (1.8): LOOP, SHOT, SHEX, PADS */
static uint32_t pk_shex_len;
static const uint8_t *pk_kmap;           /* KMAP (1.9): what ARP's black keys play; 0: each its effect pad */
static const uint8_t *pk_fxch, *pk_slce, *pk_patn;
static uint32_t pk_slce_len;   /* (1.11) the pack's FX chain, slices and patterns: set when it
                                          * comes in (snd_from_pack) */
static uint32_t pk_fxch_len;
static const uint8_t *pk_midi;           /* (INFO 11) flash-backed MIDI arrangement: 16-byte header, 8-byte events */
static uint32_t pk_midi_len, midi_ev, midi_start, midi_run, midi_done;
static uint16_t pk_midi_tracks;
static uint8_t pk_midi_invalid, midi_recovered;
static uint32_t midi_routes_used;
static void midi_recover(void);
static uint32_t pk_patn_len;
#define SND_FX_LEGACY_BYTES ((uint32_t)(sizeof(brk_fx_t) + sizeof set.mbc + sizeof set.fxx + sizeof set.fx_ext + \
                                        sizeof set.mbc_ext + sizeof set.fxx_ext)) /* the original 852-byte FXCH */
#define SND_DUB_BYTES (8u + BRK_DUB_PARAM_INSTANCES * (uint32_t)sizeof(brk_dub_params_t))   /* schema, IDs, snapshots */
#define SND_FX_BYTES (SND_FX_LEGACY_BYTES + SND_DUB_BYTES)
#define SND_SL_LEGACY_BYTES ((uint32_t)(sizeof set.keys + sizeof set.slx + 48u))
#define SND_SL_BYTES ((uint32_t)(sizeof set.keys + sizeof set.slx + sizeof(brk_padset_t)))
_Static_assert(sizeof(brk_fx_t) == 116u && sizeof set.mbc == 320u && sizeof set.fxx == 144u && sizeof set.fx_ext == 40u &&
               sizeof set.mbc_ext == 160u && sizeof set.fxx_ext == 72u && sizeof set.keys == 64u && sizeof set.slx == 64u &&
               sizeof(brk_padset_t) == 84u && SND_DUB_BYTES == 372u && sizeof(dub_q_t) == 16u,
               "legacy FXCH 852, DUB extension and SLCE 176 bytes: chpk.js reads them");
static uint32_t pk_loop_len, pk_shot_len, pk_layer;
static uint32_t pk_tag;                  /* pk_tag: the pack's id, hashed (0: no pack of v2) */
static void pk_chunks(const uint8_t *p, uint32_t size)
{
    const bank_header_t *h = (const bank_header_t *)p;
    uint32_t at = 16u + 168u * h->nslots, n, i;
    if (h->version != BANK_VERSION2 || at + 4u > size)
        return;
    n = rd32le(p + at);
    at += 4u;
    for (i = 0; i < n && i < 24u && at + 8u <= size; i++) {
        uint32_t tag = rd32le(p + at), len = rd32le(p + at + 4u);
        const uint8_t *d = p + at + 8u;
        if (len > size - at - 8u)
            return;
        if (tag == CHK_PACK && len >= sizeof(bank_pack_t))
            pk_pack = (const bank_pack_t *)d;
        else if (tag == CHK_SSET) {
            pk_sset = (const bank_sset_t *)d;
            pk_nsset = len / sizeof(bank_sset_t);
        } else if (tag == CHK_THEM && len >= 16u) {   /* its themes: 16 bytes each, up to an all-zero one (a 1.8
                                                         * pack: one theme and 16 zero bytes) */
            uint32_t k2, z;
            pk_them = d;
            for (pk_them_n = 1u; pk_them_n < 8u && 16u * (pk_them_n + 1u) <= len; pk_them_n++) {
                for (z = 0, k2 = 0; k2 < 16u; k2++)
                    z |= d[16u * pk_them_n + k2];
                if (!z)
                    break;
            }
        }
        else if (tag == CHK_OVLY && len >= sizeof(bank_ovly_t) &&
                 len - sizeof(bank_ovly_t) >= (((const bank_ovly_t *)d)->len + 1u) / 2u)
            pk_ovly = (const bank_ovly_t *)d;
        else if (tag == CHK_LOOP && len >= 4u && !pk_loop) {
            pk_loop = d;
            pk_loop_len = len;
        } else if (tag == CHK_SHOT && len >= 4u && !pk_shot) {
            pk_shot = d;
            pk_shot_len = len;
        } else if (tag == CHK_SHEX && len >= 4u && !pk_shex) {
            pk_shex = d;
            pk_shex_len = len;
        } else if (tag == CHK_PADS && len >= NPFX * (sizeof(brk_fxslot_t) + sizeof(brk_fxx_t)))
            pk_pads = d;
        else if (tag == CHK_KMAP && len >= KMAP_BYTES)
            pk_kmap = d;
        else if (tag == CHK_FXCH && (len == SND_FX_LEGACY_BYTES || len == SND_FX_BYTES)) {
            pk_fxch = d;
            pk_fxch_len = len;
        }
        else if (tag == CHK_SLCE && (len == SND_SL_BYTES || len == SND_SL_LEGACY_BYTES)) {
            pk_slce = d;
            pk_slce_len = len;
        }
        else if (tag == CHK_PATN && len >= sizeof pats && len <= sizeof pats + sizeof rc_ev) {
            pk_patn = d;
            pk_patn_len = len;
        } else if (tag == CHK_MIDI && len >= 16u && !pk_midi) {
            uint32_t count = rd32le(d + 4u), duration = rd32le(d + 8u), j, tracks = 0u;
            uint8_t track_seen[32] = {0};
            if (rd16le(d) == 1u && !(rd16le(d + 2u) & ~1u) && count > 0u && count <= 16000u &&
                len == 16u + count * 8u && duration <= 0x7FFFFFFFu && rd32le(d + 12u)) {
                uint32_t last = 0u; int valid = 1;
                for (j = 0; j < count; j++) {
                    const uint8_t *e = d + 16u + j * 8u;
                    uint32_t tm = rd32le(e);
                    if (tm < last || tm > duration || e[4] < 0x80u || e[4] >= 0xF0u || e[5] > 127u || e[6] > 127u ||
                        (((e[4] & 0xF0u) == 0xC0u || (e[4] & 0xF0u) == 0xD0u) && e[6])) { valid = 0; break; }
                    if (!(track_seen[e[7] >> 3] & (1u << (e[7] & 7u)))) {
                        track_seen[e[7] >> 3] |= (uint8_t)(1u << (e[7] & 7u));
                        tracks++;
                    }
                    last = tm;
                }
                if (valid) { pk_midi = d; pk_midi_len = len; pk_midi_tracks = (uint16_t)tracks; pk_midi_invalid = 0u; }
                else pk_midi_invalid = 1u;
            } else pk_midi_invalid = 1u;
        } else if (tag == CHK_MIDI && !pk_midi)
            pk_midi_invalid = 1u; /* truncated, unsupported or malformed MIDI chunk */
        if (tag == CHK_OVLY || tag == CHK_LOOP || tag == CHK_SHOT)
            pk_layer |= 1u << (p == plat_data(PK_BASE[1]));
        at += 8u + len + (-len & 3u);
    }
}
static void pk_scan(void)
{
    uint32_t k, i;
    n_user = 0u;
    if (midi_run) midi_recover(); /* bank replacement must not strand external notes */
    pk_pack = 0; pk_sset = 0; pk_them = 0; pk_ovly = 0;
    pk_loop = pk_shot = pk_shex = pk_pads = pk_kmap = 0;
    pk_fxch = pk_slce = pk_patn = pk_midi = 0;
    pk_fxch_len = pk_slce_len = 0u;
    pk_patn_len = pk_midi_len = 0u;
    pk_midi_invalid = 0u;
    pk_midi_tracks = 0u;
    midi_ev = midi_start = midi_run = midi_done = 0u;
    pk_nsset = pk_tag = pk_loop_len = pk_shot_len = pk_shex_len = pk_layer = 0u;
    pk_them_n = 0u;
    for (k = 0; k < PK_BANKS; k++) {
        const uint8_t *p = plat_data(PK_BASE[k]);
        const bank_header_t *h = (const bank_header_t *)p;
        pk_n[k] = 0u;
        if (!p || h->magic != BANK_MAGIC || (!h->nslots && h->version != BANK_VERSION2) || h->nslots > BANK_SLOTS ||
            h->data_size > PK_CAP(k) - 16u || crc32_of(p + 16, h->data_size) != h->crc32)
            continue;
        for (i = 0; i < h->nslots && bank_check(p, 16u + h->data_size, i); i++)
            ;
        if (i != h->nslots)
            continue;
        pk_n[k] = i;
        n_user += pk_n[k];
        pk_chunks(p, 16u + h->data_size);
        if (!pk_tag && pk_n[k])          /* a pack without an id (v1): its bank's CRC tells it from another */
            pk_tag = h->crc32 | 1u;
    }
    if (pk_pack)
        pk_tag = crc32_of(pk_pack->id, 16u) | 1u;
}

/* a slot's settings (PRD_PACKS 4): the pack's break i's, or 0 (a v1 pack, a built-in break) */
static const bank_sset_t *sset_of(uint32_t i)
{
    return i < n_user && i < BANK_SLOTS ? &mq.ss[i] : 0;   /* (pk_take put the pack's there) */
}
static void ss_from_pack(uint32_t i)    /* break i's settings as its pack has them (LOOP's SEL + a knob: back to them) */
{
    uint32_t k;
    if (i >= BANK_SLOTS)
        return;
    if (i < pk_nsset)
        for (k = 0; k < sizeof(bank_sset_t); k++)
            ((uint8_t *)&mq.ss[i])[k] = ((const uint8_t *)&pk_sset[i])[k];
    else
        ss_defaults(&mq.ss[i]);
}
static uint8_t tile_src[BRK_MAX_SLICES + 1];   /* the window's slice i came from the break's slice tile_src[i] */

/* the loop's window (PRD_PACKS PS-002): steps 16ths from step start, repeated over the break's two bars, so the loop,
 * the generator and SEQ play the window without knowing it */
static void slot_window(brk_break_t *d, int16_t *pcm, uint32_t steps, uint32_t start)
{
    uint32_t len = d->len, wl, ws, k, c, m = 0u, n = 0u, at;
    uint32_t rel[BRK_MAX_SLICES + 1];
    uint8_t src[BRK_MAX_SLICES + 1];
    for (k = 0; k <= BRK_MAX_SLICES; k++)
        tile_src[k] = (uint8_t)k;
    if (!steps || steps >= 32u || 32u % steps)
        return;
    if (start + steps > 32u)
        start = 32u - steps;
    wl = len * steps / 32u;
    ws = len * start / 32u;
    if (wl < 64u)
        return;
    for (k = 0; k < d->nslices && m < BRK_MAX_SLICES; k++) {   /* the slices in the window (and the one it starts in) */
        uint32_t a = d->slice[k], b = d->slice[k + 1u];
        if (b <= ws || a >= ws + wl)
            continue;
        rel[m] = a > ws ? a - ws : 0u;
        src[m++] = (uint8_t)k;
    }
    for (k = 0; k < wl; k++)             /* the window to the front, then again to the end */
        pcm[k] = pcm[ws + k];
    for (at = wl; at < len; at++)
        pcm[at] = pcm[at - wl];
    for (c = 0; c < 32u / steps; c++)
        for (k = 0; k < m && n < BRK_MAX_SLICES; k++) {
            d->slice[n] = c * wl + rel[k];
            tile_src[n++] = src[k];
        }
    d->nslices = n ? n : 1u;
    d->slice[d->nslices] = len;
}

/* a pack break's settings, on the break just decoded (not a split) */
static void slot_apply(brk_break_t *d, int16_t *pcm, uint32_t i)
{
    const bank_sset_t *ss = sset_of(i);
    uint32_t k;
    slot_pitch = 0;
    slot_swing = 0u;
    for (k = 0; k <= BRK_MAX_SLICES; k++)
        tile_src[k] = (uint8_t)k;
    if (!ss)
        return;
    if (ss->gain_db) {                   /* the level, into the samples */
        int32_t g = (int32_t)(brk_exp2f_c((float)ss->gain_db * 0.16609640f) * 4096.0f);
        for (k = 0; k < d->len; k++) {
            int32_t v = (pcm[k] * g) >> 12;
            pcm[k] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
    }
    if (ss->bpm_x100 >= 4000u)
        d->bpm_x100 = ss->bpm_x100;
    slot_window(d, pcm, ss->loop_steps, ss->loop_start);
    slot_pitch = ss->pitch < -24 ? -24 : ss->pitch > 24 ? 24 : ss->pitch;
    slot_swing = ss->swing >= 50u && ss->swing <= 75u ? ss->swing : 0u;
}

/* the pack's own (PRD_PACKS PM-001, PM-002): the loop settings saved are the pack's they were made with (its id hashed
 * into mq.tag), so another pack never inherits them */
static void pk_tag_keep(uint32_t tag)
{
    mq.tag[0] = (uint8_t)tag;
    mq.tag[1] = (uint8_t)(tag >> 8);
    mq.tag[2] = (uint8_t)(tag >> 16);
}
static int pk_core(void)                 /* 1: the pack's own came in (another pack, or the first) */
{
    uint32_t tag = pk_tag & 0xFFFFFFu, had = mq.tag[0] | mq.tag[1] << 8 | (uint32_t)mq.tag[2] << 16, i;
    if (tag == had)
        return 0;
    if (had || pk_pack)                  /* (saved before 1.7 with a pack of v1: its settings are this pack's) */
        mq_defaults();
    for (i = 0; i < BANK_SLOTS; i++)
        ss_from_pack(i);
    pk_tag_keep(tag);
    return 1;
}

/* ------------------------------------------------------------------ the layer --- */
/* docs/PRD_LAYER.md: the pack's loops (L1..L4: LOOP's, or 1.7's OVLY as L1) and one-shots (S1..S16, SHOT's), from the
 * flash; their settings in mq (ly_lset_t, ly_sset_t), the pack's when it came; ARP plays them (ui/arp.c) */
static struct { const uint8_t *d; uint32_t len, bars; char name[9]; } lyL[BRK_LY_LOOPS];
static struct { const uint8_t *d; uint32_t len, rate, bpm; char name[9]; } lyS[BRK_LY_SHOTS];
static uint32_t ly_nl, ly_ns;            /* loops, shots: the keys up to them have one */
typedef struct { uint8_t chromatic, root, attack, decay, sustain, release; } ly_shex_t;
static ly_shex_t ly_shex[BRK_LY_SHOTS];
/* the pack on or off (GLO > PACK, K1) and which of its themes (K2), kept with the pack's own (mq.ly_rsv[2], [1]).
 * On, the pack is the FM-1's whatever break plays, a built-in one too: its theme, its pads, its loops and shots. Off:
 * the FM-1's own theme and pads, no layer. A pack that comes in starts on, its first theme (ly_from_pack) */
#define PK_OFF 1u
static uint8_t pk_fresh;                 /* a pack just came in: ARP shows it (ui/main.c app_frame) */
static int pack_on(void) { return n_user && !(mq.ly_rsv[2] & PK_OFF); }
static uint32_t pk_theme(void) { return pk_them_n ? mq.ly_rsv[1] % pk_them_n : 0u; }
static const bank_loop_t *ly_lrec(uint32_t i)
{
    return pk_loop && i < rd32le(pk_loop) && 4u + 32u * (i + 1u) <= pk_loop_len ?
           (const bank_loop_t *)(pk_loop + 4u + 32u * i) : 0;
}
static const bank_shot_t *ly_srec(uint32_t i)
{
    return pk_shot && i < rd32le(pk_shot) && 4u + 32u * (i + 1u) <= pk_shot_len ?
           (const bank_shot_t *)(pk_shot + 4u + 32u * i) : 0;
}
static void ly_name(char *t, const char *n)
{
    uint32_t k;
    for (k = 0; k < 8u && n[k] >= ' ' && n[k] < 127; k++)
        t[k] = n[k];
    t[k] = 0;
}
BRK_COLD static void ly_shex_of(uint32_t i)   /* shot i's instrument as the pack has it (SHEX), else not chromatic (every
                                          * ly_scan: it comes after ly_from_pack and wiped it until 2 Jan 2027) */
{
    static const ly_shex_t NONE = {0u, 60u, 0u, 24u, 96u, 24u};
    ly_shex[i] = NONE;
    if (pack_on() && pk_shex && pk_shot && pk_shex_len >= 4u && rd32le(pk_shex) == rd32le(pk_shot) &&
        i < rd32le(pk_shex) && 4u + 8u * (i + 1u) <= pk_shex_len) {
        const uint8_t *x = pk_shex + 4u + 8u * i;
        if (!(x[0] & ~1u)) {
            ly_shex[i].chromatic = x[0]; ly_shex[i].root = x[1] & 127u;
            ly_shex[i].attack = x[2]; ly_shex[i].decay = x[3];
            ly_shex[i].sustain = x[4]; ly_shex[i].release = x[5];
        }
    }
}
BRK_COLD static void ly_scan(void)       /* the sources, checked (after pk_scan) */
{    uint32_t i;
    ly_nl = ly_ns = 0u;
    for (i = 0; i < BRK_LY_SHOTS; i++)
        ly_shex_of(i);
    for (i = 0; !pack_on() && i < BRK_LY_SHOTS; i++) {   /* the pack off: no layer */
        lyS[i].d = 0;
        lyS[i].name[0] = 0;
        if (i < BRK_LY_LOOPS) {
            lyL[i].d = 0;
            lyL[i].name[0] = 0;
        }
    }
    if (!pack_on())
        return;
    for (i = 0; i < BRK_LY_LOOPS; i++) {
        const bank_loop_t *r = ly_lrec(i);
        lyL[i].d = 0;
        lyL[i].name[0] = 0;
        if (r && r->flags & LPF_OVLY && pk_ovly) {   /* its ADPCM: OVLY's */
            lyL[i].d = (const uint8_t *)(pk_ovly + 1);
            lyL[i].len = pk_ovly->len;
        } else if (r && r->data_off < pk_loop_len && (r->len + 1u) / 2u <= pk_loop_len - r->data_off) {
            lyL[i].d = pk_loop + r->data_off;
            lyL[i].len = r->len;
        } else if (!pk_loop && !i && pk_ovly) {   /* 1.7's overlay: L1 */
            lyL[i].d = (const uint8_t *)(pk_ovly + 1);
            lyL[i].len = pk_ovly->len;
            lyL[i].bars = pk_ovly->bars;
            ly_name(lyL[i].name, "OVERLAY");
        }
        if (r && lyL[i].d) {
            lyL[i].bars = r->bars;
            ly_name(lyL[i].name, r->name);
        }
        if (lyL[i].d && lyL[i].bars && lyL[i].len >= 64u)
            ly_nl = i + 1u;
        else
            lyL[i].d = 0;
    }
    for (i = 0; i < BRK_LY_SHOTS; i++) {
        const bank_shot_t *r = ly_srec(i);
        lyS[i].d = 0;
        lyS[i].name[0] = 0;
        if (r && r->len >= 2u && r->data_off < pk_shot_len && (r->len + 1u) / 2u <= pk_shot_len - r->data_off) {
            lyS[i].d = pk_shot + r->data_off;
            lyS[i].len = r->len;
            lyS[i].rate = r->rate;
            lyS[i].bpm = r->bpm_x100;
            ly_name(lyS[i].name, r->name);
            ly_ns = i + 1u;
        }
    }
}
/* loop i's and shot i's settings as the pack has them (ly_from_pack; SEL + a knob on ARP: one back, LY-022) */
BRK_COLD static void ly_lset_of(uint32_t i, ly_lset_t *l)
{
    const bank_loop_t *r = ly_lrec(i);
    l->level = r ? (r->level > 100u ? 100u : r->level) : 100u;
    l->filter = r ? (int8_t)(r->filter < -50 ? -50 : r->filter > 50 ? 50 : r->filter) : 0;
    l->quant = r ? (uint8_t)(r->quant % LYQ_N) : LYQ_BAR;
    l->wstart = r ? r->wstart : 0u;
    l->wbars = r ? r->wbars : 0u;
    /* AUTO: L1 (the overlay) always, so an installed pack plays its overlay from PLAY with no key; the others as the
     * pack has them */
    l->au = r ? (uint8_t)(!i || (r->flags & LPF_AUTO) != 0u) : (uint8_t)(!pk_loop && !i && pk_ovly);
    l->rsv[0] = r && r->rsv ? (uint8_t)((r->rsv - 1u) & 3u) : (uint8_t)i;   /* its group (LY-004): A-D, else its own */
    l->rsv[1] = 0u;
}
BRK_COLD static void ly_sset_of(uint32_t i, ly_sset_t *t)
{
    const bank_shot_t *r = ly_srec(i);
    t->level = r ? (r->level > 100u ? 100u : r->level) : 100u;
    t->mode = r ? (uint8_t)(r->mode % SHM_N) : SHM_ONE;
    t->choke = r ? (uint8_t)(r->choke > 4u ? 0u : r->choke) : 0u;
    t->quant = r ? (uint8_t)(r->quant % SHQ_N) : SHQ_NOW;
    t->pitch = r ? (int8_t)(r->pitch < -24 ? -24 : r->pitch > 24 ? 24 : r->pitch) : 0;
    t->decay = r ? (uint8_t)(r->decay & 31u) : 0u;
    t->cut = r ? (uint8_t)(r->flags & SHF_CUT) : 0u;
    t->rsv = 0u;
    ly_shex_of(i);
}
/* the layer's settings, pads and keys as they may come from outside (PUTSET): each in its range */
BRK_COLD static void ly_sane(void)
{
    uint32_t i;
    mq.ly_pads = mq.ly_pads ? 1u : 0u;
    for (i = 0; i < BRK_LY_LOOPS; i++) {
        ly_lset_t *l = &mq.lset[i];
        l->level = l->level > 100u ? 100u : l->level;
        l->filter = (int8_t)(l->filter < -50 ? -50 : l->filter > 50 ? 50 : l->filter);
        l->quant %= LYQ_N;
        l->wstart &= 15u;
        l->wbars = l->wbars > 16u ? 16u : l->wbars;
        l->au &= 1u;
        l->rsv[0] &= 3u;
        l->rsv[1] = 0u;
    }
    for (i = 0; i < BRK_LY_SHOTS; i++) {
        ly_sset_t *t = &mq.sset[i];
        t->level = t->level > 100u ? 100u : t->level;
        t->mode %= SHM_N;
        t->choke = t->choke > 4u ? 0u : t->choke;
        t->quant %= SHQ_N;
        t->pitch = (int8_t)(t->pitch < -24 ? -24 : t->pitch > 24 ? 24 : t->pitch);
        t->decay &= 31u;
        t->cut &= 1u;
        t->rsv = 0u;
    }
    for (i = 0; i < NPFX; i++) {
        uint32_t k;
        brk_fxslot_t *f = &mq.pfx[i];
        if (f->type >= BRK_NFXT || f->type == FXT_MBCOMP)
            f->type = FXT_EMPTY;
        f->on &= 1u;
        f->rsv[0] = (uint8_t)(f->rsv[0] < PAD_TO_N ? f->rsv[0] : PAD_TO_MIX);
        f->rsv[1] = 0u;
        for (k = 0; k < 3u; k++)         /* (the settings 0..1, a NaN none of them) */
            f->p[k] = f->p[k] >= 0.0f && f->p[k] <= 1.0f ? f->p[k] : f->p[k] > 1.0f ? 1.0f : 0.0f;
        f->mix = f->mix >= 0.0f && f->mix <= 1.0f ? f->mix : f->mix > 1.0f ? 1.0f : 0.0f;
        for (k = 0; k < BRK_FXX; k++)
            mq.pfxx[i].x[k] = mq.pfxx[i].x[k] >= 0.0f && mq.pfxx[i].x[k] <= 1.0f ? mq.pfxx[i].x[k]
                              : mq.pfxx[i].x[k] > 1.0f ? 1.0f : 0.0f;
        if (mq.ly_key[i] > BRK_LY_SHOTS)
            mq.ly_key[i] = 0u;
    }
}
BRK_COLD static void ly_from_pack(void)  /* the layer's settings and the effect pads as the pack has them */
{
    uint32_t i, k;
    for (i = 0; i < BRK_LY_LOOPS; i++)
        ly_lset_of(i, &mq.lset[i]);
    for (i = 0; i < BRK_LY_SHOTS; i++)
        ly_sset_of(i, &mq.sset[i]);
    for (i = 0; i < NPFX; i++)
        mq.ly_key[i] = 0u;               /* (the keys: the pack's map) */
    mq.ly_pads = pk_pads != 0;
    mq.ly_rsv[1] = 0u;                   /* its first theme, */
    mq.ly_rsv[2] = 0u;                   /* and on */
    for (i = 0; pk_pads && i < NPFX; i++) {   /* PADS: each pad's slot, then its extras (an effect it can't be: empty) */
        const uint8_t *q = pk_pads + i * (sizeof(brk_fxslot_t) + sizeof(brk_fxx_t));
        for (k = 0; k < sizeof(brk_fxslot_t); k++)
            ((uint8_t *)&mq.pfx[i])[k] = q[k];
        for (k = 0; k < sizeof(brk_fxx_t); k++)
            ((uint8_t *)&mq.pfxx[i])[k] = q[sizeof(brk_fxslot_t) + k];
        if (mq.pfx[i].type >= BRK_NFXT || mq.pfx[i].type == FXT_MBCOMP)
            mq.pfx[i].type = FXT_EMPTY;
        if (mq.pfx[i].rsv[0] >= PAD_TO_N)
            mq.pfx[i].rsv[0] = PAD_TO_MIX;
    }
}
static uint32_t ly_lcfg(uint32_t i)
{
    const ly_lset_t *l = &mq.lset[i % BRK_LY_LOOPS];
    uint32_t wb = l->wbars ? l->wbars : 16u;
    return BRK_LY_LCFG_G(l->level, l->filter, l->wstart & 15u, wb > 16u ? 16u : wb, l->quant & 3u, l->au & 1u, l->rsv[0] & 3u);
}
static uint32_t ly_scfg(uint32_t i)
{
    const ly_sset_t *t = &mq.sset[i % BRK_LY_SHOTS];
    return BRK_LY_SCFG(t->level, t->pitch, t->decay & 31u, t->mode % SHM_N, t->choke & 7u, t->quant % SHQ_N,
                       t->cut & 1u);
}
BRK_COLD static void ly_apply(void)      /* the layer to the engine: the sources, their settings, the voices */
{
    uint32_t i;
    for (i = 0; i < BRK_LY_LOOPS; i++) {
        brk_ly_loop_cfg_ctx(ch_engine, i, ly_lcfg(i));
        brk_ly_loop_ctx(ch_engine, i, lyL[i].d, lyL[i].len, lyL[i].bars);
    }
    for (i = 0; i < BRK_LY_SHOTS; i++) {
        brk_ly_shot_cfg_ctx(ch_engine, i, ly_scfg(i));
        brk_ly_shot_instrument_ctx(ch_engine, i, ly_shex[i].chromatic, ly_shex[i].root, ly_shex[i].attack, ly_shex[i].decay,
                              ly_shex[i].sustain, ly_shex[i].release);
        brk_ly_shot_ctx(ch_engine, i, lyS[i].d, lyS[i].len, lyS[i].rate, lyS[i].bpm);
    }
    brk_ly_voices_ctx(ch_engine, set.ly_lv ? set.ly_lv : 1u, set.ly_sv ? set.ly_sv : 3u);
}
static void arp_pads_changed(void);      /* (ui/arp.c: the pads' table changed: the held and latched ones let go) */
/* the ARP page's effect pads (D5): the pack's while it is on, when it brought its own; else the FM-1's */
static int pfx_pack(void) { return mq.ly_pads && pack_on(); }
static brk_fxslot_t *pfx_at(uint32_t i) { return pfx_pack() ? &mq.pfx[i % NPFX] : &set.pfx[i % NPFX]; }
static brk_fxx_t *pfxx_at(uint32_t i) { return pfx_pack() ? &mq.pfxx[i % NPFX] : &set.pfxx[i % NPFX]; }
/* what black key i plays on ARP (KMAP, docs/PRD_LAYER.md 3.7): BKK_*, its loop or shot in *at. The pack's map
 * while the pack is on; a key it doesn't set, sets to something the pack hasn't got, or no map at all: its effect pad */
static uint32_t bk_kind(uint32_t i, uint32_t *at)
{
    const uint8_t *e = pk_kmap && pack_on() && i < NPFX ? pk_kmap + 4u * i : 0;
    uint32_t k = e ? e[0] : BKK_FX, x = e ? e[1] : 0u;
    if ((k == BKK_LOOP || k == BKK_SHOT) && mq.ly_key[i])   /* PRESETS gave it another of its kind (LY-021) */
        x = mq.ly_key[i] - 1u;
    if ((k == BKK_LOOP && !(x < BRK_LY_LOOPS && lyL[x].d)) || (k == BKK_SHOT && !(x < BRK_LY_SHOTS && lyS[x].d)) ||
        k == BKK_FILL || k >= BKK_N)   /* (FILL: a MATHCORE scene until 6 Dec 2026: the key's pad now) */
        k = BKK_FX;
    *at = k == BKK_FX ? i : x;
    return k;
}
/* the pack's sound and patterns (1.11, docs/PRD_PACKS.md §3.5: FXCH, SLCE, PATN), each checked, when another pack
 * comes in: the FX chain, the slices and the pads' settings into the settings, the recordings into the patterns.
 * From then on they are the user's (SAVE keeps them; a pack without them leaves the FM-1's own). 1: something set */
static float snd_f(float v, float lo, float hi) { return v >= lo && v <= hi ? v : v > hi ? hi : lo; }   /* (NaN: lo) */
static void rp_release(void);
BRK_COLD static int snd_from_pack(void)
{
    uint32_t i, k;
    int any = 0;
    if (pk_fxch) {
        const uint8_t *q = pk_fxch;
        for (k = 0; k < sizeof(brk_fx_t); k++)
            ((uint8_t *)&set.fx)[k] = *q++;
        for (k = 0; k < sizeof set.mbc; k++)
            ((uint8_t *)set.mbc)[k] = *q++;
        for (k = 0; k < sizeof set.fxx; k++)
            ((uint8_t *)set.fxx)[k] = *q++;
        for (k = 0; k < sizeof set.fx_ext; k++)   /* (slots 5 and 6) */
            ((uint8_t *)set.fx_ext)[k] = *q++;
        for (k = 0; k < sizeof set.mbc_ext; k++)
            ((uint8_t *)set.mbc_ext)[k] = *q++;
        for (k = 0; k < sizeof set.fxx_ext; k++)
            ((uint8_t *)set.fxx_ext)[k] = *q++;
        for (i = 0; i < BRK_FX_SLOTS; i++) {     /* (chs, chm, chx: the first four in brk_fx_t, 5 and 6 at the end) */
            brk_fxslot_t *f = chs(i);
            brk_mbc_t *mb = chm(i);
            float *m = (float *)mb;
            if (f->type >= BRK_NFXT)
                f->type = FXT_EMPTY;
            f->on &= 1u;
            for (k = 0; k < 3u; k++)
                f->p[k] = snd_f(f->p[k], 0.0f, 1.0f);
            f->mix = snd_f(f->mix, 0.0f, 1.0f);
            for (k = 0; k < offsetof(brk_mbc_t, solo) / sizeof(float); k++)
                m[k] = snd_f(m[k], 0.0f, 1.0f);
            if (mb->solo > MB_BANDS)
                mb->solo = 0u;
            for (k = 0; k < BRK_FXX; k++)
                chx(i)->x[k] = snd_f(chx(i)->x[k], 0.0f, 1.0f);
        }
        set.fx.wet = snd_f(set.fx.wet, 0.0f, 1.0f);
        set.fx.dj = snd_f(set.fx.dj, -1.0f, 1.0f);
        set.fx.flt_target = snd_f(set.fx.flt_target, -1.0f, 1.0f);
        set.fx.flt_res = snd_f(set.fx.flt_res, 0.0f, 0.95f);
        set.fx.flt_speed = snd_f(set.fx.flt_speed, 0.0f, 1.0f);
        set.fx.dub_div = (uint8_t)(set.fx.dub_div < BRK_DUB_DIVS ? set.fx.dub_div : 0u);
        set.fx.dub_fb = snd_f(set.fx.dub_fb, 0.0f, 0.95f);
        set.fx.dub_tone = snd_f(set.fx.dub_tone, 0.0f, 1.0f);
        set.fx.dub_mix = snd_f(set.fx.dub_mix, 0.0f, 1.0f);
        if (pk_fxch_len == SND_FX_BYTES && q[0] == 1u) {
            uint32_t j;
            set.dub_schema = *q++;
            for (j = 0; j < BRK_DUB_PARAM_INSTANCES; j++)
                set.dub_preset[j] = *q++;
            for (j = 0; j < BRK_DUB_PARAM_INSTANCES; j++) {
                brk_dub_params_t dp;
                for (i = 0; i < sizeof dp; i++)
                    ((uint8_t *)&dp)[i] = *q++;
                dub_put(j, &dp);
            }
            dub_sanitize(0);
        } else {
            for (i = 0; i < BRK_DUB_PARAM_INSTANCES; i++)
                dub_slot_from_legacy(i);
        }
        {                                /* a pack's chain is one line of six: on bus A, and the sources on a bus with it */
            uint8_t was[BRK_SRC];
            memcpy(was, set.fxb.src, sizeof was);
            brk_fx_buses_from_route(&set.fxb, (const uint8_t[BRK_SRC]){0});
            for (i = 0; i < BRK_SRC; i++)
                if (was[i] >= BRK_BUSES)
                    set.fxb.src[i] = BRK_BUSES;
        }
        any = 1;
    }
    if (pk_slce) {
        const uint8_t *q = pk_slce;
        brk_padset_t *d = &set.pads;
        for (k = 0; k < sizeof set.keys; k++)
            ((uint8_t *)set.keys)[k] = *q++;
        for (k = 0; k < sizeof set.slx; k++)
            ((uint8_t *)set.slx)[k] = *q++;
        if (pk_slce_len == SND_SL_LEGACY_BYTES) {
            for (k = 0; k < 48u; k++)
                ((uint8_t *)d)[k] = *q++;
            for (i = 0; i < 3u; i++) {
                d->roll[i].level = d->roll_level ? d->roll_level : 100u;
                d->roll[i].rsv[0] = d->roll[i].rsv[1] = d->roll[i].rsv[2] = 0u;
                d->roll[i].decay = d->roll_decay;
                d->roll[i].pitch = d->roll_pitch;
            }
        } else {
            for (k = 0; k < sizeof set.pads; k++)
                ((uint8_t *)d)[k] = *q++;
        }
        for (i = 0; i < BRK_KEYS; i++) {
            brk_keyset_t *e = &set.keys[i];
            brk_slicefx_t *x = &set.slx[i];
            e->len = (uint8_t)(e->len < BRK_KEY_LENS ? e->len : 3u);
            e->pitch = (int8_t)(e->pitch < -12 ? -12 : e->pitch > 12 ? 12 : e->pitch);
            e->start &= 15u;
            e->mode = (uint8_t)(e->mode < BRK_KEY_MODES ? e->mode : KEY_LOOP);
            if (x->type >= BRK_SLX)
                x->type = SLX_OFF;
            x->amount = (uint8_t)(x->amount <= 100u ? x->amount : 100u);
            x->tone = (uint8_t)(x->tone <= 100u ? x->tone : 100u);
            x->level = (uint8_t)(x->level <= 100u ? x->level : 100u);
        }
        for (k = 0; k < 3u; k++)
            d->roll_div[k] = (uint8_t)(d->roll_div[k] < BRK_ROLL_DIVS ? d->roll_div[k] : 1u + k);
        d->dbl_mode = (uint8_t)(d->dbl_mode < BRK_DBL_MODES ? d->dbl_mode : DBL_CHOP);
        d->gate_div = (uint8_t)(d->gate_div < BRK_GATE_DIVS ? d->gate_div : 1u);
        d->roll_level = (uint8_t)(d->roll_level >= 5u && d->roll_level <= 100u ? d->roll_level : 100u);
        for (i = 0; i < 3u; i++) {
            d->roll[i].level = (uint8_t)(d->roll[i].level >= 5u && d->roll[i].level <= 100u ? d->roll[i].level : 100u);
            d->roll[i].decay = snd_f(d->roll[i].decay, -0.9f, 0.9f);
            d->roll[i].pitch = snd_f(d->roll[i].pitch, -12.0f, 12.0f);
        }
        d->dbl_rate = (uint8_t)(d->dbl_rate < BRK_DBL_RATES ? d->dbl_rate : 0u);
        d->stop_mode = (uint8_t)(d->stop_mode < BRK_STOP_MODES ? d->stop_mode : STOP_TAPE);
        d->roll_decay = snd_f(d->roll_decay, -0.9f, 0.9f);
        d->roll_pitch = snd_f(d->roll_pitch, -12.0f, 12.0f);
        d->rev_speed = snd_f(d->rev_speed, 0.5f, 2.0f);
        d->dbl_pitch = snd_f(d->dbl_pitch, -12.0f, 12.0f);
        d->half_speed = snd_f(d->half_speed, 0.25f, 0.75f);
        d->stop_beats = snd_f(d->stop_beats, 0.25f, 4.0f);
        d->spin_steps = snd_f(d->spin_steps, 0.25f, 8.0f);
        d->gate_len = snd_f(d->gate_len, 0.1f, 0.9f);
        d->rnd_amount = snd_f(d->rnd_amount, 0.0f, 1.0f);
        d->rnd_pitch = snd_f(d->rnd_pitch, 0.0f, 12.0f);
        any = 1;
    }
    if (pk_patn) {                       /* the table, checked as RECDONE checks it, then its events */
        const uint8_t *q = pk_patn;
        uint32_t nev = rd32le(q + 4u);
        int ok = rd32le(q) == PAT_MAGIC && nev <= RC_SLOTS && sizeof pats + nev * sizeof(rc_ev_t) <= pk_patn_len;
        for (i = 0; ok && i < NPAT; i++) {
            const uint8_t *e = q + 16u + sizeof(pat_t) * i;
            uint32_t first = (uint32_t)(e[0] | e[1] << 8), n = (uint32_t)(e[2] | e[3] << 8);
            ok = first + n <= nev && e[4] <= RC_BARS_MAX && (e[5] < NPAT || e[5] == RC_SELF);
        }
        if (ok) {
            rp_release();
            rc_bin.on = 0u;
            for (k = 0; k < sizeof pats; k++)
                ((uint8_t *)&pats)[k] = q[k];
            for (k = 0; k < nev * sizeof(rc_ev_t); k++)
                ((uint8_t *)rc_ev)[k] = q[sizeof pats + k];
            rc_dirty = 1u;
            any = 1;
        }
    }
    if (any)
        set_dirty = 1u;
    return any;
}
static void pack_runtime_apply(void);    /* apply the pack's visuals and layer on every break path */

static void pk_take(void)                /* the pack's loop settings, layer and pads */
{
    uint8_t sig = (uint8_t)(1u | (pk_loop != 0) << 1 | (pk_shot != 0) << 2 | (pk_pads != 0) << 3 | (pk_ovly != 0) << 4);
    int core = pk_core(), boot = ly_init;
    if (core || boot || mq.ly_rsv[0] != sig)   /* (a pack's banks come one by one: its layer as it lands) */
        ly_from_pack();
    if (core && n_user)                  /* another pack: ARP shows it */
        pk_fresh = 1u;
    if (core && n_user && snd_from_pack() && !boot) {   /* its sound and patterns (at power-on app_init applies them) */
        settings_apply();
        pat_apply();
    }
    mq.ly_rsv[0] = sig;
    ly_scan();                           /* (on or off as kept with it) */
    if (boot && !core)                   /* (a save without the layer: the pack's, nothing new to write) */
        mq_saved = crc32_of((const uint8_t *)&mq, sizeof mq);
    ly_init = 0u;
    ly_apply();
    pack_runtime_apply();             /* activate immediately after the pack's chunks have been scanned */
    arp_pads_changed();
}

static void theme_apply(uint32_t pack)
{
    const uint8_t *t = th_prev_on ? th_prev : pack && pk_them ? pk_them + 16u * pk_theme() : 0;
    uint32_t k;
    uint16_t c[8];
    if (!t && !th_pack)
        return;
    if (t) {
        for (k = 0; k < 8u; k++)
            c[k] = (uint16_t)(t[2u * k] | t[2u * k + 1u] << 8);   /* bg panel text dim hi mid wave warn */
        th_bg = c[0];
        pal[0] = c[1];                   /* rules: the panel */
        pal[1] = c[3];                   /* inactive */
        pal[2] = c[2];                   /* labels: the text */
        pal[3] = c[5];                   /* secondary: mid */
        pal[4] = c[4];                   /* values, curves: hi */
        th_block = c[1];
        th_block_hi = c[6];
        th_warn = c[7];
    } else {
        palette_set(APP_PALETTE);
        th_bg = 0u;
        th_block = RGB(24, 24, 30);
        th_block_hi = RGB(255, 184, 70);
        th_warn = RGB(255, 104, 72);
    }
    th_pack = t != 0;
    th_dirty = 1u;
}

/* One activation path for ordinary breaks and split-composed breaks. A split is a different audio descriptor,
 * not a different pack: never let its early return skip the pack's theme, pads or overlay. */
static void pack_runtime_apply(void)
{
    static int pw = -1;
    theme_apply(pack_on());
    if (pfx_pack() != pw) {
        pw = pfx_pack();
        arp_pads_changed();
    }
    brk_overlay_on_ctx(ch_engine, pack_on());
}

/* the Slice Map as the pack says (PS-004): a role set by hand wins over the one heard */
static void slot_roles(uint32_t i, const brk_break_t *b)
{
    const bank_sset_t *ss = sset_of(i);
    uint32_t k;
    if (!ss || !b)
        return;
    for (k = 0; k < b->nslices && k < BRK_MAX_SLICES; k++) {
        uint8_t r = ss->roles[tile_src[k] & 31u];
        if (r != 0xFFu)
            roles_now[k] = r & 15u;
    }
}

/* break i's slot and its bank: the pack first, then the bank built into the image */
static const bank_slot_t *slot_of(uint32_t i, const uint8_t **bank)
{
    uint32_t k;
    *bank = 0;
    for (k = 0; k < PK_BANKS; k++) {
        if (i < pk_n[k]) {
            *bank = plat_data(PK_BASE[k]);
            return bank_check(*bank, PK_CAP(k), i);
        }
        i -= pk_n[k];
    }
#if CH_HAVE_BANK
    *bank = CH_BANK;
    return bank_check(CH_BANK, CH_BANK_SIZE, i);
#else
    return 0;
#endif
}

/* the breaks: the pack's, the bank's (no bank, no breaks: silence, nothing synthesised in their place) */
static void breaks_count(void)
{
    const uint8_t *bk;
    pk_scan();
    ly_scan();                           /* the pack's loops and shots (to the engine: pk_take's ly_apply) */
    n_breaks = 0u;
    while (n_breaks < BANK_SLOTS && slot_of(n_user + n_breaks, &bk))
        n_breaks++;
    n_breaks += n_user;
}

/* The built-in bank no longer contains THE WORM (old slot 2). Preserve saved sounds and takes:
 * old WORM and THINK both resolve to THINK; later built-in slots move down by one. Pack slots stay put. */
static uint32_t break_schema_index(uint32_t old)
{
    uint32_t bank;
    if (old < n_user)
        return old;
    bank = old - n_user;
    if (bank == 2u || bank == 3u)
        bank = 2u;
    else if (bank > 3u)
        bank--;
    return n_user + bank;
}

/* break i's name, for the screen before it is in */
static const char *break_name(uint32_t i)
{
    static char t[13];
    const uint8_t *bk;
    const bank_slot_t *s = slot_of(i, &bk);
    uint32_t k;
    for (k = 0; k < 12u; k++)
        t[k] = s ? s->name[k] : 0;
    t[12] = 0;
    return s ? t : "NO BREAK";
}

/* the split (PRD S-030): break B's number */
static uint32_t split_b_of(uint32_t a)
{
    uint32_t b = set.split_b ? set.split_b - 1u : a + 1u;
    return b < n_breaks ? b : n_user < n_breaks ? n_user : 0u;
}
/* break B a step on (d > 0) or back: never A itself (a split of a break with itself is that break) */
static uint8_t split_b_step(int32_t d)
{
    uint32_t n = n_breaks, b = split_b_of(set.brk), k;
    for (k = 0; k < 2u; k++) {
        b = (b + (d > 0 ? 1u : n - 1u)) % n;
        if (b != set.brk || n < 2u)
            break;
    }
    return (uint8_t)(b + 1u);
}

/* bar `bar` of a slot (its first n samples, n = a bar) decoded into dst; the bars before it are decoded over dst and
 * forgotten (IMA ADPCM only reads forwards). from: where the bar begins in the slot */
static uint32_t bar_decode(const uint8_t *bk, const bank_slot_t *s, uint32_t bar, int16_t *dst, uint32_t n,
                           uint32_t *from)
{
    adpcm_state_t st = {0, 0, 0};
    const uint8_t *src = bk + s->data_off;
    uint32_t bars = s->bars ? s->bars : 1u, skip;
    if (bar >= bars)
        bar = bars - 1u;
    skip = *from = (s->len / bars * bar) & ~1u;   /* (even: whole bytes) */
    while (skip) {
        uint32_t k = skip < (n & ~1u) ? skip : n & ~1u;
        adpcm_decode(&st, src, dst, k);
        src += k / 2u;
        skip -= k;
    }
    adpcm_decode(&st, src, dst, n);
    return n;
}

/* x * m / n in 32 bits: as integers while x * m fits (every split before 1.9), else in float */
static uint32_t split_scale(uint32_t x, uint32_t m, uint32_t n)
{
    return x <= 0xFFFFFFFFu / (m ? m : 1u) ? x * m / n : (uint32_t)((float)x * ((float)m / (float)n));
}

/* the split's half of a slot: its slices in the bar, re-based to `base` and scaled from the bar's n samples to m,
 * at most 16; into d->slice from k, and (src, when given) where each begins in the bar. Returns the count */
static uint32_t split_slices(const bank_slot_t *s, uint32_t bar, uint32_t from, uint32_t n, uint32_t m,
                             uint32_t base, brk_break_t *d, uint32_t k, uint32_t *src)
{
    uint32_t bars = s->bars ? s->bars : 1u, j0, j1, st, j, c = 0u;
    if (bar >= bars)
        bar = bars - 1u;
    j0 = s->nslices * bar / bars;
    j1 = s->nslices * (bar + 1u) / bars;
    st = (j1 - j0 + 15u) / 16u;          /* (a 32-slice bar: every other marker) */
    for (j = j0; j < j1; j += st) {
        uint32_t at = c && s->slice[j] > from ? s->slice[j] - from : 0u;
        uint32_t x = split_scale(at, m, n) + base;
        if (c && x <= d->slice[k + c - 1u])
            continue;                    /* (markers that met when scaled) */
        if (x >= base + m)
            break;
        if (src)
            src[c] = at;
        d->slice[k + c++] = x;
    }
    return c;
}

/* the split's MODE (K1, PRD S-035..S-039) and break B's tempo (SEL + K2, S-040) */
enum { SPM_BAR, SPM_BEAT, SPM_ROLES, SPM_PHRASE, SPM_ROULETTE, SPM_N };
enum { SPT_FIT, SPT_KEEP, SPT_MIDDLE, SPT_BLEAD, SPT_N };
#define SPG_AUTO BRK_SP_AUTO
static const uint8_t SPM_OPTS[SPM_N] = {1u, 3u, 4u, 4u, 3u};   /* each mode's options (SEL + K1) */
static const uint8_t SP_GRID[3] = {4u, 2u, 8u};                 /* BEAT: 1/4, 1/2, 1/8 of the bar take turns */
static const uint8_t SP_ROLES[4] = {1u << ROLE_SNARE, 1u << ROLE_KICK, 1u << ROLE_HAT,
                                    1u << ROLE_KICK | 1u << ROLE_SNARE};
static const uint16_t SP_PHRASE[4][2] = {{0x8u, 4u}, {0xCu, 4u}, {0x2u, 4u}, {0x80u, 8u}};   /* AAAB AABB ABAA 7+1 */
static const uint8_t SP_EVERY[3] = {8u, 4u, 16u};               /* ROULETTE: a new B every n bars */
static uint32_t split_mode_now(void) { return set.split_mode < SPM_N ? set.split_mode : SPM_BAR; }
static uint32_t split_opt_now(void)
{
    uint32_t m = split_mode_now();
    return set.split_opt < SPM_OPTS[m] ? set.split_opt : 0u;
}

/* the bar the two share, in A's samples (B TEMPO, S-040): A's (FIT, KEEP PITCH), B's (B LEADS) or between. 0: as
 * A's, when the other doesn't fit the buffer */
static uint32_t split_len(const bank_slot_t *sa, const bank_slot_t *sb, uint32_t la, uint32_t lb)
{
    float lbr = (float)lb * (float)sa->rate / (float)(sb->rate ? sb->rate : sa->rate);
    uint32_t L = set.split_tempo == SPT_BLEAD ? (uint32_t)lbr : set.split_tempo == SPT_MIDDLE
                 ? (uint32_t)(0.5f * ((float)la + lbr)) : la;
    if (L == la)
        return la;
    if (L < 64u || 2u * L + 8u > CH_PCM_MAX || L + lb + 6u + lb / L > CH_PCM_MAX || lb > 7u * L)
        return la;
    return L;
}

/* the split: bar 1 of break a, then bar 2 of break b repitched to a's bar's length (it plays in a's tempo), in
 * pcm_a; then the MODE's layout (BEAT, ROLES) and B's own pitch, level and tempo. b's bar is decoded to pcm_a's end,
 * then read forwards into place behind a's: the reads stay ahead of the writes (la + lb + 4 <= CH_PCM_MAX). BAR at
 * B's 0 st, FIT: 1.5's split, but for the seams' fades. 0: one isn't in the bank */
static const brk_break_t *split_load(uint32_t a, uint32_t b, brk_break_t *d)
{
    const uint8_t *ka, *kb;
    const bank_slot_t *sa = slot_of(a, &ka), *sb = slot_of(b, &kb);
    uint32_t la, lb, L, fa, fb, o, k, na, nb, sp[17], tp[17], mode = split_mode_now();
    int16_t *raw;
    float r, pos, inc;
    int chop;
    if (!sa || !sb)
        return 0;
    la = sa->len / (sa->bars ? sa->bars : 1u);
    lb = sb->len / (sb->bars ? sb->bars : 1u);
    if (la > (CH_PCM_MAX - 8u) / 2u)
        la = (CH_PCM_MAX - 8u) / 2u;     /* (a few samples off the slowest: nothing to hear, the steps re-cut it) */
    if (la + lb + 6u + lb / la > CH_PCM_MAX)
        lb = CH_PCM_MAX - 6u - la - 2u;
    if (la < 64u || lb < 64u || lb > 7u * la)
        return 0;                        /* (r < 8: the reads stay ahead of the writes to the end) */
    L = split_len(sa, sb, la, lb);
    bar_decode(ka, sa, set.split_bars & 1u, pcm_a, la, &fa);
    raw = pcm_a + CH_PCM_MAX - lb;
    bar_decode(kb, sb, (set.split_bars >> 1) & 1u, raw, lb, &fb);
    if (L < la)
        brk_sp_resample(pcm_a, la, L);   /* (shorter: before B's place covers its end) */
    na = split_slices(sa, set.split_bars & 1u, fa, la, L, 0u, d, 0u, 0);
    nb = split_slices(sb, (set.split_bars >> 1) & 1u, fb, lb, L, L, d, na, sp);
    for (k = 0; k < nb; k++)
        tp[k] = d->slice[na + k] - L;
    sp[nb] = lb;
    tp[nb] = L;
    inc = (set.split_tempo == SPT_KEEP ? (float)sb->rate / (float)sa->rate : (float)lb / (float)L) *
          brk_exp2f_c((float)set.split_pitch * (1.0f / 12.0f));
    chop = set.split_tempo == SPT_KEEP || set.split_pitch;
    for (k = 0; chop && k < nb; k++)     /* (its writes stay below what is still to read) */
        if (L + tp[k + 1u] + 4u > CH_PCM_MAX - lb + sp[k])
            chop = 0;
    if (chop)
        brk_sp_chop(pcm_a + L, raw, sp, tp, nb, inc);
    else {
        r = (float)lb / (float)L;
        for (o = 0, pos = 0.0f; o < L; o++, pos = (float)o * r) {   /* 4-point Hermite, as the voices read */
            int32_t i = (int32_t)pos, y;
            float t = pos - (float)i, xm = (float)raw[i > 0 ? i - 1 : 0], x0 = (float)raw[i];
            float x1 = (float)raw[(uint32_t)i + 1u < lb ? i + 1 : i], x2 = (float)raw[(uint32_t)i + 2u < lb ? i + 2 : i];
            float c1 = 0.5f * (x1 - xm), c2 = xm - 2.5f * x0 + 2.0f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm) + 1.5f * (x0 - x1);
            y = (int32_t)(((c3 * t + c2) * t + c1) * t + x0);
            pcm_a[L + o] = (int16_t)(y > 32767 ? 32767 : y < -32768 ? -32768 : y);
        }
    }
    if (L > la)
        brk_sp_resample(pcm_a, la, L);   /* (longer: B is in place behind where A ends) */
    brk_sp_level(pcm_a, L, set.split_gain);   /* B's level: its dB, or AUTO (A's) */
    d->pcm = pcm_a;
    d->len = 2u * L;
    d->rate = sa->rate;
    d->bpm_x100 = split_scale(sa->bpm_x100, la, L);   /* (two bars of the bar they share: A's tempo, or B's) */
    d->bars = 2u;
    d->nslices = na + nb;
    d->slice[na + nb] = 2u * L;
    d->split = na;
    {                                    /* where each slice's audio is from: by half to start with */
        uint32_t *fb = d == &brk_cur[1] ? &sp_from[1] : &sp_from[0];
        *fb = 0u;
        for (k = na; k < na + nb && k < BRK_MAX_SLICES; k++)
            *fb |= 1u << k;
    }
    if (mode == SPM_BEAT) {
        d->split = brk_sp_beats(pcm_a, d, L, SP_GRID[split_opt_now()]);
        {                                /* (the parts that took turns: their audio is the other's) */
            uint32_t *fb = d == &brk_cur[1] ? &sp_from[1] : &sp_from[0], g = SP_GRID[split_opt_now()];
            *fb = 0u;
            for (k = 0; k < d->nslices && k < BRK_MAX_SLICES; k++) {
                uint32_t x = d->slice[k], in = x >= L, at = in ? x - L : x;
                if (in ^ ((at * g / L) & 1u))
                    *fb |= 1u << k;
            }
        }
    } else {
        if (mode == SPM_ROLES) {
            uint8_t ro[BRK_MAX_SLICES];
            roles_hear(d, ro);        /* (the Slice Map of the two bars as they are) */
            {                            /* the slices brk_sp_roles swaps (or fills from a swapped one) change sides */
                uint32_t *fb = d == &brk_cur[1] ? &sp_from[1] : &sp_from[0], r, done = 0u, mask = SP_ROLES[split_opt_now()];
                for (r = 0; r < N_ROLES; r++) {
                    uint32_t a = 0u, bb = 0u, nA = 0u, nB = 0u;
                    if (!(mask >> r & 1u))
                        continue;
                    for (k = 0; k < d->nslices && k < BRK_MAX_SLICES; k++)
                        if (ro[k] >> r & 1u && !(done >> k & 1u)) {
                            if (k < na && nA < 16u)
                                a |= 1u << k, nA++;
                            else if (k >= na && nB < 16u)
                                bb |= 1u << k, nB++;
                        }
                    if (nA && nB) {          /* (one side without the role: both keep theirs, as there) */
                        *fb ^= a | bb;
                        done |= a | bb;
                    }
                }
            }
            brk_sp_roles(pcm_a, d, na, SP_ROLES[split_opt_now()], ro);
        }
        brk_sp_fade(pcm_a + L - BRK_SP_FADE, BRK_SP_FADE, 1);   /* the seams: where A ends, and B round to A */
        brk_sp_fade(pcm_a + 2u * L - BRK_SP_FADE, BRK_SP_FADE, 1);
    }
    for (k = o = 0; o < 5u && sa->name[o] && sa->name[o] != ' '; o++)   /* "AMEN+THINK" */
        d->name[k++] = sa->name[o];
    d->name[k++] = '+';
    for (o = 0; k < 12u && o < 12u && sb->name[o] && sb->name[o] != ' '; o++)
        d->name[k++] = sb->name[o];
    d->name[k] = 0;
    return d;
}

/* the split's PHRASE (S-038) to the render: the half of each bar, with nothing latched; 0 any other mode */
static void split_phrase_apply(void)
{
    uint32_t o = split_opt_now();
    if (set.split && split_mode_now() == SPM_PHRASE)
        brk_phrase_ctx(ch_engine, SP_PHRASE[o][0], SP_PHRASE[o][1]);
    else
        brk_phrase_ctx(ch_engine, 0u, 0u);
}

/* Reserve an unused extent of the existing PCM pool. This is a memory-neutral ping-pong: the outgoing
 * break stays where it is while the incoming break is decoded before the bar line. If both won't fit, the caller
 * takes the established muted path and decodes at pcm_a. */
static int16_t *break_pcm_target(uint32_t len, int *gapless)
{
    const brk_break_t *cur = brk_get_break_ctx(ch_engine);
    uintptr_t base = (uintptr_t)pcm_a, end = base + sizeof(pcm_a), first, last;
    uint32_t bytes = len * (uint32_t)sizeof(int16_t);
    *gapless = 0;
    if (!cur || !cur->pcm || !cur->len)
        return pcm_a;                    /* boot: nothing is reading the pool yet */
    first = (uintptr_t)cur->pcm;
    if (first < base || first >= end) {  /* an external source doesn't occupy this pool */
        *gapless = 1;
        return pcm_a;
    }
    if ((uint32_t)cur->len > (uint32_t)((end - first) / sizeof(int16_t)))
        return 0;                        /* never overwrite a descriptor whose extent is unknown */
    last = first + (uintptr_t)cur->len * sizeof(int16_t);
    if (bytes <= first - base) {
        *gapless = 1;
        return pcm_a;                    /* free space before the playing break */
    }
    if (bytes <= end - last) {
        *gapless = 1;
        return (int16_t *)last;          /* free space after the playing break */
    }
    return 0;
}

static int break_pcm_can_load_gapless(uint32_t i)
{
    const uint8_t *bk;
    const bank_slot_t *s;
    int gapless;
    if (set.split)                       /* split_load lays out two source bars in the full pool */
        return 0;
    s = slot_of(i, &bk);
    return s && s->len >= 2u && s->len <= CH_PCM_MAX && break_pcm_target(s->len, &gapless) && gapless;
}

/* break i into the descriptor the render isn't using. A free extent lets the old break keep playing during decode;
 * otherwise the caller must mute first and the decoder reuses pcm_a. Split mode retains its full-pool layout. */
static uint8_t wave_defer;               /* break_load leaves the screen's picture and the Slice Map to its caller (after
                                          * the swap: break_heard) */
/* the break loaded, looked at and listened to: the screen's picture and its Slice Map (the kicks, snares, hats and the
 * rest). Longer than the load itself, and nothing the sound waits for: a change while playing does it after its swap */
static uint8_t heard_slot;               /* the break break_load loaded (set.brk may be the next one asked by then) */
static void break_heard(const brk_break_t *b)
{
    wave_build(b);
    roles_hear(b, roles_now);
    if (!b->split)
        slot_roles(heard_slot, b);
    brk_roles_ctx(ch_engine, roles_now, BRK_MAX_SLICES);
}

static void slot_head(brk_break_t *d, const bank_slot_t *s, int16_t *pcm)   /* a slot's own numbers into a descriptor */
{
    uint32_t k;
    d->pcm = pcm;
    d->len = s->len;
    d->rate = s->rate;
    d->bpm_x100 = s->bpm_x100;
    d->bars = s->bars;
    d->nslices = s->nslices;
    for (k = 0; k <= s->nslices; k++)
        d->slice[k] = s->slice[k];
    for (k = 0; k < 12u; k++)
        d->name[k] = s->name[k];
    d->name[12] = 0;
    d->split = 0u;
}
static const brk_break_t *break_load(uint32_t i)
{
    const uint8_t *bk;
    const bank_slot_t *s = slot_of(i, &bk);
    brk_break_t *d = brk_get_break_ctx(ch_engine) == &brk_cur[0] ? &brk_cur[1] : &brk_cur[0];
    const brk_break_t *b = 0;
    int gapless = 0;
    int16_t *dst = s ? break_pcm_target(s->len, &gapless) : pcm_a;
    if (!dst)
        dst = pcm_a;                     /* safe only on the existing muted / fill-covered paths */
    pack_runtime_apply();                /* same pack stays active when the split composes a new break */
    split_phrase_apply();                /* (the PHRASE's halves, or none) */
    heard_slot = (uint8_t)i;
    if (s && set.split && split_load(i, split_b_of(i), d)) {
        set.brk = (uint8_t)i;
        if (!wave_defer)
            break_heard(d);
        return d;
    }
    if (s) {
        adpcm_state_t st = {0, 0, 0};
        adpcm_decode(&st, bk + s->data_off, dst, s->len);
        slot_head(d, s, dst);
        slot_apply(d, dst, i);           /* a pack break's own loop, level, tempo, pitch and swing */
        b = d;
    }
    set.brk = (uint8_t)i;
    if (b && !wave_defer)
        break_heard(b);
    /* pack_runtime_apply() above also covers the split path. */
    pitch_push();
    brk_swing_ctx(ch_engine, (float)(slot_swing ? slot_swing : set.swing) * 0.01f);
    return b;
}

/* A break change without a gap (PRD S-002), when the two breaks don't both fit pcm_a. The next break's Slice Map is
 * heard first, straight from the flash (chg_prepare, any time in the bar). At the bar's last 16th it is decoded into
 * pcm_a around what the playing break still reads (its read span: the render's), placed so that part of it is one it
 * won't play for a while (behind where it comes in, or well ahead), and it swaps in on the bar (chg_commit). That
 * part follows the moment the swap is done (chg_finish) and reads as silence until then (brk_guard, never the old
 * break's audio). A hit of the old break that jumps elsewhere in its last 16th hears the new one there: audio, no hole.
 * Not for a split (two bars composed in the whole pool) nor a pack loop's window (tiled from the whole break): those
 * still go quiet just before the bar (brk_change_lead), as short as the load takes, as does no room for it */
#define CHG_PIECE 128u                   /* samples decoded a piece where nothing is written (on the stack) */
static struct {
    uint8_t state;                       /* 0 none, 1 its Slice Map heard (chg_roles), 2 swapped in, a part to come */
    uint8_t slot;
    int32_t gain;                        /* the slot's level x4096, 0 none */
    uint32_t at, end;                    /* the part still to decode (even: whole bytes of the ADPCM) */
    adpcm_state_t st;                    /* the ADPCM at its start */
    const uint8_t *src;
    const brk_break_t *old;
    brk_break_t *d;
    uint8_t roles[BRK_MAX_SLICES];
} chg PLAT_POOL;                         /* (app_init clears it: the pool isn't) */

static int32_t chg_gain_of(uint32_t i)
{
    const bank_sset_t *ss = sset_of(i);
    return ss && ss->gain_db ? (int32_t)(brk_exp2f_c((float)ss->gain_db * 0.16609640f) * 4096.0f) : 0;
}
static void chg_level(int16_t *x, uint32_t n, int32_t g)   /* slot_apply's level, a piece at a time */
{
    uint32_t k;
    if (g)
        for (k = 0; k < n; k++) {
            int32_t v = (x[k] * g) >> 12;
            x[k] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
}
static void chg_decode(adpcm_state_t *st, uint32_t from, uint32_t to, int16_t *dst)   /* samples from..to (from even)
                                          * into dst, or through the stack into nothing (dst 0: the state only) */
{
    int16_t buf[CHG_PIECE];
    uint32_t at;
    if (dst) {
        adpcm_decode(st, chg.src + from / 2u, dst + from, to - from);
        chg_level(dst + from, to - from, chg.gain);
        return;
    }
    for (at = from; at < to; at += CHG_PIECE)
        adpcm_decode(st, chg.src + at / 2u, buf, to - at < CHG_PIECE ? to - at : CHG_PIECE);
}

static int chg_can(uint32_t i)
{
    const uint8_t *bk;
    const bank_slot_t *s = slot_of(i, &bk);
    const bank_sset_t *ss = sset_of(i);
    if (set.split || !s || s->len < 2u || s->len > CH_PCM_MAX)
        return 0;
    if (ss && ss->loop_steps && ss->loop_steps < 32u && !(32u % ss->loop_steps) &&
        s->len * ss->loop_steps / 32u >= 64u)
        return 0;                        /* (slot_window would tile it from the whole break) */
    return 1;
}

/* break i's descriptor (the one the render isn't using) and its Slice Map, from the flash: nothing in pcm_a moves */
static int chg_prepare(uint32_t i)
{
    const uint8_t *bk;
    const bank_slot_t *s = slot_of(i, &bk);
    const bank_sset_t *ss = sset_of(i);
    brk_break_t *d = brk_get_break_ctx(ch_engine) == &brk_cur[0] ? &brk_cur[1] : &brk_cur[0];
    roles_acc_t a;
    int16_t buf[CHG_PIECE];
    adpcm_state_t st = {0, 0, 0};
    uint32_t at;
    if (!s || !chg_can(i))
        return 0;
    slot_head(d, s, pcm_a);
    if (ss && ss->bpm_x100 >= 4000u)
        d->bpm_x100 = ss->bpm_x100;
    chg.slot = (uint8_t)i;
    chg.gain = chg_gain_of(i);
    chg.src = bk + s->data_off;
    chg.d = d;
    roles_begin(&a, d);
    for (at = 0; at < s->len; at += CHG_PIECE) {
        uint32_t n = s->len - at < CHG_PIECE ? s->len - at : CHG_PIECE;
        adpcm_decode(&st, chg.src + at / 2u, buf, n);
        chg_level(buf, n, chg.gain);
        roles_feed(&a, buf, at, n);
    }
    roles_end(&a, chg.roles);
    chg.state = 1u;
    return 1;
}

/* where the next break goes in pcm_a (samples from its start), so that what the playing one still reads, [u0, u1),
 * lands on a part of it it won't play soon after it comes in at p0: none of it if it fits beside; else behind p0 (it
 * plays that last); else ahead of it, half a 16th at least. -1: no such place */
static int32_t chg_place(uint32_t len, uint32_t u0, uint32_t u1, uint32_t p0)
{
    uint32_t room = CH_PCM_MAX - len, soon = len / 64u, sh;   /* soon: half a 16th, for chg_finish to come round */
    if (u0 >= u1 || len <= u0)
        return 0;                        /* (nothing read, or it fits below) */
    if (u1 <= room)
        return (int32_t)room;            /* (it fits above) */
    sh = u1 > p0 ? u1 - p0 : 0u;
    if (sh <= room)
        return (int32_t)sh;              /* (the part read is behind where it comes in) */
    if (u0 >= p0 + soon)
        return 0;                        /* (it's ahead, past what it plays first) */
    return -1;
}

/* the bar's last 16th: the next break into pcm_a around what the playing one still reads, all set to swap on the
 * bar. 0: no room for it (the caller goes quiet before the bar instead) */
static brk_break_t *chg_commit(const brk_status_t *st)
{
    brk_break_t *d = chg.d;
    const brk_break_t *old = brk_get_break_ctx(ch_engine);
    uintptr_t base = (uintptr_t)pcm_a, op = old && old->pcm ? (uintptr_t)old->pcm : 0u;
    uint32_t u0 = 0u, u1 = 0u, ls = d->bars * 16u, p0, a0, a1, k;
    int32_t sh;
    int16_t *dst;
    adpcm_state_t as = {0, 0, 0};
    if (op >= base && op < base + sizeof pcm_a && st->read_lo < st->read_hi) {
        uint32_t off = (uint32_t)((op - base) / sizeof(int16_t));
        u0 = off + st->read_lo;
        u1 = off + st->read_hi;
    }
    if (ls < 1u || ls > BRK_MAX_STEPS)
        ls = 32u;
    p0 = d->len * (st->steps % ls) / ls;   /* (where it comes in, played straight: under 2^27, 32 bits) */
    sh = chg_place(d->len, u0, u1, p0);
    if (sh < 0)
        return 0;
    dst = pcm_a + sh;
    d->pcm = dst;
    a0 = u0 > (uint32_t)sh ? u0 - (uint32_t)sh : 0u;   /* its part on what the old one reads: later */
    a1 = u1 > (uint32_t)sh ? u1 - (uint32_t)sh : 0u;
    if (a1 > d->len)
        a1 = d->len;
    if (a0 >= a1)
        a0 = a1 = d->len;
    a0 &= ~1u;
    a1 = (a1 + 1u) & ~1u;
    if (a1 > d->len)
        a1 = d->len;
    if (a0 < a1)
        brk_guard_ctx(ch_engine, 1u, d, a0, a1);        /* (not written yet) */
    chg_decode(&as, 0u, a0, dst);
    chg.st = as;
    chg_decode(&as, a0, a1, 0);
    if (a1 < d->len)
        chg_decode(&as, a1, d->len, dst);
    chg.at = a0;
    chg.end = a1;
    chg.old = old;
    pack_runtime_apply();                /* (as break_load) */
    split_phrase_apply();
    for (k = 0; k <= BRK_MAX_SLICES; k++)
        tile_src[k] = (uint8_t)k;
    set.brk = chg.slot;
    {
        const bank_sset_t *ss = sset_of(chg.slot);
        slot_pitch = ss ? (ss->pitch < -24 ? -24 : ss->pitch > 24 ? 24 : ss->pitch) : 0;
        slot_swing = ss && ss->swing >= 50u && ss->swing <= 75u ? ss->swing : 0u;
    }
    for (k = 0; k < BRK_MAX_SLICES; k++)
        roles_now[k] = chg.roles[k];
    slot_roles(chg.slot, d);
    brk_roles_ctx(ch_engine, roles_now, BRK_MAX_SLICES);
    pitch_push();
    brk_swing_ctx(ch_engine, (float)(slot_swing ? slot_swing : set.swing) * 0.01f);
    chg.state = 2u;
    return d;
}

/* swapped in (or the old one gone): the part the old one was reading, then the guard lets go. 1: done */
static int chg_finish(void)
{
    brk_break_t *d = chg.d;
    if (brk_get_break_ctx(ch_engine) == chg.old)
        return 0;                        /* (not yet: the bar line) */
    if (chg.at < chg.end)
        chg_decode(&chg.st, chg.at, chg.end, pcm_a + (d->pcm - pcm_a));   /* (pcm_a's own, not the const view) */
    chg.at = chg.end;
    brk_guard_ctx(ch_engine, 1u, 0, 0u, 0u);
    chg.state = 0u;
    if (brk_get_break_ctx(ch_engine) == d)
        wave_build(d);
    return 1;
}

/* A break change the pool has to be rewritten whole for (a split, a pack loop's window, no room beside the playing
 * break): at the bar's last 16th what the playing break still reads (its read span) is copied into the screen's
 * canvas, and the render reads it from there (brk_rebase, brk_window: the rest silence), its voices playing on; the
 * pool is then free for the next break, built in full, and it swaps in on the bar. The screen isn't drawn meanwhile
 * (cv_lent: a 16th at most). It needs the canvas to hold the span; else the break goes quiet just before the bar */
static brk_break_t ev_b PLAT_POOL;       /* the playing break, its window in the canvas (cv_px, gfx.c) */
static brk_break_t ev_h PLAT_POOL;       /* and its head, beside it, when the window reaches its end */
static uint8_t cv_lent PLAT_POOL;        /* (app_init clears it: the pool isn't) */
static int evac(const brk_status_t *st)
{
    const brk_break_t *old = brk_get_break_ctx(ch_engine);
    int16_t *cv = (int16_t *)cv_px;
    uint32_t lo = st->read_lo, hi = st->read_hi, wh, k, ex = 0u;
    if (!old || !old->pcm || old == &ev_b || lo >= hi || hi > old->len || hi - lo > CV_MAX)
        return 0;
    for (k = lo; k < hi; k++)
        cv[k - lo] = old->pcm[k];
    wh = hi;
    if (hi == old->len) {                /* the loop may run round its end before the bar line: its head too */
        ex = old->len / 32u + 64u;
        if (ex > CV_MAX - (hi - lo))
            ex = CV_MAX - (hi - lo);
        if (ex > lo)
            ex = lo;
        for (k = 0; k < ex; k++)
            cv[hi - lo + k] = old->pcm[k];
        wh = hi + 2u;                    /* (its last samples read as Hermite clamps them) */
    }
    ev_b = *old;
    ev_b.pcm = cv - lo;                  /* (read from lo on only: brk_window) */
    ev_h = *old;
    ev_h.pcm = cv + (hi - lo);
    ev_h.len = ex;
    cv_lent = 1u;
    brk_window_ctx(ch_engine, &ev_b, lo, wh, ex ? &ev_h : 0);
    brk_rebase_ctx(ch_engine, old, &ev_b);
    return 1;
}
static void evac_end(void)               /* the canvas back to the screen */
{
    brk_window_ctx(ch_engine, 0, 0u, 0u, 0);
    cv_lent = 0u;                        /* (the caller redraws the screen) */
}

static void store_load(void);
static void rc_break_schema_migrate(void);
void app_init(void)
{
    chg.state = 0u;                      /* (a break change: none) */
    cv_lent = 0u;
    th_prev_on = 0u;                     /* (a preview never outlives a start) */
    if (brk_engine_context_size() > sizeof ch_engine_storage.bytes ||
        brk_engine_context_alignment() > sizeof ch_engine_storage.align ||
        brk_fx_context_size() > sizeof ch_fx_storage.bytes ||
        brk_fx_context_alignment() > sizeof ch_fx_storage.align) {
        muted = 1u;
        return;                         /* SDK state grew beyond the statically reserved firmware budget */
    }
    ch_engine = brk_engine_context_init(ch_engine_storage.bytes, sizeof ch_engine_storage.bytes);
    ch_fx = brk_fx_context_init(ch_fx_storage.bytes, sizeof ch_fx_storage.bytes);
    ch_bass = bass_context_init(ch_bass_storage.bytes, sizeof ch_bass_storage.bytes);
    if (!ch_engine || !ch_fx) {
        muted = 1u;
        return;
    }
    if (ch_bass) bass_ui_init();
    brk_fx_delay_buffer_ctx(ch_fx, dub_line, CH_DUB_LEN);
    brk_fx_pad_buffer_ctx(ch_fx, pfx_mem);
    brk_stretch_layer_buffer_ctx(ch_engine, str_layer);
    breaks_count();                      /* the pack, the bank's (breaks/breaks.txt) */
    bars_load();
    store_load();
    brk_set_break_ctx(ch_engine, break_load(set.brk));  /* boot: the audio isn't running yet */
    settings_apply();
    pat_apply();
}

/* the saved settings, patterns and the pack's state from the flash, each checked (else its defaults): at power-on and after a
 * restore over USB (app_backup_restored) */
static void store_load(void)
{
    int legacy_break_schema = 0;
    settings_defaults();                 /* (what a shorter, older save doesn't reach keeps these) */
    {
        uint8_t raw[sizeof set];
        int sz = plat_store_size(OBJ_SETTINGS), expanded = 0;
        if (sz < (int)SET_SIZE_MIN || sz > (int)sizeof set || plat_store_load(OBJ_SETTINGS, raw, (uint32_t)sz) != sz)
            set.magic = 0u;
        else {
            const uint32_t marker = (uint32_t)offsetof(settings_t, stretch_time_rsv);
            expanded = sz >= (int)(marker + 3u) && raw[marker] == 0x52u && raw[marker + 1u] == 0x4Cu &&
                       raw[marker + 2u] == 0x31u;
            if (expanded)
                memcpy(&set, raw, (uint32_t)sz);
            else {
                const uint32_t pad_at = (uint32_t)offsetof(settings_t, pads);
                const uint32_t keys_at = (uint32_t)offsetof(settings_t, keys);
                const uint32_t slx_at = (uint32_t)offsetof(settings_t, slx);
                const uint32_t tail_at = (uint32_t)offsetof(settings_t, rsv_kick);
                const uint32_t legacy_keys = keys_at - 36u, legacy_slx = slx_at - 36u, legacy_tail = tail_at - 36u;
                uint32_t count, i;
                memcpy(&set, raw, pad_at);
                memcpy(&set.pads, raw + pad_at, 48u);
                for (i = 0; i < 3u; i++) {
                    set.pads.roll[i].level = set.pads.roll_level ? set.pads.roll_level : 100u;
                    set.pads.roll[i].rsv[0] = set.pads.roll[i].rsv[1] = set.pads.roll[i].rsv[2] = 0u;
                    set.pads.roll[i].decay = set.pads.roll_decay;
                    set.pads.roll[i].pitch = set.pads.roll_pitch;
                }
                count = sz > (int)legacy_keys ? (uint32_t)sz - legacy_keys : 0u;
                if (count > sizeof set.keys) count = sizeof set.keys;
                if (count) memcpy(&set.keys, raw + legacy_keys, count);
                count = sz > (int)legacy_slx ? (uint32_t)sz - legacy_slx : 0u;
                if (count > sizeof set.slx) count = sizeof set.slx;
                if (count) memcpy(&set.slx, raw + legacy_slx, count);
                count = sz > (int)legacy_tail ? (uint32_t)sz - legacy_tail : 0u;
                if (count > sizeof set - tail_at) count = sizeof set - tail_at;
                if (count) memcpy((uint8_t *)&set + tail_at, raw + legacy_tail, count);
                sz += 36;                /* subsequent size gates now refer to the migrated layout */
                set_dirty = 1u;
            }
            if (sz <= (int)offsetof(settings_t, rt_at) && set.ov_route)   /* (a save from before ROUTE: its layer
                                          * AROUND is LOOPS and SHOTS at WET 0) */
                set.rt_wet[2] = set.rt_wet[3] = 0u;
            if (sz < (int)(offsetof(settings_t, bass_p) + sizeof set.bass_p))
                bass_defaults();         /* (a save from before the bass's v2: source 1 was the fills', at WET 100) */
            if (sz < (int)(offsetof(settings_t, fxb) + sizeof set.fxb))
                buses_from_at();         /* (a save from before the buses) */
        }
        if (set.magic == SET_MAGIC) {
            uint32_t k;
            if (sz < (int)offsetof(settings_t, stretch_ratio))
                set.stretch_ratio = 2.0f + (float)(set.pads.dbl_rate > 6u ? 6u : set.pads.dbl_rate);
            legacy_break_schema = sz <= (int)offsetof(settings_t, rsv) || set.rsv != BRK_BANK_SCHEMA;
            if (sz < (int)(offsetof(settings_t, dub_snap) + sizeof set.dub_snap) || set.dub_schema != 1u) {
                for (k = 0; k < BRK_DUB_PARAM_INSTANCES; k++)
                    dub_slot_from_legacy(k); /* old saves keep their audible pad/slot settings; new controls default safely */
            } else
                dub_sanitize(0);
        }
    }
    if (set.magic != SET_MAGIC || set.tempo_x10 < 400u || set.tempo_x10 > 3000u || set.swing < 50u ||
        set.swing > 75u) {
        settings_defaults();             /* (the bank's first break) */
        legacy_break_schema = 0;
    }
    if (legacy_break_schema) {
        set.brk = (uint8_t)break_schema_index(set.brk);
        if (set.split_b)
            set.split_b = (uint8_t)(break_schema_index((uint32_t)set.split_b - 1u) + 1u);
        set.rsv = BRK_BANK_SCHEMA;
        set_dirty = 1u;
    }
    if (set.brk >= n_breaks || n_user)   /* a pack: its first break, always the one at power-on */
        set.brk = 0u;
    if (set.transition_fill >= BRK_LY_SHOTS)
        set.transition_fill = 0xFFu;
    if (set.cho_rep > 3u || set.cho_same > 1u || set.cho_shift < -50 || set.cho_shift > 50)
        set.cho_rep = set.cho_same = 0u, set.cho_shift = 0;
    if (set.half_mode > 3u) { set.half_mode = 0u; set_dirty = 1u; }
    if (set.pitch_keep < 1u || set.pitch_keep > 3u) { set.pitch_keep = 1u; set_dirty = 1u; }
    if (set.play_mode > PM_PLAY)
        set.play_mode = PM_SONG;
    if (set.seq_launch > 2u || set.seq_route > 2u || set.seq_hold > 3u || set.seq_chain_len > 16u) {
        set.seq_launch = 2u;             /* (SEQ's SESSION knobs out of range: BAR, ORDER, PATTERN, no chain) */
        set.seq_route = 0u;
        set.seq_hold = 3u;
        set.seq_chain_len = 0u;
    }
    /* A fill that is gone (its pack removed): its id stays in the setting, so the screen says "unavailable" and asks
     * for a new one. Another fill never takes its place. */
    pat_load();
    if (legacy_break_schema)
        rc_break_schema_migrate();       /* keep break changes inside existing takes aligned with the new bank */
    mq_load();
    pk_take();
}

/* ------------------------------------------------------- MIDI clock, Bluetooth --- */
#define PKT_RT(b) (0x0Fu | (uint32_t)(b) << 8)   /* a real-time byte as a USB-MIDI packet (CIN 0xF) */
#define MIDI_SLICE0 48u                  /* C3: slice 1 */
#define MIDI_PAD0 64u                    /* E4: black key 1 (to D5: black key 11) */
#define MIDI_BRK0 24u                    /* C1: break 1 (to B1: break 12) */
#define CC_K1 20u                        /* CC 20..23: K1..K4 turned (by as much as the value moves) */
#define CC_FX0 24u                       /* CC 24..39: the chain's slots 1..4, each SET 1, SET 2, SET 3, MIX */
#define CC_FX4 102u                      /* CC 102..109: slots 5 and 6, the same (A-49i: 40..47 were taken) */
static uint32_t fx_cc_num(uint32_t slot, uint32_t i)   /* chain slot's setting i (0..3) as its CC */
{
    return slot < BRK_FX_SAVED ? CC_FX0 + slot * 4u + i : CC_FX4 + (slot - BRK_FX_SAVED) * 4u + i;
}
/* for a controller whose encoders and buttons send CC only (issue #6: a JAMJUM JP-1's): */
#define CC_BRK 40u                       /* CC 40: the break by the value, 0..127 over the breaks */
#define CC_PAT 41u                       /* CC 41: the pattern, 0..127 over the 16 */
#define CC_BRK_STEP 42u                  /* CC 42 / 43: the next break / pattern (64..127) or the one before (0..63) */
#define CC_PAT_STEP 43u
#define CC_PLAY 44u                      /* CC 44: PLAY, pressed as the value goes to 64..127 */
#define CC_X2 45u                        /* CC 45: CLOCK IN's FOLLOW X2 (64..127) or FOLLOW (0..63), M-010 */
#define CC_PAD0 50u                      /* CC 50..60: black keys 1..11, held while 64..127 */
#define CC_MIX 70u                       /* CC 70..76: BREAK, LOOPS, SHOTS, BASS, PADS, GATE, DJ FILTER on any page (M-012) */
#define CC_MIX_N 16u                     /* (77 FX, 78 COMPLEXITY, 79 SWING, 80..85 the bass's TONE 1-3, DRIVE, DEPTH, GLIDE) */
#define CC_WHEEL 1u                      /* the mod wheel: the DJ filter closing; on the bass's channel its LFO's DEPTH */
#define LEARNS 8u
#define CC_NONE 127u                     /* a learnt CC that does nothing (the map's own job taken off it) */
#define LY_LOOP0 32u                     /* on the layer's channel (M-014): G#1..B1 its loops, C2..D#3 its shots, */
#define LY_SHOT0 36u
#define LY_CHROM0 52u                    /* E3 and up the chromatic shot */
#define CC_SOUND_OFF 120u                /* All Sound Off, All Notes Off: what MIDI holds is let go (M-013) */
#define CC_NOTES_OFF 123u
#define MO_NOTES 1u                      /* set.midi_out: the panel's keys as notes */
#define MO_CC 2u                         /* the knobs as CC */
#define MO_PC 4u                         /* pattern and break changes as program changes */
static uint32_t midi_pad_held, midi_pad_down;   /* black keys by note (bit i: key i): held, and pressed since the
                                          * last frame (so a note shorter than a frame still presses the key) */
static int32_t midi_enc[4];              /* K1..K4 turned by CC 20..23 since the last frame */
static uint8_t cc_in[4], cc_out[4];      /* their last value + 1 (0: none yet; out starts from 64) */
static uint8_t mo_quiet;                 /* MIDI in acting: nothing sent back out for it */
static void break_ask(uint32_t i);       /* (with the UI) */
static void pattern_go(int32_t want);
static void break_turn(int32_t d);
static void pattern_pick(int32_t d);
static uint8_t midi_play_ask;            /* PLAY from MIDI (CC 44, MMC), for input(): 1 pressed, 2 play, 3 stop */
static uint8_t cc_play_was;              /* CC 44's last value (a press is its rise past 64) */
static void midi_fx_cc(uint32_t i, uint32_t v);
static void midi_mix_cc(uint32_t i, uint32_t v);   /* (ui/mixer.c) */
static void bass_midi(uint32_t note, uint32_t vel);   /* (ui/bass.c) a note on the bass's channel, velocity 0 its off */
static void bass_midi_off(void);
static void layer_midi(uint32_t note, uint32_t vel);   /* (ui/arp.c) the same for the layer's */
static void layer_midi_off(void);
static int learn_cc(uint32_t c, uint32_t v);   /* (ui/global.c) a CC given a job: 1 taken */
static void cc_go(uint32_t c, uint32_t v, int soft, int32_t lo, int32_t hi);   /* (ui/mixer.c) a CC in, waiting for its value */
static void midi_seen(uint32_t st, uint32_t a, uint32_t v);   /* (ui/global.c) for GLOBAL > MIDI IN */

static int midi_ch_ok(uint32_t st) { return !set.midi_ch || (st & 15u) + 1u == set.midi_ch; }
static uint32_t midi_dest(void);
static uint16_t midi_slices;             /* the slices notes hold (bit s), to let go when NOTES IN goes off */
static int midi_in_ok(uint32_t st)       /* GLOBAL > CHANNEL's IN lets this kind of message in */
{
    uint32_t k = st >> 4;
    return !(set.midi_in_off & (k == 8u || k == 9u ? MO_NOTES : k == 0xBu ? MO_CC : k == 0xCu ? MO_PC : 0u));
}
/* a channel message out on the channel (OMNI: 1), when GLOBAL's CHANNEL part sends that kind */
static void midi_send3(uint32_t st, uint32_t a, uint32_t b, uint32_t kind)
{
    if (!(set.midi_out & kind) || mo_quiet)
        return;
    st |= set.midi_ch ? set.midi_ch - 1u : 0u;
    plat_midi_send(st >> 4 | st << 8 | (a & 0x7Fu) << 16 | (b & 0x7Fu) << 24, midi_dest());
}
static void midi_cc(uint32_t c, uint32_t v)   /* a CC in: K1..K4 turned, or a chain slot's setting */
{
    if (c == CC_WHEEL) {                 /* (down: the filter open) */
        midi_mix_cc(6u, 64u - v / 2u);
        return;
    }
    if (c >= CC_K1 && c < CC_K1 + 4u) {
        uint32_t i = c - CC_K1;
        if (cc_in[i])                    /* (the first only says where the fader is) */
            midi_enc[i] += (int32_t)v - (int32_t)(cc_in[i] - 1u);
        cc_in[i] = (uint8_t)(v + 1u);
    } else if (c >= CC_FX0 && c < CC_FX0 + 16u)
        midi_fx_cc(c - CC_FX0, v);
    else if (c >= CC_FX4 && c < CC_FX4 + 4u * (BRK_FX_SLOTS - BRK_FX_SAVED))
        midi_fx_cc(16u + c - CC_FX4, v);
    else if (c >= CC_MIX && c < CC_MIX + CC_MIX_N)
        midi_mix_cc(c - CC_MIX, v);
    else if (c == CC_BRK && n_breaks) {   /* (an encoder sweeping: only a change of break asks) */
        uint32_t i = v * n_breaks / 128u;
        if (i != set.brk)
            break_ask(i);
    } else if (c == CC_PAT) {
        int32_t want = (int32_t)(v * NPAT / 128u), cur = pat_next >= 0 ? pat_next : set.pattern;
        if (want != cur)
            pattern_go(want);
    } else if (c == CC_BRK_STEP)
        break_turn(v >= 64u ? 1 : -1);
    else if (c == CC_PAT_STEP)
        pattern_pick(v >= 64u ? 1 : -1);
    else if (c == CC_PLAY) {
        if (v >= 64u && cc_play_was < 64u)
            midi_play_ask = 1u;
        cc_play_was = (uint8_t)v;
    } else if (c >= CC_PAD0 && c < CC_PAD0 + 11u) {   /* the black keys, held as the notes 64..74 hold them */
        uint32_t b = 1u << (c - CC_PAD0);
        if (v >= 64u) {
            midi_pad_down |= b & ~midi_pad_held;
            midi_pad_held |= b;
        } else
            midi_pad_held &= ~b;
    }
}
static void midi_k_out(uint32_t i, int32_t d)   /* K1..K4 turned on the panel: CC 20..23, a value moved by the turn */
{
    int32_t v = (cc_out[i] ? (int32_t)cc_out[i] - 1 : 64) + d;
    v = v < 0 ? 0 : v > 127 ? 127 : v;
    cc_out[i] = (uint8_t)(v + 1);
    midi_send3(0xB0u, CC_K1 + i, (uint32_t)v, MO_CC);
}
static void midi_pc(uint32_t n)          /* program change in: 0..15 the pattern, 16..31 the break */
{
    if (n < NPAT)
        pattern_go((int32_t)n);
    else if (n - 16u < n_breaks && n >= 16u)
        break_ask(n - 16u);
}
static void midi_slice(int s, int on, uint32_t vel);   /* (with the UI: they play as the keys, and REC records them,
                                          * at their velocity) */
static uint8_t rc_from_midi;             /* what is played now came in by MIDI (REC's SOURCE: ui/rec.c) */
static void rc_midi_moves(int after);    /* (around MIDI's CCs and changes: REC's SOURCE for moves, ui/rec.c) */
static volatile uint8_t count_click;     /* REC's count-in: the metronome's level while it counts (0: set.click's) */
static void midi_drum(uint32_t role, uint32_t vel);
static uint8_t midi_from;                /* the ports (bit PORT_*) notes and CCs came from since all was let go */
static void midi_keys_off(void)          /* the slices and the pads MIDI holds, let go */
{
    uint32_t s;
    midi_pad_held = midi_pad_down = 0u;
    rc_from_midi = 1u;
    for (s = 0; s < 16u; s++)
        if (midi_slices >> s & 1u)
            midi_slice((int)s, 0, 16u);
    rc_from_midi = 0u;
    midi_slices = 0u;
}
static void midi_all_off(void)           /* and the bass: a link gone, another channel, NOTES IN off (their offs won't come) */
{
    midi_keys_off();
    bass_midi_off();
    layer_midi_off();
    bass_set_bend(ch_bass, 0.0f);
    bend_st = 0.0f;
    pitch_push();
    midi_from = 0u;
}
static void midi_gone_poll(void)             /* every pass: a link that notes came from is gone (M-013) */
{
    static uint8_t was;
    uint8_t up = (uint8_t)((plat_usb_alive() ? 1u << PORT_USB : 0u) | (plat_ble_connected() ? 1u << PORT_BLE : 0u));
    if (was & ~up & midi_from)
        midi_all_off();
    was = up;
}
static void midi_in_set(uint32_t kind, int on)   /* CHANNEL's IN: that kind in or ignored */
{
    if (on) {
        set.midi_in_off &= (uint8_t)~kind;
        return;
    }
    set.midi_in_off |= (uint8_t)kind;
    if (kind == MO_NOTES)                /* what it held is let go: its release won't come in any more */
        midi_all_off();
    else if (kind == MO_CC)
        midi_pad_held = midi_pad_down = 0u;
}
#define MS_PER_SAMPLE (1000.0f / (float)BRK_SR)
#define CLKQ 2u
/* Clock output is consumed by the 1 kHz tick. A byte timestamp is sufficient: two ticks
 * span under 17 ms at 300 BPM, inside the signed wrap window. */
static volatile uint8_t clkq_due[CLKQ];
static volatile uint8_t clkq_w, clkq_r;
#define EXT_FIT 24u                     /* one beat: refresh tempo twice as often */
#define EXT_FIT0 12u                     /* the first tempo (none yet, or the clock was gone): from half a beat, so a
                                          * clock that only runs while its host plays is followed from the start */
static volatile uint32_t sync_n24, sync_t24;
static volatile uint8_t sync_c;
static uint8_t sync_seen;
static struct {
    uint8_t i;
    uint32_t last, n, prev24, anchor24;
    uint32_t off;                        /* added to n's place: X2 switched as it plays goes on from where it is (M-010) */
    float bpm;
    uint16_t spp;
    uint8_t fit_n, run, cont, pend, port;
    uint32_t start;                      /* the last START / CONTINUE (ms) */
    uint8_t from;                        /* where the clock comes from (plat_midi_in_from): ours isn't sent back there */
} ext;

/* Average one two-beat window from its first and last hardware timestamps. Phase is corrected
 * on the incoming tick itself, independent of when the main loop reads the MIDI queue. */
static int ext_fit(uint32_t t24, float *bpm, float *at)
{
    uint32_t elapsed = t24 - ext.anchor24;
    uint32_t intervals = (uint32_t)ext.fit_n - 1u;
    int first = ext.bpm <= 0.0f && (ext.fit_n == 3u || ext.fit_n == 6u);   /* no tempo yet: two ticks' time, then five's */
    if (!elapsed || (!first && ext.fit_n < (ext.bpm > 0.0f ? EXT_FIT : EXT_FIT0)))
        return 0;
    *bpm = (float)intervals * 60000000.0f / (float)elapsed;
    *at = 0.0f;
    return 1;
}

static uint32_t midi_dest(void)
{
    return set.midi_to == 1u ? TO_USB : set.midi_to == 2u ? TO_BLE : TO_USB | TO_BLE;
}
static int ext_active(void);
/* where the clock and the transport go: MIDI TO's ports, but with clock in on never back to the link the clock (or the
 * START before it) last came from (two CHOPPAHs, or a DAW, each with clock out on: no loop). Kept between runs, not only
 * while the clock is heard: in a chain of devices a follower's first ticks after the leader's START come
 * before the leader's, and sent back they'd be followed upstream as a second clock */
static uint32_t clock_dest(void)
{
    return midi_dest() & ~(set.clk_in ? (uint32_t)ext.from : 0u);
}
static void midi_recover(void)
{
    uint32_t ch, dest = midi_routes_used ? midi_routes_used : midi_dest();
    for (ch = 0; ch < 16u; ch++) {
        plat_midi_send(0xBu | ((0xB0u | ch) << 8) | (123u << 16), dest);
        plat_midi_send(0xBu | ((0xB0u | ch) << 8) | (64u << 16), dest);
    }
    midi_routes_used = 0u;
    midi_run = 0u;
    midi_recovered = 1u;
}

static int ext_active(void)
{
    return set.clk_in && ext.i && plat_ms() - ext.last < 500u;
}

/* If an external clock is already running without FA, start on its next tick rather than at an
 * arbitrary point between ticks. An explicit restart still returns to bar one. */
static uint8_t play_wait;                /* PLAY pressed, the take's break on its way: the transport runs once it is in
                                          * (play_start, break_done) */
static void transport(int on, int restart)
{
    play_wait = 0u;
    if (!on)
        ext.pend = 0u;
    if (on && !restart && !ext.run && ext_active()) {
        ext.pend = 1u;
        if (set.clk_out)
            plat_midi_send(PKT_RT(0xFAu), clock_dest());
        return;
    }
    ext.pend = 0u;
    if (restart)
        brk_reset_ctx(ch_engine);
    else
        brk_play_ctx(ch_engine, on);
    if (set.clk_out && (on || !restart))
        plat_midi_send(PKT_RT(on ? 0xFAu : 0xFCu), clock_dest());
}

int app_ble_at_boot(void) { return !set.ble_off; }
static void rc_poll(void);               /* (ui/rec.c: the recorder, every pass) */
static void cho_poll(void);              /* (ui/rec.c: CHOKE held, its repeats) */
static void cho_poll(void);              /* (ui/rec.c: CHOKE held, its repeats) */
static void rc_bass(int32_t note, uint32_t exact);   /* (ui/rec.c: a bass note into the take, -1 its off) */
static uint32_t ed_session_ticks(uint32_t p);
static int ed_session_next(uint32_t current, uint32_t *next);
static int ed_session_launch_due(uint32_t now, uint32_t *next);
static void ed_session_launched(uint32_t next);
static void ed_loop_poll(int32_t now);
static uint32_t ed_loop_begin(uint32_t base);
static int ed_looping(void);
static void ed_session_stopped(void);
static uint8_t gm_duck;                  /* CHOPPERS (ui/chopper.c): nobody caught the slice that sounds: all but silent */
static void gm_poll(int32_t at);

/* main loop, every pass: MIDI in. Clock ticks estimate tempo; every incoming edge disciplines the
 * audio-thread phase/frequency PLL. Start, Continue and Stop drive the transport. */
static void ext_tempo(void)              /* the clock's tempo (x2: twice it) into the engine */
{
    float want = set.clk_x2 ? ext.bpm * 2.0f : ext.bpm;
    uint16_t tempo_x10 = (uint16_t)(want * 10.0f + 0.5f);
    if (tempo_x10 != set.tempo_x10) {
        brk_tempo_ctx(ch_engine, want);
        brk_fx_tempo_ctx(ch_fx, want);
        set.tempo_x10 = tempo_x10;
    }
}
#define EXT_BAR 96u                      /* the clock's ticks in a bar */
static uint8_t x2_ask;                   /* CC 45's, waiting for the clock's bar: 1 FOLLOW, 2 FOLLOW X2 */
static void clock_x2(uint32_t v);         /* CC 45 (ui/global.c) */
static void x2_go(void)                  /* the switch: from the same place in the loop, at the new tempo at once */
{
    uint8_t x2 = x2_ask == 2u;
    ext.off += (ext.n << set.clk_x2) - (ext.n << x2);
    set.clk_x2 = x2;
    x2_ask = 0u;
    if (set.clk_in && ext.bpm > 0.0f)
        ext_tempo();
    changed();
}
static uint32_t usb_midi_rx_count;    /* USB-host packets received, for diagnostics and host scenarios */

void app_loop(void)
{
    uint32_t pkt;
    int port;
    if (plat_usb_lost()) {             /* a host cable/device went away: release held MIDI controls immediately */
        midi_all_off();
        if (ext.from & TO_USB) {        /* forget a clock source that disappeared; local audio keeps its own transport */
            ext.i = ext.fit_n = 0u;
            ext.bpm = 0.0f;
            ext.run = ext.cont = ext.pend = 0u;
        }
    }
    midi_gone_poll();
    while (plat_midi_in(&pkt, &port)) {
        if (port == PORT_USB && plat_usb_host_state() == USBH_CONNECTED)
            usb_midi_rx_count++;
        uint32_t st = pkt >> 8 & 0xFFu, t = plat_ms(), t24 = plat_midi_in_t24();
        /* The host simulator advances simulated time much faster than wall time. Its plat_ticks24()
         * is therefore not a valid event timestamp for scripted MIDI; use the simulator's millisecond clock.
         * On-device, retain the hardware arrival timestamp, with plat_ms as a startup fallback. */
#ifdef PLAT_HOST
        t24 = t * 24000u;
#else
        if (!t24)
            t24 = t * 24000u;
#endif
        uint32_t d1 = pkt >> 16 & 0x7Fu, d2 = pkt >> 24 & 0x7Fu;
        if (st >= 0x80u && st < 0xF0u) {
            int off = (st & 0xF0u) == 0xB0u && (d1 == CC_SOUND_OFF || d1 == CC_NOTES_OFF);
            midi_from |= (uint8_t)(1u << port);
            midi_seen(st, d1, d2);
            if (set.bass_ch == (st & 15u) + 1u && (off || st < 0xA0u)) {   /* the bass's channel: its notes are the
                                          * bass's alone (M-011); CCs and program changes go on as on any channel */
                if (off)
                    bass_midi_off();
                else if (midi_in_ok(st))
                    bass_midi(d1, st >= 0x90u ? d2 : 0u);
                continue;
            }
            if (set.bass_ch == (st & 15u) + 1u && (st & 0xF0u) == 0xE0u) {   /* its pitch wheel: 2 semitones, as a synth's */
                if (!(set.midi_in_off & MO_NOTES))
                    bass_set_bend(ch_bass, (float)((int32_t)(d1 | d2 << 7) - 8192) * (2.0f / 8192.0f));
                continue;
            }
            if (set.ly_ch == (st & 15u) + 1u && (off || st < 0xA0u)) {   /* the layer's channel, the same way (M-014) */
                if (off)
                    layer_midi_off();
                else if (midi_in_ok(st))
                    layer_midi(d1, st >= 0x90u ? d2 : 0u);
                continue;
            }
            if (!midi_ch_ok(st))
                continue;
            if (off) {                   /* (CC IN off leaves it: it only lets go) */
                midi_keys_off();
                continue;
            }
        }
        if ((st & 0xF0u) == 0xE0u) {     /* the pitch wheel on the break: an octave either way (M-016) */
            if (!(set.midi_in_off & MO_NOTES) && set.ly_ch != (st & 15u) + 1u) {
                bend_st = (float)((int32_t)(d1 | d2 << 7) - 8192) * (12.0f / 8192.0f);
                pitch_push();
            }
            continue;
        }
        if ((st & 0xF0u) == 0xB0u && midi_in_ok(st)) {   /* learnt (M-017): instead of the map's own */
            int took;
            rc_from_midi = mo_quiet = 1u;
            took = learn_cc(d1, d2);
            rc_from_midi = mo_quiet = 0u;
            if (took)
                continue;
            if (d1 == CC_WHEEL && set.bass_ch == (st & 15u) + 1u) {
                midi_mix_cc(14u, d2);
                continue;
            }
        }
        if ((st & 0xF0u) == 0xB0u && d1 == CC_X2) {   /* (the clock's, not a sound's: CC IN off leaves it) */
            clock_x2(d2);
            continue;
        }
        if (!midi_in_ok(st))
            continue;
        rc_from_midi = (uint8_t)(st >= 0x80u && st < 0xF0u);   /* (a channel message: what it plays is MIDI's, for
                                          * REC's SOURCE) */
        mo_quiet = 1u;
        if ((st & 0xF0u) == 0xB0u || (st & 0xF0u) == 0xC0u) {
            rc_midi_moves(0);
            if ((st & 0xF0u) == 0xB0u)
                cc_go(d1, d2, set.cc_catch == CATCH_ALL, 0, 127);
            else
                midi_pc(d1);
            rc_midi_moves(1);
        }
        mo_quiet = 0u;
        if ((st & 0xE0u) == 0x80u) {
            uint32_t note = d1, on = (st & 0xF0u) == 0x90u && d2;
            mo_quiet = 1u;
            if (on && note >= MIDI_BRK0 && note < MIDI_BRK0 + 12u && note - MIDI_BRK0 < n_breaks) {
                rc_midi_moves(0);
                break_ask(note - MIDI_BRK0);
                rc_midi_moves(1);
            }
            mo_quiet = 0u;
            if (note >= MIDI_SLICE0 && note < MIDI_SLICE0 + 16u) {
                uint32_t b = 1u << (note - MIDI_SLICE0);
                midi_slices = (uint16_t)(on ? midi_slices | b : midi_slices & ~b);
                midi_slice((int)(note - MIDI_SLICE0), (int)on, on ? (d2 * 16u + 126u) / 127u : 16u);
            } else if (note >= MIDI_PAD0 && note < MIDI_PAD0 + 11u) {
                uint32_t b = 1u << (note - MIDI_PAD0);
                if (on) {
                    midi_pad_held |= b;
                    midi_pad_down |= b;
                } else
                    midi_pad_held &= ~b;
            } else if (on && note >= 36u && note <= 46u && (0x55Fu >> (note - 36u) & 1u))
                midi_drum(note == 36u ? ROLE_KICK : note == 38u || note == 40u ? ROLE_SNARE
                          : note == 37u || note == 39u ? ROLE_PERC : ROLE_HAT, (d2 * 16u + 126u) / 127u);
            continue;
        }
        if (!set.clk_in)
            continue;
        if (st == 0xF8u) {
            float bpm, at = 0.0f;
            /* the same clock on a second link (USB and Bluetooth): one is followed, until it has been quiet a while */
            if (ext.i && (uint8_t)port != ext.port && t - ext.last < 250u)
                continue;
            if (ext.i && ((uint32_t)(t24 - ext.prev24) > 250u * 24000u || t - ext.last > 2000u)) {
                ext.i = 0u;
                ext.fit_n = 0u;
                ext.bpm = 0.0f;          /* (the clock was gone: its tempo learnt again, quickly) */
                ext.run = 0u;
                ext.cont = 0u;
            }
            if (!ext.fit_n)
                ext.anchor24 = t24;
            ext.prev24 = t24;
            ext.fit_n++;
            if (ext.i < 255u)
                ext.i++;
            ext.last = t;
            ext.port = (uint8_t)port;
            ext.from = (uint8_t)plat_midi_in_from();
            if (ext_fit(t24, &bpm, &at) && bpm >= 40.0f && bpm <= 300.0f) {
                float d = bpm - ext.bpm;
                if (ext.bpm <= 0.0f && ext.fit_n < EXT_FIT0) {   /* (a first tempo: the window goes on) */
                    ext.bpm = bpm;
                    ext_tempo();
                    ext.bpm = 0.0f;
                } else {
                    ext.fit_n = 0u;      /* (over 5 % off: the tempo was changed, taken whole) */
                    ext.bpm = ext.bpm > 0.0f && d < ext.bpm * 0.05f && d > ext.bpm * -0.05f ? ext.bpm + d * 0.35f : bpm;
                    ext_tempo();
                }
            } else {
                at = 0.0f;
                if (ext.fit_n >= (ext.bpm > 0.0f ? EXT_FIT : EXT_FIT0))
                    ext.fit_n = 0u;
            }

            /* A clock need not send FA. If PLAY was pressed while it was running, start on this tick.
             * If FOLLOW was enabled mid-performance, adopt the current transport position. */
            if (!ext.run && ext.i >= 2u) {
                ext.off = 0u;
                brk_status_t bs;
                brk_status_ctx(ch_engine, &bs);
                if (ext.pend) {
                    ext.pend = 0u;
                    ext.n = 0u;
                    ext.cont = 0u;
                    ext.run = 1u;
                    brk_play_ctx(ch_engine, 0);
                    brk_play_ctx(ch_engine, 1);
                    muted = 0u;
                } else if (bs.playing && bs.steps) {
                    ext.n = ((bs.steps - 1u) * 6u + (uint32_t)   /* (steps: those begun, this one too) */
                             (bs.phase * 6.0f + 0.5f)) >> set.clk_x2;
                    ext.run = 1u;
                }
            }
            if (x2_ask && (!ext.run || ext.n % EXT_BAR == 0u))
                x2_go();
            if (ext.run) {
                /* Feed every 24-PPQN edge to the audio-thread PLL, not just eighth notes. */
                if (ext.cont && ext.n % 6u == 0u)
                    ext.cont--;
                sync_n24 = (ext.n << set.clk_x2) + ext.off;   /* (x2: the render's ticks twice the clock's) */
                sync_t24 = t24 + (uint32_t)(int32_t)(at * 24000.0f);
                sync_c++;
                ext.n++;
            }
        } else if (st == 0xF2u) {
            ext.from = (uint8_t)plat_midi_in_from();
            ext.spp = d1 | d2 << 7;
            if (set.clk_out)             /* (the transport on, as the clock goes on: never back where it came from) */
                plat_midi_send(0x3u | 0xF2u << 8 | d1 << 16 | d2 << 24, midi_dest() & ~plat_midi_in_from());
        } else if (st == 0xFAu || st == 0xFBu) {
            if (ext.run && (uint8_t)port != ext.port && ext.i && t - ext.start < 100u)
                continue;                /* (the same START on a second link) */
            ext.start = t;
            ext.fit_n = 0u;              /* the tempo's window never spans a START ... */
            if (t - ext.last > 250u) {   /* ... and a clock that was silent is new: this START is its own, not forgotten
                                          * at the first tick */
                ext.i = 0u;
                ext.bpm = 0.0f;
            }
            ext.from = (uint8_t)plat_midi_in_from();
            if (set.clk_out)
                plat_midi_send(PKT_RT(st), midi_dest() & ~plat_midi_in_from());
            ext.pend = 0u;
            if (x2_ask)
                x2_go();
            ext.off = 0u;
            ext.n = st == 0xFBu ? ext.spp * 6u : 0u;
            ext.cont = (uint8_t)(st == 0xFBu && ext.spp ? 2u : 0u);
            if (st == 0xFAu)
                ext.spp = 0u;
            ext.run = 1u;
            brk_play_ctx(ch_engine, 0);
            brk_play_ctx(ch_engine, 1);
            muted = 0u;
        } else if (st == 0xFCu) {
            ext.from = (uint8_t)plat_midi_in_from();
            if (set.clk_out)
                plat_midi_send(PKT_RT(0xFCu), midi_dest() & ~plat_midi_in_from());
            ext.pend = 0u;
            ext.run = 0u;
            if (x2_ask)
                x2_go();
            brk_play_ctx(ch_engine, 0);
        }
    }
    rc_from_midi = 0u;
    rc_poll();
    cho_poll();
}

/* A pattern's notes out (M-015): put in a little ahead (ui/rec.c, rp_out), each sent on its millisecond by the tick,
 * whatever the main loop is drawing. In order of due; an off never before its on */
#define OQ 32u
static struct { uint32_t pkt, due; } oq[OQ] PLAT_POOL;
static volatile uint8_t oq_n;
static void oq_take(uint32_t i)
{
    uint32_t k;
    oq_n--;
    for (k = i; k < oq_n; k++)
        oq[k] = oq[k + 1u];
}
static void oq_tick(uint32_t now)
{
    while (oq_n && (int32_t)(now - oq[0].due) >= 0) {
        plat_midi_send(oq[0].pkt, midi_dest());
        oq_take(0u);
    }
}
static void oq_put(uint32_t ch, uint32_t note, uint32_t vel, uint32_t due)   /* ch 1..16; vel 0 the off */
{
    uint32_t st = (vel ? 0x90u : 0x80u) | (ch - 1u), id = (ch - 1u) << 8 | (note & 127u) << 16, i, f = plat_lock();
    if (!vel)
        for (i = 0; i < oq_n; i++)       /* (its on still waits, later: after it) */
            if ((oq[i].pkt & 0x007F0F00u) == id && (int32_t)(oq[i].due - due) > 0)
                due = oq[i].due;
    if (oq_n >= OQ) {                    /* (full: the first goes now) */
        plat_midi_send(oq[0].pkt, midi_dest());
        oq_take(0u);
    }
    for (i = oq_n; i && (int32_t)(oq[i - 1u].due - due) > 0; i--)
        oq[i] = oq[i - 1u];
    oq[i].pkt = st >> 4 | st << 8 | (note & 127u) << 16 | vel << 24;
    oq[i].due = due;
    oq_n++;
    plat_unlock(f);
}
static void oq_flush(void)               /* a seek, a stop, a launch: the offs now, the ons not any more (due: still) */
{
    uint32_t i, now = plat_ms(), f = plat_lock();
    for (i = 0; i < oq_n; i++)
        if (!(oq[i].pkt & 0x1000u) || (int32_t)(oq[i].due - now) <= 3)
            plat_midi_send(oq[i].pkt, midi_dest());
    oq_n = 0u;
    plat_unlock(f);
}
/* seq.c is included later in this unity translation unit. */
static int playing_now(void);

/* 1 kHz: the clock ticks the render marked, each sent at its moment */
void app_tick(void)
{
    uint32_t now = plat_ms();
    oq_tick(now);
    while (clkq_r != clkq_w && (uint8_t)((uint8_t)now - clkq_due[clkq_r % CLKQ]) < 128u) {
        plat_midi_send(PKT_RT(0xF8u), clock_dest());
        clkq_r++;
    }
    /* MIDI arrangement: one flash-backed, absolute-time stream on the existing 1 kHz app tick. */
    if (!playing_now()) {
        if (midi_run) midi_recover();
        midi_done = 0u;
        midi_ev = 0u;
        return;
    }
    if (!pk_midi || pk_midi_len < 16u || midi_done)
        return;
    if (!midi_run) {
        midi_run = 1u;
        midi_ev = 0u;
        midi_start = now;
        midi_routes_used = 0u;
        midi_recovered = 0u;
    }
    {
        uint32_t count = rd32le(pk_midi + 4u), duration = rd32le(pk_midi + 8u), sent = 0u;
        while (midi_ev < count && sent < 32u) {
            const uint8_t *e = pk_midi + 16u + midi_ev * 8u;
            uint32_t at = rd32le(e);
            if ((uint32_t)(now - midi_start) < at) break;
            midi_routes_used |= midi_dest();
            plat_midi_send((uint32_t)(e[4] >> 4) | ((uint32_t)e[4] << 8) | ((uint32_t)e[5] << 16) |
                           ((uint32_t)e[6] << 24), midi_dest());
            midi_ev++; sent++;
        }
        if (midi_ev >= count && (uint32_t)(now - midi_start) >= duration) {
            if (rd16le(pk_midi + 2u) & 1u) { midi_ev = 0u; midi_start += duration ? duration : 1u; }
            else {
                midi_recover();
                midi_done = 1u;
            }
        }
    }
}

/* a meter: this block's peak, or the last one falling (about 20 dB a second) */
static float meter(const float *x, uint32_t n, float last)
{
    float pk = 0.0f;
    uint32_t i;
    for (i = 0; i < n; i++) {
        float a = x[i] < 0.0f ? -x[i] : x[i];
        if (a > pk)
            pk = a;
    }
    last *= 0.987f;
    return pk > last ? pk : last;
}

/* the bass's block (the render): its sound in, the LFO locked to the 16ths, the voice, its fader and the duck; its last
 * samples kept for SUBWAY's rings (one in eight, x 100) */
static float bass_buf[APP_BLOCK] PLAT_POOL;
#define BASS_SCOPE 128u
static int8_t bass_scope[BASS_SCOPE] PLAT_POOL;
static volatile uint8_t bass_scope_w;
static volatile float bass_duck_now, bass_duck_peak, meter_bass;   /* (the screen's: how far the duck holds the bass
                                          * down; its peak since the scenarios last asked) */
/* the bass in HOME's SPLIT (docs/PRD_BASS.md 10): it plays under the slices of the break it follows (FOLLOW: B or A,
 * whichever way the MODE laid them out: sp_from), KICKS on that break's kick slices, HITS on each of its slices, HOLD
 * one note through, LINE each hit a step of root, root, octave, fifth; the root NOTE on EDIT's OCTAVE, in EDIT's
 * sound. UNDER: that break FULL, DUCKed 12 dB or OUT while the bass is there. Only while playing; a key held on EDIT
 * wins. One action a block, at its sample (the kick's, the 16th's) */
static volatile uint8_t sb_in;           /* the slice sounding is the followed break's (the screen, the scenarios) */
static volatile int16_t sb_note = -1;    /* the note it sounds, -1 none */
static volatile uint32_t sb_hits;        /* notes it has played (the scenarios) */
static volatile float sb_gain = 1.0f;    /* the followed break's level now (UNDER) */
static volatile uint8_t sb_mute;         /* the pattern playing back has bass notes of its own: they play, not the split's
                                          * (rc_poll) */
#define SB_REC 8u                        /* the split's notes to record (rc_poll takes them): its tick on the transport,
                                          * the note (0xFF: off) */
static struct { int32_t t; uint8_t note; } sb_rec[SB_REC] PLAT_POOL;
static volatile uint8_t sb_rec_w, sb_rec_r;
static uint32_t sb_from(const brk_break_t *b)
{
    return b == &brk_cur[0] ? sp_from[0] : b == &brk_cur[1] ? sp_from[1] : b->split >= 32u ? 0u : ~0u << b->split;
}
static int sb_follows(const brk_break_t *b, int32_t slice)   /* slice's audio is the followed break's */
{
    uint32_t fb;
    if (!b || !b->split || slice < 0 || slice >= (int32_t)BRK_MAX_SLICES || !set.split)
        return 0;
    fb = sb_from(b) >> slice & 1u;
    return set.sbass_follow == SBF_B ? (int)fb : set.sbass_follow == SBF_A ? !fb : 0;
}
/* this block's action: 1 a note on (*note), 2 the note off, 0 none; at sample *at. Also the UNDER's level */
static int sb_plan(const brk_status_t *st, const uint16_t *so, uint32_t ns, const uint16_t *ro, const uint8_t *rb,
                   uint32_t nr, uint32_t m, float *mono, uint32_t *at, int32_t *note, uint8_t *vel)
{
    static int32_t last = -2;
    static uint8_t was, step;
    static const uint8_t LINE[4] = {0u, 0u, 12u, 7u};
    const brk_break_t *b = brk_get_break_ctx(ch_engine);
    int active = set.sbass_follow != SBF_OFF && set.sbass_follow < SBF_N && st->playing && !bass_hand
                 && !sb_mute
        ;
    int in = active && sb_follows(b, st->slice), fresh = st->slice != last, act = 0;
    uint32_t j, kick = 0u, k_at = 0u, h_at = nr ? ro[0] : ns ? so[0] : 0u, i;
    uint32_t root = 24u + 12u * (set.bass_oct > 3u ? 3u : set.bass_oct) + set.sbass_note % 12u;
    float want = !in || set.sbass_under == SBU_FULL ? 1.0f : set.sbass_under == SBU_DUCK ? 0.25f : 0.0f, g = sb_gain;
    last = st->slice;
    for (j = 0; j < nr; j++)
        if (rb[j] & 1u << ROLE_KICK) {
            kick = 1u;
            k_at = ro[j];
            break;
        }
    if (bass_hand)
        sb_note = -1;                    /* (the hand's note sounds: nothing of ours to let go) */
    if (!in) {
        if (sb_note >= 0) {
            act = 2;
            *at = ns ? so[0] : 0u;
        }
        was = 0u;
    } else {
        uint32_t p = set.sbass_plays % SBP_N;
        if (p == SBP_KICKS ? kick : p == SBP_HOLD ? !was : fresh || nr || !was) {
            act = 1;
            *at = p == SBP_KICKS ? k_at : h_at;
            *vel = kick ? 112u : 92u;
            if (!was)
                step = 0u;
            *note = (int32_t)(root + (p == SBP_LINE ? LINE[step++ & 3u] : 0u));
        }
        was = 1u;
    }
    for (i = 0; i < m; i++) {            /* UNDER: from the 16th the slice changed on (else the block's start) */
        if (!fresh || !ns || i >= so[0])
            g += (want - g) * 0.02f;
        mono[i] *= g;
    }
    sb_gain = g;
    sb_in = (uint8_t)in;
    if (*at >= m)
        *at = 0u;
    return act;
}
static void bass_block(uint32_t m, const brk_status_t *st, const uint16_t *so, const uint8_t *si, uint32_t ns,
                       const uint16_t *ro, const uint8_t *rb, uint32_t nr, float *mono)
{
    static float lvl = 0.8f, g = 1.0f;
    static uint32_t hold, dec;
    float want = (float)set.bass_level * 0.01f, low = 1.0f - 0.9f * (float)set.bass_duck * 0.01f;
    uint32_t i, j = 0u, playing = st->playing, at = 0u;
    {                                    /* the keys' SNAP, in 16ths of this break (PRD_BASS 11.1) */
        const brk_break_t *b = brk_get_break_ctx(ch_engine);
        float g = b && b->nslices ? SNAP_SL[snap_index()] * (float)(b->bars * 16u) / (float)b->nslices : 0.0f;
        bass_snap_g = playing && g >= 0.999f ? (uint32_t)(g + 0.5f) : 0u;
    }
    bass_commands_apply();
    if (!bass_snap_g && bass_pend_n) {   /* (stopped, or no grid: what waits, now) */
        uint32_t k;
        for (k = 0; k < bass_pend_n; k++)
            bass_apply_one(&bass_pend[k]);
        bass_pend_n = 0u;
    }
    static float lfo_slow = -1.0f;       /* STRETCH: the wobble's phase in slow motion, -1 on the bar */
    if (bass_lfo_beats > 0.0f && playing && st->stretch > 1.0f) {
        float spb = (float)BRK_SR * 600.0f / (float)set.tempo_x10;
        if (lfo_slow < 0.0f) {           /* (from where it was) */
            float ph = ((float)(st->steps ? (st->steps - 1u) & 15u : 0u) + st->phase) * 0.25f / bass_lfo_beats;
            lfo_slow = ph - (float)(int32_t)ph;
        }
        lfo_slow += (float)m / (spb * bass_lfo_beats * st->stretch);
        lfo_slow -= (float)(int32_t)lfo_slow;
        bass_set_lfo_phase(ch_bass, lfo_slow);
    } else
        lfo_slow = -1.0f;
    if (lfo_slow < 0.0f)
    if (bass_lfo_beats > 0.0f && playing && ns) {   /* the wobble on the bar: its phase at this block's start */
        float spb = (float)BRK_SR * 600.0f / (float)set.tempo_x10;   /* (samples a beat) */
        float ph = ((float)si[0] * 0.25f - (float)so[0] / spb) / bass_lfo_beats;
        bass_set_lfo_phase(ch_bass, ph - (float)(int32_t)ph + (ph < 0.0f ? 1.0f : 0.0f));
    }
    {                                    /* this block's actions at their samples: the split's note, a grid point's */
        uint32_t pos = 0u, a_sb = m, a_g = m, k;
        int act = 0;
        int32_t note = 0;
        uint8_t vel = 100u;
        act = sb_plan(st, so, ns, ro, rb, nr, m, mono, &at, &note, &vel);
        if (act)
            a_sb = at;
        if (bass_snap_g && bass_pend_n && ns && st->steps)
            for (k = 0; k < ns; k++) {
                uint32_t abs = st->steps - ns + k;   /* (the 16th begun at so[k], counted from PLAY's first: 0) */
                if (abs % bass_snap_g == 0u) {
                    a_g = so[k] < m ? so[k] : 0u;
                    break;
                }
            }
        for (k = 0; k < 2u; k++) {       /* (the earlier first) */
            uint32_t a = a_sb <= a_g ? a_sb : a_g;
            if (a >= m)
                break;
            if (a > pos)
                bass_render(ch_bass, bass_buf + pos, a - pos);
            pos = a;
            if (a == a_sb) {
                if (act == 1) {
                    bass_note_on(ch_bass, (uint8_t)note, vel);
                    sb_note = (int16_t)note;
                    sb_hits++;
                } else if (act == 2) {
                    bass_note_off(ch_bass);
                    sb_note = -1;
                }
                {                        /* recorded (rc_poll): at its tick */
                    uint8_t w = sb_rec_w;
                    if ((uint8_t)(w - sb_rec_r) < SB_REC && st->steps) {
                        float spt = (float)BRK_SR * 600.0f / (float)set.tempo_x10 / (4.0f * (float)RC_TPS);
                        sb_rec[w % SB_REC].t = (int32_t)((st->steps - 1u) * RC_TPS) +
                                               (int32_t)(st->phase * (float)RC_TPS) - (int32_t)((float)(m - a) / spt);
                        sb_rec[w % SB_REC].note = act == 1 ? (uint8_t)note : 0xFFu;
                        sb_rec_w = (uint8_t)(w + 1u);
                    }
                }
                a_sb = m;
            } else {
                bass_pend_fire();
                a_g = m;
            }
        }
        at = pos;
    }
    bass_render(ch_bass, bass_buf + at, m - at);
    if (!playing || !set.bass_duck)
        nr = 0u, hold = 0u;
    for (i = 0; i < m; i++) {
        while (j < nr && ro[j] <= i) {
            if (rb[j] & 1u << ROLE_KICK && !sb_in)   /* (under the followed break its kicks are the bass's notes) */
                hold = 1100u;            /* (25 ms held down) */
            j++;
        }
        if (hold) {
            hold--;
            g += (low - g) * 0.02f;      /* (down in ~2 ms) */
        } else
            g += (1.0f - g) * 0.0005f;   /* (back in ~150 ms) */
        lvl += (want - lvl) * 0.002f;
        bass_buf[i] *= lvl * g;
        if (++dec >= 8u) {
            float x = bass_buf[i] * 100.0f;
            dec = 0u;
            bass_scope[bass_scope_w % BASS_SCOPE] = (int8_t)(x > 127.0f ? 127.0f : x < -127.0f ? -127.0f : x);
            bass_scope_w = (uint8_t)(bass_scope_w + 1u);
        }
    }
    bass_duck_now = 1.0f - g;
    if (bass_duck_now > bass_duck_peak)
        bass_duck_peak = bass_duck_now;
    meter_bass = meter(bass_buf, m, meter_bass);
}

static float rt_throw(uint32_t s)        /* ROUTE's SEND of source s when it goes into the DELAY and the REVERB (ECHO), not a bus */
{
    if (set.fxb.send_to[s] < BRK_BUSES)
        return 0.0f;
    return (float)set.rt_send[s] * 0.01f;
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static struct { float mono[APP_BLOCK], r[APP_BLOCK], echo[APP_BLOCK], verb[APP_BLOCK], ovl[APP_BLOCK]; } bus PLAT_SPARE;
    float *const mono = bus.mono, *const r = bus.r, *const echo = bus.echo, *const verb = bus.verb, *const ovl = bus.ovl;

    if (!ch_engine || !ch_fx) {
        memset(lr, 0, (size_t)n * 2u * sizeof(*lr));
        return;
    }
    float gain = muted ? 0.0f : (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;
    brk_status_t st;
    uint32_t t0 = plat_ms(), done = 0u, total = n;
    if (sync_c != sync_seen) {
#ifdef PLAT_HOST
        uint32_t now24 = plat_ms() * 24000u;
#else
        uint32_t now24 = plat_ticks24();
        if (!now24)
            now24 = plat_ms() * 24000u; /* startup fallback; hardware uses the free-running 24 MHz counter */
#endif
        int32_t d;
        d = (int32_t)(now24 - sync_t24);  /* signed: the fitted tick can be just ahead of now */
        float age = (float)d * ((float)BRK_SR / 24000000.0f);
        sync_seen = sync_c;
        if (age > -(float)BRK_SR * 0.05f && age < (float)BRK_SR * 0.25f)
            brk_sync_ctx(ch_engine, sync_n24, age);
    }
    while (n) {
        uint32_t m = n < APP_BLOCK ? n : APP_BLOCK, i;
        brk_sends_ctx(ch_engine, echo, verb);           /* the slices' throws into the delay and the reverb */
        brk_overlay_out_ctx(ch_engine, ovl);            /* the pack's loops, beside the break */
        brk_shots_out_ctx(ch_engine, rt_shots);         /* (ROUTE: the shots on a bus of their own) */
        brk_engine_context_render(ch_engine, mono, m);
        {                                /* the MIXER's BREAK fader (eased: no zipper), on the break and its throws */
            static float lvl = 1.0f;
            float want = (float)set.brk_level * (gm_duck ? 0.0015f : 0.01f);   /* (CHOPPERS: a slice nobody caught) */
            float sb = rt_throw(0u), sl = rt_throw(2u), ss = rt_throw(3u);
            for (i = 0; i < m; i++) {
                lvl += (want - lvl) * 0.002f;
                mono[i] *= lvl;
                echo[i] *= lvl;
                verb[i] *= lvl;
            }
            if (sb + sl + ss > 0.0f)     /* ROUTE's SEND: each source thrown into the DELAY and the REVERB */
                for (i = 0; i < m; i++) {
                    float t = mono[i] * sb + ovl[i] * sl + rt_shots[i] * ss;
                    echo[i] += t;
                    verb[i] += t;
                }
            meter_brk = meter(mono, m, meter_brk);
        }
        meter_ov = meter(ovl, m, meter_ov);   /* (the loops and the shots: their faders in the engine, brk_ly_gain) */
        meter_sh = meter(rt_shots, m, meter_sh);
        if (set.clk_out) {               /* clock out: each tick due as its sample plays (a block from now) */
            uint16_t off[16];
            uint32_t k, nt = brk_clock_ticks_ctx(ch_engine, off, 16u);
            for (k = 0; k < nt && (uint8_t)(clkq_w - clkq_r) < CLKQ; k++) {
                clkq_due[clkq_w % CLKQ] = (uint8_t)(t0 + (uint32_t)((float)(done + off[k] + total) * MS_PER_SAMPLE + 0.5f));
                clkq_w++;
            }
        }
        done += m;
        {                                /* the metronome's clicks: on the beats begun, the bar's first higher */
            uint16_t off[8];
            uint8_t idx[8];
            uint32_t k, ne = brk_step_events_ctx(ch_engine, off, idx, 8u);
            nclick = 0u;
            for (k = 0; k < ne; k++)
                if ((set.click || count_click) && !(idx[k] & 3u) && nclick < 4u) {
                    click_at[nclick] = off[k];
                    click_hi[nclick++] = idx[k] == 0u;
                }
        }
        brk_status_ctx(ch_engine, &st);
        {                                /* BAND GATE's hits: this block's 16ths and the slices begun (A-49j) */
            uint16_t so[8], ro[8];
            uint8_t si[8], rb[8];
            uint32_t ns = brk_step_events_ctx(ch_engine, so, si, 8u), nr = brk_role_events_ctx(ch_engine, ro, rb, 8u);
            brk_fx_hits_ctx(ch_fx, so, si, ns, ro, rb, nr);
            if (ch_bass)                 /* the bass: ROUTE's source 1, ducked on the break's kicks (PRD_BASS 4) */
                bass_block(m, &st, so, si, ns, ro, rb, nr, mono);
        }
        brk_fx_sources_ctx(ch_fx, ch_bass ? bass_buf : 0, ovl, rt_shots);
        if (ch_bass && rt_throw(1u) > 0.0f)   /* its SEND into the DELAY and the REVERB */
            for (i = 0; i < m; i++) {
                float t = bass_buf[i] * rt_throw(1u);
                echo[i] += t;
                verb[i] += t;
            }
        /* ROUTE: each source in at its slot, its share around (PRD 8.5; route_push sets where); a pad's LAYER is the
         * loops and the shots */
        /* The SDK consumes each input sample before writing its left output: mono doubles as that output (1 KB saved). */
        brk_fx_process_ctx(ch_fx, mono, 0, echo, verb, 0, mono, r, m, st.pads);
        if (nclick || click_env > 1e-3f) {   /* the metronome's click: dry, over everything, both sides */
            uint32_t j = 0u;
            for (i = 0; i < m; i++) {
                float x;
                if (j < nclick && click_at[j] <= i) {
                    click_env = 1.0f;
                    click_ph = 0.0f;
                    click_inc = (click_hi[j] ? 2400.0f : 1500.0f) / (float)BRK_SR;
                    j++;
                }
                x = (float)(set.click ? set.click : count_click) * 0.006f * click_env * brk_sin_turns(click_ph);   /* (100 %: 0.6) */
                click_ph += click_inc;
                if (click_ph >= 1.0f)
                    click_ph -= 1.0f;
                click_env *= 0.9982f;    /* (~12 ms to -20 dB) */
                mono[i] += x;
                r[i] += x;
            }
            if (click_env < 1e-3f)
                click_env = 0.0f;
        }
        for (i = 0; i < m; i++) {
            lr[2u * i] = (int32_t)(mono[i] * gain);
            lr[2u * i + 1u] = (int32_t)(r[i] * gain);
        }
        lr += 2u * m;
        n -= m;
    }
}

/* (the audio interrupt, right after a render that took over 90 % of its time: PRD E-7) */
void app_overload(void) { if (ch_fx) brk_fx_overload_ctx(ch_fx); }

void app_panic(void)
{
    muted = 1u;
    if (ch_engine) brk_play_ctx(ch_engine, 0);
}

/* ----------------------------------------------------------------------- UI --- */
/* LY-054: flash operations must not race the layer's flash-backed decoders.
 * Ask the audio render to release every layer voice, wait for the actual 5 ms fades to finish,
 * and remember only the loops that were active so SAVE can resume them after the write. */
static void layer_resume_after_flash(uint8_t loops)
{
    uint32_t i;
    for (i = 0; i < BRK_LY_LOOPS; i++)
        if (loops & (1u << i))
            brk_ly_want_ctx(ch_engine, i, 1, 0u);       /* LYQ_NOW: restore the previously sounding loops */
}
static int layer_quiet_before_flash(uint8_t *resume)
{
    brk_ly_status_t st;
    uint32_t start = plat_ms();
    brk_ly_status_ctx(ch_engine, &st);
    *resume = st.on;
    brk_ly_stop_ctx(ch_engine);
    do {
#ifdef PLAT_HOST
        float discard[128];              /* the host has no audio interrupt; advance the real render deterministically */
        brk_engine_context_render(ch_engine, discard, 128u);
#endif
        brk_ly_status_ctx(ch_engine, &st);
        if (!st.busy)
            return 1;
    } while (plat_ms() - start < 30u);
    layer_resume_after_flash(*resume);  /* timeout: abort the flash operation and restore playback */
    return 0;
}

#ifndef PLAT_HOST
/* one copy each of the smallest helpers for the UI's code, called instead of written out in every place (-1.2 KB of flash);
 * the render above keeps its own inline */
static __attribute__((noinline)) float ui_clampf(float v, float lo, float hi) { return brk_clampf(v, lo, hi); }
static __attribute__((noinline)) int32_t ui_clamp(int32_t v, int32_t lo, int32_t hi) { return clamp(v, lo, hi); }
static __attribute__((noinline)) uint32_t ui_ms(void) { return plat_ms(); }
/* (a call with the font known: one register and a stack slot less, some 400 times) */
static __attribute__((noinline)) int32_t ui_text_t(int32_t x, int32_t y, const char *s, uint16_t c) { return cv_text(x, y, &FONT_T, s, c); }
static __attribute__((noinline)) int32_t ui_text_xs(int32_t x, int32_t y, const char *s, uint16_t c) { return cv_text(x, y, &FONT_XS, s, c); }
static __attribute__((noinline)) int32_t ui_w_t(const char *s) { return text_w(&FONT_T, s); }
#define cv_text(x, y, f, s, c) ((f) == &FONT_T ? ui_text_t(x, y, s, c) : (f) == &FONT_XS ? ui_text_xs(x, y, s, c) : (cv_text)(x, y, f, s, c))
#define text_w(f, s) ((f) == &FONT_T ? ui_w_t(s) : (text_w)(f, s))
#define brk_clampf ui_clampf
#define clamp ui_clamp
#define plat_ms ui_ms
#endif
static __attribute__((noinline)) void cv_strip(uint32_t h) { cv_begin(240u, h, C_BLACK); }   /* a strip of the screen, its ground */
#include "ui/common.c"
#include "ui/unlock.c"
#include "ui/bass.c"
#include "ui/fx.c"
#include "ui/pads.c"
#include "ui/keys.c"
#include "ui/global.c"
#include "ui/arp.c"
#include "ui/keybed.c"
#include "ui/seq.c"
#include "ui/rec.c"
#include "ui/edit.c"
#include "ui/highway.c"
#include "ui/chopper.c"
#include "ui/mixer.c"
#include "ui/screen.c"
#include "ui/demo.c"
#include "ui/main.c"
