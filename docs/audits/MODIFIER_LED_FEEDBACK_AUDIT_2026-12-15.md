# Modifier-combination LED feedback audit — 2026-12-15

## Goal

Make physical LED feedback reinforce the currently available modifier combinations. A modifier hold should make the relevant target controls discoverable without forcing the performer to read the screen. Feedback must be contextual, additive to normal play-state indicators, and must not change input handling or audio behaviour.

## Source-verified inventory

| Modifier / gesture | Existing action | Physical LED target | Implementation status |
|---|---|---|---|
| Hold SEL | Opens the current page's combination map and shifted K1–K4 labels | SEL plus all applicable button targets | Implemented in PR #246 and this train |
| SEL + REC | Clear pattern/lane or punch EDIT selection | REC; unavailable in PLAY mode outside SEQ | Implemented with correct PLAY/SEQ gating |
| SEL + ARP | Randomize the break's slice assignment | ARP | Implemented |
| SEL + SAVE | Undo / redo | SAVE | Implemented |
| SEL + LFO | A/B compare; only supported on FX and SEQ | LFO only on FX / SEQ | Implemented |
| SEL + ENV | Toggle the current page's feature guide | ENV | Implemented |
| SEL + PLAY | Switch PLAY / SONG mode | PLAY | Implemented |
| SEL + FX | On FX: bypass slot; ARP: open FX / set pad target; with white key: toggle loop / slice FX | FX only in those contexts | Implemented |
| SEL + EDIT | Zoom out in EDIT | EDIT only while EDIT is active | Implemented; added to the help map |
| SEL + white key | Reset the held key's loop or slice-FX settings | Held white key already has its normal slice/loop LED | No separate LED layer; existing key light identifies the target |
| SEL + black key on ARP | Latch an FX pad or restart a loop at bar one | All eligible FX-pad and loop black keys glow in the mid layer while SEL help is open | Implemented; shot keys are not highlighted because SEL adds no shot action |
| SEL + ALGORITHM | Break selection; EDIT timeline zoom | ALGORITHM is a rotary encoder, not a button LED | Screen help only; no physical LED exists on the target |
| SEL + SELECT | Contextual page/menu navigation | SELECT is a rotary encoder | Screen help only |
| SEL + PRESETS | Pattern / effect / ARP target selection | PRESETS is a rotary encoder | Screen help only |
| Hold ENV | Temporary BPM view; SELECT adjusts whole BPM and ALGORITHM adjusts tenths | ENV is lit while held; both targets are rotary encoders | Implemented by existing ENV indicator; no target encoder LEDs available |
| HOME + ALGORITHM on SPLIT | Change the unlatched half's break | HOME modifier is lit by the active HOME page; ALGORITHM is a rotary encoder | Existing HOME indication; no target encoder LED |
| HOME + PLAY | Return transport to bar one | PLAY target while HOME is held | Implemented in this train |
| Hold ARP on another page | Temporarily route white/black key performance through ARP | ARP modifier plus mapped black-key targets | Implemented in this train; mapped keys continue to use the normal ARP key-light renderer |
| FX + white key | Toggle that key between loop and slice-FX control | FX while the key is held | Implemented in this train |
| FX + SELECT on FX page | Move the focused slot along the chain | FX modifier; SELECT is rotary | Existing FX page indication; no target encoder LED |
| OCT- + OCT+ | Reset pitch to zero | Both octave buttons are themselves the gesture | No separate target; both controls are physically held |

## Implementation details

The LED map is composed in `leds()` in `app/ui/main.c`. It augments the existing button mask and leaves the platform's normal LED composition responsible for PLAY's green transport state, white-key slice/step state, black-key ARP state and dim/mid layers.

This train adds:
- context-correct SEL targets, including SEL + EDIT and the PLAY-mode exception for SEL + REC;
- a separate help row for FX + held white key, without hiding KEY + SEL reset;
- a live ARP indicator while ARP temporarily acts as a modifier on another page;
- a live FX indicator for FX + held white key;
- a PLAY target indicator while HOME is held for HOME + PLAY;
- scenario screenshots for SEL + EDIT and HOME + PLAY.

No encoder-ring LEDs are exposed through the current platform light API. ALGORITHM, SELECT and PRESETS are rotary controls, so pretending their targets can be illuminated would be misleading. The screen continues to name those actions.

## Remaining hardware verification

- Confirm the target LEDs are visibly distinct at normal stage brightness on an FM-1.
- Confirm PLAY remains green during transport while HOME + PLAY is held.
- Confirm the ARP and FX modifier indicators release immediately and restore the normal page LED map.
- Confirm no LED layer masks slice, step, snare, or ARP key state.

The host scenario suite can verify the underlying gestures and page state, but cannot certify physical LED brightness or the actual panel's visual readability.

## Acceptance criteria

- Holding SEL makes applicable physical button targets visibly brighter.
- The map changes with page/context; unavailable actions are not highlighted.
- Releasing SEL restores the ordinary LED state on the next LED pass.
- PLAY's green transport indication and existing key/pad indicators remain intact.
- No input, audio, timing, or persistence behaviour changes.
- Build and firmware test suite pass; hardware confirmation remains required for final brightness/visibility.
