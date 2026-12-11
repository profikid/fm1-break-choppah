# Select + Env quick-start audit

Captured 11 December 2026 from the 240 × 240 FM-1 host simulator.

## Findings

Before the fix, opening the guide showed its transient status message, but not the instructional panel. The panel was also erased when a held key or pad view cleared the lower display. Its old text rows overlapped the progress bar and exit label. The first step was titled “SAVE FIRST” while asking the user to press PLAY. The transient “QUICK START” status label also truncated beside its message.

The 2.0 update requests a guide redraw when it opens, advances, or a held key / pad view clears its area. The panel now gives the header, step title, two instruction lines and exit chord separate rows, with progress in a top strip. Its opening copy explains that pattern edits take effect live and SAVE keeps them. When playback is already running, that warning appears before the first slice action. The shorter “GUIDE” status label fits beside the brief prompt.

## Screenshots

- Before, stopped: [before-step-01.png](before-step-01.png)
- Before, after the first pad action: [before-step-05.png](before-step-05.png)
- After, stopped entry: [after-step-01.png](after-step-01.png)
- After, already-playing entry: [after-playing-step-02.png](after-playing-step-02.png)
- After, slice FX step: [after-step-05.png](after-step-05.png)
- After, sequencer step: [after-step-08.png](after-step-08.png)
- After, completion: [after-complete.png](after-complete.png)

## Verification

- `sh tests/ux_recovery.sh` — passed, including the complete quick-start progression.
- `./build.sh --host` — passed.
- `./build.sh` — passed; image 533,536 B, `.data + .bss` 97,996 / 98,304 B.

These are host-simulator captures and checks; no physical FM-1 validation was performed.
