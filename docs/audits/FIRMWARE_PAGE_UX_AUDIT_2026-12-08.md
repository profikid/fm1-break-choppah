# CHOPPAH firmware page UX audit

**Date:** 8 December 2026  
**Baseline:** `main`, after PR #145 (global ALGORITHM break selection)  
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
**Improvements:** strengthen A/B identity and active/latched-half feedback; show queued next-bar changes. Preserve latch behavior. ALGORITHM targets the active latched half (B when bar 2 is latched, otherwise A).  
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
**P0 confirmed defect:** built-in breaks have no editable pack-loop state; `loop_turn` exits with `PACK BREAKS ONLY`, while the footer still presents active-looking values.  
**Improvements:** on built-in breaks dim all four controls, mark them unavailable and reject edits; on pack breaks restore active styling. Keep reset-to-pack behavior.  
**Sources:** `app/ui/global.c:loop_value/loop_turn/loop_body`; `app/ui/main.c:knob_turn/foot_knob/draw_foot`.

### FX — chain and effect slot
**Purpose:** six-slot master effects chain, with per-slot MAIN/MORE/MOD (MB COMP has six parts).  
**Navigation:** SELECT walks chain/slot/part; PRESETS chooses effect type; SEL + FX toggles populated slot; chain knobs control slot mixes.  
**Findings:** bypassed slot labels dim but values remain bright; MORE parameters can display OFF without matching dim treatment; MOD depth OFF does not dim RATE/DEPTH/TARGET.  
**Improvements:** apply one state treatment to label, value and indicator; bypassed settings remain editable; MOD K4 MIX remains separate. Distinguish empty, bypassed and active slots.  
**Sources:** `app/ui/fx.c:x_value/x_knob_turn/fx_open/draw_mbcomp/draw_xview/st_slot/draw_stack`; `app/ui/main.c:draw_tabs/foot_knob/draw_foot`.

### ARP — pad performance and PACK
**Purpose:** black-key effect/loop/shot performance plus a separate pack configuration accordion; white keys remain slices.  
**Findings:** effect pads already use MAIN/MORE/MOD. Pack editor loop/shot items already have parts. Directly selected loop/shot views do not persistently show MAIN + MORE together, so the extra bank is not discoverable until cycling. OFF values (AUTO, CHOKE, CHROMA, DECAY) lack consistent footer styling.  
**Improvements:** expose MAIN + MORE together in direct loop/shot views; reuse FX parameter/state presentation; keep empty pad positions blank; dim only affected OFF controls and keep re-enable knobs editable. Preserve chromatic shot MAIN as ATTACK/DECAY/SUSTAIN/RELEASE.  
**Sources:** `app/ui/arp.c:arp_next_part/ly_knob_name/ly_value/ly_turn/pk_parts/pk_body/pk_open/draw_pack/draw_layer`; `app/ui/main.c:foot_knob/draw_foot`; `app/ui/fx.c:draw_xview`.

### Held black-key pads
**Purpose:** contextual overlay for rolls, reverse, glitch, half/double, tape stop/scratch, gate, random, filter and dub.  
**Findings:** mapping is pad- and mode-specific; unused positions correctly return no label. OFF values such as roll DECAY are not consistently dimmed.  
**Improvements:** dim only the affected parameter; do not mute unrelated controls. Keep held/latch/release states distinct. SCRATCH overrides ALGORITHM only while that pad is held.  
**Sources:** `app/ui/pads.c:pad_knob_name/pad_knob_value/pad_knob_turn`; `app/ui/main.c:foot_knob/draw_foot/break_turn`.

### GLOBAL
**Purpose:** system accordion: CONNECT (MIDI/CHANNEL/LINK), PLAY (PITCH/VOICES), SYSTEM.  
**Findings:** body dims several disabled states, but footer values remain white. Unused K4 on PITCH/VOICES is correctly blank.  
**Improvements:** unify body/footer OFF styling without dimming unrelated controls; clarify link peer/role and MIDI clock source; retain RESET ALL confirmation.  
**Sources:** `app/ui/global.c:global_value/global_turn/glo_midi/glo_chan/glo_link/glo_pitch/glo_voices/glo_system`; `app/ui/main.c:foot_knob/draw_foot`.

