# CHOPPAH firmware — release TODOs

**Current product/UI authority:** [CHOPPAH Design System](CHOPPAH_DESIGN_SYSTEM.md). This document tracks implementation evidence or release acceptance; it does not define alternate product behaviour.

**Last audit date:** 30 November 2026  
**Repository:** `profikid/fm1-break-choppah`  
**Audited firmware main:** `48aad82c4da172c82a4441ce8dce46ad0c19ad1e`  
**Audited Choppah Hub main:** `aace3c15df0f4c2e5a88fa47e17c9a38dd1d5fc7`  
**Source of truth:** [`docs/STATUS.md`](STATUS.md), with requirement detail in the linked PRDs.

> **Historical checklist:** this audit predates the 6–8 December product and UI changes. Do not treat its unchecked items or old build figures as the current release gate without reconciling them against `STATUS.md`, the current PRDs and the current source.

This document separates work that can be completed in source/CI from work that requires a physical FM-1. A HOST test is not a hardware pass. Do not mark any hardware gate complete without the device record described in [`HARDWARE_CHECK.md`](HARDWARE_CHECK.md).

## Release gate — P0

These are required before claiming the firmware is validated for the Hub launch.

### 1. Physical sample-engine and audio-load acceptance

- [ ] Run the hardware check on each declared supported FM-1 / flash variant.
- [ ] Stress the break playback, slice triggering, generator, sequencer, performance pads, six-slot master FX, maximum supported loop and one-shot voices, and pending-event boundaries.
- [ ] Record current and peak render load at the check page's 4 Hz sampling rate.
- [ ] Pass: every measured step below 85% of the 5.8 ms render budget and zero xruns.
- [ ] Run the 60-minute sample-performance soak at the maximum supported voice and FX workload; pass: below 85%, zero xruns, device remains responsive.
- [ ] Record maximum stable voice/event configuration and deterministic voice-stealing behaviour.
- [ ] Attach raw JSON, firmware SHA, board/unit identity, flash variant and notes to [issue #9](https://github.com/profikid/fm1-break-choppah/issues/9).

Owner/action: physical FM-1 operator. The repository already contains the check UI and procedure; remote CI cannot perform this test.

### 2. Physical Layer flash-write safety

- [ ] SAVE while an L1 loop and one-shot are sounding; verify no click/pop and correct loop restoration.
- [ ] Install a pack while a flash-backed loop is resident; verify no click, stuck voice or corruption.
- [ ] Exercise the 30 ms render-quiet timeout; prove no erase/write occurs when audio does not acknowledge quiet.
- [ ] Run ten SAVEs, two pack installs and a power cycle; verify all breaks, loops, shots and settings.
- [ ] Record xruns, audible results and the exact firmware SHA.
- [ ] Attach the record to [issue #10](https://github.com/profikid/fm1-break-choppah/issues/10).

The render-synchronised fade / timeout code is implemented and host-tested. This gate is specifically the remaining physical acceptance.

### 3. Install, recovery and MIDI clock acceptance

- [ ] Install CHOPPAH over stock firmware, restore stock, then reinstall CHOPPAH.
- [ ] Repeat for every declared supported flash variant.
- [ ] Verify 10 minutes of external MIDI clock: no drift, start/stop works and polymetric lanes remain in phase.
- [ ] Verify the physical ARP key map, split modes, ghost/accent articulation and screen-reader labels.
- [ ] Attach firmware SHA, board/flash identifiers, recordings and installer logs to [issue #7](https://github.com/profikid/fm1-break-choppah/issues/7).

## Remaining firmware implementation — P1

These are real PRD gaps, but they are not all P0 blockers for an invite-only Hub launch. Scope them deliberately; do not silently advertise them as implemented.

| Requirement | Gap | Acceptance / evidence |
|---|---|---|
| LY-003 | SEL + loop key restart/drop gesture | Host scenario: restart at next bar, then physical confirmation |
| LY-004 | Loop groups A–D | Host scenario proves same-group mutual exclusion at quantise boundary |
| LY-021 | PRESETS assigns a pack loop/shot to a mapped pad | Host scenario and save/reboot |
| LY-022 | SEL + knob restores pack default | Host scenario across all editable loop/shot settings |
| LY-035 | Effect-pad TARGET routing (MIX / LAYER / BREAK) | DSP isolation tests for each target |
| LY-039 | Pad settings in GETSET / PUTSET round-trip | Byte-stable pack-v2 fixture; edit on device, pull to builder, push back |
| LY-063 | Loop/shot edits persist per pack ID | Switch packs, edit, reboot, return; no cross-pack leakage |
| PT-004 | Theme preview in browser emulator | Builder preview matches firmware palette/layout for all supported themes |
| G9 | Scene transformations over groove-event data | Deterministic fixtures; original events remain recoverable after transforms |

## Additional Layer roadmap — P1 / P2

| Requirement | Priority | Gap |
|---|---:|---|
| LY-040 | P1 | REC captures shot hits and loop taps and replays them |
| LY-041 | P1 | SEQ shot lane with per-step shot selection |
| LY-042 | P2 | Pattern-start loop launches |

| LY-015 | P2 | Touch velocity controls level where supported by hardware |

## Explicitly deferred or owned by Choppah Hub

- Full Hub provenance round-trip for event source boundaries and absolute timestamps: Hub-side work.
- Distinct Hybrid export profile and its loss report: Hub-side work.
- Learned audio embeddings / hierarchical similarity explorer: Hub roadmap, not a firmware launch dependency.
- Groove event choke groups are deferred; one-shot choke groups already exist (LY-012).
- Odd/additive meters remain deferred.
- No synthesizer sequencer or synthesized instrument voices: explicitly out of scope.

## Already implemented — do not duplicate

- GRUV / EVNT validation and shared golden CHPK fixture runner: `tests/groove_fixtures.sh`.
- Groove event velocity, slice, gate, signed microtiming, pitch and timbre playback.
- Ghost/accent rendering and GHOST / GRACE articulation.
- Bounded four-lane groove playback with two voices per lane and pending-event limits.
- Layer core loops / one-shots, key map, pack tab, pack themes and pack-specific pads.
- Render-synchronised fade and flash-write abort timeout, with host coverage in `tests/layer.sh`.
- Screen-reader labels and host acceptance scenarios.

These are HOST/SRC states until a specific requirement has a recorded physical pass.

**Current product and interaction authority:** [`CHOPPAH_DESIGN_SYSTEM.md`](CHOPPAH_DESIGN_SYSTEM.md). This TODO list is a dated release checklist, not a second product specification. Revalidate each item against current `PRD.md` and `STATUS.md` before carrying it into a release.

## Release completion rule

A firmware release candidate is ready only when:
1. Every launch-scope P0 maps to passing CI or a recorded physical pass.
2. Every remaining P1/P2 is explicitly deferred or excluded from launch claims.
3. The exact release SHA's build budget is recorded (image, .data+.bss, .ram_text and sample pool).
4. The physical acceptance JSON and any audio/video evidence are attached to the relevant issue.
5. `docs/STATUS.md` is updated from evidence, not expectation.
