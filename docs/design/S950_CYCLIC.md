# S950: the cyclic stretch pad

HALF SPEED's fourth MODE (issue #310, 29 Dec 2026, `CH_CYCLIC`). An extra, not a replacement: HALF, DOUBLE and STRETCH keep
their engine, settings, saves and sound.

## Controls

| Control | Setting | Range | Default |
| --- | --- | --- | --- |
| K1 MODE | `half_mode` 3 | HALF / DOUBLE / STRETCH / S950 | HALF |
| K2 RATIO | `cyc_ratio` | 25 to 2000 %, in steps of 5, 10, then 50 | 400 % |
| K3 D-TIME | `cyc_len` | 20 to 2000 samples at 44.1 kHz | 500 |
| K4 AUTO-D | `cyc_auto` | OFF / ON | OFF |
| SEL + K4 TYPE | `cyc_poly` | MONO (a splice fades over 12 % of the cycle), POLY (60 %) | MONO |

The settings are appended at the end; an older save gets the defaults and keeps the MODE it had. D-TIME turned takes AUTO-D
off and goes on from the value heard.

## Sound

The SDK's CYCLIC (`brk_cyclic_ctx`; the method, its limits and tests: the SDK's `docs/AKAI_CYCLIC_STRETCH.md`). The break, the
keys' loops and the pack's loops and one-shots go at the ratio; the transport, the patterns and the MIDI clock keep the
tempo. No TIME or RELEASE: on and off at once.

AUTO-D hears each break once, from the main loop (`cyc_poll`), and then follows the tempo without listening again.

It is not a ROM emulation. AUTO-D and MONO / POLY carry the S950's names, but what they do is ours: no S950 was measured.

## Picture: the ribbon

Laurens's pick (29 Dec 2026) out of five ideas, then five versions of the tape splice. The tape flies off the head to the
left, swaying and twisting, its back dark.

- White is new sound, amber a cycle played again. A line at every splice, wide in POLY.
- The number beside the head is which time the cycle is heard. As many pieces a new one as RATIO says.
- A piece is as long as D-TIME (by its doublings) and shows the break's own samples there.
- At the bottom, the break and where in it the stretch has got to.
- The real splices come up to 2,000 times a second. The picture's go by at 3 to 10 a second, so they can be seen.

`tape_build` works out the 206 columns once a frame, `draw_tape` draws them in the three bands. ~1.2 KB of RAM.

## Still to do on an FM-1

- Listen: MONO and POLY, short D-TIME at high ratios, the overlay.
- The load with the break, two loops and four shots stretched (check.html), and the picture's frame rate.
- AUTO-D's pause when a break changes.
- Compare with recordings of a real S950.
