# CHOPPAH — SEQ SESSION editor (MATHCORE out)

**Shared brand and interaction base:** [CHOPPAH shared design system](https://choppah.app/hub/developers/#design-system). **FM-1 controls:** [FM-1 design-system extension](CHOPPAH_DESIGN_SYSTEM.md). This spec follows both.

**Spec v5** · 14 Dec 2026 · Status: the recorder and editor are built; the shared-event presentation is specified in §12. See docs/STATUS.md for requirement state.
(v1's five-tab design was replaced by v3. v4 introduced the three-track accordion; v5 changes FX and automation to shared event lanes and gives the slice view more room.)

> **16 Dec 2026 (Laurens): the session editor is on the SEQ button.** SEQ's own page (HITS, KICK, SNARE, HAT) is removed, its
> drum lanes with it: lanes saved before are silent. EDIT is now the separate six-engine bass sound editor ([PRD_BASS.md](PRD_BASS.md)).
> The pack's one-shots and overlay loops left AUTOMATION for a track of their own, SHOTS / LOOPS (§3.3, TE-17). This document
> describes the session editor, which is opened with SEQ.

## 1. What changes

- **MATHCORE is removed completely**: firmware, site, pack format, hub and its MCP (§9).
- **SEQ is one editor for everything recorded:** a single view with every lane of the session stacked
  (HITS, PADS, LAYER, MOVES), which you **zoom into** level by level (SESSION → PATTERN → BAR → EVENT) down to one hit,
  and edit there. Record, overdub and punch in from the same page.
- **MIDI in records, MIDI out plays back:** a session can be played in from a DAW or controller, and a session playing
  back sends its notes and knob moves out.
- **SEQ loses its TAKE and HITS lanes** (they live here now). SEQ kept the drum lanes until 16 Dec 2026, when the editor took its place.
- Built on the recorder's own events (`rc_ev`, `pats`, docs/PRD.md 8.4): every take recorded so far opens in it.

## 2. Navigation: SELECT walks, SEQ zooms

| Control | Job on SEQ |
| --- | --- |
| **SELECT** | At overview zoom, **walks the menu items** (REC, P1, P2 … and bars/16ths at their full-item views). Once zoom opens a pattern timeline (or adds detail inside PATTERN/BAR), SELECT selects the next event in the focused track; the view moves in pages of the zoom's span (15 Dec 2026, it centred the event before), so a white key keeps its column. The footer shows `SEL NAV` or `SEL EDIT`; SEL + SELECT still changes track focus |
| **SEL + SELECT** | **The lane in focus:** ALL (overview) → FX PADS → SLICES → SHOTS / LOOPS → AUTOMATION. The focused lane is drawn big, the others shrink to a line (the accordion). It also decides what EVENT walks and what an overdub records |
| **SEQ** | **Zoom in** to the item SELECT is on (SESSION → PATTERN → BAR → EVENT, then round to SESSION, as a page button again goes to its next part). The breadcrumb under the title shows where you are: `SESSION > P2 > BAR 1 > HIT 4/9` |
| **SEL + SEQ** | **Zoom out** one level |
| **White keys** | **A key is a 16th of what the view shows**, its column on the screen right above it (the zoom decides, not the level). 128 bars: P1–P16 (stopped, picked; playing, tap to queue/cancel). 64 / 32 / 16 bars: 4 / 2 / 1 bars a key. **Held, a key nudges: its part goes round while it is held**, at every zoom (§4.1). SEL + key adds/removes the key's pattern in the custom chain. Inside a pattern: 8 bars, half a bar a key; 4 bars, a beat; 2 bars, an 8th; 1 bar, a 16th; closer, finer. **SEL NAV**: a key picks the place. **SEL EDIT**, SLICES: an empty place gets a slice (the one used last, a 16th long or the key's part if shorter); a filled one is picked and heard (stopped), and its slice is the next one put in; the picked one pressed again goes. **SEL + key** picks the place without adding or removing. FX PADS / AUTOMATION: picks, and removes the picked one; nothing added. **LEDs**: lit where the open track has something, the place picked dim (blinking on a slice), the playhead flipped. Armed or recording, the keys play the slices |
| **K1–K4** | With an event selected, show its edit menu: slice/pad, nudge, length, velocity/value; **SEL + K4** deletes or copies. An empty event slot offers ADD HIT |
| Black keys | The pads, as on every page; with SHOTS / LOOPS open, ARP's keys (the pack's key map): a loop or shot pressed is the one the white keys put in. EVENT on a pad: SEL + black key swaps the pad |
| **PLAY** | Plays the session from the start of the item selected (its pattern), in SONG mode. **SEL + PLAY**: SONG or PLAY mode (docs/PRD.md R-10, 15 Dec 2026): in PLAY the session isn't heard, only the break and your hands. A white key held loops a part to listen while you edit (TE-11) |
| **REC** | Arms / ends recording (§5). Playing back on SEQ, REC starts an **overdub** |
| **SEL + REC** | **Punch** the selection: the bar or pattern selected records the next time playback passes it, in and out by itself |
| ALGORITHM | Horizontal timeline zoom on SEQ: 16 → 8 → 4 → 2 patterns, selected-pattern detail, then bars through 16ths and a final SUPERZOOM with the header and effect-pad strip removed; elsewhere, next / previous break (quantised while playing) |
| PRESETS / SEL + PRESETS | Which pattern or take to open |
| SAVE / SEL + SAVE | Save / undo–redo (an edit, a tool, an overdub pass) |
| SEL held | Full-screen combinations for the current page and its shifted knob assignments; release to return |

