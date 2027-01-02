# CHOPPAH

CHOPPAH is a hands-on, break-first performance instrument for the M-VAVE FM-1. Load a recorded break, play its sixteen slices, reshape playback with performance controls, sequence sample events and perform through the effects. EDIT adds a separate monophonic bass instrument with six original engines: SUB, 808, REESE, ACID, FM and FOLD. Its notes land on the same SNAP grid as the slices, are recorded into the patterns and are edited on SEQ's BASS track.

**Shared brand and interaction base:** [CHOPPAH shared design system](https://choppah.app/hub/developers/#design-system). **FM-1 controls:** [FM-1 design-system extension](../../docs/CHOPPAH_DESIGN_SYSTEM.md). This manual explains the player workflow; they define the interaction and visual rules.

![CHOPPAH's slicer view while playing](img/screen-slicer.png "The slicer view")

---

## Contents

1. Install
2. The screens (and the screen reader)
3. Playing
4. The pads
5. Patterns and the sequencer
6. The FX chain
7. GLOBAL: connections, packs, pitch, reset (and the MIDI map)
8. The Slice Map: the break's kicks, snares and hats
9. The mixer
10. Pages and knobs
11. The control map
12. Saving
13. Troubleshooting

---

## 1. Install

**Try it first:** the emulator runs the same code in the browser, with sound, played with the mouse.

**Install:** open the install page in Chrome or Edge, connect the FM-1 by USB and press Install. While it writes,
the FM-1 says UPDATING and DO NOT UNPLUG: CHOPPAH's slice mark fills in amber with the bar. When it is done, the page
throws confetti. If the FM-1 runs M-VAVE's FM1 Open firmware, put M-VAVE's original firmware back first (M-VAVE's workbench, *Restore original*), then
install CHOPPAH.

![Updating: CHOPPAH's slice mark and the bar filling in amber, about a third written, and under it: go to choppah.app for packs](img/screen-updating.png "UPDATING")

## 2. The screens

At power-on CHOPPAH shows its mark, then the start screen: the loaded break drops in slice by slice while a light
runs through the buttons, they all flash as it completes, and PLAY blinks green. After two
seconds, or at once on any key, the **slicer view** opens. PLAY on the start screen also starts the break.

![The start screen](img/screen-start.png "The start screen")

The slicer view, top to bottom:

- **Header:** play or stop, the break's name (a split: both, "AMEN + THINK", alike; long names shorten to their
  first word), the pattern (P1–P16; "P2>" while P2 waits for the loop's end), and REC while recording. Tempo has
  its own TAP page; it is not repeated in the shared header.
- **Tabs:** the button you pressed (as printed on the panel), then the page's parts as tabs, the one you are on lit:
  the button again (or SELECT) goes to the next. On SEQ and FX the part edited shows at the right, "< SUB FX >".
  Opening a page, or turning to another part, says the same in the header for a moment: the button, then the part
  ("GLO PITCH", "SEQ SESSION", "FX SLOT 2 TREMOLO"). The tabs sit right under the header on every
  page, tap tempo's too.
- **The break:** its waveform, the slice markers, the slice sounding lit, the playhead.
- **HOME's parts, under the waveform**: a slim row of PERFORM, SPLIT and GEN, with LOOP added only while a pack break
  is selected. The open part is lit; an active split or pack break's loop is amber. The part open has
  the rest of the screen to itself: HOME is the main screen. **SELECT walks the parts** and their items (SPLIT's
  MAIN, B and BASS), stopping at the ends; **HOME** again opens the next. The tab bar shows the part open and
  "< AMEN >", the break: **ALGORITHM changes it**.
- **Slice blocks** (PERFORM, GENERATOR): sixteen blocks, one per white key, each with its slice's waveform. The slice
  sounding is lit and a little bigger; a key held is outlined; a dot marks a key with a loop of its own (§3, key loops).
- **GATE** (PERFORM K1): how much of every slice of the loop sounds. **OFF**, all the way up, is no gate. Turn it down and
  the slices get shorter; at **0 %** the break is silent but runs on, so you can play over it: the white keys, the rolls and
  SCRATCH sound as ever, and a key you tap plays to its end. Turn it up again and the break is back, in time.
- **Pads:** the eleven black-key pads, lit while held.
- **Knobs:** the page's four knobs and their values.

**Shared control rules.** Every page has four physical knobs, K1–K4, and their assignments are contextual. Read the labels on screen; never assume a knob keeps the same meaning on another page or tab. When a context has more than four meaningful parameters, its primary and **MORE** banks are available (EDIT's bass uses sections instead: SELECT walks them); each page uses its own page-specific bank control. The active bank always determines the K1–K4 assignments. The labels and values always describe the active bank. The shared footer greys both the label and value for explicit OFF, NONE, bypassed and unavailable states. Bypassed FX settings remain adjustable; OFF styling is not an automatic lock. Body-level indicators should follow the same distinction without dimming unrelated controls. The enable/bypass control remains available. A greyed control is not the same as a selected control or a parameter set to zero.

**The rules.** **ALGORITHM changes the break** on every page except SEQ (where it zooms the timeline) and FX (where it moves the slot along its bus); while the
SCRATCH effect pad is held outside SEQ, it becomes the record's jog wheel. Tempo is set on the dedicated **TAP page**;
its current value stays visible at the header's top right, labeled BPM or EXT when an outside clock owns it.
**SELECT is the page's menu**: it picks what you edit on the page (an FX slot, SEQ's bars and events,
GLOBAL's part, HOME's parts, ARP's black keys). **PRESETS never changes the break**: it picks the FX effect,
where a ROUTE source's send goes, or a pattern on the other pages; with SEL held it keeps the pattern action, except on
ARP where it selects the shown effect, loop or shot.
It no longer changes the break. **SEQ is the session editor and sample sequencer**: your recordings, the slices, the pack's one-shots and overlay loops, on one timeline (§5). **EDIT is the bass, SUBWAY** (§5, below). White keys play slices on performance pages, play the bass's scale on EDIT, edit events on SEQ, and tap tempo on ENV. **SEL +
PRESETS is the pattern on every page** but ARP (the shown key's effect, loop or shot). A page's button pressed again is its next part. **Hold SEL** to show the current page's combinations full screen with its shifted knob names and values; release SEL to return. **SEL + ENV** opens a feature guide
for the current page. It stays open as you navigate, describes each page and section, and closes in place when you press
SEL + ENV again. The guide is also advertised on the power-on screen. On FX,
**SEL + LFO** stores the master FX slot as A; make a change, then press SEL + LFO again
to swap between the stored A and the current B. The screen reader announces “A ACTIVE” or “B ACTIVE”.
Choosing a different FX slot stores a new A. Undoing an edit or moving FX slots invalidates the comparison; store A again to compare. The snapshot is temporary (RAM only) and is not saved by SAVE. **SEL + SAVE** swaps the last
supported edit back and forth (undo/redo): a master FX slot's settings, and on SEQ the last clear. The control map (§11) shows all of it at once.

### The demo

Leave CHOPPAH alone for a minute while it is stopped (three minutes while it plays: the break plays on) and it goes into
its demo, three scenes of forty seconds each, two minutes the round, in time with the tempo (with the break's own beat
while it plays):

![The demo: WILD RIDE twice, BARREL ROLL as it rolls, VORTEX and a snare's shockwave](img/screen-demo.png)

- **WILD RIDE:** a rollercoaster that builds itself as it goes, never the same twice: loops, corkscrews, spirals, hills,
  drops and turns. The break's slices lie on the track in their sixteen lanes, and the rider from CHOPPERS catches every
  one: it bursts. A gate a bar, named after a pad; CHOP on the snares.
- **BARREL ROLL:** the rider in a square tunnel, the slices on its four walls. Each snare rolls the tunnel a quarter turn,
  and CHOPPAH, cut in four, is thrown round with it.
- **VORTEX:** a tube of twisting rings rushing at you, each in the shape of a slice, its far end bending round to a glowing
  core. A kick jolts it, a snare sends a shockwave down it.

After 500 bars played, every other WILD RIDE is a **NIGHT RIDE**, under a moon ([the unlocks](#unlocks)).

The lights play along. WILD RIDE: the white keys show the slice caught and the next two, a light on the black
ones swings with the track, and they all flash on a snare.
BARREL ROLL: the four white keys of the wall the rider is on, the black ones swept as it rolls. VORTEX: two lights swirl
round the white keys, a snare runs outwards over the black ones. The buttons follow each scene too. Touch any key, button or knob and the page you left comes
back. That touch only ends the demo: it doesn't play a slice or start the break.

### Screen reader

CHOPPAH can read its screen aloud, for players who can't see it. Connect the FM-1 to a computer by USB, open the
[FM-1 Screen Reader](https://charlesvestal.github.io/fm1-reader/) in Chrome or Edge, and click Connect. The page
speaks with its own voice, or hands the words to your own screen reader (VoiceOver, NVDA, JAWS, TalkBack).

- When the reader connects, and whenever it asks, you hear the whole screen: the page and its part, the four knobs
  with their values, the break, the pattern, the tempo, and whether it is playing.
- A new page or part, a white key held (its loop, slice effect or EDIT bass note) or a black-key pad held is said once it
  settles: its name, then its knobs. Letting go of a key or pad says nothing.
- A knob says its name and value when it stops turning. Every message on the screen is said (saved, cleared, next
  pattern, next break), and PLAY says play or stop.
- Warnings are heard whole: an FX slot bypassed for overload, nothing to undo.
- While SEL is held, the reader announces the current page's combinations and shifted knobs. SEL + SAVE announces the recovered edit; SEL + LFO announces when A is stored or swapped.

The words CHOPPAH sends are spelled out in full (CMPLX is complexity, R16 is the 1/16 roll pad, 3/16 is three
sixteenths); the list lives on this site and costs the FM-1 no space. The reader page needs nothing installed.

## 3. Playing

| Control | Does |
| --- | --- |
| PLAY | Play / stop. HOME + PLAY: back to bar 1. **SEL + PLAY: SONG mode or PLAY mode** (§5) |
| White keys | Performance pages: slices 1–16, at the next snap point while playing or at once stopped; held: loop. EDIT: the bass's scale from its octave (OCT− / OCT+). SEQ: edit the selected session position. ENV: tap tempo |
| ALGORITHM | Next / previous break except on SEQ (timeline zoom); while SCRATCH is held outside SEQ: jog the record (§4) |
| ENV | **Tap tempo**, a page of its own (below) |
| SEL (held) | Full-screen combinations for the current page and its shifted knob assignments; release SEL to return |
| SEL + PRESETS | The pattern; on ARP, the shown pad's effect or loop / shot selection instead |
| SEL + SAVE | **Undo** the last change to a master FX slot; on SEQ the last clear (§5); again: redo |
| OCT− / OCT+ | Pitch in semitones (hold to go faster), as far as GLOBAL > SYSTEM's PITCH RANGE. Both: back to 0 |
| PRESETS | Its existing page-specific selection job; it no longer changes the break. SEL + PRESETS retains the pattern / object-selection actions |
| SEQ · REC | The session editor and sample sequencer; REC arms the recorder: everything played goes into the pattern (§5). SEL + REC: clear the pattern |
| EDIT | The bass, SUBWAY: sections ENGINE / TONE / ENV / MOD / MIX (SELECT walks, EDIT again the next); PRESETS the engine (SUB, 808, REESE, ACID, FM, FOLD); white keys its scale |
| MIDI notes | Notes 48–63 (C3–D#4) still play slices 1–16, including while EDIT is open; the bass has a MIDI channel of its own (GLOBAL's CHANNEL, K2); 64–74 (E4–D5) press black keys 1–11 (on HOME the performance pads, on ARP the effect pads; SEL + the note holds an ARP pad); 24–35 (C1–B1) pick the break; 36 a kick slice, 38 a snare, 42 / 44 / 46 a hat, 37 / 39 a perc one (the Slice Map's, §8). Any channel, or the one set on GLOBAL's CHANNEL part: the whole map is in §7, [MIDI map](#midi-map) |
| SELECT | The page's menu; on HOME its parts and their items (above). |
| ALGORITHM | On performance pages: next or previous break. On SEQ: timeline zoom. While SCRATCH is held outside SEQ: jog the record. The break bank is AMEN (The Winstons), DRUMMER (James Brown, Funky Drummer), THINK (Lyn Collins), APACHE (Incredible Bongo Band): 2 bars each; your own breaks come first ([Your own breaks](#your-own-break)) |
| MASTER | Volume |

### Your own breaks

<a id="your-own-break"></a>Beside the four built in, the FM-1 holds a **pack** of breaks of your own: up to sixteen.
Make it on the site's [Your breaks](https://choppah.app/breaks/) page, in Chrome or Edge on a
computer:

1. **Load a sample** of your own: a drum loop of whole bars, in any format the browser plays. Or pick one from the
   library (From the library): Cyberworm's sixty royalty-free Amens, each with its tempo and bars, and a search. The page guesses how many bars it is from its length
   (pick another number if it guessed wrong, or type the tempo), and you pick which two bars to use. A tempo under
   95 BPM is doubled when the sample comes in (a two-bar loop at 175 would otherwise be taken for one bar at 87.5);
   ×2 and ÷2 change it.
2. **Hear it chopped**: the page makes the break exactly as the built-in ones were made (levelled to match them, at
   22.05 kHz, sixteen slices snapped to the hits) and plays what the FM-1 will play. Play loops it, a slice or the
   keys 1–8 and Q–I play one slice, Chop rearranges the slices every bar, and the slider previews it at another
   tempo. **Place the slices yourself** if a hit is cut early or late: drag a slice's start on the waveform, and
   place it exactly in the close-up below (60 ms either side), or with ← and → (1 ms; Shift: 10 ms). Each move
   plays the slice. **Warp to the grid** tightens a loose loop: each slice's start becomes a warp marker, pulled
   onto its grid line (every slice an eighth apart), and the sound between is stretched or squeezed to fit, its
   pitch kept and each hit's attack untouched. Place the slices on the hits first, then warp; you go on moving them
   on the original, and hear and send the warped break. **Auto-warp** does both by itself: it finds the hits, puts
   each slice on its own, warps and listens to the result. A loop that is tight already, or has too few clear hits,
   stays as it is.
3. **Add it to the pack**, and make the next. **Add these to the pack** in the library adds every break the search
   shows (search "amen0", say, for Cyberworm's numbered ones). The pack lists them in the order the FM-1 will: rename
   one, move it up or down, hear it, take it out.
4. **Connect** the FM-1 by USB, **stop** CHOPPAH, and **send the pack**. A full pack takes about half a minute. The FM-1
   shows it arriving: RECEIVING PACK and the pack's name over a tunnel rushing at you, faster as the bar under the name
   fills (the white keys fill with it), then PACK LOADED, and the slicer with the pack's first. Touching the FM-1
   while it comes only hides the screen (the pack keeps coming; PLAY would stop it); if the send dies, it says PACK
   NOT LOADED after a few seconds.

The flash has **344 KB** for your breaks, in two banks (252 KB and 92 KB; the page lays the pack out over them and
shows how full each is). A two-bar break takes about 5,300 KB ÷ its tempo at the pack's **quality**: at 22.05 kHz,
as the built-in breaks, about ten breaks at 170 BPM; at 16 kHz a third more; at 11.025 kHz (duller) all sixteen.
The quality is for the whole pack; a break under 99.4 BPM is kept at a slightly lower rate still, to fit its two
bars. If the pack doesn't fit, the page says by how much.

On the FM-1 your breaks come **first** (ALGORITHM: yours, then the four built in), and the pack's first is **the
break CHOPPAH starts with** every time it is switched on. Sending a pack replaces the one there. Connected, the page
lists the FM-1's breaks; **Bring them here** puts them in the pack to hear, reorder, add to and send again, and
**Delete** takes them off (the built-in breaks stay). The pack also stays in the browser until you clear it, and
**Export** saves it as one file (.chpk: the breaks and all the pack's settings) to keep or share; **Import** reads one
back (an older .chb too). Your breaks stay through updates
of CHOPPAH, and RESET ALL keeps them. A CHOPPAH 1.4 or 1.5 takes one break: the page sends the pack's first.

### Packs: a break's own loop, the pack's colours and overlay (1.7)

<a id="packs"></a>A pack made in the **pack builder** (the [Pack builder](https://choppah.app/breaks/) page, also on
[choppah.app](https://choppah.app/), where the [pack hub](https://choppah.app/hub/) keeps and shares packs) carries
more than breaks, and CHOPPAH 1.7 plays all of it:

- **Each break's own loop**: a window of it (2 bars, 1 bar, ½ bar, ¼ bar, from any step) repeated over the two bars,
  so the loop, the generator and the sequencer play the window; its level, its pitch and swing on top of
  yours, its tempo, and slices marked by hand as kicks, snares, hats or percussion (over the Slice Map's own).
- **Its colours**: the screen in the pack's theme while one of its breaks plays; a built-in break brings amber back.
- **An overlay**: a longer loop (4, 8 or 16 bars; a bass line, chords, a vocal: the rest of the track the breaks came
  from) under its breaks, on the bars, with the tempo. It has its own fader on the MIXER (LOOPS), goes into the FX
  effects where ROUTE says (§9), slows with HALF and the TAPE STOP and stops with the transport; nothing
  else of the pads touches it. Under a built-in break it is quiet.
- **Its sound and its patterns** (1.11): the FX chain (every slot with its MORE and MOD pages, MB COMP's bands, the
  chain's wet, the DJ filter, the FILTER and DUB pads), the slices' set-up (each white key's loop and each slice's own
  effect, as a key held and FX set them) with the HOME pads' own settings, and the 16 patterns, the recorder's
  takes. When the pack comes in they are yours to play, change and SAVE; a pack without them leaves your
  own as they were. **Installing a pack that carries patterns replaces yours**: keep them first in a snapshot on the
  hub, or in a pack of your own (the hub's **Take sound and patterns from the FM-1**).

With a pack break selected, **HOME after GENERATOR** opens **LOOP**, its own loop to change on the FM-1. LOOP is absent
for built-in breaks; changing to one while LOOP is open returns HOME to PERFORM:

| Knob | Sets | |
| --- | --- | --- |
| K1 LENGTH | 2 BARS · 1 BAR · 1/2 BAR · 1/4 BAR | The window, repeated over the two bars |
| K2 FROM | STEP 1–32 | Where the window starts |
| K3 PITCH | −24 … +24 | Semitones, on top of the global pitch |
| K4 GAIN | −24 … +12 dB | Its level |

The break follows at the next bar (stopped: at once). **SEL + a knob** brings the pack's own back. SAVE keeps your
changes for that pack; the builder's **Pull the changes from the FM-1** (and its Send, when you send the same pack
again) takes them back into the pack. Built-in breaks play as they are.

### The split

<a id="split"></a>**HOME again** (after PERFORM) opens the SPLIT: two breaks in one loop.
Bar 1 is a bar of break A (the break ALGORITHM picks), bar 2 a bar of break B. White keys 1–8 are A's slices, 9–16
B's. B is played at A's tempo: its bar is repitched to the length of A's, as an old sampler would, so the two stay in
time whatever their own tempos. (Until 1.5.1 the split was GLOBAL's third part; until 1.9, HOME's third, after the GENERATOR.)

![HOME's SPLIT part: Amen in bar 1, Think in bar 2](img/screen-split-home.png "HOME: SPLIT")

| Knob | Sets | |
| --- | --- | --- |
| K1 MODE | OFF · BAR · BEAT · ROLES · PHRASE · ROULETTE | How A and B share the loop (below). Any mode but OFF turns the split on: the break becomes the two at the next bar (stopped, at once); the header shows both, "AMEN + THINK" |
| K2 BREAK B | Any break | The break in bar 2 (at first, the one after A) |
| K3 BAR A | BAR 1 · BAR 2 | Which of A's two bars plays |
| K4 BAR B | BAR 1 · BAR 2 | Which of B's two bars plays |
| SEL + K1 OPTION | the mode's own | BEAT's grid, ROLES' roles, PHRASE's bars, ROULETTE's bars (below) |
| SEL + K2 B TEMPO | FIT · KEEP PITCH · MIDDLE · B LEADS | FIT: B repitched to A's bar (the split as it always was). KEEP PITCH: B keeps its pitch, each of its slices put where its hit falls in A's bar (cut short where B is slower, a gap after where it is faster, the way a sampler's chops do). MIDDLE: both repitched halfway, the tempo between theirs. B LEADS: A repitched to B's bar: B's tempo |
| SEL + K3 B PITCH | −12 … +12 st | B alone up or down, its slices kept on their hits |
| SEL + K4 B LEVEL | AUTO · −12 … +6 dB | B's level against A's; AUTO matches the two |

While SEL is held, the foot names SEL's four knobs and their values; the panel shows B's settings all the time. In the SPLIT view, each half is marked **LIVE**, **SOLO** or **MUTED** (or **OFF**); a break change waiting for its bar line is marked **NEXT BAR**. The header still names the selected A and B breaks.

![SEL held on the SPLIT: the foot shows the option and B's tempo, pitch and level](img/screen-split-sel.png "SEL + the SPLIT's knobs")

**The modes.** BAR is the split as it has always been; the rest lay the same two bars out another way. Each change
comes in at the next bar (stopped, at once).

| MODE | Plays | SEL + K1 |
| --- | --- | --- |
| **BAR** | Bar 1 is A, bar 2 is B | — |
| **BEAT** | The two take turns inside the bar: bar 1 A B A B, bar 2 B A B A, each part a quarter (or a half, or an eighth of the bar) | 1/4 · 1/2 · 1/8 |
| **ROLES** | A drum swap: bar 1 keeps A's groove with B's hits of the role (its snares, say), bar 2 B's groove with A's. The roles are the Slice Map's (K S H P on the slice blocks) | SNARES · KICKS · HATS · KICKS + SNARES |
| **PHRASE** | The two bars in a phrase's order, bar by bar from PLAY: A A A B (the switch-up at the end), A A B B, A B A A, or seven of A and one of B | A A A B · A A B B · A B A A · 7 + 1 |
| **ROULETTE** | A new break B from the bank every few bars while it plays (never A, never the one playing); its name is shown when it comes in | 8 BARS · 4 BARS · 16 BARS |

![BEAT: the quarters of the two breaks taking turns](img/screen-split-beat.png "SPLIT: BEAT 1/4")

In every mode the place where A meets B fades out over about a millisecond, so the seams don't click. In PHRASE a key
still latches its bar (the phrase waits), and SEL + a key gives the bars back to the phrase.

![PHRASE A A A B, in bar 4: B](img/screen-split-phrase.png "SPLIT: PHRASE")

Playing a split:

- **PERFORM shows the two breaks**: with the split in, the top waveform goes and the parts' row moves up under the
  tabs; under it each half is one waveform as big as the screen allows (keys 1–8 on top, 9–16 below), drawn as the
  top one, on black: its slices ticked, each with its roles (K S H P), the slice sounding lit, a key held framed, its own playhead.
  A small label on its left names it ("A AMEN", "B DRUMMER") and lights while that half is latched; the other half
  dims to a quiet silhouette, though a slice that sounds in it (from MIDI or the sequencer) still lights amber.
- **A key latches its half.** Press a key of A (1–8) and from the next bar line the loop rounds bar 1 alone; a key of
  B (9–16), bar 2 alone. Switch between them on the fly: the change always waits for the bar line, so it lands in
  time. The loop's own slices (the pattern's, the generator's, RANDOM's) stay in that half.
- **SEL + a key** plays A then B again.
- **ALGORITHM changes the break of the bar looping alone**: with bar 2 latched it turns break B, otherwise break A. The new break comes in at the next bar, as any break change, and the latch
  stays, so you can keep one bar going and swap the break under it.
- **A key of each half held plays both, layered**: the second key loops on voices of its own over the first. One key
  a half: another key in the same half takes that half over, as ever. A key held while one of the other half is held
  doesn't change the latch. The pads (rolls, REVERSE's flip) work on the first key; the layer follows the
  tempo, HALF, REVERSE's speed, the tape stop and its own key's pitch.
- The waveform marks where B begins (amber) and names A and B (the half asked for in amber); the half not playing
  is dark, and a layer's slice is lit beside the key's.
- **The split view**: whenever a slice of each break sounds at once (the keys above, a quick press of each, or the
  same notes from MIDI or a pattern), on any page where the white keys are the slices, the key's view tears on a
  diagonal straight away: A's loop top left in amber, B's bottom right in orange, each lit as far as it has played.
  Every time a loop comes round its waveform jerks sideways and strips of colour tear across the whole screen for a
  moment. Let one key go and the other's own view comes back.

![Bar 2 (Think) alone: bar 1 is dark](img/screen-split.png "The split, bar 2 latched")

![A key of A held, a key of B layered over it: the split view](img/screen-split-layer.png "The split view")

- **INTERCHANGE**: once your FM-1 has played more than **2,500 bars** (GLO, SYSTEM: BARS PLAYED), the split view
  becomes two roads that swing round each other as they come at you, A's in amber and B's in orange, one over, then the
  other. A block is one time round the loop, in the shape of its waveform: short loops come thick and fast. The one
  sounding is the lightest, and its road kicks up as it comes round. The strips across the screen are gone. The split's
  bass gets a road too, in ice blue.
- **Pick your view.** With INTERCHANGE comes a choice: GLO, SYSTEM, **K3 SPLIT VIEW**. **CLASSIC** keeps HOME's two
  waveforms on the screen, both slices lit. **SPLIT** is the torn view above. **INTERCHANGE** is the roads. SAVE keeps it.

![INTERCHANGE, after 2,500 bars: both loops as roads](img/screen-split-roads.png "The split view: INTERCHANGE")

<a id="split-bass"></a>**The bass in the split.** SELECT past SPLIT's B opens its third part, **BASS**: EDIT's bass
(its engine and sound, §EDIT) played under one of the two breaks, in whatever mode the split is in.

![SPLIT's BASS: the bass under B's kicks, B ducked](img/screen-split-bass.png "HOME: SPLIT BASS")

| Knob | Values | What it does |
| --- | --- | --- |
| K1 FOLLOW | OFF · BREAK B · BREAK A | The break the bass plays under. It follows that break's audio wherever the MODE put it: a half in BAR, PHRASE and ROULETTE, its parts in BEAT, its swapped hits in ROLES; a latched half that isn't it, and the bass rests |
| K2 PLAYS | KICKS · HITS · HOLD · LINE | KICKS: a note on each of that break's kick slices (the Slice Map). HITS: one on every slice. HOLD: one note while it sounds. LINE: every slice the next of root, root, octave, fifth |
| K3 NOTE | C … B | The root, on EDIT's OCTAVE |
| K4 UNDER | FULL · DUCK · OUT | That break while the bass is there: as it is, 12 dB down, or gone (the bass takes the bar over: a drop) |

The bass plays only while the transport runs; STOP lets it go, and a bass key held on EDIT wins over it. Its notes are
recorded with REC like EDIT's (at their own ticks, not snapped: they follow the break), and while a pattern plays notes
of its own back the split's bass waits, so nothing doubles. It stays on its own MIXER fader and ROUTE row. The panel shows the two bars as
their slices, A's audio amber and B's orange, the followed ones lit (a dark middle for DUCK, hollow for OUT), the
bass's notes under them in blue, the playhead and the slice sounding.

![UNDER OUT: the bass takes B's bar over](img/screen-split-bass-out.png "SPLIT BASS: UNDER OUT")

While the split's bass sounds, **the split view takes it in**: the break's slice tears against the bass on the
diagonal, the slice top left in its break's colour, the bass bottom right in ice blue (its own sound, newest on the
right), with its note and engine. Each new slice jerks its side; each new bass note jerks the bass's and throws ice
strips across the screen. It stays a beat after the bass's last note, and shows on every page whose keys are the
slices (under the waveform on SPLIT, the whole area on PERFORM with the split in). A key or a pad held shows its own
view, and a slice of each break held shows the A + B view.

![The split view with the bass, under the waveform on SPLIT](img/screen-split-bass-view.png "The split view: the bass")

![On PERFORM: the whole area](img/screen-split-bass-perform.png "The split view: the bass on PERFORM")

Bar 1 and bar 2 share the one break buffer, so each half is a bar: a split holds two bars, as any break. Bluetooth
audio out (to headphones and speakers) was taken out to make room for it (v1.5).

### Tap tempo

**Tap ENV** to open TAP TEMPO, which takes the whole screen: the tempo on an LED display, a metronome swinging in time (its
bob lights on each beat, white on the bar's first; BEAT counts 1–4 while playing), this run's taps beside the display. Tap **ENV again** in time, or **any white key** (the keys flash on the beat). The tempo follows
from the second tap and settles as you go on (the average of the last eight taps); each tap flashes the display and
sends a ripple out from the metronome.
Hold **ENV** on any page for a temporary BPM view: **SELECT** changes whole BPM steps and **ALGORITHM** changes tenths. Release ENV to return to the page you were using.
Stop for 2 seconds to start a new count; a tap far off the pace starts a new count from the tap before it. **K1** sets
the tempo a BPM at a time, **K2** a tenth, **K3** halves it (left) or doubles it (right), **K4** is the
metronome's **CLICK** level, OFF (the start) up to 100 %: a short tick on every beat while playing, higher on the
bar's first, dry over everything (not through the effects), kept with SAVE. Following an outside clock,
it says EXT CLOCK and waits.

![TAP TEMPO: 160.0 BPM on the LED display, six taps, the metronome on the second beat, a tap's ripple](img/screen-tap.png "TAP TEMPO")

![A slice held](img/screen-held.png "Slice 10 held")

### Key loops

Hold a white key and it loops: a window that starts in its slice plays again and again in time, until you let go
(playing, the break carries on from there; stopped, it ends with the window). Held for a moment, the slice blocks
give way to **the key's view**: its window zoomed to the screen's width, the part this repeat has played lit (from
the right when it runs backwards), the playhead, the slice lines inside the window, this repeat's progress and a dot
for each repeat. A quick tap plays the slice once and keeps the blocks. On a screen with no waveform at the top (a
split on HOME, ARP, FX, the mixer, TAP) the key's view takes the whole screen, its waveform taller; held, it always
comes first: nothing else draws over it until you let go.

While the key is held, **K1–K4 set its loop**, for that key only (SAVE keeps them; a key with a loop of its own has a
dot on its block):

| Knob | Sets | Range |
| --- | --- | --- |
| K1 LENGTH | How long the window is, shown as music for this break | 1/8 of a slice … 16 slices (2-bar breaks: 1/64 … 2 BAR), with the jungle chops between: **3/16** after 1/8 and **3/8** after 1/4 (1.5 and 3 slices) |
| K2 PITCH | The key's own pitch, on top of OCT | −12 … +12 semitones |
| K3 START | Where in the slice the window starts | 0 … 94 % of the slice |
| K4 MODE | LOOP · PING-PONG (every other repeat backwards) · REVERSE · ONE SHOT (once, then quiet while held) | |

SEL while a key is held puts its loop back to one slice, no pitch, from the start, LOOP. With several keys held the
last one pressed loops; let it go and the lowest still held takes over. Pads still work on top: REV turns the loop
round, a ROLL takes it over while held (DOUBLE and GLITCH wait until the key is let go).

![A key held: a half-bar ping-pong loop](img/screen-keyloop.png "Key 5 held, 1/2 bar, ping-pong")

### Slice effects

Every slice can have an effect of its own, there whenever that slice plays: in the loop, from its key, in a roll.
Hold the key and press **FX**: K1–K4 turn from its loop to its slice's effect (FX again turns them back; the knobs
stay on the layer you left them on for the next key). A block whose slice has an effect shows its tag (LP, HP, CR,
DR, RM, EC, VB; LV for a level alone). SEL while held resets the layer shown.

| Knob | Sets |
| --- | --- |
| K1 EFFECT | OFF · LO-PASS · HI-PASS · CRUNCH · DRIVE · RING MOD · ECHO (throws the slice into the DUB) · VERB (throws it into the reverb) |
| K2 AMOUNT | How much: darker, thinner, crunchier, harder, the ring's pitch, the throw's level |
| K3 TONE | The filters' resonance, RING MOD's mix |
| K4 LEVEL | The slice's own level: accents, or ghost notes of single hits |

ECHO and VERB throw only that slice: put a DELAY (DUB) or a REVERB in the FX chain with its MIX low, and only the
slices you marked ring out, the classic dub throw. (Without a DUB in the chain, ECHO goes into the DUB pad's delay.)

![Key 5 held, its slice effect: LO-PASS at 80 %, level 80 %](img/screen-slicefx.png "A slice effect")

## 4. The pads

The black keys, left to right, act while held and combine. While a pad is held, the slice blocks give way to an
animation of what it does, and **K1–K4 tune that pad** (the foot shows its settings; SAVE keeps them). On a screen with
no waveform at the top (a split on HOME, ARP, FX, the mixer, TAP) the animation takes the whole screen, as a held
slice's loop view does, and nothing draws over it while you hold the pad. DUB always fills the area from 44–191 on
every page, covering the waveform while held; the waveform returns when DUB is released:

| Pad | Does | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- | --- |
| R8 · R16 · R32 | Roll from the next 16th | Rate (1/2, 3/8, 1/4, 3/16, 1/4T, 1/8, 1/8T, 1/16, 1/16T, 1/32, 1/32T, 1/64) | Decay: DOWN (each repeat quieter) or UP (a swell up to full) | Pitch a repeat: −12 … +12 semitones in tenths (0.1 a detent, 0.5 when turned quickly), up to three octaves in all | Level of the repeats (5–100 %: low for ghost notes) |
| REV | Reverse | Speed | | | |
| GLT | GLITCH: the bar cut into parts on the grid. CHROMATIC: the active slice played by the other 26 keys | Mode: GLITCH or CHROMATIC | GLITCH: grid. CHROMATIC: root | GLITCH: amount. CHROMATIC: scale | GLITCH: pattern. CHROMATIC: octave |
| HLF | HALF, DOUBLE, pitch-preserving STRETCH or S950 while held; let go, normal playback again (STRETCH: over its RELEASE) | Mode: HALF · DOUBLE · STRETCH · S950 | HALF: speed. DOUBLE: rate (x2, x3, x4). STRETCH: rate (x2 … x32). S950: ratio (25 … 2000 %) | DOUBLE: style, CHOP or SPEED. STRETCH: grain (10 … 80 ms). S950: D-Time (20 … 2000) | HALF: pitch (−12 … +12). DOUBLE: pitch (−12 … +12). STRETCH: time (OFF, 1/16 … 4 BARS); with SEL: release (OFF, 1/16 … 4 BARS). S950: Auto-D; with SEL: type (MONO, POLY) |
| STP | Tape stop; let go and it spins back up. In SCRATCH mode: the record under your hand (below) | Mode: TAPE (the tape stop) or SCRATCH | Stop time (beats) | Spin-up (16ths) | |
| GAT | Gate | Rate (1/8, 1/16, 1/32) | Length | | |
| RND | Random slices, by its MODE (below) | Mode: SHUFFLE, DRIFT or TWIST | Amount (the steps rolled) | Random pitch (0–12 semitones) | DRIFT: range (1–8 slices). TWIST: twist (0–100 %) |
| FLT | Throws the DJ filter | Target (LP … HP) | Resonance | Speed | |
| DUB | Throws the break into its own stereo dub delay; the echoes ring on. Its settings, line and tail are its own, whatever the FX chain holds | Preset (12, from CLASSIC DUB; `*` once edited) | Feedback (0–98 %) | Tone | Mix |

**STRETCH.** Set HLF's K1 MODE to STRETCH, then hold HLF. The break goes into slow motion and keeps its pitch: at 4×
the loop takes four times as long, and goes round as ever. A white key held goes on looping its slice, just as slowly,
and one pressed under the pad comes in as always. K2 RATE is how much, 2× to 32×. K3 GRAIN is the size of the pieces
it is made of, 10 to 80 ms: high rates get a robotic ring, and longer grains make it deeper and softer (KEEP LENGTH in
GLOBAL > PITCH uses the same grains). K4 TIME is how long it takes to get to the RATE: OFF is at once, 1/16 to 4 BARS
let the break slip away gradually, every doubling taking as long as the one before. All of them can be turned while
you hold the pad; let go and the break is back at its tempo, where it would have been. A pack's loops (the
overlay) and one-shots slow down with the break and keep their pitch, and so does the bass's LFO; the loops are back on
their bars afterwards. The patterns and the MIDI clock keep the tempo all along.

**RELEASE** is how it lets go. Hold HLF, hold SEL as well and turn K4: OFF is back at once, 1/16 to 4 BARS lets the
stretch fall back over that long. It drops to the break's own speed and bounces there twice, each time lower, and the
screen follows it until it is back. Press HLF again on the way and it goes on from where it is.

The screen zooms out as the stretch grows. The white frame holds the break as it was, every frame round it is twice the
stretch (X2, X4, X8 …), and the number at the top is the stretch you hear now.

![STRETCH held: the break in its white frame, sinking away as the wave stretches](img/pad-stretch.png "STRETCH held")

**S950.** HLF's fourth MODE stretches the way the old Akai samplers did, the metallic sound of 90s jungle. The break
plays at its own pitch, but short pieces of it are played again and again (or left out) to make it last longer. It has
its own settings and never touches STRETCH's:

| Knob | Range | |
| --- | --- | --- |
| K2 RATIO | 25 … 2000 % | How long the break lasts. 100 % is as it is, 400 % four times as long, 50 % twice as fast at the same pitch |
| K3 D-TIME | 20 … 2000 | How long a piece is, in samples. Short buzzes with a note of its own, long stutters |
| K4 AUTO-D | OFF · ON | Picks the D-TIME that suits the break, for the smoothest stretch. Turn D-TIME and it is yours again |
| SEL + K4 TYPE | MONO · POLY | MONO cuts hard between the pieces, POLY fades them into each other |

Keys, the pack's loops and one-shots stretch with it. The patterns and the MIDI clock keep the tempo. Let go and the
break is back at once, where it would have been.

The screen shows the tape flying off the head. White is new sound, amber is a piece played again, and the number says
which time you are hearing it. Every line is a splice.

![S950 held: the tape as a twisting ribbon, white where the sound is new, amber where it is played again](img/pad-s950.png "S950 held")

**GLITCH.** Hold GLT in GLITCH mode and the one-bar loop is cut into parts on the grid (K2: 1/16, 1/8 or 1/4),
and each part gets its own treatment: **STUT** repeats its first 1/32, **BUZZ** its first 1/64, **CRSH** crushes it,
**DOWN** and **UP** bend its pitch an octave across it, and **REV** plays it backwards. K4 PATTERN picks another, and
K3 AMOUNT sets how many parts are treated. It starts at the next part's beginning and follows the grid, so every
treatment lands on the beat; let go and the loop is back in phase at the next 16th. The screen shows the parts side by
side, each drawn as its treatment does it, its tag on top, and the one playing lit. K1 MODE switches between GLITCH
and CHROMATIC; the GLITCH pattern always spans one bar.

**CHROMATIC.** Set GLT's K1 MODE to CHROMATIC and hold GLT. The other 26 keys become a piano keyboard for the active
slice; the GLT key remains the mode switch. K2 ROOT, K3 SCALE and K4 OCTAVE tune it. Choose CHROMATIC, MAJOR, MINOR,
MAJ PENTA, MIN PENTA, BLUES or DORIAN. Notes are monophonic with last-note priority and loop while held. Releasing a
note lets its slice tail finish; releasing GLT restores the slice view. The animated keyboard marks the scale tones and
root, with a moving light sweep across the keys.

![Chromatic keyboard with a moving scale sweep](img/pad-chromatic.png "Chromatic keyboard")

**RANDOM.** Hold RND and each step rolls the dice (K2 AMOUNT: how many steps), with a random pitch up to K3's
semitones. K1 MODE says what the dice can do, and each mode has its own picture:

- **SHUFFLE** plays any slice. The screen is a roulette wheel: the slices round it as spokes, and on each roll the
  ball spins once round and slows into the new slice's pocket. The slice it landed on is drawn big at the right,
  raised or lowered by its pitch.
- **DRIFT** stays close to the groove: each roll moves 1 to K4 RANGE slices away from where the loop is (round the
  break's end, or inside the split's half when one is latched). The screen shows the slices along the bottom, the
  playhead where the loop would be, and an arc from there to the slice played, as high as the jump is far; the last
  few fade behind it, with the jump and how many of the last 16 steps were rolled.
- **TWIST** plays any slice and, K4 TWIST % of the time, twists it: **REV** backwards, **RPT** the last rolled slice
  again (a stutter), or **X2** two hits in the step. The screen is a slot machine: SLICE, PITCH and TWIST reels
  spin on a roll and stop one after another.

Steps that aren't rolled play the loop as it is (ON GRID).

![RANDOM in SHUFFLE: the roulette](img/pad-random-shuffle.png "SHUFFLE") ![RANDOM in DRIFT: the jumps](img/pad-random-drift.png "DRIFT") ![RANDOM in TWIST: the reels](img/pad-random-twist.png "TWIST")

**SCRATCH.** Set STP's K1 to SCRATCH and the pad becomes your hand on the record. Hold it and the break stops
under your hand, silent (a stopped record makes no sound). **Turn ALGORITHM** and the record moves with it: forward
plays the break forwards, back plays it backwards, as fast as you turn (a detent is half a 16th of the record; the
record glides between the knob's clicks). Flick it for a chirp, drag it slowly for the groan. **The other black
keys are the crossfader** while you hold STP: press one and the sound cuts, let go and it opens, so you can play
transformers and flares by hand (they don't do their own effect meanwhile). Let go of STP and the record spins back up
in the Spin-up time and lands on the beat: the loop counted on underneath. Stopped, the record plays where the break
was, and fades when let go. The screen shows the record from above: the break's waveform round it once, turning as it
turns, the part under the needle lit, the amber label's cue line on bar 1, the speed (`>` forwards, `<` backwards)
and the fader.

![GLITCH held: the bar's parts, each its treatment](img/pad-glitch.png "GLITCH held")
![HALF SPEED in DOUBLE: the loop folded into the width, racing past the playhead](img/pad-double.png "DOUBLE")
![SCRATCH: the record under your hand, ALGORITHM moving it](img/pad-scratch.png "SCRATCH")

![ROLL held: the caught slice repeating, each copy quieter, RATE / DECAY / PITCH on K1-K3](img/pad-roll8.png "ROLL held")
**CHOKE** (TAPE STOP's third MODE) mutes the break and plays a one-shot into the gap. Choose its shots on ARP: show a
shot and turn K4 BREAK to CHOKE, on as many as you like. Each press plays one of them at random, never the same one
twice running. While you hold it, turn ALGORITHM right for another shot, left for the same one again, or set K2 REPEAT
(1/4, 1/8, 1/16) to hit on the grid. K3 NEW SHOT: HIT draws a new shot for every repeat, PRESS keeps the one the press
drew. K4 SHIFT moves the repeats off the grid, early (−) or late (+), up to half a 16th; the press itself is always yours. With no shot at CHOKE the pad only mutes the break, and says so. On the screen two jaws shut on the break; every hit kicks them open. A take keeps the shots that sounded.

![TAPE STOP held: two reels slowing down](img/pad-stop.png "TAPE STOP held") ![DUB held: echoes marching out](img/pad-dub.png "DUB held")

## 5. Patterns and the sequencer

CHOPPAH holds **16 patterns**. Each is a **recording**: everything you play over the break, as you played it, and what
you put in by hand on **SEQ**. **PRESETS** picks the pattern (SEL + PRESETS on most pages); while playing, the next one
starts when the one playing ends (the header shows "P2>").

Until December 2026 a pattern also had three drum lanes (KICK, SNARE, HAT) on a page of their own. They are gone: drum
lanes in a pattern or a pack you saved before are silent. Put the same slices in on SEQ's SLICES track instead.

### SONG mode and PLAY mode

**SEL + PLAY** switches between the two, on any page, stopped or playing. The music never stops for it.

| Mode | What PLAY plays | REC |
| --- | --- | --- |
| **SONG** (the start setting) | The patterns, one after the other: your recordings, SEQ's session in its ROUTE | Records |
| **PLAY** | Only the break and what you play on it. The patterns stay where they are and nothing recorded is heard | Off: it says SONG MODE ONLY |

The header shows **PLAY** where the pattern's number is while PLAY mode is on.

![HOME in PLAY mode: PLAY in the header, where SONG mode shows the pattern](img/screen-play-mode.png "HOME: PLAY MODE")

Switching to PLAY works at once: a recording that was playing stops and your own settings come back, as with STOP.
Switching to SONG while playing starts the pattern from its top on the next bar. In PLAY mode you can still edit on SEQ,
you hear it in SONG mode; a nudge, a punch and SEL + REC's clear need SONG mode too. While REC is
on, the mode stays: end the recording first. SAVE keeps the mode.

### Recording

**REC** arms the recorder (the header shows REC). Stopped, **PLAY** starts the take; playing, it starts with the next
pattern. Everything you play goes in, at the moment you played it: every slice key down and up (so a key held loops
and a key pressed again reloops exactly as you did it), the pads, SCRATCH's hand, ARP's shots, its loops tapped or held
on and off, its effect keys held or latched, the split's half latched, MIDI notes, and
every knob you turn that is the sound (the gate, the DJ filter, the FX chain, a pad's or a key's settings, the tempo,
the break itself). A pattern is two bars (the break's length; SEQ's BARS changes it); when it ends, **the take runs
on into the next pattern**, so a long take fills pattern 1, 2, 3 ... **REC** again (or STOP) ends it, and the take's
last pattern leads back to its first: ended while playing, the session goes back to the take's first pattern when the
one playing ends, so you hear it again at once (ORDER then walks on from there; LINKS goes round the take). A take also keeps how CHOPPAH was set
when it began (the break, the FX, the pads, the filter ...), so it plays back as it was played whatever you changed
since; STOP gives you your own settings back. A take records over the patterns it runs into.

What you hear back is what you played: each event lands on the same audio block (5.8 ms) it landed on when you played
it, the finest the FM-1 has. A slice key goes in where it sounded (the SNAP point after your press), so SEQ shows each
hit where you heard it, and a pattern plays its hits at their own ticks: a hit you put in on SEQ sounds where it is,
however close to the next one, never waiting for the SNAP. **QUANT** (SEQ, on PATTERN: K3) moves the hits that much of the way to the nearest 16th as they play;
the recording keeps your timing, so turning it back gives it back. 16 patterns share room for about 1,900 events
(a key is two, a knob turn a few a second while it moves); SAVE keeps them all.

**SEL + REC** on any page but SEQ clears the whole pattern (on SEQ it is a punch). SEL + ARP shuffles the loop's slices
for now (record it to keep it). SAVE keeps all 16 patterns.

### SEQ: the session roll

**SEQ** opens on **SESSION**, a full 128-bar overview made from 16 fixed eight-bar pattern slots. Compact **SL**, **FX**, **SHOT**, **BASS** and **AUTO** rows show activity; empty tracks are hidden. Slices, one-shots and loops, and the bass are small piano rolls: a row for each slice, for each sound the session uses, for each semitone; effects and automation are a single line each. Shorter patterns leave the unused part of their slot blank, and empty slots keep their place. Bar guides divide the timeline, with stronger pattern boundaries and no horizontal track gridlines. The navigation line shows the selected **BAR n / 128**.

On SEQ, **ALGORITHM zooms the horizontal timeline**: the session overview narrows from 128 to 64, 32 and 16 bars. The 16-bar level is eight page-aligned windows; the page number is shown beside the zoom label. Further zoom opens the selected pattern and continues from its full configured length down through bars, beats and 16ths. One final detent
opens **SUPERZOOM**, which removes the page header, tabs, effect pads and their padding; the editor fills the display
above a compact K1–K4 label strip. The selected lane header adds `EDIT` so event-edit mode stays visible there.
The ruler labels bars at the visible scale, and slice events show their waveforms
once the view is at one bar or closer, at the timeline's own scale: a hit shows what it plays, in time. A hit held
long shows its key's loop going round (the key's LENGTH and MODE, §3), a dark seam each time it starts again; a short
one shows only what sounds before it is let go. A white key held (the nudge) marks the part going round with amber
edges down the tracks. Each slice row is named by its number and its role (`5 HAT`); an empty view says what a
white key does there. Each waveform uses a bright complementary accent against its slice bar, so it
stays distinct from both the fill and the black grid. The playhead stays in view when the active pattern is playing. On every other
page ALGORITHM keeps its break-selection job.

At SESSION overview zoom, SELECT stays in **SEL NAV** and walks absolute bars 1–128; REC is immediately before bar 1. Once the view zooms past a full pattern, SELECT changes to **SEL EDIT**: it selects the next event in the focused track, and the view turns to the page that event is on. The same mode applies when zooming deeper inside PATTERN or BAR; zoom back to a full-item view
to restore navigation. The selected event is highlighted and named in the breadcrumb. K1–K4 show its edit menu
(slice/pad, nudge, length, velocity/value); SEL + K4 deletes or copies it. Empty focused tracks offer ADD HIT.

![SEQ SESSION: overview layout reference](img/edit-zoom-overview.png "SEQ: SESSION OVERVIEW")
![SEQ SESSION: zoomed timeline layout reference](img/edit-zoom-4-patterns.png "SEQ: TIMELINE ZOOM")
![SEQ SESSION: selected pattern with SEL NAV](img/edit-zoom-pattern.png "SEQ: PATTERN NAVIGATION")
![SEQ EVENT: selected waveform with the contextual edit menu](img/edit-zoom-event.png "SEQ: EVENT SELECTED")
![SEQ EVENT: the next selected waveform](img/edit-zoom-event-follow.png "SEQ: EVENT FOLLOW")
![SEQ SLICES: close timeline with slice waveforms](img/edit-zoom-waveform.png "SEQ: WAVEFORM DETAIL")
![SEQ SUPERZOOM: multiple slice waveforms in the full-screen timeline above compact knob labels](img/edit-zoom-super.png "SEQ: SUPERZOOM")

#### HIGHWAY: the whole session as a road

Turn **ALGORITHM left past 128 bars** (or press **SEL + SEQ** on SESSION) and the page to the left of SESSION opens:
everything you recorded on one full-screen road, coming at you. There is nothing to edit here, only to watch and play.

- **The sixteen lanes** are the slices, each hit its waveform in its colour (kick amber, snare blue, hat green, the rest
  purple). The lane that sounds lights up.
- **The gates** are the FX pads: you drive through one for as long as it was held. A pad you hold makes one too, and does
  to the road what it does to the break: a roll jumps back, REV drives backwards, HLF crawls, STP brakes, DUB echoes.
- **A spinning stone** over the middle of the road is one of the pack's one-shots, its name above it when you are close.
  The tail behind it is how long it sounds. At the playhead it stops and lights up while the tail reels in, then it
  bursts. The slices pass under it; one still sounding when the next begins stands beside the middle.
- **The rails** on both sides are the automation and the loops, as high as the value.
- **A kick** bumps the road and flies at you; **a snare** lights up both sides.

| Control | On HIGHWAY |
| --- | --- |
| SELECT | Zoom, from 128 bars (seen from above) to 1, 1/2 and 1/4 of a bar: the closer, the faster it comes at you |
| SEL + SELECT | Move by bars, while stopped |
| ALGORITHM right, or SEQ | Back to SESSION |
| White keys, K1–K4, PRESETS, PLAY, REC | As on SESSION at 128 bars; what you turn shows at the bottom for a moment |

![SEQ HIGHWAY: the session as a road, the slices in their lanes, an FX pad's gate ahead](img/screen-edit-highway.png "SEQ: HIGHWAY")

#### CHOPPERS: a game for one or two

Turn **ALGORITHM left once more** and you are on the same road on a motorbike. Two knobs each: K1 and K2 are player 1, K3 and
K4 player 2.

**The goal:** catch the slices and stay on the road. The last one riding wins; alone, ride as long as you can. The title
tells you the rules, a card at a time.

1. **SELECT** sets the lives: 3, 5, 9, 15 or no limit. **PRESETS** picks who you ride against: the machine, or nobody.
2. Press **PLAY**, or just turn a knob: a bar of count-in and you ride your session, round and round (the plain break where you
   recorded nothing).

**Good**

- **Catch slices:** ride over one and it takes your colour and plays. A kick or a snare is 2 points, the rest 1. What nobody
  catches goes dark and is all but silent. Points you win light up your score in your colour with a large **+** beside it
  (catches in quick succession add up), a strip down your side of the screen and a ring round your bike.
- **Every 200 points is one more life.**
- **GAS** takes you up the road: you get to the slices first and they count up to four times, but you see them later. It
  runs down by itself, so keep turning.
- **Be the first through a gate.** An FX pad is a wall with an opening, and its effect hits the other one: a roll keeps throwing
  them back, REV swaps left and right, HLF halves their steering, STP stops them, GLT and RND throw them about, GAT hides
  them, FLT makes them miss. DUB is yours: two echoes that catch too. Alone, everything counts double for a bar.
- **Bang the other one off the road.** Steer into them side by side: the harder you steer, the further they fly. Over the edge
  costs them a life and gives you 10 points.

**Bad**

- **Into a wall, or off the road:** that costs you a life. Out of lives, the game is over.
- **Every 16 bars is a level:** the openings get narrower, and from level 4 every bar has a gate.

| Control | On CHOPPERS |
| --- | --- |
| K1, K2 | Player 1: STEER (a click, a lane), GAS |
| K3, K4 | Player 2: STEER, GAS. The first turn puts them in, also halfway through a ride |
| PLAY | A ride; again: enough of it |
| SELECT | On the title the lives; on a ride how far you see: 4 bars, 2, 1, 1/2 or 1/4: the less, the faster |
| PRESETS | Alone, or against the machine (it rides player 2 until someone turns K3 or K4) |
| SEL + PRESETS | Once the RACER is unlocked: who rides which bike. They look different and ride the same |
| White keys, black keys | The slices and the pads, for a third hand; the lights show the riders' lanes |
| ALGORITHM right, or SEQ | Back to HIGHWAY |

Your recording stays as it is, and REC does nothing here. Leave the page and the ride is over; the session plays on.

![CHOPPERS: the title, the goal in words, the lives and the riders](img/screen-choppers-title.png "SEQ: CHOPPERS, the title")
![CHOPPERS: two bikes on the road of slices, a gate ahead](img/screen-choppers.png "SEQ: CHOPPERS")

#### The white keys on SEQ

**The sixteen white keys are the sixteen parts of what you see**, each key under its column, so what a key is follows
the zoom:

| The view | One white key |
| --- | --- |
| 128 bars | a pattern, P1–P16 |
| 64 · 32 · 16 bars | 4 bars · 2 bars · 1 bar |
| a pattern of 8 · 4 · 2 bars | half a bar · a beat · an 8th |
| 1 bar (and BAR, EVENT) | a 16th |
| closer | a 32nd, a 64th ... |

In **SEL NAV** a key picks the place. In **SEL EDIT**, with SLICES open (SHOTS / LOOPS: below), the keys write the beat: an empty place gets a
slice, the one you used last; on a place with a slice, the first press picks it (stopped, you hear it, and it becomes
the slice the next empty place gets), a second press takes it out, and a third puts it back. **SEL + key** goes to a
place without adding or removing. K1 changes the picked hit's slice. On FX PADS and AUTOMATION the keys pick and remove, but add
nothing.

The lights show where the slices are: lit, a slice starts there; dim, the place picked (blinking when it has a slice);
playing, the playhead runs through them. When you arm REC the white keys play the slices again.

![SEQ: one bar, a white key a 16th, slices put in with the keys](img/screen-edit-keys.png "SEQ: THE WHITE KEYS")

At 128 bars, while stopped, white keys 1–16 select P1–P16. While playing, tap another pattern to queue its launch; tap that flashing
pattern again to cancel. The active pattern key stays lit, the queued key flashes, and patterns
with recordings or a place in a custom chain glow dimly. From 128 to 16 bars, hold SEL and tap white keys to add their patterns to a custom chain in
order; tap a marked pattern again to remove it. Chain positions appear in the pattern headers.

**Hold a white key to nudge**: the part of the session under it loops for as long as you hold it, the break and what you
recorded. How much depends on the zoom: the pattern at 128 bars, 4, 2 or 1 bars at 64, 32 and 16, and inside a pattern
half a bar, a beat, down to a 16th. If the playhead is already there it loops straight away; otherwise it comes in where
LAUNCH says, or sooner for a short part. **Let go and the session plays on in order**, in time with the bar. Keep the key
held and turn SELECT to take the part before or after. Stopped, hold a key and press PLAY to start on it. At 128 bars K3
**HOLD** sets how much of the pattern loops. An amber line marks the part, amber edges run down the tracks at its ends,
and its keys stay lit.

**PLAY on SEQ starts where you are**: at the bar SELECT or a white key picked (bar 40 is bar 40, not its pattern's
first), a slot's blank bars too; with a punch armed it starts at the pattern's top, for the pre-roll. Walk away while it
plays and the view stays on the bar you picked until the playhead gets there, then follows it again. A
short pattern's blank bars are on the map (below): **BREAK ONLY**, lit while the session is in them.

**The map** sits over the open track from pattern zoom in. The top line is the whole session, a block a pattern, filled as
far as it has bars. Under it are the pattern's eight bars with the open track's events: the white frame is the part you
see, the red line the playhead. The other tracks are the names under the grid, coloured where they have something. Each
slice has its number and what it is: **KICK, SNARE, HAT, PERC**, two at once as **K+S**, and **GHOST** for a hit too
quiet to be one of them.

**The ROUTE** (SESSION, K2) is how the session walks, from power-on, whether you've opened SEQ or not: **ORDER** goes
through bars 1 to 128, a short pattern's blank bars playing the break alone, then round to bar 1; **LINKS** follows
each pattern's NEXT; **CHAIN** the patterns you tapped with SEL held. LAUNCH, ROUTE, HOLD and the chain are kept with
your settings (SAVE). **Every pattern starts on the break's first bar**, however it starts: its turn, a launch (on an
odd bar, NOW or BEAT too), PLAY from a bar (the break where it is under that bar), a take recorded into it. A one-bar
pattern going round sits on the break's first bar every round.

![SEQ: one bar nudged at 16 bars](img/screen-edit-loop.png "SEQ: A NUDGE, A WHITE KEY HELD")

Zoom levels are **SESSION** (128 bars) > **PATTERN** (the selected slot's configured bars) > **BAR** (its 16ths) > **EVENT** (one recorded event). At those
closer levels, **FX PADS** and **AUTOMATION** each use one shared event lane: effect-pad events and parameter changes are
compact labeled blocks placed by time, with overlapping events stacked only as needed. No permanent row is reserved
for each effect or automation parameter. **SLICES** keeps its slice rows from bottom to top; while stopped, slices
without hits in the visible window fold away so the remaining waveform rows can grow taller. An empty view keeps all
16 slices available. The grids show beat guides without horizontal track gridlines. The open view uses the full track
body; the other three headers compress.

Slice labels give each row's number and its Slice Map role (`5 HAT`); multiple roles get compact K/S/H/P tags, and a slice
without a role shows its number alone. Labels and colors follow the active break's Slice Map, refreshing when a
recorded break change takes effect. SEQ zooms in and SEL + SEQ zooms out. **SEL + SELECT** chooses the open track: FX PADS, SLICES, SHOTS / LOOPS, AUTOMATION, BASS.

![SEQ SESSION: compact 128-bar overview layout reference](img/edit-roll-overview.png "SEQ: SESSION OVERVIEW")
![SEQ SESSION: queued P5 launch while P1 plays](img/edit-roll-launch.png "SEQ: QUEUED PATTERN LAUNCH")
![SEQ SLICES: Slice Map labels and role-colored rows](img/edit-roll-slices.png "SEQ: SLICES")

| Level | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| SESSION | LAUNCH: NOW, BEAT, BAR | ROUTE: ORDER, LINKS, CHAIN | HOLD: 1 BAR, 2 BARS, 4 BARS, PATTERN | FX: temporary master wet mix; **SEL + K3** picks COPY / CLEAR TRACK / CLEAR PATTERN / CLEAR SESSION, **SEL + K4** runs it |
| PATTERN | BARS: 1, 2, 4, 8 | NEXT | QUANT | TOOLS: DOUBLE, CLEAR TRACK, CLEAR PATTERN, BAKE QUANT, COPY; **SEL + K4** runs the selected tool |
| BAR | SHIFT: its events earlier or later | – | **SEL + K3**: clear or copy the bar | – |
| SESSION, REC item | SOURCE: BOTH, PANEL, MIDI | MODE: NEW, MERGE, REPLACE | LANES: ALL, FOCUS, SLICES, FX PADS, AUTOMATION, SHOT/LOOP, BASS | COUNT-IN: OFF, 1 BAR, 2 BARS |
| EVENT, slice hit | SLICE | NUDGE | LENGTH | VELOCITY; **SEL + K4**: delete / copy |
| EVENT, FX pad | PAD | NUDGE | LENGTH | **SEL + K4**: delete / copy |
| EVENT, one-shot | SOUND: another of the pack's | NUDGE | LENGTH | **SEL + K4**: delete / copy |
| EVENT, overlay loop | SOUND | NUDGE | LENGTH, a beat a detent | **SEL + K4**: delete / copy (after itself) |
| EVENT, automation | PARAM | NUDGE | – | VALUE for a setting; **SEL + K4**: delete / copy |
| EVENT, bass note | NOTE: a semitone a detent | NUDGE | LENGTH | **SEL + K4**: delete / copy |
| EVENT, empty place | ADD HIT (the slice used last); on SHOTS / LOOPS, SOUND: what a white key puts there; on BASS, NOTE | – | – | – |

#### SHOTS / LOOPS: the pack's one-shots and overlays

Turn **SELECT** one to the right of SLICES and the pack's own sounds are on the timeline: its overlay loops (L1–L4) and
its one-shots (S1–S16), a row for each one the pattern uses. With nothing in it yet you see all the pack has.

![SEQ, SHOTS / LOOPS: an overlay loop over the pattern, two one-shots above it](img/screen-seq-shots.png "SEQ: SHOTS / LOOPS")

- **Pick a sound:** its **black key** plays it and picks it, or turn **K1 SOUND** on an empty place. The black keys are
  ARP's here, with the pack's key map, so the strip shows L1, S1 and so on; the other black keys are ARP's effects. Its
  name is white in the list.
- **Put it in:** zoom in to **SEL EDIT** and press a **white key**. A one-shot goes in on that place. An overlay loop goes
  in as one block as long as it is, up to the pattern's end; the white key again takes it out.
- **Change it:** K1 another sound, K2 nudge, K3 length, SEL + K4 delete or copy, the same as a slice. A loop's length
  moves a beat at a time.
- **Record it:** the black keys you play on this track while REC is on go in as you played them.

A block is as long as its key is held. The thin line after a one-shot is how long it sounds. An overlay starts and ends
where its block does: blocks that touch run on without a gap, also when the pattern goes round, and launching another
pattern stops it. Overlays of the same GROUP (ARP, MORE K3) take turns, so only one of them sounds at once; give them
different groups, and raise LOOPS on GLO > VOICES, to hear two. Without a pack that has sounds the track says so.

#### BASS: the bass's notes

Turn **SELECT** past AUTOMATION and the bass is on the timeline as a piano roll: a row a semitone, each note a blue
block from where it starts to where it stops, its name in it. The notes HOME's SPLIT BASS played carry a small dot. On
the left: the Cs, and the note a white key puts in next, in white. The overview's BASS row sits between SHOTS / LOOPS and
AUTOMATION.

![SEQ, BASS: five notes played on EDIT, one picked](img/screen-seq-bass.png "SEQ: BASS")

- **Record it:** play the bass on EDIT (or let SPLIT BASS play it) while REC is on. Only BASS on REC's LANES records the
  bass alone; FOCUS with BASS open records it too.
- **Put a note in:** zoom in to **SEL EDIT**, turn **K1 NOTE** on an empty place to pick the note (stopped, you hear
  it), press a **white key**. The same key again takes it out.
- **Change it:** K1 its note, K2 nudge, K3 length, SEL + K4 delete or copy.

On HIGHWAY the bass is a line painted on the road, across it by pitch: low notes left, high notes right.

![HIGHWAY: the bass line on the road](img/screen-highway-bass.png "HIGHWAY: the bass")

**Clearing what you see: hold SEL, press LFO, press LFO again.** The first press asks: the part that goes turns red, with
how many events it is. The second clears it. Let go of SEL, or touch anything else, and everything stays. What goes is
what the view shows, so the zoom sets how much: 128 bars down to half a bar and closer. Which track goes is the one in focus; turn
SEL + SELECT to change it. From 128 to 16 bars the tracks include **ALL**: every track together. While it
plays the view stands still until you let go of SEL, so you clear what you were asked about. A hit that starts in the
view goes whole; one that only rings into it stays. Pattern lengths, links and a take's opening state stay too.

**SEL + SAVE brings it back**, and pressed again clears it again. It works on SEQ until you record or edit over the room the cleared
events left, start a pattern anew, or switch off.

![SEQ: SEL + LFO asks before it clears what the view shows](img/screen-edit-clear.png "SEQ: CLEAR THE VIEW?")

The CLEAR tools ask the same way: **SEL + K4** shows the part in red, the next turn does it (a quick spin counts as one
turn), and SEL + SAVE undoes it. CLR TRACK removes the open track's events from the whole current pattern. CLR PAT removes
everything in the pattern with its length and link; CLR SESSION does that for all 16 patterns. If the recording is too
full to undo one of those two, the question says **NO UNDO**. On BAR, SEL + K3 to the left asks for the bar. SESSION FX changes the whole-chain wet mix
temporarily and restores the saved mix when you leave SEQ. The SESSION route defaults to ORDER, which plays through all 128 bars one after the other, the blank bars as the plain break (a take that runs over several patterns plays without a gap), and from bar 128 to bar 1; LINKS follows the
saved NEXT choice for each pattern, and CHAIN follows the custom key order. While playing, SESSION and PATTERN follow
the playhead until SELECT is turned (the next PLAY follows again). A take's opening state isn't shown or edited.

#### Recording: the REC item, overdub, punch

SESSION's first item, left of P1, is **REC**: how the next recording goes. **Hold REC** for half a second on any page to open it. **SOURCE** is what is recorded: the panel,
MIDI, or both (what isn't recorded still plays). **MODE NEW** records a new take, as REC always has: REC, then PLAY
(or a MIDI Start from your DAW), and it runs on into the next pattern until REC or STOP. **MERGE** and **REPLACE**
overdub what is playing instead: press REC while it plays and what you play goes into the pattern under the playhead,
round and round the pattern, until REC again; MERGE adds to it, REPLACE takes out what was there in the lanes it
records, as the playhead passes. **LANES** says which lanes record (FOCUS: the lane in focus, so what you see is what
you record). **COUNT-IN** clicks one or two bars before the take begins. A take's opening state is never changed by
an overdub, and the knobs the playback turns aren't recorded as yours.

A **punch** records one bar (or, on SESSION, one pattern) and nothing else: frame it, **SEL + REC** (a red corner on
its pattern), then PLAY. It records from the bar's start to its end, MERGE or (in NEW and REPLACE) replacing what was
there, then plays on, the punch done.

MIDI notes 48–63 record as the slices **at their velocity** (a hit's block is as tall as it was played; K4 on EVENT
changes it), 64–74 as the black keys, the CCs and program changes as moves, on GLO's MIDI channel. The panel's keys
are full. GLO > CHANNEL's SEQ OUT (SEL + K1) sends what a pattern plays out again as notes.

![SEQ: the REC item, a new take with a bar's count-in](img/screen-edit-rec.png "SEQ: REC")

### ARP: effects on the black keys

**ARP** turns the eleven black keys into effect pads. The white keys keep playing slices, as on HOME, so one hand
chops while the other throws effects. Each black key holds an effect of the FX library (FILTER, CRUNCH, DRIVE, PUNCH,
FLANGER, RING MOD, TREMOLO, REVERB, DELAY, EQ, CLIP, BAND GATE, SHAPER; MB COMP stays the chain's), over everything that plays (the
break, the FX chain and its tails) before the limiter. Hold a key and its effect comes in (a 5 ms fade,
no click), let go and it goes; REVERB and DELAY stop taking sound in, so their tails ring out.

**SEL + a black key holds it** (HOLD, an amber line at its foot): it stays on until SEL + the key again, also on
the other pages, so you can play HOME's slices through it. Four effects sound at once: a fifth key takes the voice of
the oldest (a held one let go first; a latched one taken over lets go).

![ARP: four pads held, DRIVE shown](img/screen-arp.png "ARP")

**The screen is the eleven black keys**, as they lie under your hand. A key that sounds goes down and opens wide with its
picture; hold more and they share the room. The others are slim: their name, and how high their MIX is.

**The key pressed last is the one shown**: it stays open, its name and state (ON, OFF, HOLD) at the top, its parts (MAIN,
MORE, MOD) above the knobs. Turn **SELECT** to show another key without playing it. **SEL + PRESETS** puts another effect on it (on MOD:
the modulator's shape), **K1–K4** set it (as on the FX page, K4 its mix), **ARP again** steps its parts: MORE's extra
knobs and MOD's tempo-synced modulator work as on the FX page (§6): the picture moves with it.

| Black key | Effect at the start |
| --- | --- |
| 1 · 2 · 3 | FILTER: a resonant low-pass · a high-pass · a band-pass |
| 4 · 5 · 6 | CRUNCH · DRIVE · RING MOD |
| 7 · 8 · 9 | FLANGER · TREMOLO (a 1/16 gate) · EQ |
| 10 · 11 | DELAY (a send into the DUB) · REVERB |

SAVE keeps each key's effect and settings.

#### A pack's black keys (1.9)

A pack can put more than effects on the black keys: **what each key plays is the pack's**, set in the
[pack builder](https://choppah.app/breaks/). A key can be its **effect pad** (as above: every key a pack leaves
alone, and every key without a pack), one of the pack's **loops** (L1–L4: tap it and it comes in on its point and
stays, tap again and it goes; hold it and it plays while held, in time; SEL + the key: off at once), one of its
**one-shots** (S1–S16: a shout over the break, or a fill that cuts it while it sounds), or **nothing**. (A key in an older pack with a removed key-map type falls back to its effect pad.)
**The white keys are always the slices**, on ARP too. Pack pages and settings are under GLO > PACK; ARP remains the live performance page.

You see what a key plays before you press it: a **loop** has a ring and its waveform in deep amber, a **one-shot** an arrow
and its waveform in white, an effect just its name. Those keys glow on the panel too.

**A loop you start runs under the keys**: from the foot of its key into a lane across the whole screen, with its bars and
the playhead, so you always see where you are in it (NEXT BAR: it waits for its point). A second loop gets a second
lane (GLO > VOICES sets two loops at once). **Every one-shot you fire is marked on the lane** until the loop has gone
round, so you can hit the same spot again. K1–K4 edit the shown loop or shot (ARP again: MORE); an
empty key has nothing to turn.

| On a loop or a shot shown | |
| --- | --- |
| Loop: K1–K4 | LEVEL · FILTER (LP / HP) · QUANT (NOW, BEAT, BAR, LOOP: where a tap starts and stops it) · AUTO (on at PLAY) |
| Loop, ARP again (MORE): K1–K3 | BARS (its window) · FROM (the window's first bar) · **GROUP** (A–D: two loops of a group never sound together; latch one and the other of its group stops at the same point, like a clip launcher's column. At first each loop its own) |
| Shot: K1–K4 | LEVEL · PITCH · DECAY · BREAK (OVER it, or CHOKE: the break is silent while the shot sounds, and the CHOKE pad plays it) |
| Shot, ARP again (MORE): K1–K3 | MODE (ONE, GATE, LOOP) · GROUP (OFF, 1–4: a shot of the group cuts another) · QUANT |
| **SEL + a knob** | That setting back to the pack's value |
| **SEL + PRESETS** | Which of the pack's loops (or shots) this key plays: a key can play another of them, or the same as another key (the settings are the loop's or shot's own, whichever key plays it). Back on its own: the pack's again |
| **SEL + a loop's key** | The loop restarts from its bar 1 at the next bar (a drop) and stays on |

On an effect pad shown, **SEL + FX** sets what it works on: the whole **MIX** (as always), the **LAYER** alone (the
pack's loops and shots: a low-pass on the loops, the break untouched) or the **BREAK** (everything but the layer). The
header says > LAYER or > BREAK while it isn't the mix. (With the overlay routed through the chain, GROOVE's OVL
ROUTE, the chain's own sound on the layer stays in both.)

![ARP: a pack's black keys, two loops running under them, a shot and two effects open](img/screen-arp-keys.png "ARP keys")

They follow the tempo playing (stopped, they keep time by themselves). SAVE keeps the amounts and the knobs.

### EDIT: the bass, SUBWAY

**EDIT** opens the bass: one mono voice with six engines, played by hand from the white keys. It is not a bass
sequencer and does not change the selected pattern on SEQ. The whole screen is **SUBWAY**, a tunnel you fly down at
the tempo: every ring is drawn from the bass you just played, the tunnel bends toward the note, fogs with the tone and
closes in when the break's kicks duck the bass; a new engine flies at you through a gate with its name.

![EDIT's SUBWAY: REESE held, every ring drawn from its sound](img/screen-bass-subway.png)
![A new engine's gate down the tunnel](img/screen-bass-portal.png)
![MIX: the duck closing the tunnel on the break's kicks](img/screen-bass-duck.png)

- **SELECT** walks the sections **ENGINE → TONE → ENV → MOD → MIX** and stops at the ends; **EDIT** again goes to the
  next one, round. **HOME** (or any other page button) leaves.
- **PRESETS** picks the engine on every section: SUB, 808, REESE, ACID, FM, FOLD. Each keeps its own sound (TONE,
  ENV, MOD) when you turn to another and back. **ALGORITHM** changes the break, as everywhere.
- **White keys** play the scale from the octave: MINOR, PHRYGIAN, DORIAN or CHROMATIC (ENGINE's K3); **OCT− / OCT+**
  move the octave (C1–C4) here, not the break's pitch. The last key held sounds; with GLIDE on, a key pressed while
  another is held glides there without a new attack. Black keys keep their pads.

| Section | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| ENGINE | Engine | Octave | Scale | Glide (legato) |
| TONE | the engine's first | its second | its third | Drive |
| ENV | Attack | Decay | Sustain | Release |
| MOD | Rate (1/1 … 1/32, triplets) | Depth | Target (TONE, PITCH, AMP) | Shape (SINE, SAW, SQUARE, RANDOM) |
| MIX | Level (the MIXER's BASS) | Bus (DRY, or A to D) | Send | Duck |

TONE by engine: **SUB** SHAPE / OCT SUB / PUNCH; **808** DROP / DROP TIME / CLICK; **REESE** CUTOFF / DETUNE / RES;
**ACID** CUTOFF / RES / ENV; **FM** RATIO / INDEX / OCT SUB; **FOLD** FOLD / FOLD MOD / OCT SUB. MOD's wobble sits on
the tempo (an outside clock too) and runs free while stopped; its RATE, TARGET and SHAPE are greyed while DEPTH is OFF.

**In the mix.** The bass is a source of its own: the MIXER's LEVELS K4 is **BASS**, and ROUTE has a **BASS** row like
BREAK, LOOPS and SHOTS (LEVEL, BUS, SEND, DJ), so it can have effects of its own on a bus, share one, or stay dry (as it
starts). MIX's LEVEL, BUS and SEND are the same settings. **DUCK** pulls the bass down on every kick slice of the break (the
Slice Map's K) while it plays, back in about 150 ms. Everything is saved with SAVE and reset by RESET ALL. MIDI notes
48–63 still play slices; the bass plays on its own channel (GLOBAL > CHANNEL, K2 BASS CH).

**On the beat.** While playing, a note waits for the same **SNAP** as the slices (GLOBAL > PLAY, K3), and so does its
end: set SNAP to 1 BEAT and every note starts and stops on a beat. SNAP OFF, finer than a 16th, or stopped: at once.
**Recording**: with REC on, what you play goes into the pattern and plays back on the same grid; SEQ's **BASS** track
shows and edits it.

See [the bass, SUBWAY](../../docs/PRD_BASS.md) for the full spec, the SDK boundary and the hardware validation gates.

## 6. The FX chain

**FX** opens the master effects chain: six slots in series, the break (through its DJ filter) into slot 1, then 2,
3 and on to 6, then on to the DUB
pad's delay and the limiter. Each slot holds any effect (two of one are fine), with
three settings, a mix and a bypass, and more knobs on two more parts (MORE and MOD, below).

The six slots are shared out over four **buses**, **A** to **D**, and **MASTER**, which every bus ends in. The page has a
**tab for each**, with a mark for every effect on it. The line under the tabs says **what comes in** (BREAK, BASS, LOOPS,
SHOTS; BUS: another bus, or an effect's own sound) and where the bus goes. Under it are the bus's effects in their order: a
slot that is **on** and under the cursor is open, with its picture as it sounds now, its level in and out, its parts (MAIN,
MORE, MOD), and **two lines that say where its two halves go**: DRY, the sound that went in, and what the effect makes of
it. The last line is an empty slot, while one is left: PRESETS puts an effect in there.

![An effect open on a bus, on its MOD part](img/screen-fxchain.png "An FX bus")

| Control | Does |
| --- | --- |
| SELECT | Through the bus's effects and their parts (MAIN, MORE, MOD; an MB COMP its six), then on to the next bus |
| FX again | The next bus |
| PRESETS | The effect in that slot, through the library (EMPTY first); a new effect comes in on, at its own starting settings. On MOD: the modulator's shape |
| SEL + PRESETS | The pattern |
| K1–K3 · K4 | Its settings · its mix (on parts with those controls) |
| SEL + K1 BUS | The bus it is on |
| SEL + K2 FX TO | Where the effect's own sound goes: **IN LINE**, down its bus as usual, or **another bus, alone**: the sound that went in stays where it was. A bus that comes back round to this one is left out, so nothing can feed back |
| SEL + K3 DRY | OFF: the sound that went in stops here, and only what the effect makes goes on. What a bus of echoes wants |
| SEL + K4 | Its mix, on every part |
| SEL + FX | That slot on (it opens) / bypassed (it folds) |
| ALGORITHM, or FX held + SELECT | Moves that slot along its bus, and past its end onto the next (the order is the sound: DRIVE before a FILTER is not a FILTER before DRIVE) |
| ROUTE's MASTER K1 FX (and HOME's K3) | Every effect against the dry sound: fade them all in or out at once |

**Only the echoes, filtered:** put a DUB on A, where the break is; hold SEL and turn K2 to C. Put a FILTER and a REVERB on
C. The break stays as it was, and its echoes alone go through both.

A pack's own effects come in on bus A, all six in a line, with every source that isn't DRY.

| Effect | K1 | K2 | K3 |
| --- | --- | --- | --- |
| FILTER | Cutoff (30 Hz – 16 kHz) | Resonance | Mode: LP · BP · HP |
| CRUNCH | Bits (16 → 2) | Rate (44.1 kHz → 1 kHz) | Drive |
| DRIVE | Gain (×1 – ×30) | Tone (dark → bright) | Level |
| PUNCH | Amount (a drum-bus compressor; low MIX for parallel squash) | Attack (0.1 – 30 ms) | Release (20 – 500 ms) |
| FLANGER | Rate (0.02 – 10 Hz) | Depth | Feedback (−90 … +90 %) |
| RING MOD | Frequency (20 Hz – 2 kHz) | Spread (the right side higher) | |
| TREMOLO | Rate on the tempo (1/2 … 1/32, 1/8T) | Depth | Pan (0 tremolo … 100 % auto-pan) |
| REVERB | Size (short room … long hall) | Tone (bright … dark) | Pre-delay (0 – 60 ms) |
| DELAY (DUB) | Time on the tempo (1/16, 1/8, 3/16, 1/4, 3/8, 1/2, 1/8T, 1/4T; custom 0.1–80 ms; capped times shown in ms) | Feedback (0–98 %) | Tone (dark … bright repeats) |
| EQ | Low (a shelf at 120 Hz) | Mid (a bell; K4 is its frequency, 200 Hz – 5 kHz) | High (a shelf at 8 kHz) |
| MB COMP | Low amount | Mid amount | High amount (five more parts of its own: below) |
| CLIP | Drive (0 – +24 dB into it) | Knee (soft … hard) | Ceiling (0 – −12 dB) |
| BAND GATE | Threshold (−60 – 0 dB; STEP: the PATTERN, SLICE: the ROLE) | Key (the band it listens to, 40 Hz – 16 kHz) | Gates: ALL · BAND · BELOW · ABOVE |
| SHAPER | Attack (each hit's front, −100 … +100 %) | Sustain (what rings after it, −100 … +100 %) | Length (how long the front lasts, 2 – 60 ms) |

**EQ**'s bands go −12 … +12 dB, flat in the middle; its K4 is not a mix but the **mid's frequency**.

**MB COMP** is a 3-band (multiband) compressor, and the one effect with a page of its own (below). **CLIP** squares
the peaks off at its ceiling: soft rounds them, hard cuts them; below the ceiling it only adds its drive. MB COMP then
CLIP last in the chain is a loud master; CLIP before a FILTER is a fizzy one.

**BAND GATE** listens to an octave around its KEY. MAIN keeps THRESH, KEY, GATES and MIX together; K1 changes to
PATTERN on STEP and ROLE on SLICE. **GATES** chooses ALL, BAND, BELOW or ABOVE; the unaffected sound passes. MORE
holds RANGE, ATTACK, RELEASE and TRIGGER. LEVEL opens above the threshold, holds for 10 ms and closes 3 dB below
it; DUCK closes while the band is loud. STEP opens on a pattern's 16ths (1/4, 1/8, 1/16, OFFBEAT, OFF 16,
BACKBEAT, TRESILLO, SKIP) and SLICE opens on the break's KICK, SNARE, HAT or PERC hits. New slots start at −40 dB.
On FX, BAND GATE uses MB COMP's full detail layout with its bus's slots above it. The upper graph marks the keyed
octave on the closed frequency response; the three lower panels show the live input against THRESH (or the selected
pattern / role for STEP / SLICE), which frequency region GATES, and the envelope as it releases down to RANGE. RANGE
stays on MORE with ATTACK, RELEASE and TRIGGER.
STEP also shows its pattern; SLICE shows its role. Gate the hats' band on OFFBEAT for a chopped shuffle, choke the
kick's low end on SLICE KICK+SNR, or put MOD's ENV on its threshold.

**SHAPER** is a transient shaper made for breaks. ATTACK turns each hit's front up or down, SUSTAIN what rings after it,
LENGTH says how long the front lasts. It has no threshold: it goes by how fast the level moves, so a ghost note is
shaped as the snare is. It comes in tightening a break: ATTACK +40 %, SUSTAIN −30 %, 12 ms. SUSTAIN far down makes a dry,
chopped break; SUSTAIN up brings out the room and the ghosts; ATTACK down puts a break behind a lead. A long LENGTH
(30 ms on) adds body, a short one only click. CLIP SOFT, on MORE, rounds the new peaks off under full scale. Put it
before DRIVE, CRUNCH or MB COMP, not after them.

![BAND GATE on MASTER: full detail view, keyed band, live threshold meter, gate scope and release contour](img/screen-bandgate.png "BAND GATE")
![BAND GATE MORE: RANGE, ATTACK, RELEASE and TRIGGER](img/screen-bandgate-more.png "BAND GATE MORE")

![SEL held on FX: the slot's bus, where its own sound goes, its dry sound, its mix](img/screen-fx-six.png "SEL on FX")

**DELAY** in the chain is **DUB**, a stereo ping-pong dub delay: the echoes bounce left, right, left, each darker.
Its parts are PRESET, CORE (TIME, FEEDBACK, TONE, MIX), COLOR, MOTION and UTILITY. PRESET is first. Its body is the
live echo visual over the whole of the DUB's view, with the selected sound's name on it (CLASSIC DUB first; `*` once
edited) and the visual in that sound's own colours; **K1** picks a sound, and its value shows the full preset name on
the left, under the knob's name. **K4** sets MIX on PRESET as well as CORE. K2–K3 are inactive. On CORE, turn TIME below 1/16 for stepped short times from 80 ms down to
1 ms. The PRESETS encoder keeps cycling the slot's effect like it does for
other FX slots, and **SEL + PRESETS** still picks the pattern.
Its MIX is a send, as DELAY's always was: the sound passes untouched, MIX is how much of it goes into the echoes, and
the echoes come back at full. The chain plays **one DUB**: a second DELAY passes the sound on (`OFF: ONE DUB`); turn
PRESETS to change its effect. If one DUB is active, trying to add DELAY in another slot skips over DELAY. The slices'
ECHO and the black keys' DELAY throw into it; with no DUB in the chain they go into the DUB pad's own delay. The chain's DUB and the DUB pad have a fixed
half of one delay memory each (about 0.34 s): at 170 BPM up to 3/16 (and 1/8T) fits; a longer time is capped, and K1
(or the pad's picture) then shows the time it plays in ms. Neither ever moves or cuts the other's echoes. DRIVE
roughens the repeats without making them louder, so every echo dies away unless FREEZE holds the loop as it is.
The FILTER sits in the feedback: the first echoes pass it by, and each round after is darker (LOW-PASS) or thinner
(HIGH-PASS).

With DUB open, the six FX slot summaries fold into the same compact strip used by MB COMP, leaving the full lower
screen for the effect: its tabs (PRESET, CORE, COLOR, MOTION, UTILITY) above the live echo visual. The folded strip
keeps the DUB's own line: its preset number, its `*`, HOLD and `OFF: ONE DUB` (where the slot's mix would be).

![DUB PRESET: the live echo visual with the sound's name on it](img/screen-fx-dub-preset.png "DUB PRESET")

![DUB CORE: time, feedback, tone and mix](img/screen-fx-dub-core.png "DUB CORE")

![DUB COLOR: drive, width and filter](img/screen-fx-dub-color.png "DUB COLOR")

![DUB MOTION: modulation and stereo feedback](img/screen-fx-dub-motion.png "DUB MOTION")

![DUB UTILITY: input and output safety](img/screen-fx-dub-utility.png "DUB UTILITY")

**REVERB** is a plate (after Dattorro's design: diffusers, then a modulated stereo tank): its MIX is how much reverb
goes over the dry sound. The tail rings on after STOP. There is one: a second REVERB slot passes the sound on. Put it
late in the chain to reverb the effects before it, or early to crunch or drive the reverb itself.

The chain starts empty: PRESETS puts an effect in the slot under the cursor, switched on. SEL + FX bypasses it.

STOP fades the break out at once (a white key held keeps looping); the reverb's and the dub delay's tails ring on.

### Each effect's view, MORE and MOD

Every effect (but MB COMP, which has its own page, below) has **MAIN**, **MORE** and **MOD** parameter banks. In the current firmware, SELECT moves between the banks and the active bank is named in the tab row. The design-system target is to show MAIN and MORE together so extra controls are discoverable without leaving the page. K1–K4 address the active bank, and labels/values change with it. K4 remains the slot mix where no fourth MORE parameter exists; effects with a fourth extra parameter use that control instead. The tab row names the active part (`< FILTER MOD >`), and the open slot shows it lit.

The picture above follows the sound as you turn:

- **FILTER, FLANGER:** the response from 20 Hz to 20 kHz (the cutoff and resonance; the flanger's comb sweeping as
  it plays). **EQ:** its three bands, ±12 dB about the middle line.
- **DRIVE, CLIP, CRUNCH:** a tone through it, the clean tone grey behind: rounded, squared, folded, stepped.
  **PUNCH:** two hits, their peaks held down. **SHAPER:** two hits' levels, as they
  came dotted. **RING MOD:** the tone times its carrier. **TREMOLO:** a tone under two
  of its cycles.
- **REVERB:** its decay over 3 s (0 to −60 dB), the pre-delay a gap. **DELAY:** its echoes, left up and right down,
  each quieter by the feedback.

On MOD the picture is the modulator's cycle, with where it is now (the white dot), what it moves and its shape;
beside the picture, the effect's level in and out.

![EQ's MORE part: the low shelf moved up, a wider mid](img/screen-fx-more.png "MORE")

| Effect | MORE K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| FILTER | Drive into it | Slope: 12 · 24 dB | Spread (the right's cutoff higher: a stereo filter) | |
| CRUNCH | Tone (a low-pass after it; OFF at full) | Dither (noise under the steps) | | |
| DRIVE | Shape: SOFT · TUBE · HARD · FOLD | Bias (lopsided: even harmonics) | Low cut before it (OFF … 800 Hz) | |
| PUNCH | Ratio (1.5:1 … 20:1) | Make-up (+0 … +12 dB) | SC HPF (the lows don't pump it; OFF … 300 Hz) | |
| FLANGER | Delay (where the sweep starts, 0.2 – 2.7 ms) | Spread (the right's phase, 0 – 180°) | Sync (OFF, or the sweep on the tempo: 4 bars … 1/4) | |
| RING MOD | Wave: SINE · TRI · SQUARE | Mode: RING · AM | | |
| TREMOLO | Shape: SINE · TRI · SQUARE · SAW | Smooth (the edges rounded) | | |
| REVERB | Width | Low cut into it (OFF … 600 Hz) | Mod (the tail's wobble) | Diffusion |
| DUB COLOR | Drive | Width (mono … full ping-pong) | Filter in its loop (OFF · LOW-PASS · HIGH-PASS) | Cutoff |
| DUB MOTION | Mod rate | Mod depth | Feedback pan | Freeze (holds the loop) |
| DUB UTILITY | Safe (feedback held under 95 %) | Input | Output | Duck (the echoes duck under what plays) |
| EQ | Low shelf's frequency (40 – 400 Hz) | Mid's Q (0.3 – 4) | High shelf's frequency (2 – 16 kHz) | Level (±12 dB) |
| CLIP | Bias (lopsided) | Output (−12 … 0 dB) | | |
| BAND GATE | Range (0 – −60 dB) | Attack (0.1 – 30 ms) | Release (5 – 1000 ms) | Trigger: LEVEL · DUCK · STEP · SLICE |
| SHAPER | SC HPF (what it listens to starts here: OFF … 300 Hz) | Output (−12 … +12 dB) | Clip: OFF · SOFT | |

Every MORE knob starts where the effect always was, so a saved sound plays as it did.

| MOD | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| | Rate on the tempo (4 bars … 1/16, 1/4T, 1/8T) | Depth (OFF in the middle; left moves it the other way) | Target: the effect's K1, K2, K3 or MIX | The slot's mix |

**PRESETS** on MOD turns its shape: SINE · TRIANGLE · SAW · RAMP · SQUARE · S&H · ENV.

**ENV** follows the effect's own input: the louder the break hits, the further it moves (a filter that opens on
every snare, a drive that bites on the kicks). **S&H** jumps to a new random place each cycle. The foot shows the
setting it moves as the modulator leaves it.

### MB COMP

The break is split into a low, a mid and a high band (by default at 200 Hz and 2.5 kHz), each pressed on its own and
added back together; with nothing pressed the bands add back up to the sound untouched. With the cursor in an MB COMP
that is on, the slots fold to six short lines at the top (two columns of three) and the rest of the screen turns into the compressor:

- **Above:** its six parts as tabs, then the spectrum from 20 Hz to 20 kHz in the three bands' colours (low red, mid
  amber, high blue). The filled shape is what the sound goes through right now: a band being pressed **dips**, a band
  turned up with GAIN stands above the 0 dB line, and the dotted line shows where it would be with nothing pressed.
  The splits are marked with their frequencies.
- **Below:** each band's curve, input across and output up (−48 … 0 dB): flat at 1:1, bending at the threshold, the
  knee rounding the bend. The white dot is the band's level, riding the curve as the break plays. Beside it, the
  band's level in (the threshold marked white) and its reduction hanging from the top in amber, its peak held for a
  second. On the right, the ratio, the threshold and any gain as they act now; at the top, the reduction in dB.

![MB COMP on AMOUNT: the low pressed 8:1, its reduction a dip in the spectrum](img/screen-mbcomp.png "MB COMP")

**SELECT** steps through the six parts, then on to the next slot; FX again jumps straight to the next slot (on its
first part). The tab bar names the part: `< MB COMP LOW >`.

| Part | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| AMOUNT | Low amount | Mid amount | High amount | Mix (parallel: the pressed sound against the dry) |
| LOW · MID · HIGH | Threshold (−48 … 0 dB) | Ratio (1:1 … 20:1, LIMIT) | Attack (0.1 – 100 ms) | Release (10 – 1000 ms) |
| GAIN | Low gain | Mid gain | High gain (each −12 … +12 dB) | Solo: OFF, LOW, MID, HIGH |
| X-OVER | Low split (40 – 800 Hz) | High split (1 – 12 kHz) | Knee (hard … 12 dB soft) | Output (−12 … +12 dB) |

The **amounts** are the knobs to ride while playing: each takes its band from untouched (OFF) to its own threshold and
ratio, and the foot shows the ratio it reaches. The band parts set where full amount lands: by default −30 dB and
8:1, the low slow (10 ms in, 150 ms out), the mid at 5 / 100 ms, the high fast (2 / 60 ms). Half of a band's
reduction at full scale is made back up by itself; GAIN adds or takes away more after it. **Solo** plays the one band
alone, with no dry sound under it, to hear exactly what it holds while you move the splits. The page outlines the band
whose part you are on.

![MB COMP's LOW part: threshold −36 dB, 16:1, a 3.3 ms attack](img/screen-mbcomp-band.png "MB COMP LOW")

![MB COMP's GAIN part with the low soloed: the rest of the spectrum falls away](img/screen-mbcomp-solo.png "MB COMP solo")

## 7. GLOBAL: connections, pack, pitch, system

**GLO** opens the GLOBAL page. Its four sections are the tabs under the header: CONNECT, PLAY, SYSTEM and PACK. The open
section's parts are the line under them, the one you are on underlined.

| Section | Its parts | |
| --- | --- | --- |
| **CONNECT** | MIDI · CHANNEL · MIDI IN | The ports and the clock; the break's, the bass's and the pack's channels and what goes in and out; what your gear sends, what it does, and your controller's own knobs (the whole [MIDI map](#midi-map)). |
| **PLAY** | PITCH · VOICES | Keep length or speed, the grain and the snap; the pack's layer voices. |
| **SYSTEM** | | PITCH RANGE, DEBUG, SPLIT VIEW (once unlocked), USB AUDIO (SEL + K3), RESET ALL, the version, the battery, the audio's load, the bars it has played. |
| **PACK** | pack sections and items | The pack's pages and settings; SELECT walks items and SEL + SELECT changes the selected item's part |

**SELECT** walks every part in that order (MIDI, CHANNEL, MIDI IN, PITCH, VOICES, SYSTEM, PACK) and stops at the ends;
**GLO again** opens the next section. In PACK, SELECT walks its section and item list, SEL + SELECT changes the
selected item's part, and K1–K4 edit it. Press ARP from GLO > PACK to return to the live key-performance page.
ALGORITHM changes the break here, its name in the header. The swing that GLOBAL used to have is the
MIXER's GROOVE ([§9](#9-the-mixer)).

![GLOBAL's CONNECT > MIDI, following a clock over USB](img/screen-global.png "The GLOBAL page")

### GLO > PACK (the pack settings)

When a pack is on the FM-1, use **GLO** to reach PACK (from another page, press GLO four times); after a pack loads,
the FM-1 opens PACK automatically. The live black-key performance controls stay on ARP. **A pack is on as soon as it
comes in**, and it stays the FM-1's whatever break plays, a built-in one too: its colours, its pads on the black keys
and its overlay under the break. Its overlay (L1) starts by itself when PLAY starts, no key needed.

PACK is an **accordion**, like the FX page: everything the pack brings, one section under another, each folded to a
slim line with its count, its name and a small live picture of it (the theme's colours, the loops playing, the shots
and pads lit as they sound, the slice that sounds). The section under the cursor is open where it stands, laid out for
what it holds:

| Section | Open, it shows | Its items, its parts | K1–K4 |
| --- | --- | --- | --- |
| **PACK** | Its name large in its colours, who made it, its theme, what it holds | one | ACTIVE (the whole pack on or off: off is the FM-1's own colours and pads, no loops, no shots) · THEME · AUTO (L1 from PLAY by itself) |
| **THEMES** (two or more) | Each theme as a tile of its eight colours, the one on marked | each theme | USE: turn right, this theme on |
| **LOOPS** | Each loop on a row: its key, name, its bars with its window lit and where it plays, and its state (LATCH, NEXT, AUTO, its quantise) | each loop · MAIN, MORE | as on its black key: LEVEL FILTER QUANT AUTO · BARS FROM GROUP |
| **SHOTS** | Each shot on a row, lit as it sounds: its mode, CUT, its level | each shot · MAIN, MORE | as on its black key |
| **FX PADS** | The eleven pads (lit while on, latched underlined), the cursor's effect drawn as it sounds, its mix and TARGET | each pad · MAIN, MORE, MOD | the pad's own, as the FX page; **SEL + PRESETS** its effect |
| **SLICES** | The break cut at its sixteen slices (the one sounding lit, a slice effect marked), the cursor's framed | each white key · MAIN, FX | LENGTH PITCH START MODE · EFFECT AMOUNT TONE LEVEL |
| **PATTERNS**, **MIDI** | What the pack recorded, read only | each one | – |

**SELECT walks** every item of every section, top to bottom. **SEL + SELECT** steps the open item's parts. A section
the pack doesn't bring isn't there; with many (more than six) the folded lines go two to a row, so the open one keeps
its room. With the pack off, PACK alone is there: K1 puts it back on. SAVE keeps the pack on or off and its theme,
with the pack's other settings. The pack builder's **Pull edits** takes the FM-1's saved loop, shot, pad and key
settings into the pack (CHOPPAH 1.9: GETSET).

![GLO > PACK: the pack accordion, with its name, author, theme and contents](img/screen-global-pack.png "GLO > PACK")

**CONNECT > MIDI** (GLO):

| Knob | Sets | |
| --- | --- | --- |
| K1 CLOCK IN | OFF · FOLLOW · FOLLOW X2 | FOLLOW X2 follows the clock twice as fast (80 BPM in plays at 160, locked to it; the picture's CLOCK IN line says X2). Following, MIDI clock from USB, the TRS jack or Bluetooth sets the tempo (TAP reports EXT; tempo editing waits), START plays from bar 1, CONTINUE from the song position the clock last sent (SONG POSITION), STOP stops, and the loop eases onto the clock's beat every beat |
| K2 CLOCK OUT | OFF · ON | While playing, 24 clocks a beat (straight, whatever the swing); PLAY sends START, stopping sends STOP, HOME + PLAY sends START again |
| K3 BLUETOOTH | ON · OFF | Bluetooth MIDI: the FM-1 shows up as **CHOPPAH XXXX** in a computer's, phone's or tablet's Bluetooth MIDI settings. Off ends the link and stops advertising; at power-on it starts as saved |
| SEL + K3 USB HOST | OFF · ON | The USB port for a MIDI device on it (a powered USB-C adapter), in place of a computer. Off again after a restart |
| K4 MIDI TO | USB+BT · USB · BT | Where MIDI goes out: the clock, and the notes, CC and program changes CHANNEL sends |

A tile for each port, USB, BT and TRS: an amber edge where MIDI TO sends, IN and OUT lit as notes, CC and program
changes pass (the clock has no light), and Bluetooth's state (READY, PAIRING, COMPUTER when a computer, phone or tablet is
connected, OFF). Under them the clock: CLOCK IN says where it follows from (its tempo is shown as EXT on TAP),
CLOCK OUT where it goes, each with the bar's four beats lit as they pass. A pack with a MIDI arrangement adds a line
for it: playing, done or looping, its events and time. The FM-1 has no MIDI out jack: MIDI goes out over USB and
Bluetooth only. On an iPhone or iPad, Bluetooth MIDI devices never show in Settings → Bluetooth:
connect from a MIDI app's Bluetooth MIDI page (GarageBand: a song's Settings → Advanced → Bluetooth MIDI Devices).

**PLAY > PITCH** (GLO twice): the pitch now in semitones (OCT- / OCT+ move it), a slice as it was against as it
plays (SPEED: shorter or longer; KEEP LENGTH and RESAMPLE: as long, cut in its grains), and under it four slices with
the points a key lands on (the snap) and what that is in this break.

| Knob | Sets | |
| --- | --- | --- |
| K1 PITCH | KEEP LENGTH (the default) · SPEED · RESAMPLE | KEEP LENGTH changes the pitch only: each slice keeps its length (a granular pitch shift, its grains the STRETCH pad's GRAIN), so a key pitched +7 still fills its loop. SPEED is the classic repitch: up plays faster and shorter, down slower and longer (K1 left). RESAMPLE keeps the break's own pitch when the tempo changes: turning the BPM moves the loop on the grid, its grains read at the break's own rate (K1 right) |
| K3 SNAP | OFF · 1/8 · 1/4 · 1/2 · 1 (the default) · 2 · 4 slices | Where a white key pressed while playing lands: at once (OFF), or at the next point of a grid that many slices apart, counted from the top of the pattern. The panel says what it is in this break (on the 2-bar breaks 1 slice = 1/8, 1/2 slice = 1/16, 2 slices = 1/4). Stopped, keys always play at once |

It covers every pitch in semitones: OCT, a key's pitch, the roll's pitch a repeat, DOUBLE's pitch, steps. The
tempo's own repitch (except in RESAMPLE, where the pitch stays the break's own), HALF, REVERSE's speed, DOUBLE's SPEED,
the tape stop and SCRATCH stay speed effects.

**PLAY > VOICES** (SELECT on from PITCH): how many of a pack's loops and one-shots may sound at once, and how long a
loop key has to be held to play only while held. The boxes light the voices allowed; LOAD under them is the audio's
load now, since every voice costs some (if the header says OVERLOAD, use fewer).

**OVERLOAD** in the header: the audio ran out of time, so the effect that costs the most is off for now, a black key's as
well as a slot's. It is tried again after 2 seconds, then after 4, 8 and so on. Turn an effect off or let go of an effect
pad and it is back at once, if there is room. The heaviest are REVERB, then MB COMP and DELAY, then EQ.

| Knob | Sets | |
| --- | --- | --- |
| K1 LOOPS | 1 (the default) · 2 | Loop voices |
| K2 SHOTS | 1 … 4 (3 the default) | One-shot voices |
| K3 HOLD | 100 … 600 ms (250 the default) | A loop key held longer than this plays while held; a shorter press latches it |

**SYSTEM** (GLO three times): **BARS PLAYED**, every bar this FM-1 has played in its life (§12), counting on while it plays.
The break's waveform under it fills up on the way to the **NEXT UNLOCK**: what those bars open next, and how many are left
([the unlocks](#unlocks)); the slice sounding is white. Beside it the firmware's version and the battery. LOAD is how hard the
audio is working, the white mark its highest since power-on (PEAK); XRUNS counts the times it came too late. Last, USB AUDIO
(SEL + K3): FOLLOW MASTER or FIXED.

![GLOBAL's SYSTEM: the bars played, the next unlock, the audio's load](img/screen-system.png "GLOBAL: SYSTEM")

| Knob | Sets | |
| --- | --- | --- |
| K1 PITCH RANGE | 12 ST (the default) · 24 ST · 36 ST · 48 ST | How far OCT- / OCT+ go, up and down. A smaller range brings a pitch beyond it back to its edge. A key's own pitch keeps its −12 … +12 |
| K4 RESET ALL | Turn once (the page asks: TURN K4 AGAIN), then again within 3 seconds | Clears everything back to how it came: tempo, generator, FX chain, mixer, keys, slices, GLOBAL, the split, all 16 patterns and the pack's LOOP settings and layer; the first break is chosen and it is saved at once. Bluetooth pairings are kept. The screen says so: LOBOTOMIZED, for 3 seconds (a key or button ends it sooner) |

![RESET ALL done: the lobotomy screen](img/screen-lobotomized.png "LOBOTOMIZED")

**CONNECT > CHANNEL** (SELECT on from MIDI): who has which MIDI channel, and what goes in and out besides the clock. The
break, the bass and the pack are three rows of the sixteen channels, each one's own lit. Two on the same channel: the row
that stays silent turns red and says who has it.

![GLOBAL's CHANNEL part: the break on channel 2, notes, CC and program changes out](img/screen-channel.png "GLOBAL: CHANNEL")

| Knob | Sets | |
| --- | --- | --- |
| K1 BREAK CH | OMNI (the default) · 1 … 16 | OMNI listens to every channel the bass and the pack don't have, and sends on channel 1. A channel listens to that one only (notes, CC and program changes; the clock has no channel) and sends on it |
| K2 BASS CH | OFF (the default) · 1 … 16 | The bass's own channel: every note on it plays the bass ([MIDI map](#midi-map)) |
| K3 PACK CH | OFF (the default) · 1 … 16 | The pack's own channel: its loops, one-shots and chromatic shot from notes ([MIDI map](#midi-map)) |
| K4 SEND | OFF (the default) · NOTES · CC · NOTES+CC · PC · NOTES+PC · CC+PC · ALL | What the panel sends (below) |
| SEL + K1 SEQ OUT | OFF · ON | While a pattern plays, what is in it goes out as notes, as the map has them, to MIDI TO's ports: slices at their velocity, black keys and drum notes on BREAK CH (OMNI: 1), the bass on BASS CH, the pack's sounds on PACK CH (a channel that is OFF sends nothing). STOP lets every note go. Knob moves don't go out |
| SEL + K2 … K4 | NOTES IN, CC IN, PC IN: ON · OFF | What is let in. All three off: sync only, the clock, START and STOP |

**What SEND sends.** NOTES: a white key as its slice's note (48–63; on SEQ and tap tempo, where the white keys edit or tap,
they don't), a black key as its pad's (64–74), velocity 100. CC: K1–K4 as CC 20–23; a chain slot's knob on the FX page as its
own CC (24–39, 102–109, below) instead. PC: a pattern change as program change 0–15, a break change as 16–31. What comes in is
never sent back out, so a DAW recording CHOPPAH's notes and knobs can play them back into it, and a MIDI thru loop doesn't feed
itself.

**CONNECT > MIDI IN** (SELECT on from CHANNEL): play a key or turn a knob on your gear, and the page shows what came in and
what it does. When it does nothing, it says why. Under it are the last four different things that came in.

![GLOBAL's MIDI IN part: a button given NEXT BREAK](img/screen-midi-in.png "GLOBAL: MIDI IN")

| Knob | Sets | |
| --- | --- | --- |
| K1 PLAYS (a note) | BREAK · BASS · PACK | Who plays the notes on that channel. Turned back, the other channels are as they were |
| K1 DOES (a knob or button) | NOTHING, then everything the CC map has | The mixer first (70–85), then K1–K4, the break, pattern and PLAY ones, the pads, the FX slots |
| K2 FROM, K3 TO | 0 … 100 % | The knob's range. FROM above TO turns it round |
| K4 BACK | 0 … 3 | Back through what came in |
| SEL + K4 TAKEOVER | LEARNT (the default) · ALL · OFF | Whose knobs wait (below) |

**To give a knob a job:** move it, then turn K1. It works at once, on every page. Eight knobs can have a job of their own; the
ninth says so: give one of the eight its first job back, and there is room. For three seconds after you turn K1–K4 the page
stays on what it shows, so a stray note or knob can't take its place. NEXT BRK and NEXT PAT step once each press of a button.
SAVE keeps the jobs; RESET ALL clears them. (CC 0 and 120–127 can't have one.) CC 20–23 are K1–K4 on every other page; here they are
only shown.

**TAKEOVER: nothing jumps.** A knob you gave a job waits until it reaches the value it sets, and only then moves it. Until
then the header says TURN UP or TURN DOWN, and MIDI IN shows both: the value white, your knob amber. Change the value on the
FM-1 and the knob waits again. The CCs of the map (70–85, 24–39 and 102–109) set their value straight away, as a DAW sends them:
ALL makes them wait too, OFF lets every knob jump.

If your DAW sends CHOPPAH's own notes back to it, switch that off (or NOTES IN): with SEQ OUT on, everything would play twice.

<a id="unlocks"></a>
### The unlocks

The more bars you play, the more CHOPPAH shows. Your FM-1 counts every bar in its life (GLO, SYSTEM: BARS PLAYED), and
four extras open on the way:

| After | What opens | Where |
| --- | --- | --- |
| 500 bars | **NIGHT RIDE** | The demo: every other WILD RIDE is by night, under a moon |
| 1,000 bars | **RACER** | CHOPPERS: SEL + PRESETS picks who rides it. It looks different and rides the same |
| 1,500 bars | **NIGHT CITY** | SEQ's HIGHWAY: the break's slices stand beside the road as buildings, each as tall as its waveform; the one that sounds lights up. From 16 bars down |
| 2,500 bars | **INTERCHANGE** | The split view: both loops as roads that swing round each other. GLO, SYSTEM, K3 picks CLASSIC, SPLIT or INTERCHANGE |

When one opens, an UNLOCKED screen says so a few seconds after you stop, never while you play. Any touch takes it away and
does what it always does. NEXT UNLOCK on SYSTEM shows what is next and how many bars are left. RESET ALL doesn't lock
anything again.

![UNLOCKED: NIGHT CITY](img/screen-unlocked.png "An unlock")

![HIGHWAY with NIGHT CITY beside it](img/screen-night-city.png "SEQ: HIGHWAY, NIGHT CITY")

![The demo: NIGHT RIDE](img/screen-night-ride.png "The demo: NIGHT RIDE")

### MIDI map

CHOPPAH's MIDI in and out, on every port: USB, the TRS jack (in only) and Bluetooth. Notes, CC and program changes
come in on any channel (OMNI) or on GLOBAL's CHANNEL; the clock and the transport on any. Note names: middle C (60)
is C4.

**Notes in** (also while stopped):

| Notes | Do |
| --- | --- |
| 24–35 (C1–B1) | Pick break 1–12 (playing: at the next bar, as ALGORITHM does) |
| 36 (C2) | A KICK slice (the first the Slice Map heard) |
| 38, 40 (D2, E2) | A SNARE slice |
| 42, 44, 46 (F#2, G#2, A#2) | A HAT slice |
| 37, 39 (C#2, D#2) | A PERC slice |
| 48–63 (C3–D#4) | Slices 1–16, held like the white keys |
| 64–74 (E4–D5) | Black keys 1–11, held like the panel's: on HOME the performance pads, on ARP the effect pads, SEL + the note holds an ARP pad |
| Any, on the bass's channel | The bass, at its own pitch and velocity (below) |
| 32–127, on the pack's channel | The pack's loops, one-shots and chromatic shot (below) |

A slice note and a drum note play at their velocity (127 full, 64 about a third as loud: the level squared); velocity 0 is a note
off. Recording, slice notes go into the take at their velocity, pad and drum notes as the keys and pads are, break
notes as a change of break (SEQ's REC item says whether MIDI, the panel or both are recorded).

**The bass on its own channel:** GLOBAL's CHANNEL, **K2 BASS CH** (OFF, 1–16; OFF to start with). Every note on
that channel plays the bass, whatever page is up, and none of the slices, pads, drum or break notes above; the other
channels play as before. It is mono: the last note held sounds, and with GLIDE up it slides from note to note. SCALE and
OCTAVE are the white keys' and don't touch it. It sounds as it comes, without the SNAP, and recorded it goes into the take's
BASS track exactly there; a take keeps no velocity for the bass, so it plays back at the panel keys' level. CCs and program
changes on that channel work as on any other (on OMNI, or when it is BREAK CH too).

**The pack's layer on its own channel:** GLOBAL's CHANNEL, **K3 PACK CH** (OFF, 1–16), with a pack on, whatever page is up:

| Notes | Do |
| --- | --- |
| 32–35 (G#1–B1) | Loops L1–L4, as their keys on ARP: a short note latches the loop or lets it go, a held one plays it while it is held |
| 36–51 (C2–D#3) | One-shots S1–S16 at their velocity (the 16 pads of most pad controllers); MODE, CHOKE and QUANT as the shot has them |
| 52–127 (E3 up) | The chromatic one-shot, pitched from its ROOT: the one ARP shows, else the pack's first. As many at once as SHOT VOICES |

Recorded, the one-shots keep their velocity; a chromatic note goes into a take when it is within 15 semitones up from the
ROOT, at full level. BASS CH and PACK CH on the same channel: the bass has it, and CHANNEL says so.

**Pitch wheel and mod wheel:** the wheel bends the break an octave either way, on any channel but the pack's. On the bass's
channel it bends the bass 2 semitones. It isn't recorded. The mod wheel (CC 1) closes the DJ filter, low-pass, as it goes up;
on the bass's channel it is the bass's LFO DEPTH.

**CC in and out:**

| CC | Does |
| --- | --- |
| 20–23 | K1–K4 on the page you are on, as if turned: by as much as the value moves (the first value only places the fader). Out: the knob's turns, as a value that moves with them |
| 24–27 | FX chain slot 1: SET 1, SET 2, SET 3 (its K1–K3), MIX (K4), 0–127 over the whole range |
| 28–31 | Slot 2, the same |
| 32–35 | Slot 3 |
| 36–39 | Slot 4 |
| 102–105 | Slot 5 |
| 106–109 | Slot 6 |

An empty slot ignores its CCs. The slot CCs set the effect's main settings (its MAIN part on the FX page), whatever
the slot holds.

**CC in, the mixer and more from any page** (MIDI IN puts your own knobs on these). They set the value straight away, the first one too, unless
TAKEOVER is ALL, and a take records them as moves, all but the bass's:

| CC | Does |
| --- | --- |
| 70 | BREAK's level, 0–100 % |
| 71 | LOOPS' level |
| 72 | SHOTS' level |
| 73 | BASS's level |
| 74 | PADS: the black keys' effects |
| 75 | GATE, in steps of 5 %: 0 is silence, 127 OFF |
| 76 | DJ FILTER: 64 is off, under it low-pass, over it high-pass |
| 77 | FX: HOME's K3, 0–100 % |
| 78 | COMPLEXITY, 0–100 % |
| 79 | SWING, 50–75 % |
| 80–82 | The bass's three TONE knobs, of the engine picked |
| 83 | Its DRIVE |
| 84 | Its LFO's DEPTH |
| 85 | Its GLIDE |

**CC in, for a controller that sends CC only** (an encoder that can't send program changes, buttons that can't send
notes, as on a JAMJUM JP-1):

| CC | Does |
| --- | --- |
| 40 | The break by the value: 0–127 sweeps over all of them, first to last (playing: at the next bar). Only a change of break asks, so an encoder can turn it |
| 41 | The pattern by the value: 0–127 sweeps over 1–16 (playing: at the loop's end) |
| 42 | The next break (a value of 64–127) or the one before (0–63), round; a relative encoder (65 / 63) turns through them |
| 43 | The next pattern or the one before, the same way |
| 44 | PLAY, as the button: pressed as the value goes from under 64 to 64–127 (a button sending 127 and 0) |
| 45 | CLOCK IN: FOLLOW X2 (64–127) or FOLLOW (0–63), at the clock's next bar |
| 50–60 | Black keys 1–11, held while the value is 64–127, as notes 64–74 hold them |

**All Notes Off** (CC 123) and **All Sound Off** (CC 120) let go everything MIDI holds: on the bass's channel the bass, on
the others the slices and the black keys. The same happens when the link the notes came from goes away (Bluetooth lost, the
cable pulled, the computer asleep) and when you change the channel.

**MMC** (MIDI Machine Control, over USB): PLAY and DEFERRED PLAY start, STOP and PAUSE stop (any device id); a
start while playing, or a stop while stopped, does nothing.

**Program changes in and out:**

| Program | Does |
| --- | --- |
| 0–15 | Pattern 1–16 (playing: at the loop's end, as PRESETS on SEQ does) |
| 16–31 | Break 1–16 (the ones the firmware has) |

**Clock and transport** (with CLOCK IN on FOLLOW): 24 clocks a beat set the tempo (the first half beat already, so a
clock that only runs while its host plays is followed from its first bar); START plays from bar 1, CONTINUE
from the last SONG POSITION (counted from the top of the song, so bar 5 of a DAW's song is the loop's first step
again), STOP stops. The same clock on two links (USB and Bluetooth) counts once. Out (CLOCK OUT on): 24 clocks a beat while playing, START with PLAY, STOP when it stops.
Following a clock with CLOCK OUT on, CHOPPAH passes the clock, START, CONTINUE, SONG POSITION and STOP on to its
other ports, but never back to the one the clock comes from, so two devices that both send clock don't loop.

**Two CHOPPAHs** (or a CHOPPAH and anything else) play together over one MIDI link: the one that leads has CLOCK OUT
and NOTES OUT on, the one that follows CLOCK IN on FOLLOW. The leader's PLAY starts both, its slices play the
follower's (at the leader's velocity: the panel's keys are full) and its pads the follower's pads; the follower's own
keys go back to the leader as notes if its NOTES OUT is on. The FM-1 has no MIDI out jack: the link is
a computer, phone or tablet both are connected to, passing MIDI on, or a USB cable with USB HOST (below).

The FM-1's Bluetooth holds one connection at a time. **USB HOST** (GLOBAL > MIDI, SEL + K3) lets a USB MIDI device, another
FM-1 too, play over the USB port through an externally **powered** USB-C adapter or hub (the FM-1 supplies no power). While it
is on, the port can't talk
to a computer.

## 8. The Slice Map

<a id="slice-map"></a>

![HOME: each slice block with what it was heard as: K kick, S snare, H hat, P the rest](img/screen-slice-map.png "The Slice Map on HOME")

Every time a break loads (a bank break, your own, a split), CHOPPAH listens to the first 60 ms of each slice's hit in
three bands: a low one (a kick's body), a middle one (a snare's body and crack) and a high one (hats and cymbals). A
slice loud in the low band is a **KICK** (K), loud in the middle a **SNARE** (S), a quiet one mostly high a **HAT**
(H), other hits **PERC** (P). Each of KICK, SNARE and HAT gets at least its likeliest slice. There is nothing to set:
the same break always gives the same map. The letters sit at the top of each slice block on HOME (and wherever the
slice blocks show).

The map colours SEQ's SLICES track, and is what MIDI's drum notes play (36 a kick, 38 a snare, 42 a hat, 39 a perc slice), what the split's ROLES mode swaps
and what BAND GATE's SLICE trigger listens to. 

## 9. The mixer

**LFO** opens the MIXER, three tabs across the top: **LEVELS**, **ROUTE** and **GROOVE**. LFO again goes to the next;
SELECT walks through them and ROUTE's rows. LEVELS has a fader for each source (K1–K4) and shows MASTER's OUT; in GROOVE,
K1 changes the swing.

![The MIXER: the break, the pack's loops and shots, the bass, MASTER](img/screen-mixer.png "The MIXER")

### ROUTE: where each sound goes, and how loud

At the left the four sources, **BREAK**, **LOOPS**, **SHOTS** and **BASS**; at the right the four effect **buses A to D**
and **MASTER**, each with its effects. A wire runs from each source to its bus, a thin one to the bus it is sent to; the row
you are on lights the whole way its sound goes. A line down the right edge is an effect's own sound on its way to another bus
(FX, SEL + K2, §8).

![ROUTE: LOOPS on bus B, half of it sent to C](img/screen-route.png "ROUTE")

So each source can have effects of its own (a bus each), share a bus, or be sent, as much of it as you like, into one bus of
echoes.

| Row | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| A source | LEVEL: its fader on LEVELS | BUS: DRY (no bus: straight to MASTER), A, B, C, D | SEND: how much goes to a second place as well | DJ: the DJ filter on it, or not (at first on BREAK) |
| A bus | LEVEL | WET: its effects against what came in | INTO: the bus it runs into, or MASTER | |
| MASTER | FX: every effect against the dry sound (also HOME's K3) | PADS: the black keys' effects | CLICK: the metronome | OUT: a trim into the limiter (−12 to +6 dB) |

**PRESETS** on a source picks where its SEND goes: **ECHO**, the DUB's and the REVERB's tails alone, wherever they are (or
the DUB pad's delay without a DUB), or a bus, through all its effects. **SEL + K2** on a source is its own WET: the rest of
it goes around all the effects.

For USB recording, **GLO → SYSTEM → SEL + K3 USB AUDIO** selects **FOLLOW MASTER** (turn left; default) or **FIXED** (turn right). FIXED sends the stereo mix to USB before the MASTER knob, so you can turn down analog monitoring without changing the recording level. Press **SAVE** to keep the mode.

After MASTER's effects come the black keys' effect pads, then the limiter and the MASTER pot.

A save from before the buses sounds as it did: the chain is cut into buses where a source came in, each running into the next.
HOME keeps the gate, FX and COMPLEXITY to ride (K1, K3, K4) and the **DJ filter** (K2), which filters the sources ROUTE gives
it as a DJ mixer's filter does. The FLT pad throws it the same way.

## 10. Pages and knobs

The labels on the FM-1 are authoritative while playing: assignments depend on the open page, subpage, selected object and held control. On EDIT, SELECT walks the bass's sections and PRESETS picks the engine; the section and engine-specific labels are shown on screen. The design-system target is to keep MAIN and MORE visible together wherever a context has more than four parameters. A feature that is OFF greys out its controls, while preserving adjustment where the current context permits it. The complete control contract and audit status are in the [CHOPPAH Design System](../../docs/CHOPPAH_DESIGN_SYSTEM.md#5-knob-assignment-registry--source-of-truth).

| Page / context | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| HOME / PERFORM | Gate: OFF to 0 % (silence) | DJ filter | FX wet | Generator complexity |
| HOME / GENERATOR | Complexity | Anchor | Roll | Fill |
| HOME / SPLIT MAIN | Split mode | Break B | Bar of A | Bar of B |
| HOME / SPLIT B | Mode option | B tempo | B pitch | B level |
| HOME / SPLIT BASS | Follow | Plays | Note | Under |
| HOME / LOOP (pack break only) | Length | From | Pitch | Gain |
| FX / slot MAIN | Effect parameter 1 | Effect parameter 2 | Effect parameter 3 | Mix / effect-specific |
| FX / MORE | Extra parameter 1 | Extra parameter 2 | Extra parameter 3 | Extra parameter / mix |
| FX / MOD | Rate | Depth | Target | Mix |
| FX / any slot, SEL held | Bus | FX to | Dry | Mix |
| ARP / effect pad | Effect parameter 1 | Effect parameter 2 | Effect parameter 3 | Mix |
| ARP / loop or shot | Object-specific | Object-specific | Object-specific | Object-specific |
| MIXER / LEVELS | Break level | Loops level | Shots level | Bass level |
| MIXER / ROUTE source | Level | Bus (SEL: wet) | Send | DJ filter |
| MIXER / ROUTE bus | Level | Wet | Into | Inactive |
| MIXER / ROUTE MASTER | FX | Pads | Click | Output |
| MIXER / GROOVE | Swing | Inactive | Inactive | Inactive |
| GLOBAL / MIDI | Clock in | Clock out | Bluetooth (SEL: USB host) | MIDI to |
| GLOBAL / CHANNEL | Break's channel (SEL: seq out) | Bass's channel (SEL: notes in) | Pack's channel (SEL: CC in) | What goes out (SEL: PC in) |
| GLOBAL / MIDI IN | What it plays or does | From | To | Back (SEL: takeover) |
| GLOBAL / PITCH | Pitch mode | Inactive | Snap | Inactive |
| GLOBAL / VOICES | Loop voices | Shot voices | Loop hold | Inactive |
| GLOBAL / SYSTEM | Pitch range | Debug (measurements in the header) | The split's view, once unlocked | Reset all |
| SEQ / SESSION REC | Source | Mode | Lanes | Count-in |
| SEQ / SESSION | Launch | Route | Hold | FX wet; SEL+K3: tool, SEL+K4: run |
| SEQ / PATTERN | Bars | Next | Quant | Tools |
| SEQ / BAR | Shift | – | SEL: clear / copy | – |
| SEQ / EVENT HIT | Slice | Nudge | Length | Velocity |
| SEQ / EVENT PAD | Pad | Nudge | Length | Inactive |
| SEQ / EVENT SHOT, LOOP | Sound | Nudge | Length | SEL: delete / copy |
| SEQ / EVENT MOVE | — | Shift | — | Value |
| EDIT / ENGINE | Engine | Octave | Scale | Glide |
| EDIT / TONE | Engine-specific | Engine-specific | Engine-specific | Drive |
| EDIT / ENV | Attack | Decay | Sustain | Release |
| EDIT / MOD | Rate | Depth | Target | Shape |
| EDIT / MIX | Level | Wet | Send | Duck |
| TAP | Tempo | Fine | Half / double | Click level |

A session's notes go out with GLO > CHANNEL's SEQ OUT (SEL + K1); its knob moves don't.

## 11. The control map

Every page, button, encoder and key in one place. On the [site's manual](https://choppah.app/manual/#controls)
this section is interactive: pick a page and the screen, the seven encoders and the keys show what they do there;
below it, each button with its parts, the whole map as one table, and which of a held key, a held pad or the page
owns K1–K4. Here, in short: §2 has the rules, §10 every page's knobs.

## 12. Saving

SAVE keeps the tempo, pitch, swing, generator, the FX chain, the break chosen, each key's loop, the mixer, the
GLOBAL settings, all 16 patterns and each pack's own LOOP settings, layer and keys; SAVE is lit when something changed.
Undo/redo is a single, temporary edit snapshot: a burst of related changes is grouped for 1.5 seconds, and SEL + SAVE
swaps between the before and after states. It covers one master FX slot (including its effect and detail settings). SEQ's last clear has an undo of its own (§5). A/B comparison stores one temporary snapshot of the master FX slot;
switching to another target replaces it. These snapshots are lost at power-off and are deliberately separate from SAVE.
The page guide only explains the current screen; it does not change the pattern. A new version keeps what an older
one saved: new settings start at their defaults. (2.0 is the exception for patterns: it stores them in a new way, so 1.6's
16 patterns start empty.) (Version 0.32 changed the layout: what 0.31 and older saved starts
over at the defaults once; Bluetooth pairings stay.) GLOBAL's RESET ALL clears it all on purpose (§7).

**The bars you have played.** The FM-1 counts every whole bar it plays, in one total for its life: GLOBAL > SYSTEM shows it. Connect it to
[choppah.app](https://choppah.app/hub/fm1s) and the total is logged there, under My FM1s. It keeps itself, 3 seconds after
the sound has stopped: press PLAY to stop before you switch off, or the bars since the last stop are lost. RESET ALL, a
restored snapshot and a new version leave it as it is.

## 13. Troubleshooting

- **No sound:** turn MASTER up; press PLAY.
- **A crash screen:** press a key to restart. Two failed starts in a row start safe mode, which the installer can
  still reach.
- **The install stops:** press Install again; it finishes a write that was cut off.
