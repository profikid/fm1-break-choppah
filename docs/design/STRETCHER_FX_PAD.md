# Stretcher FX Pad

## Goal

Improve STRETCH inside HALF SPEED's existing mode selector. This is a refinement of the existing effect pad, not a new pad, global setting or settings page.

## Interaction

- Keep HALF / DOUBLE / STRETCH on the existing MODE control.
- In STRETCH mode, the RATE control selects a continuous 2.0x–32.0x ratio with tenths displayed.
- Retain the existing HALF and DOUBLE behavior and their current knob assignments.
- Preserve the saved meaning of existing STRETCH settings.

## Visual treatment

- Replace the coarse/repetitive static stretch indicator with a smooth, legible animation.
- Show the source waveform, active read/grain windows and a moving playhead.
- Visually communicate compression/overlap as the ratio increases; interpolate between ratio changes rather than jumping.
- Keep the animation deterministic, bounded and cheap for the FM-1 display refresh budget.
- Avoid flicker and avoid adding a new persistent/global setting.

## Implementation status

- Implemented in this branch: 2.0x–32.0x ratio persisted as an append-only firmware setting, 0.1x encoder increments, tenths display, and live/recorded pad activation.
- Existing saves without the appended field migrate from their former 2x–8x `dbl_rate` value, preserving the old audible selection.
- Implemented in this branch: moving waveform with alternating grain-window shading and playhead markers.
- Still required: firmware build/automated checks, real app screenshot, and physical FM-1 audio validation.

## Implementation status

- Implemented in this branch: 2.0x–32.0x ratio persisted as an append-only firmware setting, 0.1x encoder increments, tenths display, and live/recorded pad activation.
- Existing saves without the appended field migrate from their former 2x–8x `dbl_rate` value, preserving the old audible selection.
- Implemented in this branch: moving waveform with alternating grain-window shading and playhead markers.
- Still required: firmware build/automated checks, real app screenshot, and physical FM-1 audio validation.

## Integration and acceptance

- Consume the ratio contract from the CHOPPAH SDK; do not duplicate stretch DSP in the firmware UI.
- Keep all firmware playback calls on the current context-based SDK APIs.
- Keep animation state transient and local to the pad UI.
- Test HALF, DOUBLE and STRETCH mode switching, saved settings, low/high ratio rendering, and display refresh cost.
- Capture the updated pad screen for the PR once the implementation is present; do not present a documentation-only screenshot as an implementation result.
