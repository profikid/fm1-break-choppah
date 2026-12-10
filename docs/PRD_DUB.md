# CHOPPAH DUB — Effect Engine & UI Redesign

**Product requirements document** · v1.0 · 10 Dec 2026  
**Status:** Proposed implementation specification  
**Target:** CHOPPAH firmware for M-VAVE FM-1  
**Related work:** PR #177 — DUB pad redesign  
**Design reference:** FabFilter Timeless 3, interpreted as a compact, hardware-aware performance delay, not a feature-for-feature port.

## 1. Summary

Redesign DUB from a basic delay throw into a characterful, playable stereo dub-delay instrument: a mini Timeless-inspired effect with strong factory sounds, musical feedback, tone shaping, motion and a clear animated representation of the repeats.

The DSP implementation is shared. **Runtime instances are not shared.** Every DELAY/DUB FX-chain slot owns an independent instance, and the DUB performance pad owns another independent instance. Their buffers, parameters, filter history, modulation phase, feedback state and visual state must never alias or borrow from one another.

The DUB pad is a standalone effect instance. It must not become a controller for a DELAY slot when one exists in the chain.

## 2. Problem

The current DUB experience is too basic and weak by default. Its visual treatment does not communicate a delay machine convincingly. The implementation has one global delay line and a first-DELAY-slot ownership rule. The DUB pad can delegate its controls to that slot. This prevents independent effects and makes the pad's behaviour depend on chain composition.

A visual redesign over the existing singleton engine is not sufficient.

## 3. Goals

1. Make DUB immediately sound like a deliberate dub instrument: audible, saturated, rhythmic repeats with useful feedback and tone.
2. Provide a compact but expressive control surface inspired by Timeless 3.
3. Allow multiple DUB FX slots, each with independent settings and audio history.
4. Keep the DUB pad independent from every FX-chain slot.
5. Reuse one DSP implementation and common parameter semantics across all DUB instances.
6. Keep audio processing deterministic, allocation-free in the render path and stable on FM-1 hardware.
7. Make each UI view show the state of the instance it actually controls.

## 4. Non-goals

- Recreating Timeless 3 feature-for-feature.
- A desktop-style modulation matrix or unrestricted routing graph.
- Unbounded feedback or uncontrolled runaway as a normal operating mode.
- Runtime heap allocation or buffer creation in the audio callback.
- Sacrificing audio stability to preserve the current maximum delay time for every possible instance.
- Adding pitch shifting, granular processing or expensive diffusion unless measurements prove they fit. These are optional extensions, not blockers.

## 5. Mandatory instance architecture

### 5.1 Shared implementation, independent instances

There is one reusable DUB DSP engine implementation and a distinct runtime instance for each configured effect occurrence.

Required ownership:
- Each FX slot configured as DUB owns its own instance.
- The DUB performance pad owns a dedicated instance.
- Every instance owns its own ring-buffer region, length and write position; parameter snapshot and smoothing state; left/right feedback and filter state; delay-time interpolation state; modulation phase; freeze state; and visualisation snapshot.

No instance may read or write another instance's buffer or DSP history. Updating one instance's parameters must not alter another. Bypass must not clear or transfer state to another instance.

### 5.2 Shared definitions

Use a common DUB parameter structure and common DSP entry points for the pad and FX slots. UI code may present different layouts, but must map to the same parameter meanings and ranges.

The pad and each slot retain separate parameter storage. Remove the DUB pad's delegation to delay-slot value and knob handlers. Pad controls must never call FX-slot parameter handlers.

### 5.3 Routing

- FX-slot instances process only the signal routed through their own position in the chain.
- The DUB pad processes its own dedicated send/return path and instance state.
- A pad press/hold may trigger or gate its own send, but it must not change any FX-slot parameter or state.
- Preserve existing source routing and send semantics unless a separate routing change is approved.
- Remove any first-slot-only delay ownership guard.

## 6. DSP requirements

### 6.1 CORE page — essential

| Control | Behaviour |
| --- | --- |
| TIME | Tempo-synchronised musical divisions; free time if supported by the control model |
| FEEDBACK | Repeat regeneration, with a useful range and safe upper bound |
| TONE | Damping / filtering in the feedback loop; repeats darken naturally |
| MIX | Dry/wet balance with a strong, useful wet range |

