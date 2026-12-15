# Modifier-combination LED feedback audit — 2026-12-15

## Goal

Make physical LED feedback reinforce the currently available modifier combinations. A modifier hold should make the relevant target controls discoverable without forcing the performer to read the screen. Feedback must be contextual, additive to normal play-state indicators, and must not change input handling or audio behaviour.

## Source-verified inventory

| Modifier / gesture | Current behaviour found in source/manual | LED treatment | Status / plan |
|---|---|---|---|
| Hold SEL | Full-screen page-specific combination list and shifted K1–K4 labels (`draw_help`, `ui.help`) | Light the physical button targets for available SEL actions; preserve play/key/pad indicators | Implemented in this PR for confirmed button targets |
| SEL + REC | Clear pattern / lane, or EDIT punch | REC LED is foreground-lit while SEL help is active, except in PLAY mode where the action is unavailable | Implemented |
| SEL + ARP | Random pattern / contextual ARP operation | ARP LED foreground-lit | Implemented |
| SEL + SAVE | Undo / redo | SAVE LED foreground-lit | Implemented |
| SEL + LFO | A/B compare on FX and SEQ only | LFO LED foreground-lit only on FX / SEQ | Implemented |
| SEL + ENV | Page guide | ENV LED foreground-lit | Implemented |
| SEL + PLAY | SONG / PLAY mode switch | PLAY LED foreground-lit | Implemented |
| SEL + FX | Slot bypass, open FX page, or held-key slice FX depending on context | FX LED foreground-lit only in those contexts | Implemented |
| SEL + ALGORITHM | Break change / EDIT timeline zoom | No extra button LED assigned pending verification of the exact physical control mapping; do not guess an enum or light an unrelated control | Follow-up verification |
| SEL + SELECT | Page menu / contextual item navigation | SELECT is a rotary control, not a confirmed individually addressable button LED | No separate button LED; screen continues to show the action |
| SEL + PRESETS | Pattern selection or ARP target selection | PRESETS is contextual; its physical LED identity is not confirmed by the current button enum inventory | Follow-up verification |
| SEL + white key | Reset key settings / contextual key operation | Key LEDs already communicate slice/step state; a full-key overlay risks masking useful performance state. Evaluate a restrained key-layer indication separately | Follow-up design |
| ENV held | TAP tempo view; ENV + SELECT adjusts whole BPM, ENV + ALGORITHM fine BPM | Candidate for the same discoverability treatment, but only after confirming which encoder/button indicators are independently controllable | Follow-up |
| HOME held in SPLIT | HOME + ALGORITHM changes the unlatched split half's break | Candidate for a contextual target LED; preserve the split's existing page indication | Follow-up |
| FX held + white key | Held slice's FX context | Candidate key-layer feedback; avoid flooding all 16 key LEDs | Follow-up |
| ARP held + black key | ARP-specific pad / loop / shot interaction | Black-key LEDs already indicate assigned/sounding targets; audit whether the held ARP modifier needs a distinct dim/mid layer | Follow-up |

## Implementation

The SEL overlay is composed in the existing `leds()` pass in `app/ui/main.c`, after normal page / transport / REC / SAVE state is collected and before the platform LED write. It foreground-lights only source-confirmed button identifiers whose actions are present in the current help view:

- REC except in PLAY mode
- ARP, SAVE, ENV and PLAY
- LFO only on FX / SEQ
- FX only when the held-key / FX / ARP help row describes an FX action
- SEL itself while the help view is active

The overlay does not write hardware LEDs from the input handler, introduce timers, alter the audio path, or replace key/pad LED state. Existing transport green remains owned by the normal LED renderer.

## Follow-up plan

1. Verify the board/platform button map for ALGORITHM and PRESETS rather than infer physical identities from UI labels.
2. Determine whether SELECT/encoders expose any independent indicator layer; if not, retain screen-only indication for rotary targets.
3. Prototype modifier-specific target indication for ENV, HOME, FX and ARP. Use the existing normal/dim/mid LED layers and avoid flashing; never obscure slice, step, or pad state unnecessarily.
4. Add regression coverage for page/context gating (especially LFO only on FX/SEQ and REC disabled in PLAY mode), plus a hardware smoke test on an FM-1.

## Acceptance criteria

- Holding SEL makes applicable physical button targets visibly brighter.
- The map changes with page/context; unavailable actions are not highlighted.
- Releasing SEL restores the ordinary LED state on the next LED pass.
- PLAY's green transport indication and existing key/pad indicators remain intact.
- No input, audio, timing, or persistence behaviour changes.
- Build and firmware test suite pass; hardware confirmation remains required for final brightness/visibility.