**In short:** SELECT navigates the overview, then selects events and recenters at timeline zoom; SEL + SELECT changes track focus, SEQ in, SEL + SEQ out, knobs edit the selected event.

**Follow:** while playing at overview zoom, the view follows the playhead. In event-edit mode, SELECT moves the event
cursor and recenters the view on the selection; zooming back to overview restores normal navigation.

## 3. The single view (240 × 240)

The same screen at every zoom level; only the time scale and the knobs change.

| Rows | What |
| --- | --- |
| 0–21 | **SEQ**, right: the state (`PLAYS`, `STOPPED`, `REC`, red `OVERDUB PADS`, `MIDI IN` while notes come in) |
| 24–41 | **Breadcrumb**: `SESSION > P2 > BAR 1 > HIT 4/9`, the level you're on amber |
| 44–58 | **Overview strip**: the whole session (its patterns, a tick per event), the selection framed white, the playhead red, a red underline over what is recording or punched |
| 62–164 | **The lanes**, stacked: H (hits: blocks with their slice number and waveform), P (pads: bars with names), L (layer: shots, loops, notes), M (moves: the knob lines). ALL: four equal rows. A lane in focus: big, the other three a thin line each |
| 166–186 | **Info line**: the selection in words (`BAR 1 · 38 EVENTS · HITS 14 PADS 3 MOVES 21`), hints while recording (`ONLY PADS RECORD`) |
| 190–203 | Pad strip (as every page) |
| 206–239 | K1–K4 |

Waveforms in one colour; only what changes is redrawn (selection, playhead, the lane that changed).

### 3.1 HIGHWAY: the whole session as a road (TE-14)

Laurens's pick of three playable designs (Skyline, Highway, Record), 16 Dec 2026: the ALL view he missed, zoom only.
It is the page **left of SESSION**: SEQ opens on SESSION as before; ALGORITHM turned left of 128 bars (a fast spin stops
at 128 first) or SEL + SEQ opens it, ALGORITHM right or SEQ goes back.

