# What's New Since the 28 November 2026 Release

> **Historical release note — not a description of current CHOPPAH.** This snapshot records changes in its stated comparison window only. MATHCORE and the 2.0 fill-assisted break-switching feature were removed from the product on 6 December 2026; do not use this document as a current feature list or promotion brief. See [PRD.md](PRD.md) and [CHOPPAH_DESIGN_SYSTEM.md](CHOPPAH_DESIGN_SYSTEM.md) for current scope.

Comparison window: changes merged to `main` from 2026-11-29 through 2026-12-02. This is a user-facing summary of implemented firmware changes, not a list of roadmap items.

## New performance and rhythm features
- **Fill-assisted break switching:** choose a fill to bridge a change between breaks; two built-in audio fills are included, and pack-provided fills can join the fill catalogue.
- **Recorder / take-based patterns:** REC + PLAY records a performance across patterns, including slice and pad hits, layer shots, loop taps, half latch, jog, MATHCORE scene jumps and sound-setting changes. Replaying a pattern replays the recorded take.
- **RANDOM pad modes:** SHUFFLE chooses slices; DRIFT moves a bounded number of slices from the current loop position; TWIST adds repeat/reverse/double-hit variations.
- **GLITCH pad and performance updates:** GLITCH added; DOUBLE replaces FREEZE; TAPE STOP gains TAPE and SCRATCH modes; DUB range and pad visuals updated.

## Effects and sound design
- **Six-slot FX chain:** the effects chain expands from four to six slots.
- **BAND GATE:** a frequency-keyed gate/expander with band selection, threshold, range, mix, attack/release and trigger modes.
- **FX page redesign:** accordion-style chain view; clearer slot controls and routing/mixer presentation.
- **Per-source routing and levels:** BREAK, FILLS, LOOPS and SHOTS each have their own bus and can enter the six-slot chain at a chosen preset slot, with level, wet/around, send and DJ-filter controls; MASTER controls remain available.
- **MB COMP visual refresh:** three-band colours use the CHOPPAH palette and gain-reduction heat display.

## Packs, backup and recovery
- **Packs can carry sound and patterns:** FX chain (including all six slots), MB COMP bands, MORE/MOD settings, wet/DJ settings, effect-pad settings, slice setup and the 16-pattern recorder image can travel with a pack.
- **USB snapshot backup and restore:** back up and restore Hub snapshots over USB.

## Interface and visual polish
- **Depth-rich waveforms throughout firmware:** theme-aware waveform rendering, clearer slice blocks and stronger playhead/playing-slice emphasis.
- **Effect visual consistency:** effect-band colours now follow the selected theme.
- **Firmware build and test hardening:** expanded engine/scenario/pack checks and CI coverage for firmware and emulator validation.

## Important boundaries
- The MATHCORE phase-2 transitions roadmap is documentation/planning, not a claim that every planned transition feature shipped in this window.
- This document is a historical record of the comparison window, not current behaviour. MATHCORE and fill-assisted break switching were subsequently removed on 6 December 2026; current docs and promotion must not present them as available features.
- Before recording, verify the current main branch and current release/tag; this date-based baseline should be adjusted if the previous public release was later than 28 November.

## Primary implementation references
- Fill-assisted switching and built-in fills: firmware commits around `369f00c`, `9128bc0`.
- Waveform renderer: `2c11fd5`.
- FX chain / BAND GATE: `c6557b7`, `c287799`.
- USB snapshots: `f604e99`.
- Recorder: `9ba1c38`.
- Pack sound/pattern chunks: `7e5e2eb`.
- RANDOM modes: `aa8b6ed`.
- Source routing: `8b1a305`.

The production prompt must inspect the full commits and current source before making detailed claims.
