/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the app's half of the contract with fm1-base (device/unity.c, host/plat_host.c) and its settings. */
#pragma once

/* Packed-glyph decode cache: keep the UI responsive while saving firmware flash. */
#define APP_FONT_CACHE 4096u
#include <stdint.h>
#include "plat.h"
#include "choppah/engine/brk.h"
#include "choppah/engine/brk_fx.h"
#include "build_version.h"

/* USB MIDI host adds static state. Move the USB-audio capture ring into the existing pool so the host stack fits
 * in SRAM without disabling USB recording. PLAT_POOL is empty in the host simulator. */
#define FM1B_UAC_RING_POOL 1

#define APP_NAME "CHOPPAH"
#define APP_TAGLINE "AMEN CHOPPER"
#define APP_DEFAULT_TEMPO_X10 1600u     /* 160 BPM */
#define APP_SPLASH_RGB RGB(255, 184, 70)
#define APP_SYS_TEXT                     /* the platform's own screens (crash, safe mode, update, calibration) write in
                                          * CHOPPAH's faces (app_sys_* in app.c): fm1-base's own 15- and 31-pixel ones
                                          * stay out of the flash (28 KB) */
#define APP_SPLASH                       /* the first screen at power-on is the app's (app_splash) */
void app_splash(void);
#define APP_PALETTE 1u                   /* gfx.c's amber */
#ifndef CH_BASS_SUBWAY
#define CH_BASS_SUBWAY 1                 /* the feature flag for EDIT's SUBWAY bass (docs/PRD_BASS.md v2): its screen,
                                          * sections, recall, the bass as ROUTE's source 1, MIXER's BASS, the duck.
                                          * 0: v1's compact page, the bass dry after the chain */
#endif
#ifndef CH_SPLIT_BASS
#define CH_SPLIT_BASS CH_BASS_SUBWAY     /* the feature flag for the bass in HOME's SPLIT (docs/PRD_BASS.md 10, PRD S-042):
                                          * its BASS part, the bass on the break it follows; needs CH_BASS_SUBWAY */
#endif
#ifndef CH_BASS_SESSION
#define CH_BASS_SESSION CH_SPLIT_BASS    /* the feature flag for the bass in the session (docs/PRD_BASS.md 11): its notes
                                          * on the keys' SNAP grid, recorded into the patterns (EDIT's and the split's),
                                          * played back, SEQ's BASS track and HIGHWAY's band; needs CH_SPLIT_BASS */
#endif
#ifndef CH_CHOPPERS_POINTS
#define CH_CHOPPERS_POINTS 1             /* the feature flag for CHOPPERS' points shown as they are won (TE-16): the score
                                          * lit in its rider's colour, a large +N beside it (quick catches added up), a
                                          * strip down that rider's side, a ring and more sparks on its bike.
                                          * 0: the score and a small +N over the bike, as before */
#endif
#ifndef CH_SEQ_MAP
#define CH_SEQ_MAP 1                     /* the feature flag for SEQ's map (docs/PRD_TAKE_EDITOR.md TE-24): the session's 16
                                          * patterns and the pattern's eight bars over the open track, the view framed; the
                                          * closed tracks as one line of tabs, so sixteen rows keep their names; a slice named
                                          * with its role wherever it is named (HIT 5 HAT).
                                          * 0: the closed tracks' headers, numbers alone, a box for the blank bars */
#endif
#ifndef CH_SEQ_ROLLS
#define CH_SEQ_ROLLS 1                   /* the feature flag for SESSION's piano rolls (docs/PRD_TAKE_EDITOR.md TE-25): SHOTS /
                                          * LOOPS a row a sound and BASS a row a semitone, as SLICES has its sixteen; FX and
                                          * AUTOMATION one line each, lower. 0: only SLICES has rows, all tracks as high */
#endif
#ifndef CH_HW_GEMS
#define CH_HW_GEMS 1                     /* the feature flag for HIGHWAY's one-shots (docs/PRD_TAKE_EDITOR.md TE-26): a spinning
                                          * stone over the middle of the road, its tail as long as it sounds, used up at the
                                          * playhead. 0: a stick on the rails beside the road, as before */
#endif
#ifndef CH_STRETCH_RELEASE
#define CH_STRETCH_RELEASE 1             /* the feature flag for STRETCH's RELEASE (docs/design/STRETCHER_FX_PAD.md): the pad let
                                          * go, the ratio falls back over that many bars and bounces there; SEL + K4 while it is
                                          * held, the tunnel on the screen until it is back. 0: off at once, as before */