- **The whole screen**, no header, tabs, pads or knobs. What a control did shows at the bottom while its message lasts.
- **Sixteen lanes**, a slice each: a hit is its waveform in its role's colour, as long as it was held, as wide as its velocity.
- **FX pads are gates** over the road for as long as they were held, a frame each repeat; a pad held by hand has its own.
- **Automation is rails** on both sides, a kind of move each, as high as its value, held until the next one.
- **SELECT zooms**, 128 bars to 1, then 1/2 and 1/4 of a bar (16 Dec 2026), where streaks beside the road and dashed lanes show the speed. At 128 the road is seen from straight above, flat: the whole session. The closer, the lower the eye.
- **What sounds moves it** (the engine's own status, so also the plain break and your keys): a kick bumps the road and
  flies at you, a snare lights both sides, the lane sounding is lit. Rolls jump back, REV drives backwards, HLF and
  STRETCH crawl, DOUBLE races, STP brakes into the dark, GAT shuts, GLT slips, RND jumps to the slice it took, FLT blurs, DUB echoes.
- The white keys, K1–K4, PRESETS, PLAY and REC keep their job at SESSION's 128 bars; SEL + SELECT moves by bars.
- In PLAY mode the session isn't heard, so the road stands still; kicks, snares and pads still move the picture.
- No copy of the recording: each band of rows reads `rc_ev` again (`app/ui/highway.c`), about 30 frames a second.

### 3.2 CHOPPERS: a game for one or two on that road (TE-16)

Laurens, 16 Dec 2026: "a 1/2 player game for the knobs, a player gets 2 knobs", "you should be able to bang each other of
the road". The page **left of HIGHWAY**: ALGORITHM left once more (or SEL + SEQ), ALGORITHM right or SEQ goes back.

- **Two knobs a rider**: K1 / K3 STEER (a detent, a lane), K2 / K4 GAS (up the road: at the slices first, up to 4x, seen
  later; it runs down by itself). K1, K2 are player 1; the first turn of K3 or K4 puts player 2 in, halfway a ride too.
- **The goal** (Laurens, 16 Dec 2026: "a game should be much longer, set the amount of life, be descriptive what is good, what
  is the goal"): catch the slices, stay on the road; the last one riding wins. Alone: ride as long as you can.
- **Lives**: SELECT on the title, 3 / 5 / 9 (at first) / 15 / no limit. Into a wall, or banged off the road: one less. Every
  200 points: one more. Out of them, the game is over.
- **A ride**: PLAY, or any knob. A bar of count-in, then the session in order from the pattern picked, round and round; where
  nothing is recorded, the plain break's slices, and a gate every other bar that has no pad of its own. PLAY ends it
  (the points decide). Afterwards the pattern and ROUTE are as they were; the recording is never
  touched and REC is refused here. With the machine on both bikes: 3 lives ~2 minutes, 9 lives 5 to 9.
- **Levels**: every 16 bars one more, the openings narrower (6.8 lanes down to 4 at level 8); from the fourth a gate every bar.
- **The title explains it**, a card at a time: THE GOAL, GOOD, BAD, GATES, KNOBS, with the lives and the riders under them. On
  the ride what just happened is a line of words ("P2 STEERS BACKWARDS", "P1 HIT THE WALL: LOSES A LIFE"); the lives are
  hearts under the score. Over: who won, the points, the bars, the level.
- **Points are seen as they are won** (Laurens, 20 Dec 2026: "its hard to understand when a player gets a point when taking
  a slice"; feature flag `CH_CHOPPERS_POINTS`, app.h): the score lit in the rider's colour for each catch, a large +N in the
  multiplier's place (what comes within 0.7 s added up), a strip down that rider's side of the screen, a ring going out
  from its bike, more sparks, and the +N over the bike boxed and larger. The flag at 0: the small +N over the bike alone.
- **You hear what is caught**: kick and snare 2 points, the rest 1. A slice nobody catches goes dark and plays 16 dB down.
- **An FX pad is a wall with an opening** (the same all bar). Nobody through it: it doesn't sound. The first one
  through has it sound and hit the other rider: rolls throw it back to its lane, REV swaps its steering, HLF halves it, STP stops
  it, GLT and RND throw it about, GAT hides it, FLT narrows what it catches; DUB is the rider's own, two echoes that
  catch too. Alone, a gate makes all count double for a bar. Into the wall: a life gone, thrown back.
- **Banging**: side by side, the one that steers shoves the other one lane, up to six the harder it steers; then neither
  can for three quarters of a bar. Past the edge is off the road: a life, and 10 points to the one that did it.
- **PRESETS**: alone, or against the machine, which rides player 2 until someone has K3 or K4. **SELECT** on a ride: 4 bars to 1/4.
- The white keys play the slices, the black keys the pads (a third hand); the keys' lights are the riders' lanes.
- Built in `app/ui/chopper.c` on HIGHWAY's road; a byte a 32nd of a bar, eight bars round, keeps what was caught.

### 3.3 SHOTS / LOOPS: the pack's sounds as a track (TE-17)

SELECT's stop between SLICES and AUTOMATION. A row for each loop (L1–L4) and one-shot (S1–S16) the pattern uses, and for
the one a key puts in next; nothing used yet: all the pack has.

- **Putting in** (SEL EDIT): a white key puts the sound picked on an empty place, picks a filled one, takes the picked one
  out. The sound is picked by its black key or K1 on an empty place; K1 puts nothing in on this track.
- **A loop is one block**, an on and an off (`RC_LOOP`, its byte marked `RC_PLACED`): as long as its bars (its window,
  if it has one), to the pattern's end or the next block of the same loop at the most. Its off shows only when it has
  no on before it (a tap recorded). LENGTH moves by beats, copy goes after the block, BAR's copy leaves out a loop
  longer than the bar.
- **Playing**: a placed loop comes in at once, in phase, and is on only as long as its block. Its off waits a few
  ticks, so a block that follows, or the pattern's next round, runs on without a gap. Launching another pattern, a
  nudge and STOP end it; a nudge begun inside a block has it on. A loop tapped while recording plays as before.
- **Groups stay**: loops of one GROUP cut each other (LY-004), whatever the blocks show.
- **Recording**: FOCUS records this track (and moves) when it is open; LANES has SHOT/LOOP beside AUTOMATION.

### 3.4 BASS: the bass's notes as a track (TE-18)

The accordion's last track (SELECT from AUTOMATION; the overview's row between SHOTS / LOOPS and AUTOMATION). Notes are
EDIT's bass, played on EDIT (on the keys' SNAP grid) or by HOME's SPLIT BASS, recorded with REC (docs/PRD_BASS.md §11).

- **The roll**: a row a semitone, an octave at the least round the notes; each note a block in ice from its down to its
  up, named where there is room; the split's (exact) marked with a dot. Cs and the note a key puts in next are named
  on the left. Header: NOTES, lowest–highest.
- **Putting in** (SEL EDIT): a white key puts the note picked on an empty place, a 16th long at the most; picks a filled
  one; takes the picked one out. K1 on an empty place picks the note (heard when stopped).
- **A note picked**: K1 NOTE (a semitone a detent, kept with its up), K2 NUDGE, K3 LENGTH, SEL + K4 away or copied.
- **Mono**: a down pairs with the next up; a legato change is an up marked legato and the next down at the same tick.
- **Recording**: FOCUS with BASS open records it (and moves); LANES has BASS after SHOT/LOOP.

## 4. The levels and their knobs

### 4.1 SESSION — the whole recording

SESSION is a 128-bar timeline: 16 fixed eight-bar pattern slots. A 1/2/4-bar pattern leaves its unused slot remainder blank; empty slots reserve their position. SELECT walks absolute bars **1–128**, with **REC** (the recording setup, §5.1) immediately before bar 1. White keys select P1–P16 at 128 bars, then 4, 2 and 1 bars a key (§2). SEQ on REC opens its settings; on a pattern zooms into it. ALGORITHM zooms the overview from 128 to 64, 32 and 16 bars; the 16-bar level is eight page-aligned windows.

| K1 LAUNCH | K2 ROUTE | K3 HOLD | K4 FX |
| --- | --- | --- | --- |
| NOW · BEAT · BAR: when a queued pattern starts | ORDER · LINKS · CHAIN | 1 BAR · 2 BARS · 4 BARS · PATTERN: what a held pattern key loops (it was LOOP, 20 Dec 2026) | Temporary whole-chain wet mix; restored when leaving SEQ |

LAUNCH, ROUTE, HOLD and the CHAIN are kept with the settings (20 Dec 2026), and the session walks its ROUTE from power-on, ORDER unless you chose another, whether SEQ has been opened or not. **PLAY** on SEQ starts at the bar SELECT or a white key picked, a slot's blank bars too (a punch armed: its pattern's top, for the pre-roll). Walked away while playing, the view stays on the bar picked until the playhead comes to it, then follows again. **Every pattern begins on the break's bar 1** (TE-22): its turn, a launch (NOW and BEAT too), a start from a picked bar (the break where it is under that bar), a take recorded into it; a 1-bar pattern round and round sits on bar 1 every round. A take ended with REC while playing goes back to its first pattern when the one playing ends, whatever the ROUTE.

