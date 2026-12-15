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

- 2.0x to 32.0x, kept in the settings (`stretch_ratio`, appended), 0.1x a detent. Saves without it take their old 2x to 8x from `dbl_rate`.
- The firmware only sends the ratio (`settings_apply`); the engine plays it while the pad is held in STRETCH and at no other time. Nothing in the firmware switches the stretch on or off: that was done in five places, and they didn't agree (the pad played DOUBLE's rate, any knob turned it off).
- `tests/stretch.sh`: the ratio heard is the one on the screen, and slices played leave no hole.
- Still to do on an FM-1: listen, and read the load (check.html).

## Integration and acceptance

- Consume the ratio contract from the CHOPPAH SDK; do not duplicate stretch DSP in the firmware UI.
- Keep all firmware playback calls on the current context-based SDK APIs.
- Keep animation state transient and local to the pad UI.
- Test HALF, DOUBLE and STRETCH mode switching, saved settings, low/high ratio rendering, and display refresh cost.
- Capture the updated pad screen for the PR once the implementation is present; do not present a documentation-only screenshot as an implementation result.
