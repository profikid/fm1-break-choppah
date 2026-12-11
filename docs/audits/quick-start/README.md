# Select + Env quick-start audit

Captured 11 December 2026 from the 240 × 240 FM-1 host simulator.

## Findings

Before the fix, opening the guide showed its transient status message, but not the instructional panel. The panel was also erased when a held key or pad view cleared the lower display. Its old text rows overlapped the progress bar and exit label. The first step was titled “SAVE FIRST” while asking the user to press PLAY. The transient “QUICK START” status label also truncated beside its message.

The 2.0 update requests a guide redraw when it opens, advances, or a held key / pad view clears its area. The panel now gives the header, step title, two instruction lines and exit chord separate rows, with progress in a top strip. Its opening copy explains that pattern edits take effect live and SAVE keeps them. When playback is already running, that warning appears before the first slice action. The shorter “GUIDE” status label fits beside the brief prompt.

The sequencer edit prompt now names K1 and explains how to add a hit on an empty step. The guide advances only when that turn actually changes the selected slice, so a different knob or a no-op turn does not skip the edit.

## Screenshots

- Before, stopped: [before-step-01.png](before-step-01.png)
- Before, after the first pad action: [before-step-05.png](before-step-05.png)
- After, stopped entry: [after-step-01.png](after-step-01.png)
- After, already-playing entry: [after-playing-step-02.png](after-playing-step-02.png)
- After, slice FX step: [after-step-05.png](after-step-05.png)
- After, sequencer step: [after-step-08.png](after-step-08.png)
- After, completion: [after-complete.png](after-complete.png)

The complete 20-page flow, including the active-pack path, is captured at 240 × 240 in the RAGGA pack theme. The same numbered images are embedded in the PR review comment.

1. [Start playback](steps/01-start-playback.png)
2. [Play a slice](steps/02-play-a-slice.png)
3. [Hold to loop](steps/03-hold-to-loop.png)
4. [Try a pad](steps/04-try-a-pad.png)
5. [Add slice FX](steps/05-add-slice-fx.png)
6. [Change the break](steps/06-change-the-break.png)
7. [Open the sequencer](steps/07-open-sequencer.png)
8. [Select a step](steps/08-select-a-step.png)
9. [Edit the step](steps/09-edit-the-step.png)
10. [Save your pattern](steps/10-save-pattern.png)
11. [Open the take](steps/11-open-take.png)
12. [Arm recording](steps/12-arm-recording.png)
13. [Play into the take](steps/13-play-into-take.png)
14. [Finish recording](steps/14-finish-recording.png)
15. [Return to perform](steps/15-return-to-perform.png)
16. [Hold R16 to roll](steps/16-hold-r16-to-roll.png)
17. [Open the pack](steps/17-open-pack.png)
18. [Trigger a pack sound](steps/18-trigger-pack-sound.png)
19. [Save your work](steps/19-save-work.png)
20. [Complete](steps/20-complete.png)

## Verification

- `sh tests/ux_recovery.sh` — passed, including the complete quick-start progression.
- `sh tests/pack_tab.sh` — passed, including the active-pack quick-start path.
- `./build.sh --host` — passed.
- `./build.sh` — passed; image 534,064 B, `.data + .bss` 97,996 / 98,304 B.

These are host-simulator captures and checks; no physical FM-1 validation was performed.
