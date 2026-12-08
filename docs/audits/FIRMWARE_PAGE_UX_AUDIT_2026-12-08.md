# CHOPPAH firmware page UX audit

**Date:** 8 December 2026  
**Baseline:** current `main` on 8 December 2026, after the explicit LINK approval-flow implementation (PR #152)  
**Design authority:** [CHOPPAH Design System](../CHOPPAH_DESIGN_SYSTEM.md)  
**User manual:** [Firmware manual](../../app/docs/MANUAL.md)

This is a source-backed audit of the actual firmware screens and their input/render paths. It is not a hardware acceptance report. Screen descriptions are based on page renderers, knob-name/value functions, input handlers and the current manual. Visual details requiring a physical display or emulator capture remain verification items.

## Shared interaction contract

- Header: transport, break, pattern and recording state. BPM/EXT belongs only on TAP.
- ALGORITHM: global next/previous break selector, including TAP; while the SCRATCH effect pad is held it becomes the jog control.
- SELECT walks the current page's items/sections; the page button advances its documented part.
- PRESETS keeps its page-specific task and never changes the break.
- K1–K4 are contextual. The active context and knob assignments must be visible.
- More than four relevant parameters use persistent MAIN + MORE tabs.
- OFF/BYPASS/NONE/UNAVAILABLE/UNUSED are distinct. OFF and BYPASS may remain editable; genuinely unavailable controls must not accept input.
- A held-key/pad view takes priority over the underlying page.

## Page-by-page audit

### Start / splash
**Purpose:** identify CHOPPAH and load the break before entering the slicer.  
**Observed:** splash mark, version and break-loading intro precede the slicer.  
**Finding:** no confirmed interaction defect. Verify intro never delays PLAY or key input.  
**Sources:** `app/ui/screen.c` splash/intro renderers; manual §2.

### HOME — PERFORM
**Purpose:** default live performance surface; sixteen break slices remain primary.  
**Knobs:** K1 GATE, K2 DJ FILTER, K3 FX wet, K4 GENERATOR COMPLEXITY.  
**Finding:** footer values are always white. GATE reports OFF at its full/open state and DJ FILTER has a neutral/off point, but neither gets consistent OFF styling.  
**Improvements:** dim label and value when those features are off, without locking knobs; distinguish held slice from currently sounding slice. Do not displace the slice surface.  
**Sources:** `app/ui/main.c:1513-1629` (`foot_knob`, `draw_foot`); `app/ui/main.c:knob_turn/knob_value`; `app/ui/screen.c:home_chips/draw_home`.

### HOME — SPLIT
**Purpose:** perform two breaks as one A/B relationship.  
**Knobs:** K1 split mode; K2 break B; K3 bar A; K4 bar B. B/SEL context exposes option, B tempo, B pitch and B level.  
**Finding:** no confirmed handler mismatch.  
**Implemented (P2):** each half now reports OFF, WAIT, LIVE, SOLO or MUTED; a queued break change is marked NEXT BAR. Preserve latch behavior. ALGORITHM targets the active latched half (B when bar 2 is latched, otherwise A).  
**Sources:** `app/ui/global.c:split_value/split_sel_value/split_turn/split_body`; `app/ui/main.c:home_walk/draw_tabs/break_turn`.

### HOME — GENERATOR
**Purpose:** rearrange the currently loaded break without changing its sample source.  
**Knobs:** K1 COMPLEXITY, K2 ANCHOR, K3 ROLL, K4 FILL.  
**Finding:** zero ROLL/FILL may mean inactive, but footer state is not consistently communicated.  
**Improvements:** apply OFF styling only where zero truly disables the feature; keep re-enable knobs editable. Do not add a fifth control.  
**Sources:** `app/ui/main.c:knob_turn/knob_value/foot_knob`.

### HOME — LOOP
**Purpose:** edit the loop window/settings belonging to the loaded pack break.  
**Knobs:** K1 LENGTH, K2 FROM, K3 PITCH, K4 GAIN; SEL + knob restores the pack value.  
**Resolved on current main:** built-in breaks show the LOOP controls as unavailable (dimmed label and value); `loop_turn` rejects edits without mutating state. Pack breaks retain editable values and SEL + knob restores the pack value. Keep this behavior covered by a host scenario.  
**Sources:** `app/ui/global.c:loop_value/loop_turn/loop_body`; `app/ui/main.c:knob_turn/foot_knob/draw_foot`.

### FX — chain and effect slot
**Purpose:** six-slot master effects chain, with per-slot MAIN/MORE/MOD (MB COMP has six parts).  
**Navigation:** SELECT walks chain/slot/part; PRESETS chooses effect type; SEL + FX toggles populated slot; chain knobs control slot mixes.  
**Resolved in the shared footer:** bypassed/empty FX slots and explicit OFF values dim both knob labels and values through `foot_knob_state`; bypassed settings remain editable. The MOD body also displays its OFF state distinctly. Remaining refinement: verify every effect-specific MORE/OFF indicator against the same state contract, especially MB COMP subpages.  
**Sources:** `app/ui/fx.c:x_value/x_knob_turn/fx_open/draw_mbcomp/draw_xview/st_slot/draw_stack`; `app/ui/main.c:draw_tabs/foot_knob/draw_foot`.

### ARP — pad performance and PACK
**Purpose:** black-key effect/loop/shot performance plus a separate pack configuration accordion; white keys remain slices.  
**Resolved on current main:** loop/shot items expose their MAIN + MORE banks directly; PACK header crumb identifies section, selected item and parameter bank, with section-specific navigation hints. The shared footer dims explicit OFF/NONE values without locking controls that must remain editable. Remaining refinement: check every AUTO, CHOKE, CHROMA and DECAY state in the body renderer, not just the footer. Preserve chromatic shot MAIN as ATTACK/DECAY/SUSTAIN/RELEASE.  
**Sources:** `app/ui/arp.c:arp_next_part/ly_knob_name/ly_value/ly_turn/pk_parts/pk_body/pk_open/draw_pack/draw_layer`; `app/ui/main.c:foot_knob/draw_foot`; `app/ui/fx.c:draw_xview`.

### Held black-key pads
**Purpose:** contextual overlay for rolls, reverse, glitch, half/double, tape stop/scratch, gate, random, filter and dub.  
**Findings:** mapping is pad- and mode-specific; unused positions correctly return no label. OFF values such as roll DECAY are not consistently dimmed.  
**Improvements:** dim only the affected parameter; do not mute unrelated controls. Keep held/latch/release states distinct. SCRATCH overrides ALGORITHM only while that pad is held.  
**Sources:** `app/ui/pads.c:pad_knob_name/pad_knob_value/pad_knob_turn`; `app/ui/main.c:foot_knob/draw_foot/break_turn`.

### GLOBAL
**Purpose:** system accordion: CONNECT (MIDI/CHANNEL/LINK), PLAY (PITCH/VOICES), SYSTEM.  
**LINK flow:** the page discovers nearby CHOPPAHs by alternating scan/advertise; it does not auto-connect. Sender presses SEL on a discovered device; receiver gets a dedicated request screen and must press SEL to approve or HOME to decline. The connection is one-to-one, with lead/follow negotiated after approval; a computer Bluetooth connection blocks LINK. LINK has no K1–K4 actions: SEL starts/disconnects or approves, HOME declines. Physical two-device approval/disconnect remains unverified.  
**Findings:** body and footer OFF/NONE styling still need a full control-by-control pass; unused K4 on PITCH/VOICES is correctly blank. Retain RESET ALL confirmation and keep MIDI clock source explicit.  
**Sources:** `app/ui/global.c:link_poll/link_input/glo_link/link_agree/global_value/global_turn/glo_midi/glo_chan/glo_pitch/glo_voices/glo_system`; `app/ui/main.c:foot_knob_state/draw_foot`; `tests/scenarios/link.txt`.

### EDIT — SESSION / PATTERN / BAR / EVENT
**Purpose:** hierarchical editor for recorded performance events.  
**Controls:** SESSION (QUANT/NEXT/TOOLS; K3 unused), PATTERN (BARS/NEXT/QUANT/TOOLS), BAR (SHIFT; SEL+K3 tools), EVENT varies by event lane.  
**Resolved on current main:** EVENT/MOVES K1 is blank (no false MOVE label); K2 SHIFT and K4 VALUE remain. SESSION K3 is intentionally unused. The current editor exposes SEL-dependent labels for destructive actions; retain explicit normal/SEL mappings as the contract. The session-editor PRD still assigned MIDI OUT to K3 and is being corrected separately. Both `app/ui/seq.c` and `app/ui/main.c` now use an empty `SL_SHOTS` sentinel label; no TAKE lane is exposed.  
**Sources:** `app/ui/edit.c:405-425` (`ed_knob`); `app/ui/edit.c:619-764` (`ed_turn`); `app/ui/main.c:foot_knob/draw_foot`; `docs/PRD.md:R-06`.

### SEQ
**Purpose:** pattern step sequencer for break hits and kick/snare/hat role lanes.  
**Reachable lanes:** HITS 1–16, HITS 17–32, KICK, SNARE, HAT. HITS: SLICE/NUDGE/QUANT/DELETE. Drum lanes: FILL/ROTATE/CLEAR-4X4/COPY.  
**Resolved on current main:** `SL_SHOTS` remains the upper-bound sentinel and both `SEQ_LANE_NAME` and the page-announcement `SEQL` entry are blank; no TAKE label is exposed. `docs/PRD.md` R-06 explicitly states there is no TAKE lane. Keep lane indices and sentinel unchanged. HITS K4 deletes on left-turn; K1 adds on an empty step on right-turn—ensure help keeps these directional semantics explicit.  
**Sources:** `app/ui/seq.c:5-7`; `app/ui/main.c:SEQL/page_say`; `app/ui/rec.c:seq_value/seq_turn/seq_clear/draw_seq`; `docs/PRD.md:R-06`.

### MIXER (LFO page)
**Purpose:** LEVELS, ROUTE (BREAK/LOOPS/SHOTS/MASTER), GROOVE.  
**Resolved in the shared footer:** absent LOOP/SHOT sources report NONE and dim both label and value; zero SEND/WET remains a valid editable routing value and must not be styled as unavailable. ROUTE directional arrows and WET/DRY legend are implemented. Preserve route-editing semantics and SEL route-row focus.  
**Sources:** `app/ui/mixer.c:mix_value/draw_levels/draw_mixer_view`; `app/ui/main.c:knob_turn/foot_knob/draw_foot`.

### TAP
**Purpose:** dedicated tempo and metronome screen.  
**Knobs:** K1 TEMPO, K2 FINE, K3 HALF/X2, K4 CLICK. White keys and ENV tap tempo.  
**Resolved on current main:** external clock marks K1-K3 unavailable in the footer and `tap_knob` rejects their edits; K4 CLICK remains active. Keep BPM off the shared header and identify the external source.  
**Sources:** `app/ui/main.c:12-39` (`tap_knob`), `app/ui/main.c:foot_knob/draw_foot`; `app/ui/screen.c:draw_tap`.

## Prioritized implementation plan

### P0 — correctness / misleading controls
1. **Done:** EDIT EVENT/MOVES K1 is blank until a real operation exists.
2. **Done:** HOME LOOP on built-in breaks is visibly unavailable and rejects edits.
3. **Partial:** shared footer state metadata distinguishes active, OFF, bypassed, NONE and unavailable, with paired label/value styling. Continue auditing body indicators and control-specific states.

### P1 — navigation and state consistency
4. **Done:** direct ARP loop/shot views expose persistent MAIN + MORE banks.
5. **Mostly done:** EDIT shows modifier-dependent labels; verify all destructive actions remain explicit.
6. **Partial:** footer OFF/NONE styling is shared; body-level OFF states still need a full pass across FX, ARP, pads and GLOBAL.
7. **Done:** TAP external-clock state disables/dims K1-K3 while K4 CLICK remains active.
8. **Done in UI:** no TAKE label is exposed and SEQ indices are unchanged; reconcile remaining feature-PRD wording.

### P2 — refinement
9. **Done:** SPLIT A/B status (LIVE / SOLO / MUTED / OFF / WAIT) and queued NEXT BAR feedback.
10. **Done:** PACK selected-object hierarchy in the header and section-specific contextual navigation hints.
11. **Done:** directional mixer signal-flow arrows and a WET / DRY path legend.

## Acceptance criteria

- No visible knob label points to an unimplemented/no-op action.
- A genuinely unavailable control is visibly unavailable and its handler does not mutate state.
- OFF and BYPASS styling dims label and value together; re-enable/edit paths remain usable where intended.
- NONE/absent-source is distinguishable from a valid zero value.
- MAIN and MORE are simultaneously discoverable wherever both parameter banks exist.
- SEL-dependent actions are visibly different while SEL is held.
- ALGORITHM changes the active break globally except during the held SCRATCH-pad gesture; TAP tempo remains on K1-K3 and is not duplicated in the header.
- Existing split, audio, clock, pack and MIDI behavior remains unchanged by presentation-only fixes.
- Host scenarios and firmware build pass; emulator screenshots cover each page and representative conditional state. Physical hardware validation is a separate release check.

## Verification limits

This audit is source-verified against `main`. No physical FM-1 session was run. Before release, capture emulator/device screens for every page and the conditional states above, then perform existing hardware acceptance checks.