**SEL + K3** cycles COPY, CLEAR TRACK, CLEAR PATTERN and CLEAR SESSION; **SEL + K4** runs the displayed tool. While stopped, keys 1–16 select P1–P16.
While playing, tap another pattern to queue it for the next launch point; tap it again to cancel. **A key held is a nudge** (TE-11, 15 Dec 2026):
after 0.3 s the part of the session under it goes round for as long as it is held, the break and what is recorded: 128
bars the pattern (K3's LOOP of it), 64 / 32 / 16 bars 4 / 2 / 1 bars, inside a pattern what a key is there, half a bar,
a beat, down to a 16th. When the playhead is in it, it goes round at once; else it comes in at LAUNCH's point, or on the
grid of its own length when that is shorter. **Let go, the session plays on from there, in order** (after a part shorter
than a bar, on to the next place in the pattern that is in time with the bar). SELECT turned while a key is held takes
the part before or after. Stopped, PLAY starts on the part held. An amber line marks it, its keys are lit. In SEL EDIT a
key therefore edits when it is let go, and a nudge edits nothing.

**ORDER plays forward through all 128 bars** (TE-12): a pattern's slot is played whole, its blank bars the break alone,
then the next slot; P16 is followed by P1. A pattern whose NEXT is the pattern after it (a take running on) plays its own
bars and goes straight on, without a gap. LINKS and CHAIN play each pattern's own bars in their order.

The active pattern key is solid,
the pending key flashes, and recorded or custom-chain patterns glow dimly. Hold SEL and tap keys to build a custom chain
in tap order; tap a chain member again to remove it. Chain positions appear in pattern headers. ORDER goes through
the bars in order, LINKS follows each pattern's saved NEXT destination, and CHAIN follows the custom order. The loop length is
set by K3.

### 4.2 PATTERN — one pattern, its bars

| K1 BARS | K2 NEXT | K3 QUANT | K4 TOOLS (SEL + K4) |
| --- | --- | --- | --- |
| 1 · 2 · 4 · 8 (shorter: events past the end kept, greyed, not played) | as SESSION | as SESSION | DOUBLE (the bars again after themselves) · CLEAR · BAKE QUANT (write the quantised times in) · COPY |

### 4.3 BAR — one bar, 16 columns

| K1 SHIFT | K2 SWING | K3 DEL \| COPY (SEL + K3) | K4 PUNCH |
| --- | --- | --- | --- |
| Every event of the lane in focus (ALL: all) earlier / later, 1/12 of a 16th a detent | The bar's own swing on its hits (off = as played) | Left: clear the bar (lane in focus). Right: copy it to the next bar | What SEL + REC punches: BAR · PATTERN |

The 16th SELECT is on is framed; the info line says what's there (`16TH 7 · 3 EVENTS`). SEQ zooms into its first event.

### 4.4 EVENT — one thing that was played

The lane of the event grows, and a **detail box** shows it large: a hit's slice waveform against the grid (how late or
early it landed, how long it was held, its velocity), a pad's name and length, a move's line with its points.
SELECT walks to the bar's next event (only in the lane in focus); the overview and the lanes show where it is.

| Event | K1 | K2 | K3 | K4 | SEL + K4 |
| --- | --- | --- | --- | --- | --- |
| Hit | SLICE | NUDGE (SEL + K2: snap to the 16th) | LENGTH (held) | VELOCITY | Left: delete · right: copy to the next 16th |
| Pad | PAD (or SEL + black key) | NUDGE | LENGTH | — | as hit |
| Layer | SOUND | NUDGE | LENGTH | VELOCITY | as hit |
| Move | — | SHIFT | — | VALUE (the whole move up / down) | Left: delete the move in this bar · right: copy to the next bar |

An empty 16th (BAR, then SEQ): K1 **adds** a hit there (the slice used last), SEL + black key adds a pad.
Stopped, landing on a hit plays it.

