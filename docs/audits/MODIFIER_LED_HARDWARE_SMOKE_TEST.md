# Modifier LED feedback — FM-1 hardware smoke test

Run this on a physical FM-1 after installing the PR build. Host screenshots validate the LCD only; this checklist verifies the panel LEDs and their timing.

## SEL map

1. Visit HOME, FX, SEQ, ARP, EDIT and GLOBAL.
2. Hold SEL. Confirm SEL and the applicable button targets are foreground-lit.
3. On FX and SEQ, confirm LFO is lit for A/B compare. On other pages, LFO must not be lit as a shifted target.
4. On EDIT, confirm EDIT is lit for zoom-out.
5. In PLAY mode, confirm REC is not lit as an available clear action on HOME / FX / GLOBAL, but remains available on SEQ.
6. Release SEL. Confirm the normal page / transport / key / pad indications return on the next LED pass.

## Live modifiers

1. On ARP, hold SEL. Confirm available FX-pad and loop black keys glow in the mid layer; shot keys do not. Confirm the help row describes the shown key's latch / restart action.
2. On a non-ARP page, hold ARP. Confirm ARP is lit and the black-key mapping continues to show the active loop / shot / effect targets. Release and confirm ARP returns to its normal page state.
3. Hold a white slice key, then hold FX. Confirm FX is lit while the key's loop / slice-FX layer is active. Release FX and confirm its modifier indication clears without changing the slice light.
4. On HOME / SPLIT, hold HOME. Confirm PLAY is lit as the HOME + PLAY target. Press PLAY; confirm the transport returns to bar one and PLAY retains its normal green transport colour when running. Release HOME and confirm the normal page / transport LEDs return.
5. Hold ENV. Confirm ENV remains lit during the temporary BPM view. SELECT and ALGORITHM are encoders; no encoder LED should be expected or fabricated.

## Regression checks

- No rapid flashing or flicker is introduced.
- No snare dim markers, slice/step indicators, ARP key map, or pad state are hidden.
- All modifier target indications clear immediately on release.
- No audible gap, transport change, or parameter change occurs from merely holding a modifier.