#endif
#ifndef CH_STRETCH_LAYER
#define CH_STRETCH_LAYER 1               /* the feature flag for STRETCH over everything: the pack's loops and one-shots and the
                                          * bass's LFO go as slowly as the break and come back with it (3.3 KB of pool).
                                          * 0: they keep the tempo, as before */
#endif
#ifndef CH_CYCLIC
#define CH_CYCLIC 1                      /* the feature flag for S950, HALF SPEED's fourth MODE (docs/design/S950_CYCLIC.md): the
                                          * old Akai samplers' cyclic stretch, with settings and a picture of its own.
                                          * 0: HALF, DOUBLE and STRETCH, as before */
#endif
#ifndef CH_DEMO_2
#define CH_DEMO_2 1                      /* the feature flag for the demo's 2.0 scenes (docs/PRD.md B-54): CATCH, BARREL ROLL and
                                          * VORTEX (the pack's screen too), each with its lights.
                                          * 0: WAVE, TUNNEL and WORMHOLE, as before */
#endif
#ifndef CH_SPLIT_ROADS
#define CH_SPLIT_ROADS 1                 /* the feature flag for the split view's INTERCHANGE (docs/PRD.md S-043): two roads
                                          * swinging round each other in place of the two waveforms and their tears, once this
                                          * FM-1 has played more than SPLIT_ROADS_BARS. 0: the torn waveforms, always */
#endif
#ifndef CH_UNLOCKS
#define CH_UNLOCKS 1                     /* the feature flag for the unlocks (docs/PRD.md R-12): what the FM-1's bars played
                                          * open (ui/unlock.c's table), the UNLOCKED screen, GLOBAL > SYSTEM's NEXT UNLOCK.
                                          * 0: none of it (INTERCHANGE has its own flag, above) */
#endif
#ifndef CH_GLO_TABS
#define CH_GLO_TABS 1                    /* the feature flag for GLOBAL as tabs (docs/PRD.md H-009a): CONNECT, PLAY, SYSTEM and
                                          * PACK across the row under the header, the open one's parts under them, SYSTEM
                                          * laid out again. 0: the accordion, as before */
#endif
#ifndef CH_MIDI_IN
#define CH_MIDI_IN 1                     /* the feature flag for GLOBAL > CHANNEL's NOTES, CC and PC IN (docs/PRD.md M-009): SEL +
                                          * K2..K4, each ignored on its own; the clock and the transport are the MIDI part's.
                                          * 0: all of them come in, always, as before */
#endif
#ifndef CH_X2_CC
#define CH_X2_CC 1                       /* the feature flag for CC 45, CLOCK IN's FOLLOW X2 without the menu (docs/PRD.md M-010),
                                          * landing on the clock's bar. 0: CC 45 does nothing, as before */
#endif
#ifndef CH_ARP_KEYS
#define CH_ARP_KEYS 1                    /* the feature flag for ARP as its black keys (docs/PRD_LAYER.md 3.4b, ui/keybed.c): what
                                          * sounds is open, a running loop a lane under the keys. 0: the page before (the
                                          * effect's view, the loop lanes, the shot's envelope, the key strip) */
#endif
#ifndef CH_MIX_TABS
#define CH_MIX_TABS 1                    /* the feature flag for LFO's MIXER as tabs (docs/PRD.md A-58): LEVELS, ROUTE and
                                          * GROOVE across the row under the header, the open one the whole page.
                                          * 0: the accordion under its path, as before */
#endif
#ifndef CH_BUSES
#define CH_BUSES CH_MIX_TABS             /* the feature flag for the FX buses (docs/PRD.md 8.5a): four buses and MASTER in place
                                          * of one chain, ROUTE and the FX page drawn as them, an effect's own sound sent to
                                          * another bus. Needs CH_MIX_TABS. 0: the chain and IN AT, as before */
#endif
#define SPLIT_ROADS_BARS 2500u           /* the FM-1's total (GLOBAL > SYSTEM's BARS PLAYED, R-11) INTERCHANGE opens after */
#define APP_BLOCK 128u                  /* bounded render scratch: process 256-frame callbacks in two chunks */
#define APP_DIM_LEVELS                   /* expose adjustable dim pulse; slice-role LEDs use its 500 ns minimum */
#define APP_CANVAS_PX (240u * 60u)       /* draw in strips of 60 rows at most: the pool goes to the breaks (and the
                                          * Bluetooth audio queue) */
#ifdef APP_VERSION
#define CH_VERSION APP_VERSION
#else
#define CH_VERSION "DEV"
#endif

/* MIDI and Bluetooth (PRD N-1, N-2, N-5): the GLOBAL page's clock in / out and Bluetooth MIDI. The platform calls
 * app_loop every pass of the main loop (MIDI in), app_tick at 1 kHz (clock out on time); Bluetooth starts at
 * power-on as the saved setting says, advertising as "CHOPPAH XXXX" */
#define APP_LOOP
#define APP_OVERLOAD                     /* the render over 90 % of its time: the FX chain sheds slots (PRD E-7) */
void app_loop(void);
#define APP_TICK
void app_tick(void);
int app_ble_at_boot(void);
#define APP_BLE_AT_BOOT (app_ble_at_boot())
#define BLE_DEVICE_NAME "CHOPPAH"

/* the store (PRD 8.4): settings in Felucca's settings pair, the panel calibration where every fm1-base firmware
 * keeps it. The break bank will take 0x97000..0xD9FFF and PLAT_XDATA1 (M5), patterns 0xDA000 (M2). */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_PAT, OBJ_BARS, OBJ_MQ, OBJ_NOBJ };   /* OBJ_BLE: Bluetooth's address and
                                         * pairing; OBJ_PAT: the 16 patterns; OBJ_BARS: the bars this FM-1 has played
                                         * (MATHCORE's scenes until 6 Dec 2026: told apart by the magic); OBJ_MQ: the
                                         * pack's own state */
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u, 0xDA000u, 0xD6000u, 0xD8000u}