Requirements:
- Stereo delay with cross-feedback / ping-pong behaviour.
- Smooth delay-time changes and interpolation to avoid clicks.
- Parameter smoothing for feedback, tone and mix.
- Feedback-loop filtering.
- Feedback protection: bound unstable gain; freeze is a separately defined mode, not accidental runaway.
- No abrupt buffer clearing on normal knob movement or tempo changes.

### 6.2 COLOR page — hardware-gated

| Control | Behaviour |
| --- | --- |
| DRIVE | Saturation in the feedback path, adding character to repeats |
| DIFFUSE | Lightweight repeat smearing / diffusion if CPU and memory allow |
| PITCH | Optional pitch treatment of repeats only if a low-cost stable implementation is demonstrated |
| WIDTH | Stereo width / cross-feedback character |

CORE plus DRIVE and WIDTH are preferred for the first implementation. DIFFUSE and PITCH may be deferred if the measured device budget does not support them. Do not expose inert or cosmetic controls.

### 6.3 MOTION page — target features

| Control | Behaviour |
| --- | --- |
| MOD RATE | Rate of delay-time modulation |
| MOD DEPTH | Subtle-to-obvious modulation depth |
| FEEDBACK PAN | Movement / placement of repeats across the stereo field |
| FREEZE | Holds a controlled recirculating buffer state; release returns smoothly to normal feedback |

Modulation must be bounded and smoothed. Freeze must not create a discontinuity or permanently lock the instance after release.

### 6.4 Factory defaults

The default DUB sound must be clearly audible without requiring the user to push every control:
- Noticeable wet level.
- Clearly audible ping-pong / stereo movement.
- Strong but controlled feedback.
- Audible tone shaping.
- Saturation / character where implemented.

Defaults must remain stable at supported tempos and must not self-oscillate uncontrollably. Validate with representative breaks and full-chain levels, not only a test impulse.

### 6.5 Resource-aware quality

The current project baseline documents 336 KB of pool memory and a 30,720-sample delay allocation (about 61 KB for interleaved int16 storage). Multiple full-size buffers cannot be assumed to fit alongside sample and other FX allocations.

Before choosing instance count and delay duration:
1. Inspect linker / pool boundaries and all pool-memory consumers.
2. Measure free pool capacity in the target build.
3. Calculate memory cost for the maximum supported number of simultaneous DUB instances.
4. Allocate all delay memory statically at startup; never allocate in the audio callback.
5. Choose a documented per-instance maximum delay length and maximum supported instance count with headroom.
6. If needed, partition a fixed DUB memory budget into independent per-instance buffers with a shorter maximum delay. Never alias or time-share one live buffer between instances.
7. Expose a safe unavailable/resource-limit state if a configuration cannot be provisioned; never silently route it through another instance.

The first release prioritises independent instances and audio stability over preserving the existing 0.70 s per-side delay length for every instance. Document actual measured limits after implementation.

## 7. UI and interaction

### 7.1 Shared visual identity

Create one recognisable DUB visual language for both contexts:
- Animated delay machine / echo path.
- Two stereo streams or paths with repeat markers.
- Repeats decay or grow according to feedback.
- Tone is reflected in the appearance of later repeats.
- Modulation is visible as movement in the delay path.
- Freeze has a clearly distinct held state.
- CHOPPAH amber remains dominant; secondary colours communicate stereo separation and state without competing with the brand.

The animation must represent the active instance's parameters and state, not be a generic loop identical for every instance.

### 7.2 FX-chain slot

- Compact view shows DUB identity and a live, legible echo visual.
- Expanded view exposes CORE / COLOR / MOTION using existing FX navigation conventions.
- Each slot renders its own values and animation.
- Display name is DUB where consistent with product identity.
- Active, bypassed, frozen and unavailable states remain distinguishable.

### 7.3 DUB pad

- The pad has its own full performance visual and parameter values.
- Holding the pad opens its own full-screen view under existing held-pad rules.
- Knobs always edit the pad instance, regardless of how many DUB FX slots exist.
- Pad animation and meters read only the pad instance's state.

### 7.4 Interaction quality

Knob changes are immediate and predictable. Navigation follows existing FX accordion conventions. No unrelated waveform/content overlaps the expanded DUB view. Avoid flicker and animations that obscure values. Freeze and high-feedback states are obvious and recoverable.

