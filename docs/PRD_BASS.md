# EDIT — six-engine bass instrument

**Status:** firmware integration in review · PR #270  
**SDK:** `profikid/choppah-sdk`, optional `choppah::synth` component  
**Scope:** one monophonic bass voice, played directly from EDIT

## Engines

| Engine | Character | Main controls |
| --- | --- | --- |
| SUB | Fundamental-first sub bass | Tone, decay, sub blend |
| 808 | Tuned 808-style bass/kick note | Pitch drop, decay, drive |
| REESE | Detuned dual-saw bass | Cutoff, detune, drive |
| ACID | Resonant saw bass | Cutoff, resonance, envelope depth |
| FM | Two-operator phase modulation | Ratio, FM index, decay |
| FOLD | Folded triangle bass | Fold, fold modulation, drive |

Each engine also has a contextual MORE bank for sustain, release and its remaining engine-specific controls. Controls are normalized in the SDK; the firmware owns their presentation and mapping.

## EDIT interaction

- EDIT opens the bass editor. Press EDIT again to return to PERFORM.
- K1 selects the engine.
- K2-K4 edit the selected engine's MAIN controls.
- Turn ALGORITHM to switch between MAIN and MORE control banks.
- The sixteen white keys audition diatonic notes C2 through D4. Releasing the last held key sends note-off.
- The session editor remains on SEQ. Opening EDIT does not change the selected pattern or edit position.
- The bass voice is monophonic; pressing another key retriggers the voice. Releasing a held key returns to the most recently pressed key that is still held.
- Switching engines loads that engine's defaults; per-engine parameter recall is not included in this first integration.
- Bass engine and parameter settings are not saved and reset on reboot.

## Audio and real-time boundary

The SDK is portable C99 and exposes one caller-owned context per mono voice. It has no UI, MIDI transport, storage or hardware dependencies. The firmware owns the context and applies UI changes and note events on the audio thread through a bounded single-producer/single-consumer command queue; SDK control and render calls therefore remain serialized.

The bass voice is mixed independently into the stereo master output after the break FX chain. It does not consume a sample lane, alter the SEQ event model, or change the break playback/FX context API.

## Scope exclusions

- No bass sequencer, note lane, arpeggiator or MIDI note-instrument mode in this change.
- No synthesized kick, snare, hi-hat, percussion or lead engines.
- No polyphony or sample/wavetable assets.
- No copied or ported DSP source; the six SDK engines are original CHOPPAH implementation code.

## Validation and release gates

Host CI must compile the SDK source in the firmware build, run the existing regression suite, and exercise the EDIT page scenario. The SDK component tests cover engine selection, note rendering, independent contexts and finite output.

The following are not claimed by host CI and remain device acceptance work:

- Actual FM-1 CPU cost with the break engine and full FX chain active.
- RAM and firmware image budget after linking the synth.
- Audible output level, aliasing, note response and control zippering on hardware.
- Long-soak stability and interaction with maximum representative break/FX load.

Record the exact firmware SHA, build budget, device/flash variant and audio/CPU measurements in `docs/HARDWARE_CHECK.md` before making a physical-device performance claim.