/* backup and restore over USB (fm1.toml backup = true: fm1-base device/backup.c, PRD_PACKS §10.12): the settings, the 16
 * patterns, the pack's own state (its loop settings, keys and layer), all or nothing, the FM-1 asking RESTORE FROM USB? first.
 * Never the panel's calibration (the unit's), the bars played (OBJ_BARS: the unit's too) nor Bluetooth's pairings (OBJ_BLE: this FM-1's, and a backup may be
 * shared on choppah.app). The pack's banks are the hub's section of the same file (fm1link.js READ / BEGIN..COMMIT),
 * restored before it. The image's version follows the objects: a new magic in one of them, a new version here */
#define APP_BACKUP_OBJS {OBJ_SETTINGS, OBJ_PAT, OBJ_MQ}
#define APP_BACKUP_MAGIC 0x4B424843u     /* "CHBK" */
#define APP_BACKUP_VERSION 2u          /* (2: MATHCORE's scenes out, 6 Dec 2026) */
#define APP_BACKUP_WHAT "REPLACES SETTINGS"
int app_backup_playing(void);            /* 1: playing (a restore refused: STOP FIRST) */
void app_backup_flush(void);             /* a backup starts, stopped: what isn't saved yet, saved (SAVE's) */
void app_backup_hold(int on);            /* a backup streams: SAVE waits */
void app_backup_restored(void);          /* a restore done: everything from the flash again */

/* the pool: the break playing, decoded to 16-bit PCM (PRD 8.2). M1 has one buffer; M5 adds the second */
#define CH_PCM_MAX 106496u               /* samples: 4.8 s at 22.05 kHz (2 bars at 99.4 BPM and up: Funky Drummer) */
#define CH_RATE 22050u                   /* the built-in break's rate */

/* the contract: the platform calls these */
void app_init(void);                     /* boot: the engine, then the saved settings (or defaults) */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);   /* audio interrupt: n stereo frames, 24-bit */
void app_panic(void);                    /* silence now (before an update rewrites the flash) */
void app_ui_init(void);                  /* the first screen, after the splash */
void app_frame(void);                    /* the UI: input and a redraw, about 60 times a second */
void app_input_only(void);               /* between frames: input only */
void app_say(const char *a, const char *b);   /* a short message on the screen */
int arp_chromatic_note(uint32_t key, uint32_t *shot, uint8_t *note);

/* the break manager's SysEx (ui/main.c app_sysex: the pack, PRD S-003) */
#define APP_SYSEX
int app_sysex(const uint8_t *p, uint32_t n);

/* the host simulator's own commands (app_host_cmd in app.c) */
#define APP_HOST_CMD
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d);
#define APP_HOST_FAILS                   /* expect_bpm's failures, counted into the run's */
int app_host_fails(void);
#define APP_HOST_EXPECT                  /* expect page / gpage / kpage / seq_lane / fx_focus / fx_on / lane_kick /
                                          * lane_hat / pattern / brk / brk_next / help / drums_chain / lobo */
int app_expect(const char *what, int *got);