## 8. Persistence and migration

- Each FX slot persists its own DUB parameters through the existing FX-chain settings mechanism.
- The DUB pad persists its own parameter set independently.
- Loading a preset / pack restores the correct values for each slot and for the pad.
- Old saves and packs remain readable.
- Existing pad fields (division, feedback, tone and mix) must be migrated deliberately. Preserve their meaning where possible; initialise new controls to safe defaults.
- Do not reinterpret one slot's old values as the pad's values or vice versa.
- If settings structures change, update schema/version documentation and pack serialization together. Keep reserved bytes reserved unless the format migration is explicit and tested.

## 9. Performance and reliability

- No heap allocation, locks, blocking calls or unbounded loops in the audio render path.
- All instance state is preallocated and reset deterministically.
- Parameter updates cross into DSP through the existing safe control mechanism.
- DSP cost scales predictably with active instances.
- Bypass, slot reorder, preset load, transport stop and tempo changes must not cause clicks, stale pointers or cross-instance state leakage.
- Optional processing may be reduced under overload before audio stability is compromised.
- A one-hour soak at the maximum supported instance configuration must complete without audio underruns.

## 10. Acceptance criteria

### Architecture / isolation
- [ ] Two DUB FX slots can be enabled simultaneously.
- [ ] Each slot can use different time, feedback, tone and mix and both are audible independently.
- [ ] Changing or bypassing slot A does not alter slot B's buffer, parameters or tail.
- [ ] The DUB pad remains independent with zero, one or multiple DUB FX slots in the chain.
- [ ] Turning a DUB pad knob never changes an FX slot value.
- [ ] Reordering FX slots preserves each slot's settings and independent state.
- [ ] No first-slot-only ownership guard remains.

### Sound
- [ ] Factory defaults produce a clearly audible, musical stereo dub delay on representative breaks.
- [ ] Feedback repeats are controlled at all supported tempos.
- [ ] Tone shapes / darkens repeats as expected.
- [ ] TIME and tempo changes do not produce objectionable clicks.
- [ ] DRIVE, WIDTH, modulation and FREEZE behave as labelled when implemented.
- [ ] Freeze can be entered and released without runaway or a stuck state.

### UI
- [ ] Pad and FX slot use a recognisable shared DUB visual identity.
- [ ] Each visual reflects its own instance values and state.
- [ ] Compact and expanded views remain legible on the 240 × 240 display.
- [ ] Active, bypassed, frozen and unavailable states are distinguishable.

### Compatibility / performance
- [ ] Existing 1.6-era saves and packs load without corruption.
- [ ] New pad and slot values save, reload and remain independent.
- [ ] Static memory budget and supported instance limits are documented.
- [ ] Engine tests cover isolation, parameter smoothing, bounds, freeze and buffer wrap.
- [ ] Target build passes essential firmware build and size checks.
- [ ] Maximum-supported-instance soak test has no audio underruns.

## 11. Implementation sequence

1. **Inventory and budget:** map delay call sites, render paths, slot state, pad state and pool consumers; measure available memory.
2. **Instance architecture:** introduce common parameter/state types and independent preallocated buffers; remove singleton ownership and first-slot restriction.
3. **Routing isolation:** wire every FX slot and the DUB pad to its own instance; remove pad-to-slot delegation.
4. **CORE DSP:** implement stereo cross-feedback, interpolation, tone, smoothing, safe feedback and strong defaults.
5. **COLOR / MOTION:** add only features that fit measured CPU/RAM; defer unsupported controls rather than shipping stubs.
6. **UI:** build the shared instance-aware echo visual and separate compact slot / full pad presentations.
7. **Persistence:** migrate legacy pad and slot values and verify pack round-trips.
8. **Verification:** run focused host engine tests, target build/size checks and device listening / soak tests.

## 12. Out of scope

- Reworking unrelated FX algorithms or the whole FX-chain architecture.
- Changing the global source routing model.
- Adding a new synthesizer or sample voice.
- Replacing the existing clock architecture.
- Requiring screenshots or elaborate CI workflows unrelated to correctness.

---

**Definition of done:** DUB feels like a deliberate, expressive dub-delay instrument; every occurrence is truly independent; pad and FX slot share code and visual language without sharing live state; the implementation fits the measured FM-1 resource budget and preserves existing user data.
