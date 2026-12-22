# Stretcher FX Pad

## Goal

Improve STRETCH inside HALF SPEED's existing mode selector. This is a refinement of the existing effect pad, not a new pad, global setting or settings page.

## Interaction

- HALF / DOUBLE / STRETCH stay on K1 MODE.
- STRETCH: K2 RATE, 2.0x to 32.0x in tenths; K3 GRAIN, 10 to 80 ms (it was GLOBAL > PITCH's K2; KEEP LENGTH uses the same setting); K4 TIME, from the press to the RATE: OFF, 1/16, 1/8, 1/4, 1/2, 1 BAR, 2 BARS, 4 BARS.
- SEL + K4 RELEASE (Laurens, 22 Dec 2026: "control the release almost like an envelope over the bars, when releasing it should bounce back"): OFF, 1/16 to 4 BARS, from the pad let go to the break's own speed. It falls like a dropped ball, in doublings: down to 1x after 2/5 of the time, up to a quarter of the doublings (16x: 2x), down at 4/5, up to a sixteenth, down. The break runs in slow motion until then and is where it would have been after. Pressed again on the way, it goes on from where it is. OFF is the default.
- Everything stretches together (Laurens, 22 Dec 2026: "important that the overlay is also stretching with the breaks and other instruments", `CH_STRETCH_LAYER`): the pack's loops and one-shots, pitch kept, and the split's bass, which follows the slices, with its LFO. The bass is a synth: a note held by hand just sounds on. A CUT shot that lands a break change keeps its time.
- With a TIME every doubling takes as long as the one before, so the zoom runs at one speed. There, RATE is followed as it is turned.
- It is slow motion (Laurens, 15 Dec 2026): held, the loop goes by RATE times as slowly and round as ever, the GENERATOR's fills and the drum lanes with it, and a white key's loop too, its whole slice each time. The transport, the patterns and the MIDI clock keep the tempo; let go, the break and a key's loop are where they would have been. HALF, DOUBLE and STRETCH share the pad and nothing else: no mode hears another's settings.

## Visual treatment: the tunnel

Chosen by Laurens from three playable versions (Pull back, Floor, Tunnel), 15 Dec 2026. Only the stretched wave, and what shows its size:

- The white frame in the middle holds the break as it was, a bar of it round the playhead. Each frame round it is twice the stretch, X2 to X16, and they sink into the distance as the ratio grows. It shows the ratio heard (`brk_status_t.stretch`), not the one set.
- The picture is the same at every depth: a column v frames out shows the loop log2(v) on, v times as tall. What is near moves more than what is far.
- Past the white frame the wave is made of grains, as wide as GRAIN says.
- The whole area, 148 rows, on every page (`pad_full`, as DUB).
- RELEASE: set, it is named beside the title. The pad let go, the tunnel stays until the stretch is back (`back_on`, ui/main.c), on the page it was held on; a key, another pad or another page takes the screen, and K1-K4 are the page's at once.
- `tunnel_build` works the 240 columns out once a frame, from the break's own samples; `draw_tunnel` draws them in the three bands.

## Implementation status

- The settings: `stretch_ratio`, `grain_ms`, `stretch_time` (appended; older saves: OFF). Saves without `stretch_ratio` take their old 2x to 8x from `dbl_rate`.
- The firmware only sends them (`settings_apply`); the engine plays the stretch while the pad is held in STRETCH and at no other time.
- `tests/stretch.sh`: the ratio heard is the one on the screen, halfway and at the end of TIME; the loop and a key's loop slowed by it, and in time again once it is let go; and slices played leave no hole.
- Still to do on an FM-1: listen, the picture's frame rate, and the load (check.html).

## Integration and acceptance

- Consume the ratio contract from the CHOPPAH SDK; do not duplicate stretch DSP in the firmware UI.
- Keep all firmware playback calls on the current context-based SDK APIs.
- Keep animation state transient and local to the pad UI.
- Test HALF, DOUBLE and STRETCH mode switching, saved settings, low/high ratio rendering, and display refresh cost.
- Capture the updated pad screen for the PR once the implementation is present; do not present a documentation-only screenshot as an implementation result.
