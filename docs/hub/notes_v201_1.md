CHOPPAH 2.1.1: MIDI clock that stays with your DAW, and auto-warp in the pack builder.

Your settings, patterns and packs stay.

**Fixed: following a MIDI clock**

- After a pause, pressing play in your DAW could leave CHOPPAH a 16th ahead for the rest of the song. It now starts on the clock.
- The tempo is right after the first few clocks, and a tempo change comes through at once.
- The same clock over USB and Bluetooth at the same time no longer plays at double speed.
- SWING keeps working while CHOPPAH follows a clock.

These fixes are tested in the simulator and have not been tried on an FM-1 yet. If the clock still slips for you, please open an issue and say which DAW and which connection you use.

**New in the pack builder: Auto-warp**

One button for a loop that was played loose. It finds the hits, puts each slice on its own and pulls them onto the grid, with the pitch and the attacks kept. A loop that is tight already, or has too few clear hits, stays as it is. You can still move every slice by hand. On choppah.app it opens step by step, so you may not see it there yet.

It works on the breaks you make in the builder. The breaks built into the firmware are the same as in 2.1.
