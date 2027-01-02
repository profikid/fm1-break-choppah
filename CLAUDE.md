# CHOPPAH: notes for Claude sessions

Firmware for the M-VAVE FM-1 (JieLi AC791N): a hands-on live breakbeat instrument. FM-1 interaction authority: `docs/CHOPPAH_DESIGN_SYSTEM.md`, which extends the shared brand and interaction system (choppah.app/hub/developers/#design-system, source in choppah-hub `docs/CHOPPAH_DESIGN_SYSTEM.md`). Spec: `docs/PRD.md` (feature IDs A-*, B-*,
E-*, N-*; milestones M0–M8). Keep the PRD in step when scope changes. **Each feature requirement's state lives in
`docs/STATUS.md`** (HW / HOST / SRC / HUB / OPEN / DEF; the PRDs' status lines point there): change a row there, dated,
when its state changes. What needs the device is `docs/HARDWARE_CHECK.md` with `app/site/check.html` (the load and the
xruns over STATUS, a soak, the ears-only checks, one JSON record a run).

## Layout

`app/app.c` is the core (settings, patterns, MIDI, the render); it ends by including the UI sources in unity-build
order: `common`, `fx`, `pads`, `keys`, `global`, `arp`, `seq`, `rec`, `edit`, `highway`, `chopper`, `mixer`, `screen`, `demo`, `main`.
A page file sees what the files before it define. `app/sdk/src/engine/*.c` are the pinned CHOPPAH SDK `o2` units; `app/dsp/brk_bank.h` remains FM-1-specific pack-bank layout.

**MATHCORE is gone** (removed 6 Dec 2026, Laurens's call: "gone and gone"; its docs in `docs/archive/`): no scenes,
lanes, chain, macros or groove events anywhere, firmware, site, pack format or hub. What stays is **the Slice Map**:
heard when a break loads (`roles_hear`, brk.c; `roles_begin` / `roles_feed` / `roles_end` in a stream), shown as K S H P
on the slice blocks, played by MIDI's drum notes
(`brk_role_hit`), the split's ROLES mode and BAND GATE's SLICE trigger (`brk_role_events`). Every hit is a slice on the
break's own voice (`chop_hit`). Nothing is synthesised: the kick and snare/hat engines are gone (their settings bytes
reserved). Kept for old saves and files: OBJ_MQ's first 84 bytes (MATHCORE's chain, `rsv_mc0`, `tag`: the pack's
id hashed, `rsv_mc`), settings `rsv_mc2` (the macros), the scenes' object's place (0xD6000: `OBJ_BARS` since
16 Dec 2026, told apart by its magic), the recorder's ops `RC_MC1` / `RC_MC2` (skipped on playback), KMAP kind 3 (FILL:
read as the key's pad),
GETSET's first 1604 bytes (zeros), STATUS's 44-byte layout (MATHCORE's bytes zeros; the load at 38..43). A pack's
SCNE, CHAN, GRUV, EVNT, GROO are read and sent on without them. INFO version 12 says so.

**SEQ is the session editor** (docs/PRD_TAKE_EDITOR.md, 7 Dec 2026, on the SEQ button since 16 Dec 2026, Laurens's call; `app/ui/edit.c`, `PG_SEQ`, page 4; EDIT has nothing on it, page 6 is free): the recorder's
events (`rc_ev`, `pats`) zoomed into, SESSION > PATTERN > BAR > EVENT (`ed.lvl`); SELECT walks (`ed_walk`), SEL + SELECT
the lane in focus (`ed.focus`), SEQ / SEL + SEQ zoom (`ed_zoom`), the white keys are the view's sixteen parts at every
zoom (`ed_key`, `ed_cell`; TE-10: in event edit they add, pick and remove slices; LEDs `ed_lit`; the view turns in pages,
`ed_view_lo`; held: the nudge, `ed_loop_*`, TE-11, the part under the key round while held, the break too by its steps, `ed_brk_step` in `pat_apply`, `rp_seek` the recording; ORDER plays whole slots, `ed_slot_bars`, TE-12; armed or recording they play the slices: `ed_keys`), K1-K4 `ed_turn`. **A pattern's keys at their ticks** (TE-19, 20 Dec 2026): a `PF_EXACT` pattern's
KEY_DN / KEY_UP go to the SDK's `brk_key_at_ctx` (not snapped, each its own hit), `rp_ahead` sending them `RC_AHEAD_MS`
ahead (`rp.ka`: sent up to there; `rp_key_flush` on a begin, seek or release); a pattern without the flag (older takes)
plays them as a hand's keys, snapped. `rc_exact` moves its downs where the SNAP had them sound and sets it (SEQ opening,
`rc_end`, `rc_dub_begin`, `ed_add`); an overdub into one records a down at its sounding tick (`rc_t_sound`). Test:
`edit_timing.txt` (`expect_heard SLICE TICK TOL`, host). A hit's waveform is drawn at the timeline's scale, its key loop
going round (`ed_hit_wave`, TE-20). **The walk and the routes** (TE-21..23, 20 Dec 2026): `ed_select` (SELECT walks,
SEL + SELECT the track; HIGHWAY / CHOPPERS keep theirs); LAUNCH, ROUTE, HOLD (K3, was LOOP) and the CHAIN are the
settings' `seq_*` (appended, outside `rc_musical`), the route on from power-on (`ed.route_active` 1); every pattern
start sets `ed.loop_shift` so the break begins on its bar 1 (`ed_align` in `rp_begin` / `rc_open`, the next start's
first two steps already by `ed_align_ahead`, `pat_step`); PLAY on SEQ from the bar picked (`ed.start_bar`,
`ed_loop_begin`); a take ended while playing sets `pat_next` to its first. Host: `seq_state` (a line of where the
session is), expects `seq_route` .. `brk_shift`. Test: `seq_routes.txt`. **The map** (TE-24, 22 Dec 2026): `ed_draw_map` over the open track, `ed_draw_tabs` the closed ones; a slice's name with its role is `ed_slice_name` (`GHOST`: `roles_now` 0, a label only). Test: `seq_map.txt`. **SESSION's rolls** (TE-25, 24 Dec 2026): `ed_ov_rolls` finds the rows for SHOTS / LOOPS and BASS from the whole session, `ED_OV_UNITS` a track's height (FX, AUTO a line). Host: `roll_session` after `road_session`. Test: `seq_rolls.txt`. Edits change events in place, then `ed_sort` puts the pattern back
in time order (a setting's value slots stay behind it); a down and its up pair by `ed_up`. A take's STATE (its tick-0
settings) is never shown (`ed_state`). **HIGHWAY** (TE-14, 16 Dec 2026, `app/ui/highway.c`, `ed.road`, `hw_on()`): the page left of
SESSION (ALGORITHM left of 128 bars, SEL + SEQ), the session as a road over the whole screen; `app_frame` draws it alone
(`hw_draw`), in four bands that each read the events again. A new pad or pad mode: give it its turn in `hw_pads` / `hw_bend`.
**Its one-shots** (TE-26, 24 Dec 2026): `hw_gem`, from `hw_events` (one walk over the events for all of the road: `HE_BLOCKS` .. `HE_RAILS`). Test: `tests/highway_gems.sh` (`hw_gems`, `hw_bursts`).
Test: `edit_highway.txt` (`road_session`: a full session, made up). **CHOPPERS** (TE-16, 16 Dec 2026, `app/ui/chopper.c`,
`ed.road` 2, `gm_on()`): a game on that road, the page left of it. `hw_events` hands every slice and gate to `hw_item`, which
draws it or, with `hv.who`, lets a rider meet it (`gm_touch`); `gm.by` is a byte a 32nd of a bar, eight bars round. It
reaches the sound in three places: `gm_duck` (app_render's BREAK fader), `gm_shut` (rp_fire's pads), `gm_poll` (rc_poll).
Riders are at least 0.11 bar ahead of what sounds, so a catch is known in time. A ride goes on past bar 128: `hw.t` and every bar in it count on (`gm_clock`, `gm.lap`), the session's pattern is `P % NPAT`. `chopper_robots` (host): the machine on both bikes; retune the lives with it. Test: `chopper.txt`.
**Clearing** (TE-15, 16 Dec 2026): SEL + LFO (`ed_clear_view`), the CLR
tools and BAR's K3 all go through `ed_ask` (asked in red, the same control again does it: `ed_wipe`; SEL let go: `ed_ask_off`); the events wait at the end of
`rc_ev` (`rc_bin`) for SEL + SAVE (`ed_undo`). Code that starts a pattern anew or loads other recordings ends that undo (`rc_bin_drop`, `rc_bin.on = 0`).
Tests: `edit_clear.txt`, `edit_clear_tools.txt` (`rec_keep`, `expect_rec same|other`, `clear_fuzz N`, `rec_room N`). SEQ's old page (HITS, the KICK, SNARE and HAT lanes) is gone: the lanes'
bytes stay in `pat_t.rsv`, never played; the SDK's `brk_drum_lanes` isn't called. Expects: `ed_lvl` .. `ed_on`, `ed_rec`, `rec_dub`, `rec_count`, `rec_punch`, `ed_vel`, `ed_lights`, `ed_place`, `loop_pat` .. `brk_off`. Test: `tests/edit.sh`.
**BASS** (TE-18, 20 Dec 2026, `EF_BASS`, docs/PRD_BASS.md §11): the bass's notes, `RC_BASS_DN` / `RC_BASS_UP` (the note in `a`, `RC_BASS_EXACT` the split's at its tick / an up's legato), mono (`ed_k` 0), lane `RL_BASS`; EDIT's notes wait for the keys' SNAP in the render (`bass_pend`), MIDI's (M-011, `bass_ch`, `bass_midi`) don't wait and are recorded exact, the split's are recorded through `sb_rec` and stay quiet while a pattern plays its own (`sb_mute`). Test: `bass_session.txt`.
**SHOTS / LOOPS** (TE-17, 16 Dec 2026, `EF_LAYER`): the pack's sounds as a track, `ed_snd` 0..3 its loops, 4..19 its shots (`ed.sound` goes in
next; `ed_layer_on()`: the black keys are ARP's there, `arp_here`). A loop put in is an RC_LOOP on and off, both marked `RC_PLACED`: one block (`ed_up`
pairs them, `ed_tail` hides the off), played by `rp_loop_off` / `rp_loops_go` (rec.c): the off waits a few passes so the
next round runs on. Test: `tests/seq_layer.sh` (`ly_offs`: the offs the playback sent).
**Recording** (PRD_TAKE_EDITOR §5, §6.1, 7 Dec 2026): SESSION's first item is REC (`ed.recit`): SOURCE, MODE, LANES,
COUNT-IN (settings appended `rec_src` .. `rec_count`, outside `rc_musical`). MODE NEW is the take as before
(`rc_begin`); MERGE / REPLACE overdub what plays (`rc_dub_begin`, `rc.dub`): its events go in under the playhead
(`rc_dub_at`; ahead of it marked `RC_FRESH` so the playback doesn't play them twice, `rc_unmark` at a pattern's end
and STOP), REPLACE takes out the armed lanes' events as the playback passes them (`rc_replacing`), its moves diffed
against `rc_fold` (a byte each settings word, in the pool: a changed word goes in whole, RC_SET32), which the playback's own moves follow. SEL + REC on SEQ: a punch
(`rc_punch`, `ed_punch`). The count-in: `rp.t0` that many bars on, `count_click` the metronome. SOURCE: `rc_from_midi`
(app_loop's channel messages, `pad_by_midi`), moves around MIDI's CCs by `rc_midi_moves`. A hit's velocity: a key
down's `a` high 4 bits (16 - velocity: 0 full), `brk_key_vel` (the lane's `vel`, squared). Test: `record.txt`.

## Hard rules

- **No feature flags in this firmware** (Laurens, 30 Dec 2026: flags are for the phone app and the CHUNKER). A feature is
  plain code: no `CH_*` 0 / 1 switch in app.h, no old version kept beside the new one (git has it). Work that isn't ready
  waits on a branch. The last 19 switches were taken out that day, the image the same byte for byte.
- **The design system is authoritative** (`docs/CHOPPAH_DESIGN_SYSTEM.md`, on the shared system it extends). Every UI feature and refactor must follow the shared product identity and its page grammar and exact K1–K4 registry. Update the registry and relevant PRD/manual in the same change whenever behaviour changes. Do not invent a universal K1–K4 meaning; mappings are explicit per page, subpage and selected object. No silent no-op controls.

- `app/dsp/` stays platform-free: no `plat_*`, no fm1-base headers, no libc beyond `<stdint.h>`. It must build with
  plain `cc` (tests/engine) and as fm1-base `o2` units.
- **No double precision** anywhere in `app/` (the device build rejects it): `f` suffix on every float literal,
  no `math.h` in dsp (use `brk_math.h`). `tests/engine/run.sh` builds with `-Wdouble-promotion -Werror`.
- No 64-bit division on the device (no libgcc `__udivdi3`): keep sample maths in 32 bits.
- The render (`app_render`, `brk_render`) runs in the audio interrupt: no flash writes, no blocking, no
  allocation. Main loop → render through `brk_*` setters (single words) and the key queue.
- Pool RAM budget (PRD 8.2): canvas 240×60 (28 KB) + the PCM buffer + the delay lines; the build wants 8 KB of the
  344 KB spare (21 Nov 2026: 312,872 B used).
- Flash writes stall audio: only on SAVE or while stopped.
- **The FX chain is six slots** (PRD A-49i): `brk_fx_t` (and the settings' `fx`, `mbc`, `fxx`) hold slots 1–4
  (`BRK_FX_SAVED`), 5 and 6 are the settings' `fx_ext`, `mbc_ext`, `fxx_ext` (`brk_fx_set_ext`); reach any slot through
  `chs(k)`, `chm(k)`, `chx(k)` (app.c), never `set.fx.slot[k]`. Slots 1–4 keep their state in the engine (RAM); 5 and 6
  and the pads' voices in the pool (`brk_fx_pad_buffer`, BRK_FX_POOL_ST of them; without it they pass the sound
  untouched: the engine tests give it once in main).
- Settings (`settings_t`, magic CHP7) only grow at the end: append new fields after the last one (`fxx`, each FX slot's extras) and
  give them defaults in `settings_defaults()`; a shorter (older) save loads into the front (`SET_SIZE_MIN`: the
  offset of the first appended field, `rsv2`, the dropped fills' bytes; keep it there).
  Anything else needs a new magic (saves lost). Patterns are their own object (`OBJ_PAT`, 0xDA000, magic PAT2: the
  recorder's table; their events in XDATA0, below).
- Bluetooth MIDI is on (`ble = true`, `ble_stack = "own"`: fm1-base's own stack, nothing of JieLi's); the GLOBAL
  page switches it, `APP_BLE_AT_BOOT` follows the saved setting. It costs ~40 KB of flash. Bluetooth audio out
  (A2DP) was removed 21 Nov 2026 (v1.5, Laurens's call) to make room for the split (`bt_audio = false`; its
  settings byte `bta_on` stays as reserved). **GLOBAL is an accordion** (7 Dec 2026, PRD H-009, ui/global.c `glo_*`,
  `draw_global`; since 23 Dec 2026 drawn as tabs, H-009a: `glo_tabs` from draw_tabs, `glo_parts`; test `glo_tabs.txt`): sections CONNECT (MIDI, CHANNEL), PLAY (PITCH, VOICES), SYSTEM (RESET ALL), and PACK. The first
  three use the whole content area (no waveform: `nowave`); PACK uses it for the pack accordion. `ui.gpage` keeps the parts' old numbers (`GP_*`: GROOVE's 4 is SYSTEM's; the swing is
  the MIXER's GROOVE); SELECT walks `G_ORDER` (`global_walk`, stopping at the ends), GLO again the next section
  (`global_button`). **MIDI IN** (2 Jan 2027, M-018, M-019, `GP_MAP`, LINK's old number; it was MAP for a day): `midi_seen` keeps the last four
  notes and CCs (`mi[]`, `mi_at` shown), `mi_does` what one does or why nothing, `mi_turn` the knobs (`mi_was`: the channels before K1;
  `mi_t0`: a turn holds the page 3 s). A learnt CC: `learn[]` (from, to; to `CC_NONE` nothing), `learn_r[]` its range, `learn_cc` before the
  map's own; a new CC in the map needs its name in `cc_name`, its place in `job_turn`'s `SEG` and, if it has a value, in `cc_now`.
  TAKEOVER: every CC with a value goes in by `cc_go` (`cw_was`, `cw_put`: a job's last CC value and what it left; not its knob's: it
  waits). CHANNEL: `ch_lane`, `ch_lost`; SEL + K1 SEQ OUT (`rp_out` in rec.c puts a pattern's notes `RC_AHEAD_MS` ahead into `oq`,
  `app_tick` sends each on its ms; `out_release` lets all go); PACK CH is `layer_midi` (ui/arp.c). Tests: `midi_play.txt`, `midi_map.txt`, `tests/midi_layer.sh`. The open part's body is a live picture, never the knobs' values again (they are the foot's).
  **LINK is gone** (29 Dec 2026, Laurens's call, for S950's room: 12.5 KB): no pairing over Bluetooth, no `ble_central`;
  settings `link_auto` / `link_name` are reserved bytes. USB HOST moved to MIDI's SEL + K3.
- Flash: the app slot is 581,564 B (`APP_SLOT` 0x8DFBC in base/tools/fm1pkg_make.py: not 581 KiB); 549,084 B used on
  21 Nov 2026 (the split, Bluetooth audio out): **~32 KB left**; by 30 Nov 2026 the layer had taken it to 580,584 B
  (980 B left), and HOT PANTS came out of the built-in bank (45 KB) for 1.9's pack pages; 2 Dec 2026 (six FX slots,
  BAND GATE): with the recorder, image 577,064 B (~4.4 KB left), RAM .data+.bss 97,196 of 98,304 B, pool 333,032 of
  344,064 B (the build wants 8 KB of it spare: slots 5 and 6's state is in the pool beside the pads', 1-4's in RAM). 2 Dec 2026 (RANDOM's MODE and its three pictures): image 581,516 B, **48 B left** (the pictures share `fx_spoke` / `fx_disc` / `fx_slice_at` with SCRATCH and TAPE STOP; FONT_M is not linked: a first use costs ~12 KB). 6 Dec 2026 (the 2.0 fills out, SNARE TURN with them): image 557,488 B, **~24 KB left**; RAM .data+.bss 97,932 of 98,304 B. fm1-base's resource region (`resources`, APP_RES_BASE) could
  take some of the break bank out of the app slot (it only fits the data area's ~268 KB, not the whole bank). The break bank (`CH_BANK`, ~369 KB) is most of it. Watch the image line: when it fills again, anything new needs something taken out first (ask Laurens what).
  16 Dec 2026: 496 B left, then `font_trim` (fm1.toml: each glyph stored as its lit box, the same pixels) gave 11.5 KB back.
  Code of ours that reads a font's bitmaps itself (`cv_textn`, the big text) must read that format; fm1-base's `cv_text` does.
  CI's image is up to ~100 B bigger than a local one (its version label).
  With CHOPPERS (~11 KB with its lives and rules): image 581,012 B with the bar counter, ~550 B left; with SEQ's old page out and SHOTS / LOOPS in, image 579,796 B (~1.7 KB left). `font_pack` is on too since (no more to get there). 24 Dec 2026: 581,288 B, 276 B left; 29 Dec 2026, LINK out and S950 in: ~570.6 KB, ~11 KB left; 2 Jan 2027 (the MIDI map, M-011..M-017): 580,516 B, **1,048 B left**; `int_cat(t, s, v)` (a label, then a number) instead of `text_cat` + `int_text`.
  The guide's texts (`GUIDES`, ui/main.c) are `PACKED_TEXT` since then: in .data, so LZMA-packed in the flash (~1.7 KB less), walked by
  `guide_line`; the RAM for it: app_render's buses (`bus`) are in `PLAT_SPARE` (NOINIT's spare room, ~13 KB, zeroed at boot; 11 KB left). With
  MIDI IN: 580,536 B, 1,028 B left; RAM .data+.bss 96,828 B. Long texts of the UI can go the same way.
  Block-rate engine code is `BRK_COLD` (built for size) and calls the shared maths (`brk_exp2f_c` and the like,
  brk_math.c; the UI too) instead of an inline copy; the FX chain's per-sample loop (`fx_samples`) is `BRK_RAM`:
  .ram_text on the FM-1 (fast, packed in flash), so nothing it reaches may be a call (`BRK_INL` in brk_fx.c forces
  inlining; the build fails on "ram_text contains calls"; flash code reaches it through a pointer). CPU: the render
  must stay under its 5.8 ms block, or audio glitches and the watchdog resets the FM-1; `APP_OVERLOAD` sheds FX slots
  as a last resort (PRD S-024; `fx_guard` in the SDK: the heaviest first, its `COST` table follows a change to an effect).
  `brk_fx_samples` takes `FXC` (16) samples through one effect at a time, each effect a loop of its own (`EACH` .. `MIXED`).
  The SDK's contexts must fit `CH_*_CONTEXT_BYTES` (too small: no sound at all); the device build checks it.
  Compare an engine change's cost on the host against the last release before shipping (`APP_SYS_TEXT` in app.h draws the platform's screens in CHOPPAH's faces,
  saving fm1-base's fonts): check `./build.sh`'s image line;
  the canvas is 240×60 (`APP_CANVAS_PX`), so draw in strips of ≤ 60 rows (draw_fx / draw_key draw two bands).
- **S950** (PRD PD-001c, 29 Dec 2026, docs/design/S950_CYCLIC.md): HALF SPEED's MODE 3, the SDK's CYCLIC
  (`brk_cyclic_ctx`), settings `cyc_*`; `cyc_time()` is D-TIME as it sounds, `cyc_poll` hears AUTO-D once a break. The
  picture: `tape_build` once a frame, `draw_tape` in the three bands. A new pad mode must also be in `HALF_MODES`,
  `pad_full` and highway.c's `hw_bend`. Test: `tests/s950.sh`.
- **The split** (PRD S-030 to S-032): `split_load` (app.c) builds one 2-bar break from a bar of break A and a bar of
  break B (repitched to A's bar) in `pcm_a`; `brk_break_t.split` is its first half's slice count, which the engine
  uses for the half latch (`brk_half`) and the layer (a second key lane, `kl[1]`, with voices `lv[2]`). ALGORITHM's break turn (`break_turn`, ui/main.c) moves break B while bar 2 is latched. Without a
  split (`split` 0) the engine behaves as before. Its page is HOME's second part (`PG_SPLIT`: HOME cycles PERFORM,
  SPLIT, GENERATOR, and LOOP only for pack breaks since 1.9; `split_value` / `split_turn` / `draw_split` in ui/global.c), since v1.5.1 (it was GLOBAL's).
  **Its MODE** (1.9, PRD S-035..S-040): K1 OFF / BAR (the split as before, first) / BEAT / ROLES / PHRASE / ROULETTE,
  SEL + K1..K4 the mode's option and B's TEMPO, PITCH, LEVEL (settings appended `split_mode` .. `split_gain`).
  `split_load` drives `app/dsp/brk_split.c` (in-place repitch, B slice by slice, BEAT's swaps, ROLES' swap by the
  Slice Map, B's level, the seams' fades; engine test `test_split_layouts`); PHRASE is the render's `brk_phrase`
  (the half at each bar line when none is latched), ROULETTE `split_roulette` in the main loop. BAR at FIT, 0 st,
  0 dB is the 1.5 split but for the seams' ~1 ms fades. `tests/scenarios/split_modes.txt`.
- **The split view's INTERCHANGE** (PRD S-043, 23 Dec 2026, ui/keys.c `rd_*`): past `SPLIT_ROADS_BARS`
  bars played (`bars.n`) `draw_duo_band` / `draw_bduo_band` draw two roads, with no `gt_spawn`; `rd_on` is settled in
  `gt_off` (while no split view is up) from `sv_look()` (S-044: SYSTEM's K3 picks CLASSIC, SPLIT, INTERCHANGE once
  unlocked; `duo_keys` is 0 on CLASSIC, `duo_both` asks whatever the look). Host: `set_bars N`, expect `split_road`. Test: `split_roads.txt`.
- **A break change** (PRD S-002, 6 Dec 2026: no gap): `break_poll` (ui/main.c) takes, in order, the ping-pong when
  both breaks fit `pcm_a` (`break_pcm_target`); else `chg_prepare` / `chg_commit` / `chg_finish` (app.c): the Slice
  Map streamed from the flash (`roles_*`), the decode at the bar's last 16th around the render's read span
  (`status.read_lo` / `read_hi`; `chg_place`), the part on it after the swap (`brk_guard` 1: silence until then);
  else (a split, a pack loop's window, no room) `evac` (app.c) at the bar's last 16th: the playing break's read span
  (and its head, for the loop's round) copied into the screen's canvas (`cv_px`, gfx.c), the render moved onto it
  (`brk_rebase`, `brk_window`: the rest silence), `cv_lent` stops `app_frame` drawing, the pool rebuilt in full,
  swapped in on the bar; if the canvas can't hold the span, `brk_change_lead`: the render mutes itself just before
  the bar line, the lead learnt (`chg_learn`). `wave_build` after the swap. While a change is on its way (`brk_hurry`)
  `app_input_only` runs `break_poll` too, between frames; evac waits, with nothing armed (no lead: its learnt quiet
  cut the old break's last slice), until the last poll before the bar line that leaves its learnt build time
  (`ev_build_ms`) and the longest gap between polls (`ev_gap_ms`, a frame drawing), so the screen holds only for
  those ms (`status.to_next`: samples to the next step). Only a CUT shot, or an evac that can't hold the span,
  arms the lead. Test: `tests/break_change.sh`, engine `test_change`.
  Since 24 Dec 2026 (S-002i, S-002j): the render swaps on its **next step**, so a break built before the bar's last 16th
  waits for it (`muting` 5); the picture and the Slice Map (`break_heard`) come after the swap; `ev_gap_ms` is the longest
  gap, eased only from one change to the next; while `brk_hurry`, a pattern's hits go `RC_HURRY_MS` ahead. **A take's
  breaks**: `rp_state` asks for a break only if it differs, `rp_look_ahead` (from `ed_look_ahead`) asks for the next
  take's in the bar before it, `play_start` holds the transport until the take's is in (`play_wait`, `break_done`): start
  playing from the panel through it, not `transport(1, 0)`. The host's loads take no time: a slow one has to be made up.
- Breaks: `breaks/breaks.txt` (paths relative to `breaks/`) marks with `*` the WAVs built into the firmware;
  `./build.sh` regenerates `app/bank_data.h` (never commit it, never edit it). The bank has 400 KB (`IMAGE_CAPACITY`
  in `tools/prep_breaks.py`) and 16 slots, a break at most `CH_PCM_MAX` 106,496 samples (pool ~326 of 344 KB). The breaks are the bank's only (no bank: silence; brk_synth is test material only,
  `tests/engine/`). The breaks stay 2 bars (32 steps). The player's **pack** (PRD S-003, v1.6; 1.4-1.5 had one
  break): up to 16 breaks in two banks in the built-in bank's format, bank 1 the data area 0x97000-0xD5FFF (63
  sectors, where the custom break was) and bank 2 XDATA1 0xE5000-0xFBFFF (23 sectors; "AT" never at a sector's 0xF06:
  `pk_at` refuses it, the page and `tools/cu_frames.py` nudge it out) (`PK_BASE`, `PK_SECT`, `pk_scan`: each bank
  checked whole), written over USB SysEx by the site's break manager (`app/site/breaks.html` -> site `breaks/`;
  `app_sysex` in ui/main.c: F0 7D 43 48 CMD 7-bit-packed DATA F7, the bank in CMD's bits 4-5; INFO version 2, 24
  bytes, the first 12 as version 1; BEGIN may also carry the pack's bytes, those before this bank and its name (16),
  for the upload screen: `up_*` in ui/demo.c, PRD S-034, tests/pack_screen.sh); the pack comes first (`n_user`, `slot_of`: bank 1's, bank 2's, the built-in
  ones), its first always the break at power-on; a pack change sets the split's B back to 0. fm1-base's resource
  region can't hold it (it only takes the build's own payload). Tests: `tests/pack.sh` (both banks: order, play,
  reboot, read back, "AT" refused, delete), `tests/custom_break.sh` (a break of one, the 1.5 page's way),
  `tests/page_parity.sh` (the page's conversion and a bank of three = prep_breaks.py, byte for byte; the AT nudge =
  cu_frames.py's), `tests/page_warp.sh` (the page's groove warp: hits onto the grid sample for sample), `tests/page_send.sh` (Send
  in Chrome over a bad link: frames and answers lost, late, a restart; the pack must still arrive byte for byte). The
  send never trusts the link: every command is sent again when its answer is lost (`must`, 8 tries; all are safe twice),
  DATA is 448 bytes a frame (521 on the wire, inside the 594 felucca-bsp always takes) and answers with its offset
  (1.6), and a bank that doesn't check at COMMIT, or an FM-1 that restarted, is sent again from BEGIN (`sendBank`). The page's library is Cyberworm's Amens from breaks/
  (tools/site_style.py converts them at site build); a page-only change goes live by running site.yml by hand (version: the
  latest release, package-from: release: it rebuilds from that release's tag), no firmware release needed; the pages
  themselves are ported into choppah-hub's `public/`, so most page changes are made there.
- **Packs v2 and the hub** (docs/PRD_PACKS.md): the pack file `.chpk` is `app/site/chpk.js` (MPL-2.0, no DOM: META,
  BANK, SCNE, OVLY, THMB chunks; `tests/chpk.test.mjs`, its bank byte for byte = breaks.html's `buildBank`). The site
  build copies it next to the builder (`breaks/chpk.js`, tools/site_style.py); the page's section 4 edits the pack's
  name, author, tags, theme and picture, each break's loop settings (`e.slot`), exports / imports `.chpk` (a `.chb`
  still reads), uploads to the hub and opens `#hub=<id>`. The hub is **choppah.app**, a private repo
  (`profikid/choppah-hub`: a Cloudflare Worker, D1, R2, Email Service), which vendors chpk.js pinned to a commit
  (`npm run vendor`) and serves this site: its pages ported into its `public/`, what the release builds (the emulator, the packages, the
  words, the library) sent to it by site.yml (choppah-hub src/release.js). Change chpk.js here, never there.
  The FM-1 link is `app/site/fm1link.js` (MPL-2.0, no DOM: `FM1Link` open / status / install, breaks.html's must and
  sendBank rules; `tests/fm1link.test.mjs` against `tests/page_send/fake_fm1.js`, which plays a 1.6 or a 1.7): the
  hub vendors it with chpk.js and installs a pack straight onto the FM-1 (PRD_PACKS §10.7; `installImages` in chpk.js;
  a pack's `.chpk` downloads only for its owner or when the owner allows it).
  **The emulator takes packs too** (PRD_PACKS PH-035): `app/fm1.toml` `emu = ["midi", "port", "data"]` (fm1-base
  web/emu/parts: its USB MIDI with SysEx into `app_sysex`, a BroadcastChannel port for the site's other pages, the
  data area kept in IndexedDB), so the hub installs with fm1link.js into `/emu/` as onto an FM-1 (`tests/emu_install.sh`:
  the real emulator in Chrome, a pack over both banks byte for byte, still there after a reload). ci.yml also sends
  main's emulator to choppah.app/beta/emu/ (PH-036).
  The builder's cut is `app/site/breakcut.js` (MPL-2.0, no DOM: level, slicePoints, warp copied from breaks.html
  unchanged, `tests/breakcut.test.mjs` holds them equal; `cut`, `makeBreak`, `autoEdit`): the hub's library slicer
  (PRD_PACKS §10.8) makes breaks from your samples with it. Change those functions in both places, or the test fails.
  **Auto-warp** is `app/site/autowarp.js` (no DOM): `autoWarp` gives the marks for `warp`, `autoWarpEdit` (breakcut.js) a
  sample's edit with them. `tools/autowarp.py` is the same in Python (`prep_breaks.py --auto-warp`), choppah-chunker-1's
  `firmware/core/autowarp.c` in C: change all three, `tests/autowarp.test.mjs` compares the first two.
  It also cuts a break from the drums alone (an edit's `drums`: beats.js `stems` on the bars and half a second around
  them) and makes a pack's overlay (`makeOverlay`: bars on the edit's grid, the rest or the mix, `seamless`, `level`, the
  best of 22.05 / 16 / 11.025 kHz that fits): the hub's pack maker (library and MCP) uses them. A slow break (under
  ~99.4 BPM) keeps the rate that fits CH_PCM_MAX (`breakRate`, e.g. 22013 Hz): chpk.js reads any break rate of
  8000–22050 Hz (the FM-1 plays a slot at any rate); the overlay keeps to 22050 / 16000 / 11025.
  Live from the builder (INFO version 4, PRD_PACKS §10.10): SysEx PUTSET (8: the layer written into RAM, playing or
  not) and STATUS (9: 44 bytes, the audio's load, its peak and the xruns: fm1link.js `load`, check.html). THEME (11, INFO version 6, PT-004): a THEM record previewed live in RAM (`th_prev`; {} the
  pack's own; BEGIN / DELETE / a start end it), fm1link.js `previewTheme`, chpk.js `themeBytes`; the builder sends it
  to the site's emulators and a connected FM-1 as you pick (`tests/theme_preview.sh`, `tests/page_theme.sh`).
  The builder's ears are `app/site/beats.js` (no DOM: onsets, tempo, bars, `findLoops`, `stems` (harmonic /
  percussive), `seamless`; `tests/beats.test.mjs` on the classics) in a module Worker (`beats_worker.js`); on
  choppah.app the page also reads your hub library and saves to it (script 3 of breaks.html). `tests/page_pack.sh`:
  the builder in Chrome, a track to a pack with an overlay and back.
  **The firmware reads v2 (1.7)**: bank version 2 (`brk_bank.h`: chunks after the slot table, PACK SSET THEM OVLY
  (and the layer's); `pk_chunks`), INFO version 3, GETSET (7: 1604 zeros, then OBJ_MQ: the LOOP settings and the layer as in RAM). A pack
  break's settings (`slot_apply`: gain, tempo, the loop's window tiled over the two bars by `slot_window`, pitch and
  swing on top of the global ones; `slot_roles` through the tiling) come from `mq.ss[]` (OBJ_MQ, 1.6's 88-byte saves
  load into its front), which `pk_take` fills from the pack's SSET when the pack changes (its id hashed into
  `mq.tag`; a v1 pack's tag is its bank's CRC); HOME's LOOP part is available on pack breaks
  (`PG_LOOP`, page 7, ui/global.c) edits them, SEL + a knob: the pack's own. The theme (`theme_apply`): gfx.c's
  `pal[]` and CHOPPAH's ground (`C_BLACK` is `th_bg` in the app) and blocks. **Since 1.9 a pack is on everywhere**
  (`pack_on()`: its theme, its pads and its layer under every break, a built-in one too) until GLO > PACK turns it
  off (`mq.ly_rsv[2]` PK_OFF; `mq.ly_rsv[1]` the theme of the pack's up to 8, THEM 16 bytes each then 16 zero bytes,
  `pk_them_n`); L1's AUTO is on when a pack comes in; a new pack opens GLO > PACK (`pk_fresh`, ui/arp.c
  `draw_pack`, docs/PRD_LAYER.md 3.4a, `tests/pack_tab.sh`). **ARP's keys since 1.9** (PRD_LAYER 3.7): the white keys
  are the slices, always; each black key plays what the pack's `KMAP` chunk says (`bk_kind` in app.c: BKK_FX its pad,
  the default and every key without a map or the pack off; LOOP, SHOT,
  OFF; FILL, MATHCORE's until 6 Dec 2026, its pad), drawn in the foot (`key_short`) and the middle (`draw_layer`'s key map); chpk.js `keysChunk` / `readKeys` /
  `defaultKeys` (the hub's install sends that for a pack without a map: its loops, then its shots, on the first keys). The
  overlay (`brk_overlay`, brk.c): ADPCM read from the flash as it plays, marks every 4096 samples, on the bars;
  `brk_overlay_on` while the pack is on; MIXER K2 LOOPS (`set.lane_level`); where it goes into the chain: ROUTE. The builder sends v2 to INFO 3 (`chpk.deviceBanks`) and pulls the
  FM-1's changes back first. Tests: `tests/pack_v2.sh`, `test_overlay`.
- **ARP is its black keys** (PRD_LAYER 3.4b, 23 Dec 2026, `app/ui/keybed.c`): `kb_draw` has rows 28..191 in three
  bands, `kb_head` the header (from `draw_head`), `kb_parts` the foot's first row; `kb_on()` says when (a held slice's or
  pad's view and ENV's tempo take the page as before, with the old strip). `kb_step` settles a frame once (widths, lanes,
  curves by `x_plot`, on the stack), the bands only draw it. The peaks and the marks (`KBM`) are SUBWAY's rings' memory
  (`swr`): made anew when ARP opens (`kb_open`), as SUBWAY's are when EDIT opens; don't use either from another page. What
  the keys say goes through `app_say`, then `arp_quiet()`: the header shows it already. Test: `tests/arp_keys.sh`
  (expects `kb_open` .. `kb_read`).
- **Releases are tags, not merges** (since 6 Nov 2026): `scripts/release.sh` tags vX.Y and pushes it; the shared
  builder (`zvenson/fm1-build@v1`, via `.github/workflows/release.yml`) builds it on GitHub, signs the build
  provenance, publishes the release and rebuilds the site. The Firmware Hub only shows "Built from source" for
  packages built that way. A push to main builds and tests (`.github/workflows/ci.yml`) but releases nothing.
  Releases come in three kinds (`scripts/bump_version.sh`, from the last `vX.Y[.Z]` tag, floor `VERSION`): patch
  1.2 → 1.2.1, minor 1.2 → 1.3, major 1.2 → 2.0. Tag with `scripts/release.sh [patch|minor|major|X.Y[.Z]]` (default
  minor) or the Actions workflow `bump.yml` ("Release: patch, minor or major", workflow_dispatch: it tags and runs
  release.yml on the tag, since a tag pushed with GITHUB_TOKEN starts nothing). A Claude session can't push tags
  through its proxy, but can run bump.yml: `gh api -X POST repos/profikid/fm1-break-choppah/actions/workflows/bump.yml/dispatches
  -f ref=main -f 'inputs[bump]=patch'` (`gh workflow run` needs GraphQL, which is blocked). Don't tag by hand or edit `VERSION` for a release.
  Release notes live in `docs/hub/notes_vXY.md` (v0.96 → `notes_v096.md`), a patch's in `notes_vXY_Z.md`
  (v1.2.1 → `notes_v102_1.md`; `scripts/notes_path.sh`); without that file the release keeps GitHub's
  auto-changelog. Write the notes **before** the tag, so the release has them.
- **The build is bit-reproduceerbaar**: the same commit gives the same `.fwsc` (v0.96 built locally = the published
  `85fabff9…`, 611,743 B). The site therefore serves the *attested* package of the release, not a second build.
- **Always push to GitHub after changes** (Laurens' standing rule, 4 Nov 2026): commit and push as soon as a change is
  done, before moving on. Finished, tested work goes to main; work in progress that doesn't build or fit
  yet goes to a branch of its own and is pushed there.

- **ROUTE** (docs/PRD.md 8.5, 2 Dec 2026, LFO's second part, `app/ui/mixer.c`): three sources on buses of their own,
  BREAK (`brk_fx_process`'s in), LOOPS (`brk_overlay_out`), SHOTS (`brk_shots_out`), handed to
  the chain by `brk_fx_sources`; each goes in at its slot (`rt_at`) and through the rest, its `rt_wet` through and the
  rest around (after slot 6), `rt_send` into DELAY / REVERB (`app_render`), `rt_dj` the DJ filter; MASTER `pads_level`,
  `out_db` (`brk_fx_route`, `route_push` every pass). `set.ov_route` stays only for older saves. Source 1 was 2.0's FILLS (removed 6 Dec 2026: the whole fills feature, its page, built-in fills, the pack's FILL chunk; its settings bytes reserved): the arrays keep their four places. To make room, BREAK
  TURN came out of the built-in fills (2 Dec 2026: image 565,812 B). Test: engine `test_route`, `tests/scenarios/route.txt`.

- **The FX buses** (docs/PRD.md 8.5a, 24 Dec 2026; LFO is tabs since the same day): `set.fxb` (the SDK's `brk_fx_buses_t`, appended) goes in by `brk_fx_buses_ctx` from `route_push`. A
  slot's byte is its bus (high 4 bits) and its place (low 3, a permutation of the six: only `slot_place` changes it). Anything
  that sets FX TO or INTO asks `bus_reach` first (no rings). `fx_land` keeps the FX page's cursor on the open bus (`ui.fx_bus`);
  `ui.fx_chain` 1 now means that bus is empty and all six are in use. ROUTE's rows: the sources 0-3, MASTER 4, the buses from
  `RT_BUS`. A send with `send_to` 4 is ECHO, the old throw (`rt_throw`). Older saves: `buses_from_at`. Test: `route.txt`.
- **One copy of the smallest helpers** (24 Dec 2026): before `ui/common.c` app.c turns `clamp`, `brk_clampf`, `plat_ms`, and
  `cv_text` / `text_w` in FONT_T and FONT_XS into calls (`ui_*`), device builds only; `redraw_bf()` and `cv_strip(h)` are the
  blocks-and-foot redraw and a strip on the page's ground. Use them: together ~3.6 KB. `chs`, `chm`, `chx` take any slot
  number (they wrap): no `% BRK_FX_SLOTS` at the call.

- **Snapshots** (docs/PRD_PACKS.md §10.12, 2 Dec 2026): `fm1.toml` `backup = true` (fm1-base device/backup.c: the
  objects in app.h `APP_BACKUP_OBJS`, magic CHBK; never OBJ_PANEL or OBJ_BLE), the hooks `app_backup_*` in ui/main.c
  (`save_all` is SAVE's; `store_load` in app.c is power-on's load, used again after a restore), INFO version 8.
  `app/site/snapshot.js` (no DOM) is the hub's side: the file (`.chbk`: the image, then CHSM / BNK1 / BNK2), capture,
  restoreTo. A new magic in a backed-up object (settings, patterns, MQ) needs `APP_BACKUP_VERSION` bumped (2 since MATHCORE left; snapshot.js reads 1 and 2).
  Tests: `tests/snapshot.sh`, `tests/snapshot.test.mjs`.

- **The recorder** (docs/PRD.md 8.4, 2 Dec 2026, `app/ui/rec.c`): patterns are recordings. The UI's calls that play
  go through `rc_key`, `rc_pad`, `rc_ly_hit`, `rc_ly_want`, `rc_half`, `rc_jog`,
  `rc_role`, `rc_bass` (a new way to play something: give it its `rc_*` and an `RC_*` op, or it isn't recorded); the sound's
  settings are diffed (`rc_diff`, `rc_musical` says which bytes: a new settings field that isn't the sound goes in its
  exclusion list). Events are 4 bytes (`rc_ev_t`: tick, op, byte; a setting 2-3 slots), 1,916 in the pool (`rc_ev`),
  kept in XDATA0 0x93000-0x96FFF as two A/B copies (`rc_save`, `rc_load`), the table in OBJ_PAT (PAT2). `rc_poll` (every
  pass) turns the patterns and plays the events; INFO 9's GETREC / PUTREC / RECDONE (12-14) move them.
  Tests: `tests/recorder.sh` (replay = take, sample for sample; onto a fresh FM-1), `tests/scenarios/recorder.txt`,
  `seq.txt`, `tests/layer_seq.sh`.

- **SONG and PLAY** (docs/PRD.md R-10, 15 Dec 2026): SEL + PLAY, `play_mode_turn` (ui/rec.c), `set.play_mode` (PM_*, not
  recorded). In PLAY `rc_poll` returns before the patterns' clock: `rp.run` stays 0, so everything that asks it (SEQ's
  playhead, launches, nudges) sees a session that is stopped while the transport runs: ask `rp.run` for the session,
  `playing_now()` for the transport. Back to SONG while playing: `rp.join`, the bar
  line its pattern starts on. Test: `tests/scenarios/play_mode.txt`.

- **The bars played** (docs/PRD.md R-11, 16 Dec 2026): `bars` (app.c, in the pool), one total for the FM-1's life, in
  `OBJ_BARS`, outside the settings, RESET ALL and the backup. `bars_count` (from `rc_poll`, before PLAY mode returns) takes
  the engine's 16ths and skips jumps; `bars_keep` (`app_frame`) writes it 3 s after the last sound, never while playing.
  Shown on GLOBAL > SYSTEM (`glo_system`); SysEx 10 {'B'}; fm1link.js `bars`; the hub's My FM1s. Test: `tests/scenarios/bars.txt` (expects `bars`, `bars_saved`).

- **The unlocks** (docs/PRD.md R-12, 23 Dec 2026, `app/ui/unlock.c`): extras that open past a number of bars
  played (`bars.n`): the table `UL`, `ul_open(UL_..)` where each is drawn (NIGHT RIDE `demo.night`, RACER `gm.bikes`, NIGHT
  CITY `hw_city`, INTERCHANGE `rd_on`). Only new things go behind one. `ul_check` (in `bars_keep`) queues what opened since
  `bars.told`; `ul_frame` (demo.c) shows it when it is quiet. A new one: a row in `UL` in order of bars, its picture's
  `ul_open`, the manual's table. Host: `set_bars N`. Test: `unlocks.txt`.
- **A pack's sound and patterns** (docs/PRD_PACKS.md §3.5, 2 Dec 2026, INFO 10): bank 1's `FXCH` (the chain's six slots: `brk_fx_t`,
  `mbc`, `fxx`, then `fx_ext`, `mbc_ext`, `fxx_ext`: 852 B), `SLCE` (`keys`, `slx`, `pads`, 176 B) and `PATN` (GETREC's image) are set by `snd_from_pack`
  (app.c, each checked) when another pack comes in (`pk_take`'s core); GETSND (15, ui/main.c) reads FXCH then SLCE.
  chpk.js `readFxChain` / `fxChainChunk`, `readSlices` / `slicesChunk`, `readPatterns` / `patternsChunk`; fm1link.js
  `getSound`, `packSound`. A change to `brk_fx_t`, `brk_mbc_t`, `brk_fxx_t`, `brk_keyset_t`, `brk_slicefx_t` or
  `brk_padset_t` changes these chunks: their `_Static_assert` in app.c says so. Test: `tests/pack_sound.sh`.

- **The demo** (docs/PRD.md 12.4, B-54, `app/ui/demo.c`): WILD RIDE, BARREL ROLL, VORTEX, 40 s each. `demo_build`
  once a frame (what sounds, the roll), then each scene a band at a time. WILD RIDE (23 Dec 2026, `ride_*`): `RIDE` is the
  table of pieces, each level at both ends; `ride_piece` lays them, `ride_at` a beat's direction, `ride_build` the track as
  the camera sees it (2.2 KB, on `demo_frame`'s stack). A new piece: a row there, then check the rider stays on the screen
  over many rides. It borrows `hw_spark` / `hw_fade` / `hw_pieces`, `gm_sprite` and `sw_seg`: change those and look at it
  too. `demo_wormhole` is also behind the pack arriving (`up_frame`). Test: `demo.txt`, `tests/pack_screen.sh`.

## The screen reader (fm1-reader)

fm1-base's `device/announce.c` sends the screen to a reader; CHOPPAH's side is in `app/ui/main.c` ("the screen
reader": `speak()`, `screen_text()`, `foot_knob()`) and `app_say` / `app_warn` (common.c). The words are
`app/words.tsv`; each build writes its words file into `app/web/words/` (committed, every one kept: devices point at
them; never edit or delete a published one). After changing any text on the screen run `./build.sh --host` and
`tools/sr_audit.sh` (fm1-reader cloned next to this repo, or FM1_READER=...): no errors, no warnings. They are published
on choppah.app/words/ (`# url:` in words.tsv): ci.yml sends every one on each push to main, a release carries them in its
site (choppah-hub src/release.js keeps them all, never changes one; /words/ lists them). The reader's
text buffer shares the demo's stars in the pool (`sp_buf`).

## The update screen

The screen the FM-1 shows while an update is written ("UPDATING", "DO NOT UNPLUG", the bar, and under it "GO TO
CHOPPAH.APP FOR PACKS!"; its own 5x7 font: a letter it lacks needs a glyph in `SCR_FONT`) is the update loader's,
built from felucca-bsp (`base/bsp/loader/`), which has no hook: `build.sh` copies `app/loader/ldr_screen.c` over
`base/bsp/loader/ldr_screen.c` for a device build and puts the original back when it ends (never commit the
submodule changed). Keep its function names, the panel's start and RAM-only buffers as felucca-bsp's: the loader runs
while the app area is rewritten. It ships in the package, so it shows when that package is installed.

## Site

`base/tools/make_site.py` builds the site (site.yml sends it to choppah.app: there is no GitHub Pages any more);
`tools/site_style.py` then gives it CHOPPAH's look
(`app/site/site.css`; the installer and the emulator, fm1-base's pages, also `app/site/install.css` and
`app/site/emu.css`: only their style, never their markup, ids or script) and puts the interactive control map (`app/site/controlmap.html`) into the manual's section
"The control map". When a page's controls change, update that file's `PAGES` list with the manual. Manual screenshots
come from the host scenarios: `tools/doc_shots.py` (after `./build.sh --host`) runs them all and refreshes every
picture in `app/docs/img`, the README's composites and the Hub card (`docs/img`) from its `MAP`; run it after any
change to what the screen draws (`--check` lists stale ones). A new picture in the docs gets a line in `MAP`.

**The 2.0 manual** (choppah.app/manual/ with the hub's `manual_v2` flag) is written in choppah-hub (`docs/manuals/v2/`); its
pictures are made here, after `./build.sh --host`: `tools/manual_clips/clips.py OUT` (the animated clips: a short script of
presses and turns each, played on the host simulator, the FM-1's controls drawn under its screen; `--sheet` for a contact
sheet) and `tools/manual_clips/screens.py OUT` (every page as a still, and `screens.json`: what the screen reader says
there). After a UI change run both into the hub's `public/manual/clips` and `public/manual/screens`, then `npm run manual`
there: it stops on every knob the text names that the FM-1 no longer has.

**The manual, step by step** (the hub's `manual_steps` flag, `docs/manuals/v3/` there) has a still for every step instead of clips:
`npm run manual:steps` in the hub writes each procedure's script to `public/manual/steps/steps.json`, `tools/manual_clips/steps.py
../choppah-hub/public/manual/steps [ID ...]` plays them on the host simulator and shoots them (and packs the two starting points the
browser's play-along loads), and `npm run manual` there stops on a word the screen didn't say at that step. After `./build.sh --web`,
`EMU=... npm run test:manual3` in the hub plays every step on the emulator.

## Commands

```
./build.sh test        # engine tests (fast, run after every dsp change)
./build.sh             # firmware (needs scripts/bootstrap.sh, Docker/OrbStack on macOS)
./build.sh --host      # host simulator
./build.sh flash       # macOS Terminal only: the sandboxed shell has no USB access
scripts/release.sh     # release: tag vX.Y (the next minor) and push it; the workflow builds and attests it
scripts/release.sh patch # the next patch (1.2 -> 1.2.1); or major
scripts/release.sh 0.97  # release this version
```

## The workflows

- `ci.yml` — every push to main: the engine's tests, the firmware build, the emulator's build. Releases nothing, but
  uploads the package as an artifact (`choppah-main-<sha>`, `choppah-main-<sha7>.fwsc`, 30 days): the bleeding edge to
  test on a device. Fetch it: `gh run download <run id> -R profikid/fm1-break-choppah -n choppah-main-<sha>`.
  Once it has passed, it also sends that package to choppah.app's beta (`choppah.app/beta`: the installer with the
  newest test build), signed in by the run's GitHub OIDC token (`id-token: write`; choppah-hub's src/beta.js checks
  it's this repository, main and ci.yml). So `/beta` is always the latest change on main that builds and passes.
- `bump.yml` — run by hand (patch / minor / major): tags the next version and runs `release.yml` on that tag.
- `release.yml` — a tag vX.Y[.Z] (pushed, or bump.yml's dispatch on it): the shared builder (`zvenson/fm1-build@v1`) builds the package, signs the build
  provenance (an attestation), and the release is published with it; the site is rebuilt from the same package.
  This is what makes the Firmware Hub show "Built from source on GitHub" — a build in another workflow does not.
  Its `extras` job adds two assets (not attested, never holding the release back): `choppah-size-X.Y.txt`
  (`tools/size_report.py` on the ELF's objdump: the image against the app slot, the families, the biggest symbols; new
  code that lands in "other" gets a family there) and `choppah-screens-X.Y.zip` (`tools/release_screens.py`: every
  scenario's screens as JPEGs, `scenario/shot.jpg`; a crashing scenario fails the job).
  The release's notes are `docs/hub/notes_vXY.md`; write them before the tag.
- `site.yml` — the site, called by `release.yml` with the version: built from the release's tag with the *attested*
  package from the release's artifact (so the site and the Hub serve the same bytes), then sent to choppah.app file by
  file and switched to at once (`/api/release-site`, signed in by the run's GitHub OIDC token: choppah-hub
  src/release.js accepts site.yml from release.yml on a tag, or by hand on main). GitHub Pages is not used any more.

## Platform facts (fm1-base a40f9e8, 26 Dec 2026)

**The newest fm1-base** (27 Dec 2026, from c8e0599 of 13 Nov: 426 commits): `ble_diag = false` (fm1.toml) leaves out the
Bluetooth link layer's debug counters, 4.5 KB of flash and 2.8 KB of RAM; without it the image is 2.4 KB over the slot and
RAM 396 B over. Image 579,460 B (2,104 B left), RAM .data+.bss 95,868 of 98,304 B, pool 342,008 of 344,064 B. The browser
emulator is built with Zig, not Emscripten (`base/tools/setup_toolchain.sh --only zig`; site.yml keeps both, for a rebuild of
2.0 and older). The panel gets M-VAVE's whole setup (`lcd_panel`, on by default), and so does `app/loader/ldr_screen.c`:
compare that file with felucca-bsp's at every update of the base.

44.1 kHz stereo, 256-frame blocks; 581,564 B app flash; 96 KB RAM + 336 KB pool; 240×240 screen; 27 keys
(16 white / 11 black, `PLAT_WHITE_KEYS` / `PLAT_BLACK_KEYS`); 14 buttons (`B_*`), 7 encoders (`EN_*`), MASTER pot.
Store objects ≤ 3840 B; data area 0x97000–0xDFFFF, XDATA0 0x93000–0x96FFF, XDATA1 0xE5000–0xFBFFF (keep bytes
0xF00–0xF07 of each XDATA sector erased).