### 4.5 Clearing: the view, asked first (TE-15)

- **SEL + LFO** asks; **LFO again** (250 ms or more later: a double press is one) clears; **SEL let go**, or any other button,
  knob or white key, keeps everything. The part that goes is red, the foot says how many events, where and which track.
- **The zoom is the range:** the window on the screen, 128 bars to a fraction of a bar. **The track in focus is what goes**; ALL is one of
  SELECT's tracks from 128 to 16 bars (it was not reachable before).
- **Playing, the view is frozen** from the first press until SEL is let go, so what is cleared is what was asked about.
- **An event belongs to where it starts:** its release goes with it, wherever that is; one that only lasts into the view stays.
- **Only events go.** Bars, NEXT, QUANT, the drum lanes and a take's STATE stay (CLR TRACK used to take the STATE from AUTOMATION
  and ALL: no more). Events past a shortened pattern's end aren't shown, so the view's clear leaves them.
- **SEL + K4's CLR TRACK / CLR PAT / CLR SESSION and BAR's SEL + K3 left** use the same step (a detent within 250 ms of the last is the same turn).
- **Undo: SEL + SAVE** on SEQ, again: redo. No copy is kept: the events taken out wait at the end of `rc_ev`, in the room they
  freed (`rc_bin`, app.c), and go back in by their times. CLR PAT and CLR SESSION also keep the patterns' table entries there,
  4 slots each; without room the question says NO UNDO. It ends when that room is written over or (for the redo) the
  recordings changed (a CRC each), when a pattern it took from begins anew (`rc_bin_drop`), another recording is loaded, or at power-off.
- Not while recording, not on HIGHWAY or REC's setup (said). Two events on the same tick may come back in the other order.

## 5. Recording, overdub, punch

### 5.1 The REC item (SESSION's first item)