### EDIT — SESSION / PATTERN / BAR / EVENT
**Purpose:** hierarchical editor for recorded performance events.  
**Controls:** SESSION (QUANT/NEXT/TOOLS; K3 unused), PATTERN (BARS/NEXT/QUANT/TOOLS), BAR (SHIFT; SEL+K3 tools), EVENT varies by event lane.  
**P0 confirmed defect:** EVENT/MOVES displays K1 `MOVE`, but `ed_turn` has no K1 action for that lane. This violates the no-dead-controls rule.  
**Fix selected:** remove the misleading K1 label until a concrete move operation is specified; keep K2 SHIFT and K4 VALUE. Do not invent a new event-edit gesture in this cleanup.  
**Other findings:** SESSION K3 is intentionally blank; PRD R-06 incorrectly describes TAKE as a SEQ lane. EVENT PAD/LAYER K4 and BAR K3 are modifier-dependent, but labels do not consistently reveal the SEL requirement.  
**Improvements:** show normal/SEL mappings explicitly; keep destructive delete/copy operations discoverable and unambiguous.  
**Sources:** `app/ui/edit.c:405-425` (`ed_knob`); `app/ui/edit.c:619-764` (`ed_turn`); `app/ui/main.c:foot_knob/draw_foot`; `docs/PRD.md:R-06`.

### SEQ
**Purpose:** pattern step sequencer for break hits and kick/snare/hat role lanes.  
**Reachable lanes:** HITS 1–16, HITS 17–32, KICK, SNARE, HAT. HITS: SLICE/NUDGE/QUANT/DELETE. Drum lanes: FILL/ROTATE/CLEAR-4X4/COPY.  
**Findings:** `SL_SHOTS` is used as the upper-bound sentinel, but `SEQ_LANE_NAME` contains an unreachable TAKE label. PRD R-06 also describes TAKE as a current lane. HITS K4 deletes only when turned left; K1 adds on an empty step only when turned right.  
**Improvements:** remove stale TAKE label/claim without changing lane indices or the sentinel; clarify directional actions in help/feedback.  
**Sources:** `app/ui/seq.c:5-7`; `app/ui/main.c:SEQL/page_say`; `app/ui/rec.c:seq_value/seq_turn/seq_clear/draw_seq`; `docs/PRD.md:R-06`.

### MIXER (LFO page)
**Purpose:** LEVELS, ROUTE (BREAK/LOOPS/SHOTS/MASTER), GROOVE.  
**Findings:** LEVELS body dims absent loops/shots and shows NONE, but footer values remain bright. Source routing may still be configurable for a future pack, so zero send/wet is not automatically unavailable.  
**Improvements:** mirror unavailable source state in footer only where source is absent; preserve route-editing semantics; make SEL route-edit context obvious and signal path legible.  
**Sources:** `app/ui/mixer.c:mix_value/draw_levels/draw_mixer_view`; `app/ui/main.c:knob_turn/foot_knob/draw_foot`.

### TAP
**Purpose:** dedicated tempo and metronome screen.  
**Knobs:** K1 TEMPO, K2 FINE, K3 HALF/X2, K4 CLICK. White keys and ENV tap tempo.  
**Findings:** external clock blocks K1-K3 in `tap_knob`, but footer does not dim those controls. K4 remains usable.  
**Improvements:** dim and disable only K1-K3 under external clock; leave K4 active; clearly identify external source. BPM stays off shared header.  
**Sources:** `app/ui/main.c:12-39` (`tap_knob`), `app/ui/main.c:foot_knob/draw_foot`; `app/ui/screen.c:draw_tap`.

## Prioritized implementation plan

### P0 — correctness / misleading controls
1. EDIT EVENT/MOVES K1: remove the false MOVE label until a concrete operation is specified.
2. HOME LOOP on built-in break: visibly unavailable and non-interactive.
3. Establish shared per-control state metadata for active, OFF, bypassed, zero, unavailable and unused; render label/value/indicator consistently.

### P1 — navigation and state consistency
4. Direct ARP loop/shot views: persistent MAIN + MORE tabs.
5. EDIT: dynamic normal/SEL labels for modifier-dependent actions.
6. FX, ARP, pads, GLOBAL, MIXER: consistent OFF/NONE styling.
7. TAP: external-clock state on K1-K3.
8. Remove stale TAKE UI/documentation residue without changing SEQ indices.

### P2 — refinement
9. Improve SPLIT A/B/queued-break feedback.
10. Improve selected-object hierarchy and contextual help.
11. Refine mixer signal-flow presentation.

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