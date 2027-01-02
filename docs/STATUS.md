# CHOPPAH — status snapshot of the feature PRDs

**Shared brand and interaction base:** [CHOPPAH shared design system](https://choppah.app/hub/developers/#design-system). **FM-1 controls:** [FM-1 design-system extension](CHOPPAH_DESIGN_SYSTEM.md). This document tracks implementation evidence and acceptance.

**Historical evidence matrix:** baseline snapshot 2026-12-01 with incremental updates through 2026-12-09. It is not a current release checklist and its old build-budget figures are not current measurements. Some rows below refer to superseded MATHCORE / FILL work; those are historical evidence only and must not be interpreted as current product scope.

**Current release authority:** [RELEASE_2.0.md](RELEASE_2.0.md) and [FIRMWARE_RELEASE_TODOS.md](FIRMWARE_RELEASE_TODOS.md). Current product scope is [PRD.md](PRD.md); interaction rules are [CHOPPAH_DESIGN_SYSTEM.md](CHOPPAH_DESIGN_SYSTEM.md).

**Hardware status:** no physical FM-1 acceptance record is present in this document as of 10 December 2026. CPU, timing, flash-write safety, gapless break changes, MIDI stability and long-soak gates remain release-blocking until evidenced in [HARDWARE_CHECK.md](HARDWARE_CHECK.md). Do not mark a feature HW based on host tests or emulator behaviour.

| State | Means |
| --- | --- |
| **HW** | Passed on a physical FM-1, with the record (firmware SHA, device and log/recording) in `docs/HARDWARE_CHECK.md` |
| **HOST** | In source and held by automated CI tests |
| **SRC** | In source without an automated test holding it |
| **HUB** | Hub-side implementation, held by Hub tests |
| **OPEN** | Not built or not passing |
| **DEF** | Deferred, changed or superseded; read the row's note |

**Important:** this matrix is detailed historical requirement evidence, not proof that the current default branch is release-ready. Reconcile any row used for 2.0 against current source, current tests and the exact candidate SHA before release.

| State | Means |
| --- | --- |
| **HW** | Passed on a physical FM-1, with the record (firmware SHA, the device, the log or recording) in `docs/HARDWARE_CHECK.md` |
| **HOST** | In the source and held by an automated test that runs in CI (engine tests, host scenarios, node tests) |
| **SRC** | In the source; no automated test holds it |
| **HUB** | The hub's side (choppah-hub), held by the hub's own tests; listed here so the PRD reads whole |
| **OPEN** | Not built, or built and not passing |
| **DEF** | Deferred, or changed / superseded by a later decision (the row says by what) |

**No requirement is HW yet.** Nothing in either repository records a physical FM-1 acceptance run; every P0 that
needs the device (timing, CPU, memory, no-pop flash writes, long soaks) is HOST at best and stays release-blocking
until `docs/HARDWARE_CHECK.md` (issues #7, #9, #10) is run and recorded.

**Last recorded build budget** (1 Dec 2026, GLITCH, DOUBLE in HALF SPEED, SCRATCH, `a64ac7b`): image 561,720 of 581,564 B (19,844 left);
`.data+.bss` 97,020 of 98,304 B (1,284 left: the waveform caches moved to the pool); `.ram_text` 17,288 of 32,768 B; pool 315,176 of 344,064 B. The host bench (`tests/engine/bench.c`): the break's
voice 5.4 µs a 256-sample block on the host, the legacy four-lane groove benchmark about +1 %, and its scheduler about +10 %; this is historical and does not describe the current product. The device's factor is unknown (#9).

## Pitch modes (PRD.md S-008..S-009a)

| ID | P | Requirement | State | Evidence |
| --- | --- | --- | --- | --- |
| S-009a | P1 | RESAMPLE pitch mode (19 Dec 2026): the break keeps its own pitch when the tempo changes; GLOBAL > PLAY > PITCH K1 cycles KEEP LENGTH, SPEED, RESAMPLE; `pitch_keep` 3, older saves 1/2 unchanged | HOST | engine `test_resample`; `tests/pitch.sh` (`g_pitch_resample.png`, caption "SAME PITCH AT ANY BPM"); emulator pitch checks at 144.72 and 99.81 BPM; on the FM-1: user reported RESAMPLE working after flashing `FM-1_8600` (19 Dec 2026), `docs/HARDWARE_CHECK.md` record not yet filled |
| S-010a | P1 | HOME's GATE from OFF to 0 %, silence to play over (31 Dec 2026) | HOST | engine `test_gate_silent`; scenario `gate.txt` (0 %: -180 dB, keys and a roll over it, kept over a power cycle) |

## The pads: GLITCH, DOUBLE and SCRATCH (PRD.md 8.1a)

| ID | P | Requirement | State | Evidence |
| --- | --- | --- | --- | --- |
| PD-001 | P1 | DOUBLE (HALF SPEED's MODE): the loop x2 x3 x4 on the grid, CHOP or SPEED, back in phase | HOST | engine `test_double_scratch` (2X and 4X slices a step, the slice at twice the step, in phase let go, SPEED twice the speed, HALF still half); 1 Dec 2026 |
| PD-001a | P1 | STRETCH (HALF SPEED's MODE): RATE x2 to x32, GRAIN, TIME (OFF, 1/16 to 4 BARS), the pitch kept, only while the pad is held; slices played on the keys leave no hole | HOST | `tests/stretch.sh` (8x and 32x heard as asked, halfway and there with TIME at a bar and at four, off let go, the loop and a key's loop slowed by it, in time again let go, no silence between slices or on the way), engine `test_stretch_pad_ratio`, `test_keys_no_gap`, `test_stretch_time`, `test_stretch_slow`, `test_half_modes_apart`, `test_stretch_keys`; its sound and load on an FM-1 to check; 15 Dec 2026 |
| PD-001a (RELEASE) | P1 | STRETCH's RELEASE (SEL + K4: OFF, 1/16 to 4 BARS): let go, the ratio falls back and bounces twice, the tunnel on until it is back | HOST | engine `test_stretch_release` (the bounces, its length, heard as shown, never quiet, on the grid after, pressed again, HALF pressed on the way), `stretch_release.txt` by `tests/stretch.sh`; its sound and feel on an FM-1 to check; 22 Dec 2026 |
| PD-001a (LAYER) | P1 | STRETCH takes the pack's loops and one-shots and the bass's LFO with it | HOST | engine `test_stretch_layer` (4x as slow, the pitch kept, no click, the loop sample for sample on its bars after, a one-shot 4x as long), `tests/layer.sh`; the bass's LFO has no test; the load with two loops and four shots on an FM-1 to check; 22 Dec 2026 |
| PD-001b (LAYER) | P1 | A loop keeps its pitch to the last sample, at any rate: its place is whole samples and the rest (one float was 17 cents flat at 16 kHz from 65,536 samples on) | HOST | engine `test_loop_pitch` (11025, 16000, 22050 Hz, 8 bars); 25 Dec 2026. Not tried on a device |
| PD-001b | P1 | STRETCH's picture: the tunnel | HOST | `tests/scenarios/stretch.txt` (`stretch_*`), `pads.txt` (`p_stretch`); its frame rate on an FM-1 to check; 15 Dec 2026 |
| PD-001c | P1 | S950 (HALF SPEED's MODE 4): RATIO, D-TIME, AUTO-D, TYPE | HW | `tests/s950.sh` (25 % and 400 % heard as asked, both ends of D-TIME, STRETCH's settings untouched, off let go, no hole between slices), engine `test_cyclic`, `test_cyclic_layer`; open: the sound, the load and AUTO-D's pause on an FM-1, a comparison with a real S950; 29 Dec 2026: Laurens tried the beta and says it all works (no load figures kept) |
| PD-001d | P1 | S950's picture: the ribbon | HW | `s950.txt`, `pads.txt` (`p_s950`); its frame rate on an FM-1 to check; 29 Dec 2026: Laurens tried the beta and says it all works (no load figures kept) |
| PD-002 | P1 | DOUBLE's picture | HOST | `tests/scenarios/pads.txt` (`p_dbl`, `p_dbl3`); 1 Dec 2026 |
| PD-003 | P1 | SCRATCH: the hand stops it, ALGORITHM moves it either way, the other black keys cut, let go it spins back on the beat | HOST | engine `test_double_scratch` (silent stopped, forward and back, behind where it was, a black key cuts and is no pad, back at speed and on the beat); on the device (the feel of the knob, the level against its speed): OPEN, `docs/HARDWARE_CHECK.md`; 1 Dec 2026 |
| PD-004 | P1 | SCRATCH's picture | HOST | `tests/scenarios/pads.txt` (`p_scratch`, `p_scratch_back`, `p_scratch_cut`); 1 Dec 2026 |
| PD-005 | P1 | GLITCH: the parts on the grid, each its treatment, quantised, back in phase | HOST | engine `test_glitch` (AMOUNT 0 and 100, another pattern, quantised to the next part, a STUT stays on its 1/32, a REV runs backwards, in phase let go); the sound on the device: OPEN; 1 Dec 2026 |
| PD-006 | P1 | GLITCH's picture | HOST | `tests/scenarios/pads.txt` (`p_glt_wait`, `p_glt`, `p_glt16`); 1 Dec 2026 |
| PD-007 | P2 | DUB's feedback to 98 % (SAFE off) | HOST | engine `test_dub` (98 % rings longer than 70 %, never past full scale); 10 Dec 2026 (was 116 %, 1 Dec 2026) |
| PD-010 | P1 | DUB: the chain's DUB and the DUB pad independent (one DUB in the chain), the delay pool in two fixed halves (~0.34 s each), ECHO and the black keys' DELAY into the pad's without a chain DUB | HOST | engine `test_dub_instances` (a second DELAY passes untouched, the pad's tail kept, FREEZE, ECHO and a black key's DELAY in the pad's line, 3/16 x 2 at 170 BPM not capped, 1/2 at 40 BPM capped and told, stepped 0.1–80 ms choices below 1/16, the chain's time changed while the pad's frozen tail plays on, a chain DUB put in beside the pad's long frozen tail, the chain DUB's MIX a send: dry untouched, throws back at full); the pool in two fixed halves (~0.34 s each), PRESETS cycles a chain DUB's effect and K1 on its PRESET page chooses a preset, a 1.11 DELAY or DUB pad migrates with its pair decay (the DUB's feedback the root of 1.11's, after a slot's 95 %: p[1] = fb² / 0.95; SAFE off where it would cut the tail; engine check on 1.11's ping-pong at 0.475 and 0.95), CLASSIC DUB and BROKEN MACHINE repeats keep level and die away, `tests/chpk.test.mjs` (FXCH's DUB extension on the 1/255 grid, legacy edits kept), `tests/fm1link.test.mjs` (GETSND's legacy prefix, the extension after SLCE); the target build, listening and the load on the FM-1: OPEN; 11 Dec 2026 |
| PD-008 | P1 | RANDOM's MODE: SHUFFLE, DRIFT (within RANGE), TWIST (REV, RPT, X2) | HOST | engine `test_random_modes` (DRIFT +-2 never out of range, the status's slice the one sounding, TWIST 100 % twists); the sound on the device: OPEN; 2 Dec 2026 |
| PD-009 | P1 | RANDOM's three pictures (roulette, jumps, reels) | HOST | `tests/scenarios/pads.txt` (`p_rnd`, `p_rnd_drift`, `p_rnd_twist`); 2 Dec 2026 |
| PD-011 | P1 | GLITCH pad's CHROMATIC mode: the other 26 keys play the active slice as a configurable keyboard; release returns to the slice view | SRC | Host capture in `tests/scenarios/pads.txt` (`p_chromatic` and its animated sweep); audio on the FM-1 remains OPEN; 12 Dec 2026 |

## The FX page's accordion (PRD.md 8.2a)

| ID | P | Requirement | State | Evidence |
| --- | --- | --- | --- | --- |
| A-49c | P1 | One list: CHAIN, each slot and its parts; FX the next slot | HOST | `tests/scenarios/fxchain.txt` (the parts, on to slot 3, FX to slot 4, back to CHAIN), `fxviews.txt`, `mbcomp.txt`, `pages.txt`; 2 Dec 2026 |
| A-49d | P1 | Open is on: SEL + FX opens and folds; the open slot's picture, levels and parts; MB COMP's and DUB's own views | HOST | `tests/scenarios/fxchain.txt`, `fxviews.txt`, `mbcomp.txt` (screens); the DUB's own view (the live echo visual, the preset's name on it); 11 Dec 2026 |
| A-49e | P1 | A mix ring for every slot; K4 the mix; CHAIN's K1–K4 the slots' mixes | HOST | `tests/scenarios/fxchain.txt` (CHAIN's K1 to 50 %: `fx1_mix`); 2 Dec 2026 |
| A-49f | P1 | MOD: RATE DEPTH TARGET, the mix on K4, SHAPE on PRESETS | HOST | `tests/scenarios/fxviews.txt` (the FILTER's MOD); `fx_shape`; 2 Dec 2026 |
| A-49h | P2 | MB COMP in the theme's three colours; the reduction's heat | SRC | the screens of `mbcomp.txt` (`app/docs/img/screen-mbcomp*.png`); 2 Dec 2026 |
| A-49g | P2 | The tab bar's chain at a glance; no waveform on FX | SRC | the screens of `fxchain.txt`; 2 Dec 2026 |
| A-49i | P1 | Six chain slots: 5 and 6 appended to the settings, all slots' state in the pool, slim lines, SEL + K1 / K2 on CHAIN, CC 102–109 | HOST | `tests/scenarios/bandgate.txt` (slot 5 and 6, CHAIN's SEL mixes: `fx5_mix`, `fx6_mix`, the MB COMP and DUB views, the MIXER), engine `test_band_gate` (slots 5 and 6 sound); the build (with the recorder): image 577,064 B, RAM 97,196 B, pool 333,032 B (8 KB spare kept). On the FM-1: the load with six heavy slots, #9; 2 Dec 2026 |
| A-49j | P1 | BAND GATE: keyed on an octave band; LEVEL, DUCK, STEP, SLICE; ALL, BAND, BELOW, ABOVE | HOST | engine `test_band_gate` (LEVEL shut and open, DUCK, BAND leaves 8 kHz, ABOVE shuts it, STEP only on its 16ths, SLICE on a snare), `tests/scenarios/bandgate.txt` (`bg_trig`, the screens); host cost as PUNCH's. Ears on the FM-1: OPEN; 2 Dec 2026 |
| A-49k | P1 | SHAPER: a transient shaper made for breaks (ATTACK, SUSTAIN, LENGTH; SC HPF, OUTPUT, CLIP) | HOST | engine `test_shaper` (fronts and tails up and down, a ghost 16 dB under a snare keeps its front, a steady 80 Hz note left alone, the soft clip), `tests/scenarios/shaper.txt` (the screens); host cost about DRIVE's; image +1.4 KB. Ears and load on the FM-1: OPEN; 31 Dec 2026 |
| PD-003a | P1 | CHOKE's shots: a pool set on ARP (BREAK: CHOKE), one at random a press, ALGORITHM and REPEAT to hit again, SHIFT early or late | HOST | `tests/choke.sh` (the pool, no shot twice running, ALGORITHM, 1/8 on the grid, SHIFT 30 ticks late and early, a take, stopped), engine `test_layer` (a timed shot). Ears and feel on the FM-1: OPEN; 1 Jan 2027 |

The accordion's cost (2 Dec 2026, on `8068c7a`): image 564,224 B (+2,344; 17,340 left), `.data+.bss` unchanged
(97,020), `.ram_text` unchanged. Its pictures are drawn in the main loop (about 500 points of `x_plot` a frame, ~15
frames a second while a slot is open): the device's frame time is not measured yet (#9).

## EDIT's bass, SUBWAY (PRD_BASS.md v2)

Branch `feat/bass-subway`, 19 Dec 2026; SDK `bass_mod_t`: choppah-sdk PR #187.
Device build (host toolchain, 19 Dec 2026): image 549,248 of 581,564 B (+8,104 against main's 541,144); `.data+.bss`
97,084 of 98,304 B (−16); pool 338,932 of 344,064 B (+2,084). Device CPU and frame time not measured.

| ID | P | Requirement | State | Evidence |
| --- | --- | --- | --- | --- |
| BS-01 | P0 | SUBWAY: the tunnel, header, tabs, foot; whole screen in 60-row bands | HOST | `bass.txt` (screenshots of every section, the portal, the duck); 19 Dec 2026 |
| BS-02 | P0 | Sections; SELECT stops at the ends; EDIT again the next; PRESETS the engine; ALGORITHM the break | HOST | `bass.txt` (`bass_sec`, `bass_engine`), `pages.txt`; 19 Dec 2026 |
| BS-03 | P0 | The knob map; greyed states | HOST | `bass.txt` (`bass_tone0`, `bass_depth`, `bass_duck`); the off-state seen in its shots; 19 Dec 2026 |
| BS-04 | P0 | Per-engine recall, saved; RESET ALL | HOST | `bass.txt` (REESE's CUTOFF kept across ACID and back, SAVE + reboot); 19 Dec 2026 |
| BS-05 | P0 | The scale and octave on the white keys, OCT− / OCT+ | HOST | `bass.txt` (`bass_note` 39 = D#2 in MINOR, 50 = D3 CHROMATIC from C3); 19 Dec 2026 |
| BS-06 | P0 | The bass as ROUTE's source 1; LEVELS K4 and the ROUTE BASS row | HOST | `bass.txt` (`bass_level`, `bass_rt_wet`), `route.txt`, `mixer.txt`; 19 Dec 2026 |
| BS-07 | P0 | The duck on the break's kick slices | HOST | `bass.txt` (`bass_ducking` > 40 % playing AMEN); by ear: OPEN (device) |
| BS-08 | P1 | The tempo-synced LFO, phase on the 16ths | SRC | SDK component test holds the LFO (`bass_set_lfo_phase`); the firmware's lock by ear: OPEN |
| BS-09 | P1 | Rings from the bass's own output, the portal, the duck on screen | HOST | `bass.txt` (`sw_lit` > 2 with a note held); 19 Dec 2026 |
| BS-10 | P1 | The screen reader: section, knobs, engine, note | SRC | `foot_knob` / `app_say`; `sr_audit.sh` 0 errors, 1 warning (main's own "debug"), 20 Dec 2026 |
| BS-20 | P0 | SDK `bass_mod_t`: attack, legato, sub octave, LFO | HOST | choppah-sdk `choppah_sdk_synth_component` (PR #187) |

### The bass in the SPLIT (PRD.md S-042, PRD_BASS §10)

Branch `feat/split-bass`, 20 Dec 2026. Device build (host
toolchain): image 553,836 of 581,564 B (+4,588 against main's 549,248: ~27.7 KB left); `.data+.bss` 97,116 of
98,304 B (+32); pool 338,936 of 344,064 B (+4). Device CPU and frame time not measured.

| ID | P | Requirement | State | Evidence |
| --- | --- | --- | --- | --- |
| S-042 | P1 | The bass in the split (BS-30..BS-33 below) | HOST | `split_bass.txt`; 20 Dec 2026 |
| BS-30 | P1 | SPLIT's BASS part: SELECT's order, chip, guide, knobs; saved, not recorded | HOST | `split_bass.txt` (`sp_part`, `sb_*`, SAVE + reboot), `home.txt`, `record_focus_automation.txt`; 20 Dec 2026 |
| BS-31 | P1 | Under the followed break's slices in every MODE; KICKS / HITS / HOLD / LINE; the root | HOST | `split_bass.txt` (`sb_from`: bar 2 in BAR, bits in bar 1 in BEAT 1/4; `sb_hits`, `sb_note_set`); the timing on the kicks by ear: OPEN (device) |
| BS-32 | P1 | UNDER FULL / DUCK / OUT; only while playing; EDIT's keys win | HOST | `split_bass.txt` (`sb_gain` 0 in B's bar with OUT, 100 in A's; STOP: `sb_note` −1); the hand's priority by code (`bass_hand`) |
| BS-33 | P1 | The split view with the bass; the reader | HOST | `split_bass.txt` (`sb_view` 1 playing, 0 stopped; shots); `sr_audit.sh` 0 errors, 1 warning (main's "debug"); frame time on the FM-1: OPEN |

### The bass in the session (PRD.md R-12, PRD_BASS §11, PRD_TAKE_EDITOR TE-18)

In PR #280, 20 Dec 2026. Device build (host toolchain):
image 556,860 of 581,564 B (+3,024 against the split's bass, +7,612 against main's 549,248: ~24.7 KB left);
`.data+.bss` 97,148 of 98,304 B (+32); pool 339,000 of 344,064 B (+64: the split's note ring). Device CPU and frame
time not measured.

| ID | P | Requirement | State | Evidence |
| --- | --- | --- | --- | --- |
| R-12 | P1 | The bass in the session (BS-40..BS-44 below) | HOST | `bass_session.txt`; 20 Dec 2026 |
| TE-18 | P1 | SEQ's BASS track | HOST | `bass_session.txt` (BS-43) |
| BS-40 | P1 | EDIT's notes, on and off, on the keys' SNAP grid while playing | HOST | `bass_session.txt` (`bass_pend` 1 off the beat, 0 after it, for an on and an off); by ear against the break's keys: OPEN (device) |
| BS-41 | P1 | `RC_BASS_DN` / `UP`, lane BASS; EDIT's and the split's notes recorded | HOST | `bass_session.txt` (`bass_evs` 5 with a legato pair; `bass_exact` > 0 from the split; SAVE + reboot) |
| BS-42 | P1 | Playback; the split quiet under a pattern's own notes | HOST | `bass_session.txt` (`rp_bass` 1 playing back, 0 at STOP; P3 after the reboot: `rp_bass` 3, `sb_mute` 1, `sb_in` 0) |
| BS-43 | P1 | SEQ's BASS track: roll, overview row, put in, pick, K1 NOTE, NUDGE, LENGTH, DEL/COPY | HOST | `bass_session.txt` (`ed_focus` 5, a note put in: `bass_evs` 6, K1: `ed_bnote` 39; shots); `home.txt`, `edit_clear*.txt`, `seq.txt` unchanged |
| BS-44 | P2 | HIGHWAY's bass line | HOST | `bass_session.txt` (`ed_road` 1, shot); frame time on the FM-1: OPEN |

## ROUTE (PRD.md 8.5)

| ID | P | Requirement | State | Evidence |
| --- | --- | --- | --- | --- |
| A-50 | P1 | Four sources on buses of their own | HOST | engine `test_route` (FILLS, LOOPS, SHOTS, the BREAK, each alone); `route.txt` (`meter_fl`, `meter_sh`); 2 Dec 2026 |
| A-51 | P1 | IN AT: in at a slot, through every slot after it | HOST | `test_route`: LOOPS in at 1 through its low-pass, in at 2 past it; the BREAK in at 2; `route.txt`; 2 Dec 2026 |
| A-52 | P1 | WET: the share through, the rest around; OVL ROUTE's saves | HOST | `test_route`: WET 0 around, 50 % half; `route.txt` (SAVE, reboot); 2 Dec 2026 |
| A-53 | P1 | SEND into DELAY and REVERB | SRC | `app_render`; by ear on a device: OPEN |
| A-54 | P1 | DJ per source | HOST | `test_route`: FILLS through the DJ filter when asked; `route.txt`; 2 Dec 2026 |
| A-55 | P1 | MASTER: PADS, OUT, FX, CLICK | HOST | `test_route`: OUT −6 dB halves it; `route.txt`; 2 Dec 2026 |
| A-56 | P1 | The ROUTE page | HOST | `tests/scenarios/route.txt` (screens), `mixer.txt`; `tools/sr_audit.sh` 0 / 0; 2 Dec 2026 |
| H-001 | P1 | HOME's parts under the waveform (a row of parts, the open one full size) | HOST | `tests/scenarios/ui.txt`, `split.txt`, `home.txt` (screens); `tools/sr_audit.sh` 0 errors; 6 Dec 2026 |
| H-002 | P1 | SELECT walks HOME's parts and their items | HOST | `tests/scenarios/split.txt`, `home.txt`; 6 Dec 2026 (the fills out) |
| H-007 | P1 | SELECT the menu; ALGORITHM changes break globally except EDIT (timeline zoom/SUPERZOOM; SELECT selects and centers events at timeline zoom); SCRATCH jog outside EDIT; tempo on TAP, live BPM / EXT at shared header top right when visible | HOST | `controls.txt`, EDIT zoom/event/SUPERZOOM captures in `app/docs/img/edit-zoom-*.png`; 9 Dec 2026 |
| H-008 | P1 | Superseded: PRESETS no longer changes breaks; its page-specific selection jobs remain | HOST | `controls.txt`, `arp.txt`, `tests/layer_controls.sh`; 8 Dec 2026 |
| USB AUDIO | P1 | SYSTEM SEL + K3: FOLLOW MASTER / FIXED capture | HOST | `tests/scenarios/usb_audio.txt`: default, selection, SAVE/reboot and RESET ALL, K3 alone stays SPLIT VIEW; physical output check pending; 23 Dec 2026 |
| H-009 | P1 | GLOBAL as an accordion: CONNECT (MIDI, CHANNEL), PLAY (PITCH, VOICES), SYSTEM, PACK | HOST | `controls.txt`, `midi.txt`, `midimap.txt`, `pitch.txt`, `snap.txt`, `reset.txt`, `tests/layer.sh`; 8 Dec 2026. 9 Dec: pack accordion and settings moved to GLO > PACK; new packs open there, ARP remains the live performance page. LINK pairing now explicit with receiver approval; physical two-FM-1 verification pending |
| H-009a | P1 | GLOBAL as tabs, SYSTEM laid out again | HOST | 23 Dec 2026: `tests/scenarios/glo_tabs.txt`. Not yet seen on an FM-1 |
| H-003 | P1 | Superseded: global ALGORITHM break selection replaces PRESETS break selection | HOST | `controls.txt`, `split.txt`; 8 Dec 2026 |
| H-004 | P1 | A split on PERFORM: the two halves full size, no top waveform, A / B labels, the latched half lit | HOST | `tests/scenarios/home.txt` (`home_perform_split.png`), `split.txt`; 6 Dec 2026 |
| H-005 | P1 | A held key's view first; full screen with no waveform | HOST | `tests/scenarios/home.txt` (`home_split_key.png`), `keys.txt`, `keylen.txt`, `slicefx.txt`; 6 Dec 2026 |
| H-006 | P1 | A held pad's picture full screen with no waveform | HOST | `tests/scenarios/home.txt` (`home_split_pad.png`), `pads.txt` (unchanged under the waveform: `doc_shots --check`); 6 Dec 2026 |
| H-010 | P1 | DUB's held view fills 44–191 on every page, covering a visible waveform; redraw the waveform when released | SRC | `app/ui/pads.c` full-height DUB render; `app/ui/main.c` redraws the covered waveform on release; 11 Dec 2026 |
| A-57 | P1 | LEVELS' five channels, FX's B F L S | HOST | `mixer.txt`, `route.txt` (screens); 2 Dec 2026 |

| A-58 | P1 | LFO as tabs | HOST | 24 Dec 2026: `route.txt`, `mixer.txt`. Not yet seen on an FM-1 |
| A-59 | P1 | Four buses and MASTER | HOST | 24 Dec 2026: SDK `test_buses`, `route.txt` (SAVE, reboot). The render's load on an FM-1: OPEN |
| A-60 | P1 | FX TO and DRY, no ring | HOST | 24 Dec 2026: SDK `test_buses`, `route.txt` (`fx_to`, `fx_dry`). By ear on a device: OPEN |
| A-61 | P1 | The FX page as the buses | HOST | 24 Dec 2026: `fxchain.txt`, `bandgate.txt`, `mbcomp.txt`, `controls.txt`, `pages.txt`; `tools/sr_audit.sh` 0 errors |
| A-62 | P0 | Older saves sound the same | HOST | 24 Dec 2026: a save made by `9b8b0bb` (four effects, four sources in at three slots, WETs, a send), played by both: at most 1 of 65,536 apart |
| A-63 | P2 | A pack's chain on bus A | HOST | 24 Dec 2026: `tests/pack_sound.sh` |

The buses' cost (24 Dec 2026, on `9b8b0bb`): image 580,532 B (main: 580,744; 1,032 B left), `.ram_text` 18,124 B (+384),
`.data+.bss` 98,060 (+64), pool 342,008 (+44). They would have taken ~3.4 KB: one copy each of the UI's smallest helpers
(app.c, before `ui/common.c`: clamp, plat_ms, text in the small faces; `redraw_bf`, `cv_strip`) paid for them. The chain on
the host: about +3 %. On an FM-1: not measured.

ROUTE's cost (2 Dec 2026, on `4386271`): image 565,812 B with BREAK TURN out of the built-in fills (main: 581,516 B,
48 B left; without the fill 562,572), `.ram_text` 18,336 B (+732), `.data+.bss` 97,468 (+96), pool 335,100 (+2,064: the
fills' and the shots' buses; 8,964 spare). The chain on the host: about +15 % with two sources, more with four and the
DJ filter on them all; the FM-1's own time: #9.

## The split's modes (PRD.md S-035..S-041)

Added 30 Nov 2026 (HOME's SPLIT K1 MODE; SEL + K1..K4). HOST 6. The sample work is `app/sdk/src/engine/brk_split.c`, done once
as a split loads; the PHRASE is the render's (`brk_phrase`). On the device: the load's time at the bar line (two bars
decoded, as before, plus BEAT's swaps or ROLES' Slice Map, a few ms) is unmeasured.

| ID | Pri | Requirement | Status | Evidence / what is left |
| --- | --- | --- | --- | --- |
| S-035 | P1 | K1 MODE: OFF, BAR (first, the split as before), BEAT, ROLES, PHRASE, ROULETTE; saved | HOST | `tests/scenarios/split_modes.txt`; older saves load as BAR |
| S-036 | P1 | BEAT 1/4 · 1/2 · 1/8: the parts take turns, markers with their audio | HOST | engine `test_split_layouts`; split_modes.txt |
| S-037 | P1 | ROLES: A's groove with B's hits of the roles, bar 2 the mirror | HOST | engine `test_split_layouts` |
| S-038 | P1 | PHRASE A A A B · A A B B · A B A A · 7 + 1; a latch wins | HOST | engine `test_split`; split_modes.txt (bar 4 is B) |
| S-039 | P2 | ROULETTE: a new B every 8 · 4 · 16 bars | HOST | split_modes.txt (said, in on the bar) |
| S-040 | P1 | B TEMPO FIT · KEEP PITCH · MIDDLE · B LEADS; B PITCH; B LEVEL AUTO / dB; the seams faded | HOST | engine `test_split_layouts`; split_modes.txt (lengths, tempos) |
| S-041 | P2 | The split view: a slice of A and one of B sounding at once tear the key view on a diagonal ("Glitch"), at once, on every page whose keys are the slices; each loop round jerks its waveform and tears strips across the screen | HOST | 7 Dec 2026: `tests/scenarios/split_view.txt` (both orders, a quick press, MIDI, HOME full, GLOBAL, ARP, HOME's SPLIT under the waveform, back to one key, the tears gone); on the FM-1: the tears are painted straight onto the panel each frame (`gt_paint`) and the parts under one redrawn as it moves (header, tabs, foot): frame time unmeasured |
| S-043 | P2 | INTERCHANGE: the split view as two roads after 2,500 bars played, no tears | HOST | 23 Dec 2026: `tests/scenarios/split_roads.txt` (2,500: not yet; 2,501 with the keys held: not until the next view; HOME, GLOBAL, playing, the bass on SPLIT and PERFORM; back under it); flag off builds; frame time on the FM-1: OPEN |
| S-044 | P2 | SPLIT VIEW: CLASSIC, SPLIT or INTERCHANGE on GLOBAL > SYSTEM K3, once unlocked | HOST | 23 Dec 2026: `split_roads.txt` (the three, both ends, kept over a power-on) |

## Break changes without a gap (PRD.md S-002)

Added 6 Dec 2026 (Laurens: "every time I switch a sample I hear a gap"; the 2.0 fills' bridge, gone with them, had
covered it). Before: the break muted at the bar's last 16th and the new one was decoded over `pcm_a` in the quiet
(70-80 ms on the host, a 16th). Now (`chg_*` in app.c, `brk_guard` / `read_span` / `brk_change_lead` in brk.c): the
next break's Slice Map is heard from the flash first; at the last 16th it is decoded into `pcm_a` around what the
playing break still reads (the render's read span), placed so that part lands where the new break won't play for a
while, and swaps in on the bar; that part follows at once (silence until then, never the old audio). A split, a pack
loop's window, or no room (a key holding both breaks' fronts) go quiet just before the bar instead, for the load's
time as learnt; since the evening of 6 Dec 2026 those too go without a gap where the canvas holds the playing break's
read span (S-002e: the screen not drawn for that 16th). Budget: image 559,272 B (+1,784), `.data+.bss` 97,964 (+32: the change's state is in the pool), pool
334,384. On the device: how long the decode takes in the last 16th, and the fallback's learnt lead, are unmeasured.

| ID | Pri | Requirement | Status | Evidence / what is left |
| --- | --- | --- | --- | --- |
| S-002a | P0 | A break change while playing comes in on the bar line with no quiet in front of it (the loop's end and its middle) | HOST | `tests/break_change.sh` (no 4 ms of quiet over four changes); the ears on an FM-1: OPEN |
| S-002b | P1 | A split / a pack loop's window / no room: quiet only just before the bar (`brk_change_lead`, learnt) | HOST | engine `test_change`; `tests/break_change.sh` (held key: under 45 ms); since 6 Dec 2026 (evening) only when S-002e can't |
| S-002e | P0 | The split's changes (break A or B, MODE, ROULETTE) and a pack loop's window without a gap: the playing break's read span moved to the canvas for the last 16th (`evac`, `brk_rebase`, `brk_window`, its head beside for the loop's round), the pool built in full | HOST | `tests/break_change.sh` (three of the split's: no quiet; was 30-38 ms each), engine `test_change` (a rebased window = the break in place, sample for sample); image 559,916 B; the ears on an FM-1, and the split's build time inside the last 16th: OPEN |
| S-002f | P0 | The change needs the bar's last 16th: while one is due (its last two 16ths) the main loop doesn't draw and `break_poll` runs from `app_input_only` too, so it starts that 16th on time (Laurens, 6 Dec 2026: a split with bar 2 latched, ALGORITHM turning B, still gapped on the FM-1: a frame drawing longer than half a 16th missed it, and the break went quiet before the bar) | HOST | host with 70 ms frames (as a heavy screen): latched B turned twice, 172-174 ms of quiet on main, none now; `tests/break_change.sh` covers the latched turn at the host's frames; the FM-1: OPEN |
| S-002g | P0 | A split's change (A or B) plays the old break's last slice in full, and the screen doesn't freeze for the bar's last 16ths (Laurens, 6 Dec 2026, evening: the last slice was missing and the freeze bothered him). The lead's quiet is no longer armed beside evac (on the FM-1 its learnt length, a slow split build and a frame, reached into the last slice); evac lends the canvas as late as its learnt build time and poll gap allow (`status.to_next`); S-002f's no-drawing is gone (`break_poll` still runs between frames) | HOST | host with a 90 ms lead forced and 40 ms frames: 4 ms dips on main, none now; the screen holds ~build + a frame (host ~50 ms); the FM-1: OPEN |
| S-002h | P1 | A break come in redraws only what it changes: the waveform and the slices (HOME's split halves, their A / B labels), `RG_BREAK`; the header and HOME's tab with the name at the turn (Laurens, 6 Dec 2026: a full screen refresh at each change bothered him) | HOST | host, the first frame after a split change: 99 % of the screen drawn on main, 62 % now (the header and the foot left as they are); doc_shots: no picture changed (the two that differ, differ on main too) |
| S-002c | P1 | A key held across a change plays on in the new break at once (was quiet until its next repeat, ~180 ms) | HOST | `tests/break_change.sh` |
| S-002d | P1 | The next break's Slice Map heard in a stream = `mc_auto_roles` | HOST | engine `test_change` |
| S-002i | P0 | A take's break changes play back as they were played: PLAY starts on the take's first break (the transport waits for its load), every round and every launch begins on it at its bar line (asked for in the bar before), the same break isn't loaded again, and no hit waits for a load (sent 150 ms ahead meanwhile). Before, a take whose first move was a break change began on that break, and the change came a bar late with a hole before it (Laurens, 24 Dec 2026: a silence at a recorded change) | HOST | 24 Dec 2026: `tests/break_change.sh` (`break_replay.txt`; four of its checks fail on the version before); with loads and frames made to take time (up to 3x the estimate, 40 ms frames) the split's replays have no quiet after PLAY's wait (at 3x a plain break's first change can still be a 16th late); the version before had 92-190 ms at up to 2x; the ears on an FM-1: OPEN |
| S-002j | P0 | A split's change never comes in before its bar line: built early, it waits for the bar's last 16th (it came in a 16th early, then quiet until the bar); the picture and the Slice Map after the swap, so the build is shorter | HOST | 24 Dec 2026: `tests/break_change.sh` (`break_replay_split.txt`, 260 BPM: 56 ms of quiet without the wait); the ears on an FM-1: OPEN |

## The recorder (PRD.md 8.4)

Patterns as recordings (2 Dec 2026). HOST 8, HW 0: what the device's own block timing and flash do is to check on an
FM-1 (`docs/HARDWARE_CHECK.md`).

| ID | P | Requirement | State | Evidence |
| --- | --- | --- | --- | --- |
| R-01 | P0 | Everything that plays recorded (keys, pads, jog, layer, effect keys, half, MIDI, the sound's settings) | HOST | `tests/scenarios/recorder.txt`, `tests/layer_seq.sh`; 2 Dec 2026 |
| R-02 | P0 | Played back on the audio block it was played on | HOST | `tests/recorder.sh`: take.wav against replay.wav 0.9997, every quarter second over 0.99; 2 Dec 2026 |
| R-03 | P0 | Pattern to pattern; REC / STOP end it; it plays round | HOST | `tests/scenarios/recorder.txt` (pattern 1 into 2, NEXT back to 1) |
| R-04 | P0 | A take's STATE; your settings back at STOP; SAVE saves yours | HOST | `tests/recorder.sh` (the filter moved before the replay: the take still sounds as played) |
| R-05 | P1 | QUANT as it plays | SRC | `rc_eff`; `tests/scenarios/seq.txt` sets it |
| R-06 | P1 | The patterns edited on SEQ: the session editor (PRD_TAKE_EDITOR); SEL + REC off SEQ clears the pattern. SEQ's HITS and drum lanes removed, lanes saved before silent (16 Dec 2026) | HOST | `tests/scenarios/seq.txt`, `tests/edit.sh` |
| R-07 | P0 | Kept in OBJ_PAT (PAT2) and XDATA0 (A/B, CRC); the drum lanes' bytes kept, not played (16 Dec 2026) | HOST | `tests/scenarios/recorder.txt`, `seq.txt` (SAVE, reboot) |
| R-08 | P1 | GETREC / PUTREC / RECDONE (INFO 9); snapshots carry them | HOST | `tests/recorder.sh` (onto a fresh FM-1: the same sound), `tests/snapshot.test.mjs` |
| R-09 | P0 | The RAM budget | SRC | PR #66's device build: image 574,104 B of 581,564; RAM .data+.bss 95,772 of 98,304; pool 328,360 of 344,064 (15.7 KB spare) |
| R-10 | P0 | SEL + PLAY: SONG (patterns, session, recorder) or PLAY (the break and your hands; no patterns, no REC) | HOST | `tests/scenarios/play_mode.txt` in `tests/edit.sh`; 15 Dec 2026. By hand on a physical FM-1: open |
| R-11 | P1 | The bars this FM-1 has played, one total for its life; on GLOBAL > SYSTEM, read over SysEx, logged by the hub under My FM1s | HOST | `tests/scenarios/bars.txt`, `tests/fm1link.test.mjs`; 16 Dec 2026. By hand on a physical FM-1: open (the write 3 s after a stop makes no sound; the total kept over a power-off) |
| R-12 | P2 | The unlocks: NIGHT RIDE, RACER, NIGHT CITY, INTERCHANGE by bars played; the UNLOCKED screen; NEXT UNLOCK on GLOBAL > SYSTEM | HOST | 23 Dec 2026: `tests/scenarios/unlocks.txt` (at 500 not, at 501 told once and kept over a power-on; three told in a row; every zoom of the city; the bikes; locked, SEL + PRESETS is the riders'); on the FM-1: OPEN (HIGHWAY's frame time with the city, NIGHT RIDE's) |

## SEQ, the session editor (PRD_TAKE_EDITOR.md)

On the SEQ button since 16 Dec 2026, EDIT's until then (EDIT is empty); rows dated before say EDIT.

7 Dec 2026, build step 3 of §11 (the editor on the recorder's own events). Recording from the page, overdub, punch,
Packs carrying sessions are the next step.

| ID | P | Requirement | State | Evidence |
| --- | --- | --- | --- | --- |
| TE-01 | P0 | MATHCORE's EDIT UI out; EDIT opens on SESSION, the pattern playing framed | HOST | `tests/edit.sh` (`edit.txt`, `pages.txt`, `controls.txt`); 7 Dec 2026 |
| TE-02 | P0 | SELECT navigates overview items, then selects and centers events at timeline zoom (SEL NAV / SEL EDIT); event knobs expose nudge/delete/copy and other edits; SEL + SELECT changes track focus | HOST | `tests/scenarios/edit.txt`, EDIT zoom/event captures in `app/docs/img/edit-zoom-*.png`; 9 Dec 2026 |
| TE-03 | P0 | The single view: overview, breadcrumb, stacked lanes with focus, info line | HOST | `edit.txt`'s shots (`app/docs/img/screen-edit-*.png`); the detail box is the info line for now, no partial redraws yet |
| TE-04 | P0 | The knobs of §4, events kept in time order, each down with its up | HOST | `edit.txt` (slice, nudge, length, copy, delete, add, bar copy, DOUBLE, COPY); `ed_sort`; a hit's VELOCITY (`record.txt`, 7 Dec 2026); PUNCH is SEL + REC on the bar or pattern framed. Not yet: BAR's SWING, SESSION's MIDI OUT, NEW STATE, THIN MOVES |
| TE-05 | P1 | MOVES named from the settings' offsets | OPEN | a move shows its offset (`MOVE @412`) |
| TE-06 | P1 | Undo / redo of edits, tools and overdub passes | OPEN | the clears have theirs (TE-15, 16 Dec 2026); single edits, COPY, DOUBLE, BAKE QUANT and overdub passes not yet |
| TE-07 | P0 | SEQ's TAKE, HITS and drum lanes removed, the editor on SEQ; the Quick Start rewritten for the editor | HOST | `tests/scenarios/seq.txt`, `pages.txt`, `ux_quick_start.txt`; 16 Dec 2026 |
| TE-08 | P0 | Host scenarios for every level, recording, overdub, punch, MIDI | HOST | the levels and the edits: `edit.txt`; recording, count-in, MIDI in with velocity, SOURCE, MERGE, REPLACE, punch: `record.txt` (7 Dec 2026). Not yet: MIDI out compared with what went in (step 5) |
| TE-09 | P0 | 128-bar SESSION coordinates: 16 fixed eight-bar slots, full overview, eight 16-bar pages, bar navigation and playhead | HOST | CI run 575: engine tests and UX recovery passed; `tests/edit.sh` exercises bars 1/9/128, all eight page boundaries and REC navigation. Physical FM-1 review remains open |
| TE-10 | P0 | The white keys follow the zoom: a key a 16th of the view (128 bars: a pattern; 64-16: 4, 2, 1 bars; in a pattern its beats, 16ths and finer); SEL EDIT adds, picks and removes slices; LEDs where they are; the view in pages | HOST | `tests/scenarios/edit_keys.txt` in `tests/edit.sh` (every zoom, stopped and playing), reader audit 0 errors; 15 Dec 2026. The LEDs on a physical FM-1: open |
| TE-11 | P0 | The nudge: a white key held loops the part under it (the pattern .. a 16th, by the zoom), the break with it; let go, it plays on in order; SELECT the part before / after; a tap edits on letting go | HOST | `tests/scenarios/edit_loop.txt` in `tests/edit.sh`; a held part repeats sample-close in the simulator's WAV; 15 Dec 2026 (was a latch). By ear on a physical FM-1: open |
| TE-12 | P0 | ORDER through every bar, the blank ones too; a take's linked patterns without a gap | HOST | `edit_loop.txt`, `edit_order.txt`; 15 Dec 2026 |
| TE-14 | P1 | HIGHWAY, left of SESSION: the whole session as a road, full screen, zoom only | HOST | `edit_highway.txt` in `tests/edit.sh`; 16 Dec 2026. To check on an FM-1: the frame rate, and the audio load with a full session |
| TE-15 | P1 | CLEAR VIEW: SEL + LFO asks and clears what the view shows; the CLR tools ask too; SEL + SAVE undo / redo | HOST | `edit_clear.txt` (every zoom, each track and ALL, 3000 random clears against a plain list, undone and redone), `edit_clear_tools.txt` (the tools, playing, recording, a reboot) in `tests/edit.sh`; 16 Dec 2026. To check on an FM-1: the red on the panel, the 250 ms by feel |
| TE-16 | P2 | CHOPPERS, left of HIGHWAY: a game for one or two riders, two knobs each; lives (SELECT), levels, the goal and the rules on the title | HOST | `chopper.txt` in `tests/edit.sh`; 16 Dec 2026. 20 Dec 2026: points shown as won, host frames checked. To check on an FM-1: the frame rate with two bikes, the feel of a lane a detent, the audio load |
| TE-17 | P0 | SHOTS / LOOPS: the pack's one-shots and overlay loops a track of SEQ's, put in, changed, cleared and undone like slices; a loop seamless from round to round, off when its pattern is left | HOST | `tests/seq_layer.sh`; 16 Dec 2026. To check on an FM-1: a loop's seam by ear, the black keys while it plays |
| TE-19 | P0 | Every hit where it is: a pattern's keys at their own ticks (`PF_EXACT`, `brk_key_at_ctx`), not snapped again; hits closer than the SNAP all sound; older takes moved once to where they sounded | HOST | `edit_timing.txt` in `tests/edit.sh`, `tests/recorder.sh` (replay = take), SDK `test_timed_keys`; 20 Dec 2026. To check on an FM-1: hits a 32nd apart by ear, and the render's load with a dense pattern |
| TE-20 | P1 | A hit's waveform at the timeline's scale: a held hit's key loop going round with its seams; a nudge's edges down the tracks; rows by number and role; the REC card on a clear body; the SEL list's eleventh row above the foot | HOST | `edit_timing.txt`, the SEQ scenarios' pictures; 20 Dec 2026 |
| TE-21 | P0 | The routes from power-on and kept: LAUNCH, ROUTE, HOLD, the CHAIN in the settings; ORDER without opening SEQ; a take ended while playing back to its first pattern | HOST | `seq_routes.txt` in `tests/edit.sh`, `bass_session.txt`; 20 Dec 2026 |
| TE-22 | P0 | Each pattern from the break's bar 1: its turn, a launch, a start from a bar, a take, a 1-bar pattern round and round | HOST | `seq_routes.txt` (`brk_shift`, `brk_off`); 20 Dec 2026. To check on an FM-1: a 1-bar pattern's downbeat by ear, round after round |
| TE-23 | P0 | SELECT walks, SEL + SELECT the track; PLAY from the bar picked; the view back on the playhead; the blank bars said at pattern zoom | HOST | `seq_routes.txt`, the SEQ scenarios moved to the new mapping; 20 Dec 2026 |
| TE-24 | P0 | SEQ's map (the session, the pattern's eight bars, the view framed, the blank bars on it), the closed tracks as tabs, every slice named with its role | HOST | `seq_map.txt` in `tests/edit.sh`; 22 Dec 2026. To check on an FM-1: the small labels by eye, the frame rate while playing |
| TE-25 | P1 | SESSION's overview: SHOTS / LOOPS and BASS as piano rolls, FX and AUTOMATION a line each | HOST | `seq_rolls.txt` in `tests/edit.sh`; 24 Dec 2026. Image 581,384 B (+240 B). To check on an FM-1: the rows by eye with all five tracks, the frame rate at 16 bars while playing |
| TE-26 | P1 | HIGHWAY's one-shots as stones over the middle of the road, used up at the playhead | HOST | `tests/highway_gems.sh` (run by `tests/seq_layer.sh`); 24 Dec 2026. Image 581,288 B (276 B left; 96 B less than before it: SEQ's two event streams, HIGHWAY's three walks, the guide's DUB words and `int_cat` are one copy each now). To check on an FM-1: the frame rate with several stones in view, and that they read from where you play |
| B-54 | P2 | The demo's 2.0 scenes, each with its lights: WILD RIDE (was CATCH), BARREL ROLL, VORTEX (PRD 12.4) | HOST | `demo.txt` in `tests/ux_recovery.sh`, `tests/pack_screen.sh`; 23 Dec 2026. BARREL ROLL and VORTEX seen smooth on an FM-1 (Laurens, 23 Dec). To check on an FM-1: WILD RIDE, the frame rate of each scene, the audio load while it plays, a pack's upload time |
| TE-10 | P0 | Remove THE WORM from built-in firmware bank; migrate saved break indices and recorded break moves | OPEN | `breaks/breaks.txt`, settings reserved-byte schema marker, `rc_break_schema_migrate`; pending legacy-save regression and device build |
| RE-01 | P0 | New take: REC arms, PLAY or MIDI Start begins it after the count-in (EDIT's REC item: SOURCE, MODE, LANES, COUNT-IN; settings `rec_src` .. `rec_count`) | HOST | `tests/scenarios/record.txt`; 7 Dec 2026 |
| RE-02 | P0 | Overdub: MERGE adds, REPLACE takes out the armed lanes' events in the stretch recorded (a release of what plays kept); the STATE never changed; the playback's own moves not recorded (`rc_base`) | HOST | `record.txt` (MERGE from the panel, REPLACE of HITS); 7 Dec 2026 |
| RE-03 | P1 | Loop overdub, a pass an undo step | OPEN | an overdub runs on round the pattern (REPLACE: each pass replaces the last); no undo of a pass yet (TE-06) |
| RE-04 | P1 | Punch: SEL + REC on EDIT arms the bar (or the pattern, on SESSION) framed; in at its start, out at its end, then plays on | HOST | `record.txt`; 7 Dec 2026 |
| RE-05 | P0 | Events into a pattern while it plays (the playback's next index kept; an event ahead of it marked `RC_FRESH`, not played twice); RECORDING FULL ends the pass | HOST | `record.txt`; 7 Dec 2026 |
| RE-06 | P1 | Velocity: a hit's in its event's high 4 bits (0 full: older takes as they were), played as its level (`brk_key_vel`, squared); MIDI's own, the panel's full | HOST | engine `test_key_velocity`, `record.txt`; 7 Dec 2026 |
| MI-01 | P0 | MIDI in recorded as played (notes 48-63 at their velocity, 64-74 the pads, CCs, program changes and break notes as moves); SOURCE PANEL / MIDI / BOTH | HOST | `record.txt` (a MIDI note at velocity 64, one left out by SOURCE PANEL); 7 Dec 2026. The pads from MIDI notes are MIDI's (`pad_by_midi`) |
| MO-01, 03, 04 | | MIDI out of a session playing back | HOST | as M-015 (`midi_map.txt`), 2 Jan 2027 |
| MO-02, 05 | | Its knob moves out; a take as a MIDI file | OPEN | |

## MIDI (PRD.md 9.2; audited 7 Dec 2026)

| ID | P | Requirement | State | Evidence |
| --- | --- | --- | --- | --- |
| M-001 | P0 | MIDI clock in (24 PPQN): one-beat tempo fit plus faster per-pulse phase/frequency PLL | HOST | `midi.txt`, `midimap.txt`, `midi_link.txt` (`tests/midi_clock.sh`); 7 Dec 2026: first tempo from 12 clocks (`EXT_FIT0`), steady-state tempo refreshed every 24 clocks with a 0.35 filter; phase and frequency loop gains raised for quicker lock, so a clock that only runs while its host plays is followed from its first bar (before: 48, two beats at the FM-1's own tempo); learnt again when the clock was gone. 30 Dec 2026 (`midi_restart.txt`): a first tempo from 3 clocks, a change over 5 % taken whole, no tempo window across a START, one link followed at a time (USB and Bluetooth sending the same clock played double), SWING kept while following (SDK `brk_sync_ctx`). In the simulator: under 0.1 ms off on average over 5 minutes, 90 to 174 BPM. On the FM-1: open (#9) |
| M-002 | P0 | Start / Stop / Continue and song position | HOST | `midimap.txt` (START against the clock's 16ths, CONTINUE from SONG POSITION), `midi_link.txt`; `midimap.txt` passes again (7 Dec 2026); 30 Dec 2026 (`midi_restart.txt`): a START after 250 ms or more of silence was forgotten at its first clock and the transport stayed a 16th ahead, now on it. On the FM-1: open |
| M-003 | P1 | Clock out, aligned to the transport | HOST | `midi.txt`; 7 Dec 2026: following a clock, the clock and START / CONTINUE / SONG POSITION / STOP go on to the other ports, never back to the clock's (`clock_dest`, `ext.from`): two CHOPPAHs or a DAW with clock out on don't loop (`midi_link.txt`) |
| M-004 | P1 | CC map (K1-K4, the chain's slots) in and out | HOST | `midimap.txt`, `midi_cc.txt` |
| M-005 | — | No MIDI note instrument mode | HOST | notes play slices and pads, and the bass on its own channel (M-011) |
| M-006 | P1 | A CC-only controller: CC 40-44, 50-60, MMC | HOST | `tests/midi_cc.sh` |
| M-007 | P1 | Two CHOPPAHs on one MIDI link: leader's clock, transport, notes and pads on the follower | HOST | `midi_link.txt`; since 29 Dec 2026 through a computer or USB HOST: GLOBAL's LINK (pairing over Bluetooth) is gone, its 12.5 KB went to S950 |
| M-008 | P2 | CLOCK IN x2: K1 CLOCK IN's third step (FOLLOW X2) on GLOBAL's MIDI part, the outside clock's tempo doubled and its ticks counted twice for the PLL (`clk_x2`, appended to the settings) | HOST | `clock_x2.txt` (in `tests/midi_clock.sh`), 7 Dec 2026: an 80.6 BPM clock followed at 161.3, the playhead on the doubled clock's step; back to 80.6 with x2 off. On the FM-1: works (7 Dec 2026, an 80 BPM clock played at 160) |
| M-009 | P1 | NOTES IN, CC IN, PC IN: SEL + K2..K4 on GLOBAL's CHANNEL (`midi_in_off`, a reserved settings byte) | HOST | `midi_in.txt`, `link_midi_in.txt` (in `tests/midi_clock.sh`), 29 Dec 2026. Not yet tried on an FM-1 |
| M-010 | P1 | FOLLOW X2 by CC 45, on the clock's bar (`x2_go`, `ext.off`, `clock_x2`) | HOST | `x2_cc.txt`, `link_midi_in.txt` (in `tests/midi_clock.sh`), 29 Dec 2026. Not yet tried on an FM-1 |
| M-011 | P1 | BASS CH: the bass on a MIDI channel of its own, K2 on GLOBAL's CHANNEL (`bass_ch`, a reserved settings byte) | HOST | `midi_bass.txt` (in `tests/midi_clock.sh`), 1 Jan 2027. Not yet tried on an FM-1 |
| M-012 | P1 | CC 70–76: the levels, GATE and DJ FILTER from any page (`midi_mix_cc`) | HOST | `midi_bass.txt` (in `tests/midi_clock.sh`), 1 Jan 2027. Not yet tried on an FM-1 |
| M-013 | P0 | CC 120 / 123, a lost link and a changed channel let go what MIDI holds (`midi_all_off`, `midi_gone_poll`) | HOST | `midi_bass.txt` (in `tests/midi_clock.sh`), 1 Jan 2027. Not yet tried on an FM-1 |
| M-014 | P1 | PACK CH: the pack's loops, shots and chromatic shot from notes (`ly_ch`, `layer_midi`) | HOST | `tests/midi_layer.sh`, 2 Jan 2027. Not yet tried on an FM-1 |
| M-015 | P1 | SEQ OUT: a pattern's notes out (`seq_out`, `rp_out`, `oq_*`) | HOST | `midi_map.txt`, `tests/midi_layer.sh`, 2 Jan 2027. Not yet tried on an FM-1 |
| M-016 | P2 | The wheels, drum velocity (`bend_st`, `bass_set_bend`, `brk_role_hit_vel_ctx`) | HOST | `midi_map.txt`, 2 Jan 2027. Not yet tried on an FM-1 |
| M-017 | P1 | MIDI learn, CC 77–85 (`learn`, `learn_cc`, `cc_name`) | HOST | `midi_map.txt`, 2 Jan 2027. Not yet tried on an FM-1 |
| M-018 | P1 | MIDI IN: what came in, what it does, K1 changes it; CHANNEL's three lanes (`midi_seen`, `mi_does`, `mi_turn`, `glo_in`, `glo_chan`) | HOST | `midi_play.txt` (in `tests/midi_clock.sh`), 2 Jan 2027. Not yet tried on an FM-1 |
| M-019 | P1 | TAKEOVER: a knob waits until it reaches the value (`cc_go`, `cc_now`, `cc_waits`, `cc_catch`) | HOST | `midi_play.txt` (in `tests/midi_clock.sh`), 2 Jan 2027. Not yet tried on an FM-1 |
| LS-001 | P0 | LINK SESSION protocol: numeric BPM metadata, per-peer latency compensation and session revisions | DEF | LINK was removed 29 Dec 2026 (Laurens, for S950's room) |
| LS-002 | P1 | Lead browses follower-owned breaks and requests quantized remote selection | DEF | LINK was removed 29 Dec 2026 (Laurens, for S950's room) |
| LS-003 | P1 | Follower-owned layers can be assigned to owner-labelled remote pads and triggered remotely; breaks can be explicitly installed as local copies | DEF | LINK was removed 29 Dec 2026 (Laurens, for S950's room) |
| LS-004 | P2 | Multiple followers / daisy-chain / 3–4 machine session | DEF | LINK was removed 29 Dec 2026 (Laurens, for S950's room) |
| LS-005 | P1 | Persistent LINK status in the header on every page while connected | DEF | LINK was removed 29 Dec 2026 (Laurens, for S950's room) |
| LS-006 | P1 | Atomic Split B exchange between the two linked devices, each hearing its own local output | DEF | LINK was removed 29 Dec 2026 (Laurens, for S950's room) |
| LS-007 | P1 | Share/receive actual breaks over LINK with resumable transfer and explicit replacement | DEF | LINK was removed 29 Dec 2026 (Laurens, for S950's room) |
| LS-008 | P1 | Bounded BLE SysEx bridge for remote read-only pack inspection | DEF | LINK was removed 29 Dec 2026 (Laurens, for S950's room) |

## A pack's sound and patterns (PRD_PACKS.md 3.5)

FXCH, SLCE, PATN (2 Dec 2026, CHOPPAH 1.11, INFO 10).

| ID | P | Requirement | State | Evidence |
| --- | --- | --- | --- | --- |
| PS-101 | P0 | A new pack's chain, slices and patterns become the FM-1's, checked; without them its own stay | HOST | `tests/pack_sound.sh` (as it comes in, after a reboot, PLAY plays the take; a bare pack changes nothing) |
| PS-102 | P0 | GETSND (15): the sound as the player has it | HOST | `tests/pack_sound.sh`, `tests/fm1link.test.mjs` |
| PS-103 | P0 | chpk.js and fm1link.js: read, write, check, install the legacy `FXCH` to INFO 10-12, the whole to 13; take from an FM-1 | HOST | `tests/chpk.test.mjs`, `tests/fm1link.test.mjs` |
| PK-012 – PK-014 | P0 | chpk.js held to the SDK's numbers; unknown META keys kept; one list of the INFO versions an install changes at | HOST | `tests/chpk.test.mjs`; 15 Dec 2026 |
| PS-104 | P1 | The hub: shows them, takes them from the FM-1 into a version, removes them; MCP | HUB | choppah-hub |

## The Slice Map (was MATHCORE's, PRD_MATHCORE.md, archived)

**MATHCORE was removed 6 Dec 2026** (Laurens's call: firmware, site, pack format, hub; docs/archive/). Its rows MM-LE, MM-Q,
MM-P, MM-V, MM-N, MM-F, MM-L, MM-T and the groove-event layer's (MG-*) are **DEF: removed**. The Slice Map stays: it
plays the drum lanes, MIDI's drum notes, the split's ROLES and BAND GATE's SLICE trigger.

| ID | Pri | Requirement | Status | Evidence / what is left |
| --- | --- | --- | --- | --- |
| MM-SM-001 | P0 | Assign or clear one or more role tags per slice | DEF | Changed: the Slice Map is heard (`roles_hear`, §4.2a); roles set by hand travel in the pack (PS-004) and are set on the hub, not on the FM-1 |
| MM-SM-002 | P0 | Show role tags clearly in the slice map | HOST | K S H P on the slice blocks; host screenshots |
| MM-SM-003 | P0 | Save role map per break / sample identity | HOST | heard per break as it loads; a pack's roles by its id |
| MM-SM-004 | P0 | Allow multiple slices per role | HOST | engine tests (`test_slice_map`, `test_roles`) |
| MM-SM-005 | P1 | Allow one slice to belong to multiple roles | HOST | engine tests (`test_slice_map`, `test_roles`) |
| MM-SM-006 | P0 | Provide a deterministic fallback for unassigned roles | HOST | silence and `role_missing`; engine test |
| MM-SM-007 | P0 | Preserve slice map across firmware restart | HOST | heard again at load (the same map every time); a pack's own in its SSET |
| MM-SM-008 | P2 | Optional browser-side transient suggestions | HUB | the hub's analysis (Audio Intelligence) suggests, the pack carries |

## Packs (PRD_PACKS.md): the firmware's rows

The FM-1 side has been built since 1.7 (pack v2, slot settings, scenes per pack, the theme, the overlay, GETSET) and
grown in 1.8 / 1.9 (the layer, the GLO > PACK accordion, a pack on everywhere, the key map). The builder's (PB-*) and the hub's
(PH-*) rows are the hub's: held by choppah-hub's tests and its release checklist (`docs/release` there). HOST 29, OPEN 2, DEF 2, HUB 1 (2 Dec 2026: snapshots, SN-*).

| ID | Pri | Requirement | Status | Evidence / what is left |
| --- | --- | --- | --- | --- |
| PK-001 | P0 | Firmware reads bank v2 and v1; v1 gets factory theme, scenes and slot settings | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PK-002 | P0 | Firmware before packs v2 refuses a v2 bank instead of misreading it (check pk_scan … | DEF | 1.6 checks the version byte; nothing to build |
| PK-003 | P0 | INFO answers version 3: pack support, chunk tags known, bytes free per bank | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PK-004 | P0 | The built-in bank is the factory pack (amber, factory scenes, default slot settings) | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PK-010 | P0 | Export / import .chpk; import .chb as a pack with factory settings | HOST | `tests/page_pack.sh`, `tests/chpk.test.mjs` |
| PK-011 | P1 | One parser shared by the builder and the hub's Worker (a JS module) | HOST | the hub vendors chpk.js (`npm run vendor`); one parser, the same golden fixtures (issue #11) |
| PS-001 | P0 | Loading a break applies its slot settings at the bar swap | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PS-002 | P0 | Loop window in the engine (brk_break_t) | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PS-003 | P1 | EDIT shows and edits the slot's settings (BREAK part) | HOST | HOME's LOOP part |
| PS-004 | P1 | Roles set by hand override the heard Slice Map for that slice only | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PT-001 | P0 | A runtime palette | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PT-002 | P0 | The theme changes with the break, at its bar swap (see Q1) | HOST | since 1.9 the theme follows the pack, not the break (PRD_LAYER D9) |
| PT-003 | P1 | The builder warns on low contrast (text on bg < 4.5 : 1) | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PT-004 | P1 | The builder previews the theme in the browser emulator | HOST | SysEx THEME (11, INFO version 6): a THEM record into RAM, the screen in it at once over the built-in look or a pack's; THEME {} / a pack sent / a reboot end it. The builder sends it as the colours change to every emulator of the site open in the browser (emu/parts/port_client.js) and to a connected FM-1 (fm1link.js `previewTheme`, chpk.js `themeBytes`). `tests/theme_preview.sh` (host: the colours where the firmware keeps them, shots), `tests/page_theme.sh` (the page in Chrome: emulator and FM-1 follow a preset and a colour, untick, a 1.9 told nothing, the pack file unmoved), `tests/fm1link.test.mjs`, 1 Dec 2026. The hub's pack editor: HUB |
| PM-001 | P0 | A pack may carry its 16 scenes, its chain and its black keys; without them, the … | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PM-002 | P0 | OBJ_MC holds the active pack's id and its edited scenes; OBJ_MQ its chain and keys. … | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PM-003 | P1 | A scene format change (MCS5 → MCS6) converts old packs in the builder, not on the device | DEF | standing rule: none needed (MCS5) |
| PO-001 | P0 | Streaming overlay voice in app/dsp/ (platform-free) | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PO-002 | P0 | Render cost measured on the device against the last release (flash-cache misses | OPEN | host cost measured; on the device against the last release: #9 |
| PO-003 | P0 | MIXER: an OVERLAY fader and mute (the old LANES fader's reserved bytes) | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PO-004 | P1 | Which performance actions reach the overlay (Q2) | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PO-005 | P1 | Through the FX chain or around it (like the old drums' route) | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PO-006 | P0 | While a flash write stalls reads (SAVE, a pack being sent), the overlay fades out … | HOST | and the layer: LY-054 |
| PE-001 | P0 | Store edits keyed by pack id | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PE-002 | P0 | SysEx GETSET: the edits of the pack on the FM-1, as chunks (SSET, SCNE) | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| PE-003 | P0 | The builder's Pull edits merges them into the pack in IndexedDB (a new updated; … | HOST | the builder |
| PE-004 | P0 | Before Send replaces a pack with edits on the FM-1, the builder pulls them and asks: … | HOST | the builder |
| PE-005 | P2 | On the FM-1, SEL + SAVE on EDIT's BREAK part: revert the slot to the pack's defaults | HOST | `tests/pack_v2.sh`, `tests/pack.sh` |
| SN-001 | P1 | Snapshot: the saved objects over fm1-base's backup protocol (settings, patterns, the pack's state; version 2 since MATHCORE left), never the calibration or the pairings; INFO version 8 | HOST | `tests/snapshot.sh` (host: backup, the unsaved saved first), 2 Dec 2026. The device build's flash and pool cost: the PR's CI; on a device: OPEN |
| SN-002 | P1 | Snapshot restore: checked whole, asked on the FM-1, refused while playing, everything reloaded | HOST | `tests/snapshot.sh` (host: refused playing, restored, a damaged file changes nothing), 2 Dec 2026 |
| SN-003 | P1 | Snapshot: the pack's banks read and written back byte for byte before the rest | HOST | `tests/snapshot.test.mjs` (stand-in FM-1), 2 Dec 2026 |
| SN-004 | P1 | Snapshot: the firmware's identity recorded; a restore onto other firmware refused before anything is written | HOST | `tests/snapshot.test.mjs`; the hub pins and installs the package: HUB |
| SN-005 | P1 | Snapshot file: the backup image with CHSM / BNK1 / BNK2 sections, every part checked | HOST | `tests/snapshot.test.mjs` |
| SN-006 | P1 | The hub's snapshots: page, restore, download, public / private, MCP | HUB | choppah-hub |

## The layer (PRD_LAYER.md)

L1 (types and format), L2 (ARP plays the layer, 1.8) and the 1.9 additions (GLO > PACK LY-110–116, the key map
LY-100–104) are built and held by host tests; LY-054's fade before a flash write is in (PR #16) and needs its
no-pop check on the device; LY-053 (the render's cost on the device) is open. HOST 44, HUB 14, OPEN 4, DEF 4 (1 Dec 2026: LY-003, 004, 021, 022, 035, 039, 063 built; then LY-040, 041, 042: the layer in the pattern).

| ID | Pri | Requirement | Status | Evidence / what is left |
| --- | --- | --- | --- | --- |
| LY-001 | P0 | Tap (pressed < 250 ms) latches a loop | HOST | `tests/layer.sh` |
| LY-002 | P0 | Hold (≥ 250 ms) plays it while held | HOST | `tests/layer.sh` |
| LY-003 | P1 | SEL + a loop key: the loop restarts from its bar 1 at the next bar (a drop) and latches | HOST | engine `test_layer` (restart, latched); `tests/layer_controls.sh` (SEL + key latched), 1 Dec 2026 |
| LY-004 | P1 | Groups | HOST | engine `test_layer` (a loop of group A replaces the other at the bar); ARP loop MORE K3 GROUP A–D, LOOP's byte 31 (chpk.js `group`); `tests/layer_controls.sh` (two of a group never together, apart both sound), 1 Dec 2026 |
| LY-005 | P0 | At most 2 loops at once (two streaming voices; GLOBAL VOICES K1, 1 by default, D6). A … | HOST | D6's limits (1 loop, 3 shots by default); engine test |
| LY-006 | P0 | AUTO start (per loop, default on for L1 when the pack came from a 1.7 overlay, off … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-007 | P0 | PLAY's stop and HOME + PLAY stop every loop; TAPE STOP, HALF and STOP reach the … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-010 | P0 | A white key The black key the map gives it (§3.7, 1.9) fires its shot. Quantise per … | HOST | on the black key the map gives it (LY-101) |
| LY-011 | P0 | Modes per shot | HOST | `tests/layer.sh` (GATE) |
| LY-012 | P1 | Choke groups (0 none, 1–4) | HOST | engine test |
| LY-013 | P0 | 4 voices (GLOBAL VOICES K2; 3 by default, D6); one more hit takes the oldest. The … | HOST | engine test |
| LY-014 | P1 | SEL + a white key plays the slice instead Superseded by D12 (1.9) | DEF | superseded by D12: the white keys are the slices |
| LY-015 | P2 | Velocity sets the level (APP_TOUCH, when it works on the device) | OPEN | not built |
| LY-020 | P0 | SELECT walks the shown key through all of them (L1–L4, the pads, S1–S16) without … | DEF | superseded by LY-103 (PACK, then keys 1-11) |
| LY-021 | P1 | PRESETS on a pad | HOST | PRESETS on a black key showing a loop or a shot: which of the pack's loops / shots it plays (`mq.ly_key`, kept with the pack, GETSET's); changed by D12/D13: the settings stay each sample's own, not each key's; `tests/layer_controls.sh`, 1 Dec 2026 |
| LY-022 | P1 | SEL + a knob: back to the pack's value (as LOOP's settings, PE-005) | HOST | every loop and shot knob, MAIN and MORE (`ly_lset_of` / `ly_sset_of`); `tests/layer_controls.sh`, 1 Dec 2026 |
| LY-023 | P0 | SEL + ARP stays randomize (B-42's undo with it) | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-024 | P0 | Hold ARP on any page and the keys are ARP's keys while it is held | HOST | `tests/layer.sh` |
| LY-025 | P1 | MIDI | HOST | as M-014, on PACK CH: 32–35 loops, 36–51 shots, 52 up chromatic; 2 Jan 2027. Notes 64–74 still press the black keys |
| LY-030 | P0 | The page as drawn above; the screen reader speaks the shown key (L1 BASS LATCHED, S3 … | HOST | speech prefixes; `tools/sr_audit.sh` clean in CI; the device's reader: #7 |
| LY-110 | – | GLO opens PACK when a pack is in; SELECT walks pack sections/items; ARP SELECT walks black keys 1–11 … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-111 | – | When a new pack comes in, the FM-1 shows GLO > PACK once PACK LOADED goes (a key … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-112 | – | The tab | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-113 | – | K1 ACTIVE, the pack on / off | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-114 | – | K2 THEME: one of the pack's themes (mq.ly_rsv[1]), the screen recoloured at once, kept | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-115 | – | K3 AUTO: L1 from PLAY by itself (on when the pack came in) | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-116 | – | The pack's theme, pads and overlay under a built-in break too, while the pack is on | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-117 | – | GLO > PACK is an accordion (FX page's layout): SELECT through sections/items; SEL + SELECT changes the open item's part (9 Dec 2026) | HOST | `tests/pack_tab.sh`, `tests/layer_controls.sh` |
| LY-100 | – | The white keys play the slices on ARP (and with ARP held on another page) | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-101 | – | Each black key plays its map's kind; a key mapped to something the pack hasn't got … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-102 | – | ARP shows the map | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-120..LY-127 | P0 | ARP as its black keys, loops running under them | HOST | 23 Dec 2026: `tests/arp_keys.sh`. Frame rate and load not yet seen on an FM-1 |
| LY-103 | – | On ARP, SELECT walks black keys 1–11 in order, each shown as its kind; a key … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-104 | – | The hub's builder sets the map by dragging a loop, a one-shot or a fill onto a key … | HUB | choppah-hub tests |
| LY-035 | P1 | Each effect pad gets a TARGET | HOST | MIX / LAYER / BREAK (slot `rsv[0]`, PADS' byte 2, chpk.js `target`); SEL + FX on ARP's pad; engine `test_pad_fx` (a LAYER low-pass leaves the break, a BREAK one the layer); `tests/layer_controls.sh`, 1 Dec 2026 |
| LY-036 | P0 | The MIXER's K2 OVERLAY fader becomes the loops' level (LOOPS); K3 the shots' level … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-037 | P0 | When the pack changes, ARP's pads become the pack's (PADS chunk, §6). A pack without … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-038 | P0 | Pads edited on the FM-1 (PRESETS, K1–K4, MORE, MOD) while a pack with pads is on are … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-039 | P1 | GETSET / PUTSET carry the pads, so Pull edits (PE-003) takes the FM-1's pad edits … | HOST | GETSET reads `mq_t` to its end, PUTSET writes the layer (checked, `ly_sane`); chpk.js `layerFromSet` / `layerToSet` / `applyLayer`, fm1link.js `layer` / `putLayer`; `tests/fm1link.test.mjs` (1.7: none; 1.9: round trip, into a pack), `tests/layer_controls.sh`; the hub builder's Pull edits: HUB, 1 Dec 2026 |
| LY-03A | P2 | With loops in the pack (black keys 1–4 are L1–L4), the pack's pads 1–4 are kept, … | DEF | superseded by the key map: a key plays its pad or what the map puts there |
| LY-040 | P1 | The looper (REC) records shot hits and loop taps like slice hits, and plays them back | HOST | a step's layer event (`pat_t.st[k][3]` → `brk_step_t.rsv[0]`, BRK_EV_*; `ly_step` plays it); REC writes a shot hit at the step it lands on (its quantise's point; a step still to come plays it there, so never twice) and a loop tap's on or off at its point (`rec_layer`, seq.c); held loops aren't recorded; `tests/layer_seq.sh`, 1 Dec 2026 |
| LY-041 | P1 | One-shots on the pattern's grid | HOST | SEQ's SHOTS / LOOPS track (PRD_TAKE_EDITOR TE-17, `tests/seq_layer.sh`), in place of the SHOTS lane SEQ had in 1.x; 16 Dec 2026 |
| LY-042 | P2 | Loop launches in a pattern | HOST | a block on SEQ's SHOTS / LOOPS track, from any place (TE-17); a pattern without one leaves the loops as they are; 16 Dec 2026 |
| LY-043 | P2 | MATHCORE lanes may pick shots (a SHOT role beside K S H P) | DEF | MATHCORE removed 6 Dec 2026 |
| LY-050 | P0 | brk_overlay grows to 2 loop voices reading the pack's loop table; each keeps its own … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-051 | P0 | In-phase entry | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-052 | P0 | Shot voices (brk_shot, platform-free, in app/dsp/) | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-053 | P0 | Render cost | OPEN | host bench; on the device: #9 / #10 |
| LY-054 | P0 | A flash write (SAVE, a pack arriving) fades loops and shots out first (PO-006) | HOST | render-synchronised fade (PR #16), `tests/layer.sh`; no pop on the device: #10 |
| LY-055 | P0 | Code | HOST | the image line in CI: 538,340 of 581,564 B (1104825) |
| LY-060 | P0 | chpk.js writes and reads LOOP, SHOT and PADS; packLayout places them over both banks … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-061 | P0 | The firmware reads them (pk_chunks, brk_bank.h bank_loop_t, bank_shot_t, … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-062 | P0 | INFO version 5 says the FM-1 plays the layer; installImages sends LOOP, SHOT and … | HOST | host tests (`tests/layer.sh`, `tests/pack_v2.sh`, engine `test_layer`) |
| LY-063 | P1 | The FM-1's own edits to loops and shots (their settings, LY-022) are kept by pack id … | HOST | kept in `OBJ_MQ` with the pack (another pack: its own, `tests/layer_controls.sh`), SAVE and a reboot keep them, GETSET / PUTSET carry them (LY-039), 1 Dec 2026 |
| LY-070 | P0 | The room bar (builder, hub pack page, PH-044) splits the 344 KB into breaks / loops … | HUB | the builder's and the hub's room bar |
| LY-071 | P1 | What doesn't fit is refused before anything is made, with what would make it fit: … | OPEN | refused with the reason; the suggestion: open |
| LY-080 | P0 | On upload each file gets a type | HUB | choppah-hub tests |
| LY-081 | P0 | The guess (beats.js, as the file is heard) | HUB | `guessType`; the DOA folder check: open |
| LY-082 | P0 | The type can change later (library, sample_update); the sample's edit for its new … | HUB | choppah-hub tests |
| LY-083 | P1 | The library filters and sorts by type; each sample shows its type's badge and its … | HUB | choppah-hub tests |
| LY-090 | P0 | New pack / Add to puts each sample where its type says | HUB | choppah-hub tests |
| LY-091 | P1 | The pack page shows three sections (breaks, loops, shots) | HUB | choppah-hub tests |
| LY-092 | P0 | Today's overlay (pack_overlay, makeOverlay) becomes L1 of the pack | HUB | choppah-hub tests |
| LY-093 | P0 | MCP parity (PRD_PACKS §10.11) | HUB | choppah-hub tests |
| LY-095 | P0 | The pack's effect pads on the hub | HUB | choppah-hub tests |
| LY-097 | P1 | The pads look as the FM-1 shows them (26 Nov 2026) | HUB | choppah-hub tests |
| LY-096 | P1 | Packs made by the pack maker get the factory pads unless asked otherwise (pads_from: … | HUB | choppah-hub tests |
| LY-094 | P1 | Turn a pack's breaks into shots | HUB | the pack page and `pack_break_to_shot` |

## Fills (removed 6 Dec 2026)

The 2.0 fills (FILL-001 to FILL-021, and PRD_MATHCORE_TRANSITIONS) are **removed** (6 Dec 2026, Laurens: it didn't
work out): HOME's FILLS part, the built-in fills (`fills/`), the bridge on a break change, the fill voice, the MIXER's
FILLS fader and ROUTE's FILLS line, the pack's FILL chunk (chpk.js drops it from an older pack), the builder's fills
and the hub's Fills box. Their settings bytes are reserved (`rsv_fill_id`, `rsv_fills`, `rsv_fill_level`). Kept: the
black keys' FILL kind (a MATHCORE scene once; with MATHCORE, out since: the key's pad), a CUT shot as a break fill, the GENERATOR's FILL (SEQ's lane FILL went with the lanes, 16 Dec 2026).