| K1 SOURCE | K2 MODE | K3 LANES | K4 COUNT-IN |
| --- | --- | --- | --- |
| PANEL · MIDI · BOTH (what is recorded; the rest still plays) | NEW (a new take, as now) · MERGE (overdub adds) · REPLACE (overdub replaces what was there, in its lanes, where it records) | ALL · FOCUS (the lane in focus: what you see is what you record) · or one lane | OFF · 1 BAR · 2 BARS (the clicks of TAP's metronome) |

The box also says how recording starts (PLAY, or MIDI Start while armed) and the MIDI channel and notes in use.

### 5.2 Requirements

| ID | Requirement | P |
| --- | --- | --- |
| RE-01 | **New take** (MODE NEW): REC arms, PLAY or an incoming MIDI Start begins it (after the count-in), runs on into the next pattern, REC or STOP ends it (today's recorder, R-01…R-05) | P0 |
| RE-02 | **Overdub**: a session playing back, REC records into it: MERGE adds events, REPLACE removes the armed lanes' events in the stretch recorded and puts the new ones in. Only the LANES armed record; moves made during it go to MOVES if MOVES is armed. The take's STATE is never changed by an overdub | P0 |
| RE-03 | **Loop overdub**: with the selection looping each pass layers on the last; each pass is one undo step (SEL + SAVE takes the last pass away) | P1 |
| RE-04 | **Punch**: SEL + REC on a bar or pattern arms it; playback records there only, in at its start, out at its end, then plays on | P1 |
| RE-05 | Events go into a pattern while it plays (the playback's next index kept right); a full recording ends the pass with RECORDING FULL, what was recorded kept | P0 |
| RE-06 | **Velocity**: a hit's velocity kept in the event's spare bits (the slice uses 4 of `a`'s 8: velocity in the other 4, 16 steps; 0 = full, so old takes stay as they are); played back as the slice's level (A-8). Panel keys give full (or `APP_TOUCH`'s when on), MIDI its own | P1 |

## 6. MIDI

### 6.1 In (recorded as if played on the panel)

| What comes in | Recorded as |
| --- | --- |
| Notes 48–63 (velocity) | Hits, slices 1–16 |
| Notes 64–74 | Pads (black keys 1–11) |
| GLO's LAYER channel, any note | The pack's chromatic shot at that pitch, with velocity (§10.3) |
| Break notes / Program Change | Break changes (MOVES) |
| CCs of the CC map (K1–K4, FX) | Moves |
| Start / Stop / clock | Starts an armed recording; the clock leads the tempo as today |

SOURCE decides whether MIDI, the panel or both are recorded. GLO's MIDI channel applies.

### 6.2 Out (future scope — not implemented)

The requirements below describe a possible future MIDI playback feature. They are not current firmware behavior and are not assigned to SESSION K3. Do not expose a MIDI OUT control until its implementation, routing, note lifecycle and acceptance tests are delivered.

| ID | Requirement | P |
| --- | --- | --- |
| MO-01 | With MIDI OUT on, playback sends the take's events out (GLO's MIDI TO: USB, Bluetooth, both): hits as notes 48–63 with their velocity, note off at their release; pads as 64–74; chromatic notes on the LAYER channel (§10.3) | P0 |
| MO-02 | NOTES + CC: the moves that have a CC in the map go out as that CC; break and pattern changes as Program Change (as live) | P1 |
| MO-03 | No double notes: playback sends the take's events, the panel its own (live playing over playback is sent too, as now); SOURCE PANEL keeps a DAW's echo from being recorded again | P0 |
| MO-04 | All notes off on STOP and at a pattern's end with a note held (no hanging notes) | P0 |
| MO-05 | The hub: a take exported as a MIDI file and a MIDI file imported as a take (`GETREC` / `PUTREC`, the hub and its MCP) | P2 |

## 7. Other requirements

| ID | Requirement | P |
| --- | --- | --- |
| TE-01 | MATHCORE's SEQ UI out; SEQ opens on SESSION, the pattern playing selected | P0 |
| TE-02 | The controls of §2 on every level, SELECT walking items and stopping at the ends | P0 |
| TE-03 | The single view of §3: overview, breadcrumb, stacked lanes with focus, info line, detail box; partial redraws | P0 |
| TE-04 | The knobs of §4; events kept in time order, each down with its up | P0 |
| TE-05 | MOVES named from the settings' offsets (a name table) | P1 |
| TE-06 | Undo / redo of edits, tools and overdub passes | P1 |
| TE-07 | SEQ's TAKE, HITS and (16 Dec 2026) drum lanes removed, the editor on SEQ; the Quick Start's MATHCORE steps (10–13) rewritten for the editor | P0 |
| TE-08 | Host scenarios: record from the panel and from MIDI, overdub MERGE and REPLACE, punch a bar, edit a hit / pad / move, MIDI out compared with what went in; screenshots of every level | P0 |
| TE-10 | The white keys follow the zoom on every level (§2, 15 Dec 2026): a key a 16th of the view; in SEL EDIT slices added, picked and removed with them; the LEDs show where they are | P0 |
| TE-11 | The nudge: a white key held loops the part under it at every zoom while it is held, break and recording; let go, the session plays on in order (§4.1, 15 Dec 2026) | P0 |
| TE-12 | ORDER goes through every bar of the 128, the blank ones too; a take's linked patterns without a gap (§4.1, 15 Dec 2026) | P0 |
| TE-14 | **HIGHWAY**, the page left of SESSION (§3.1, 16 Dec 2026): everything recorded as a road over the whole screen, no header, no foot; zoom only; kick, snare and the pads move it; SEQ still opens on SESSION | P1 |
| TE-15 | **CLEAR VIEW** (§4.5, 16 Dec 2026): SEL + LFO asks, in red, to clear what the view shows of the track in focus; again does it; SEL let go keeps it. The CLR tools and BAR's clear ask the same way. SEL + SAVE undoes and redoes it | P1 |
| TE-16 | **CHOPPERS**, the page left of HIGHWAY (§3.2, 16 Dec 2026): a game for one or two, two knobs a rider; what is caught is heard, the FX pads are gates, a rider can be banged off the road | P2 |
| TE-17 | **SHOTS / LOOPS** (§3.3, 16 Dec 2026): the pack's one-shots and overlay loops as a track: put in with the white keys, picked by their black keys or K1, changed, copied, cleared and undone like slices; a loop one block, seamless from round to round, off when its pattern is left | P0 |
| TE-18 | **BASS** (§3.4, 20 Dec 2026, `CH_BASS_SESSION`): the bass's notes a track, the accordion's last: a piano roll, put in with the white keys (the note picked with K1), picked, K1 NOTE, NUDGE, LENGTH, SEL + K4 away or copied, cleared and undone like slices; REC's LANES BASS; the overview's BASS row; HIGHWAY's bass line. docs/PRD_BASS.md §11 | P1 |
| TE-19 | **Every hit where it is** (20 Dec 2026): a pattern's slice keys play at their own ticks (`PF_EXACT`, the SDK's `brk_key_at_ctx`, sent ~24 ms ahead so each begins on its sample), not again at the SNAP as a hand's key: a hit on a 16th sounds on it (it sounded a slice late), and hits closer together than the SNAP all sound (a second one took the first one's place). A recorded down goes in at the tick it sounded on (the SNAP's point after the press); the takes before are moved there once (`rc_exact`: SEQ opening, a take's end, an overdub's start), so they sound as they did | P0 |
| TE-20 | **A hit's waveform at the timeline's scale** (20 Dec 2026): at one bar or closer a slice hit shows what it plays, in time, not the slice stretched over the block: held, its key's loop going round (LENGTH from START; PING-PONG, REVERSE, ONE SHOT), a dark seam where it starts again; let go early, only what sounded. A nudge's part has amber edges down the tracks; rows are named by number and role; an empty view says what a key does there | P1 |
| TE-21 | **The routes from power-on, kept** (20 Dec 2026): LAUNCH, ROUTE, HOLD and the CHAIN in the settings; ORDER walks bars 1-128 from power-on (before, the session followed each pattern's NEXT until SEQ was opened); a take ended while playing goes back to its first pattern | P0 |
| TE-22 | **Each pattern from the break's bar 1** (20 Dec 2026): a pattern's start, however it starts, sets the break's steps on from the transport's (`ed_align`; its first two steps already before the turn, `ed_align_ahead`), recording included | P0 |
| TE-23 | **The walk** (20 Dec 2026): SELECT walks, SEL + SELECT the track, as on every page; PLAY from the bar picked; the view back on the playhead once it reaches the bar walked to; a slot's blank bars said at pattern zoom (BAR n OF 8 - THE BREAK ALONE; on the map since TE-24) | P0 |
| TE-24 | **The map, and every slice's role** (22 Dec 2026, `CH_SEQ_MAP`): from pattern zoom in, over the open track, the session's 16 patterns (filled as far as they have bars) and the pattern's eight bars with the open track's events, the view framed, the playhead, the bar in words. A short pattern's blank bars are on it (`BREAK ONLY` where the ROUTE plays them, lit while it does), in place of the red box over the grid. The closed tracks are one line of tabs (in their colour where they have events), so sixteen rows keep their names. A slice is named with its role everywhere on SEQ (row, header, path, K1: `5 HAT`, `1 K+S`); one too quiet for the Slice Map is `GHOST`, a label only: nothing plays by it | P0 |
| TE-25 | **SESSION's piano rolls** (24 Dec 2026, `CH_SEQ_ROLLS`): in the overview SHOTS / LOOPS has a row a sound used in the session and BASS a row a semitone (an octave at the least), as SLICES has its sixteen; a loop and a bass note as long as they play. Only FX and AUTOMATION are a single line, lower than the rolls. The rows are the whole session's: the same at every zoom and page | P1 |
| TE-26 | **HIGHWAY's one-shots** (24 Dec 2026, `CH_HW_GEMS`; Laurens's pick of three, GEM, medium): a pack's one-shot is a cut stone spinning over the middle of the road, its shadow under it, its name over it (six bars or closer), its tail as long as it sounds; the slices pass under it. At the playhead it stops, lit, while the tail reels in, and bursts when it is over. One still sounding when the next begins stands beside the middle. Not on the rails any more; loops still are. CHOPPERS keeps the rails | P1 |

## 8. Decided (6 Dec 2026)

1. **MATHCORE goes completely**, nothing kept (§9).
2. **Packs carry sessions and talk MIDI** (§10).
3. **Chromatic shots listen on a MIDI channel and play**, and send on it (§10.3).
4. Still open: **velocity per hit** (RE-06, a small engine change): first version or later? Recommended: first version,
   since MIDI in brings velocity anyway.

## 9. MATHCORE out, everywhere

| Where | What goes |
| --- | --- |
| Firmware UI | `ui/mc.c` (EDIT's LIVE / LANE / SCENE, the chain), the K S H P letters on HOME's slices and split halves, the black keys' FILL kind, the GENERATOR / SEQ FILL knobs, the Quick Start's MATHCORE steps |
| Firmware engine | The scene player and lanes (`brk_mc_*`), the Slice Map and its roles (`brk_role_*`, roles in the bank), their settings bytes (kept as reserved, as before) |
| Recorder | `RC_MC_JUMP`, `RC_MC_START`, `RC_ROLE` no longer recorded; in old takes they are skipped on playback and dropped by the editor's next save of that pattern |
| MIDI in | Drum notes 36–46 (they played role slices) are freed: nothing plays them (the LAYER channel is the way to play the pack by notes) |
| Site / emulator | `site/mathcore.js`, the MATHCORE chunk in `chpk.js`, MATHCORE in snapshots and `fm1link.js` |
| Pack format | The MATHCORE / scene / chain / Slice Map chunks dropped from the format; old packs still install (unknown chunks ignored, as bank-v2 already does) |
| Hub | The MATHCORE editor, the pack builder's automatic Slice Map and scene presets, the MCP tools `mathcore_*` (13), the Slice Map in `sample_map` and `pack_overlay`/`pack_break_settings` fields about scenes or roles, the front page's MATHCORE feature |
| Docs | PRD_MATHCORE, PRD_MATHCORE_GROOVE archived; manual, site, tutorials updated; `tests/mc_live.sh`, `groove_*`, `mathcore.txt` removed |

Flash and RAM come back (the release notes say how much); the editor is paid for out of it.

## 10. Packs and MIDI

### 10.1 A pack carries sessions

| ID | Requirement | P |
| --- | --- | --- |
| PS-01 | A pack may hold **sessions**: recorded takes with their edits (the recorder's image: table and events, PAT2 / `RECS`), as a `SESS` chunk | P0 |
| PS-02 | The hub's pack builder takes a session **from the FM-1** (GETREC over USB), from a `.mid` file (converted to hits / pads / layer notes) or from another pack | P0 |
| PS-03 | Installing a pack with sessions: the installer asks whether they replace the FM-1's own recordings (default: keep yours; a snapshot keeps both ways safe) | P0 |
| PS-04 | The hub shows and edits a pack's sessions in the **same single view as SEQ** (the hub's editors look like the FM-1's screens): zoom, lanes, nudge, delete, quantise | P1 |
| PS-05 | MCP parity: `session_get`, `session_edit` (move / delete / add events, quant, bars, next), `session_from_midi`, `session_to_midi` | P1 |

### 10.2 The pack's MIDI arrangement in the editor

| ID | Requirement | P |
| --- | --- | --- |
| PM-01 | A pack's MIDI arrangement (PRD_MIDI_PACKS) shows in SEQ as a fifth lane **MIDI** (notes as ticks per channel), playing with the session from the same transport | P1 |
| PM-02 | On the device the MIDI lane can be muted (SEL + SELECT to it, K1 MUTE) and offset by bars; its notes are edited on the hub (PS-04) | P1 |
| PM-03 | A session can be exported from the device or hub as the pack's MIDI arrangement (a session recorded on the FM-1 becomes the arrangement other gear plays) | P2 |

### 10.3 Chromatic shots on a MIDI channel

| ID | Requirement | P |
| --- | --- | --- |
| CH-01 | **LAYER channel** (GLO, default 2, OFF possible; a pack may set its own): every note on it plays the pack's chromatic shot pitched from its root, with velocity and its ADSR, polyphonic as the chromatic voices allow; note off releases | P0 |
| CH-02 | Several chromatic shots in a pack: the shot picked on ARP plays, or the pack maps note ranges to shots (the builder sets the ranges) | P1 |
| CH-03 | Recorded into LAYER as chromatic notes (`RC_CHROM_DN/UP`) with SOURCE MIDI or BOTH | P0 |
| CH-04 | Sent out on the LAYER channel during playback and when played on the panel (MIDI OUT NOTES) | P0 |
| CH-05 | MIDI in on the LAYER channel does not also play slices (channels kept apart: GLO's channel for slices and pads, the LAYER channel for chromatic) | P0 |

## 11. Build order (proposed)

1. Firmware: MATHCORE out (one PR), flash measured.
2. Hub + MCP + pack format: MATHCORE out (one PR in choppah-hub), old packs checked to still install.
3. Firmware: the SEQ session editor (§2–§4), SEQ's TAKE / HITS out.
4. Recording: overdub, punch, loop overdub, MIDI in sources, velocity (§5, §6.1).
5. MIDI out of sessions and the LAYER channel (§6.2, §10.3).
6. Packs with sessions and the MIDI lane; the hub's session editor and MCP tools (§10.1–10.2).

## 12. Firmware view update (9 Dec 2026)

This section supersedes the stacked-lane layout and focus control in §§2–3. SEQ keeps its SESSION → PATTERN → BAR → EVENT zoom levels and three content views in fixed order: FX, SLICES and AUTOMATION. FX and AUTOMATION are event streams, not piano-roll parameter tracks.

At SESSION, show the full **128-bar timeline** by default: 16 fixed pattern slots, each reserving eight session bars. A pattern configured for 1, 2 or 4 bars plays only that duration; the remainder of its eight-bar slot is blank. An empty pattern slot also reserves its position, so later patterns never slide. The overview contains SLICES, FX and AUTOMATION activity rows, omitting any track with no recorded events. FX and AUTOMATION each occupy one shared row; event color and compact labels identify the individual pad or parameter. SELECT walks absolute session bars 1–128 (REC remains immediately before bar 1); white keys are the view's sixteen parts (§2): the patterns at 128 bars, 4, 2 and 1 bars a key closer in. ALGORITHM zooms from 128 to 64, 32 and 16 bars; the 16-bar view is eight page-aligned windows. SEQ zooms into the selected content view. Draw a guide at every bar and a stronger boundary at each pattern slot; do not draw horizontal track gridlines or beat subdivisions in this overview.

1. **FX** at the top. All effect-pad events share one time lane. Each event is a compact labeled block; overlapping/held events stack only as needed in temporary subrows. No permanent row is reserved for each effect or pad.
2. **SLICES** in the middle. The time grid follows slice order from bottom to top. It shows Slice Map role labels (KICK, SNARE, HAT, PERC; compact initials when a slice has multiple roles), never slice numbers; an unassigned slice's label stays empty. Labels and row colors follow the active break's Slice Map and refresh when a recorded break change takes effect. In stopped views, slices without events in the visible window fold away so the remaining slice waveforms and event blocks can grow vertically. An empty view keeps all 16 slices available. The playhead moves across time during playback.
3. **AUTOMATION** at the bottom. Break, tempo, FX, pad, slice, filter, generator, layer and other changes share one time lane. Each event carries a compact parameter-family label and its own color; simultaneous or overlapping events stack in temporary subrows. There are no permanent parameter rows.

The selected content view opens its body and the other headers compress around it. Its grid fills the body; the navigation line carries the absolute session bar at overview zoom and the selected pattern, bar, step and event at closer levels. Pattern headers show P1–P16; the 16-bar zoom also labels each bar and the page. **SEL + SELECT** cycles the open content view. At SESSION overview zoom, SELECT walks bars 1–128; at timeline zoom, SELECT walks events in the focused view, the viewport turning to the page the event is on. K4 defaults to **CLEAR TRACK**. Its tool menu also offers **CLEAR PATTERN** and **CLEAR SESSION**; **SEL + K3** cycles the displayed tool and **SEL + K4** runs it. CLEAR SESSION removes recordings from all 16 patterns. Track clears remove the selected content view's events from the current pattern.

**Presentation-only constraint:** the recorder event model, event timestamps, paired note/pad releases, playback ordering, overdub/punch behavior, save format and existing take compatibility remain unchanged.
