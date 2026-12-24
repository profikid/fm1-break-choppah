# EDIT — the bass, SUBWAY

**Spec v2** · 19 Dec 2026 (v2.1, the bass in the SPLIT: §10; v2.2, the bass in the session: §11, 20 Dec 2026) · Status: in build (see `docs/STATUS.md`, BS-*) · Design: the "Bass EDIT redesign — three
directions" canvas, direction A **SUBWAY** (Laurens's pick, 18 Dec 2026, over RIDGE and CONE)
**SDK:** `profikid/choppah-sdk`, `choppah::synth` (`choppah/synth/bass.h`), with the additive `bass_mod_t` (BS-20)
**Feature flag:** `CH_BASS_SUBWAY` (`app/app.h`, on by default). Off, the firmware builds v1's compact bass page: no
sections, the bass after the chain, no MIXER row, no duck. The settings' bass bytes are there either way.

v1 (PR #270) put one mono voice with six engines on EDIT: K1 the engine, three bars, ALGORITHM a MAIN / MORE bank,
nothing saved, mixed dry after the chain. v2 makes it an instrument: a screen you play into, the controls a bass
needs, per-engine sounds that are kept, and a place in the mix.

## 1. What changes

- **The screen is SUBWAY** (§3): a tunnel you fly down at the tempo. Every ring is born from the bass you just
  played (its waveform, pitch-synced), so the tunnel is the sound's own history. It bends toward the note, fogs
  with the tone, closes in on the break's kicks (the duck), and a new engine flies at you through a portal.
- **Five sections**, the design system's accordion grammar (§2): ENGINE · TONE · ENV · MOD · MIX.
- **Per-engine recall**: each engine keeps its own TONE, ENV and MOD; turning to another engine and back finds it
  as you left it. Saved with the settings (SAVE), reset by RESET ALL.
- **Scale and octave**: the sixteen white keys play a scale (MINOR, PHRYGIAN, DORIAN, CHROMATIC) from C1 to C4;
  OCT− / OCT+ move it (they don't touch the break's pitch on EDIT).
- **Legato glide**: a key pressed while another is held glides there without a new attack (GLIDE > 0).
- **A real envelope**: ATTACK, DECAY, SUSTAIN, RELEASE (v1's attack hung on the tone).
- **A tempo-synced wobble**: MOD's LFO, 1/1 to 1/32 with triplets, on the TONE, PITCH or AMP.
- **An OCT SUB**: a sine an octave below, on SUB, FM and FOLD.
- **In the mix**: the bass is a ROUTE source (BASS, the engine's source 1, FILLS' old place): its LEVEL is MIXER
  LEVELS K4 (inactive until now), it has its own ROUTE row (LEVEL, WET, SEND, DJ; PRESETS: IN AT), so it can go
  through the FX chain or around it, and throw into DELAY / REVERB.
- **The DUCK**: the bass is pulled down on every kick slice of the break (the Slice Map's K), recovering in ~150 ms.

## 2. Controls

| Control | Job on EDIT |
| --- | --- |
| **SELECT** | Walks the sections ENGINE → TONE → ENV → MOD → MIX, stopping at the ends |
| **EDIT** (again) | The next section, round to ENGINE (a page button again: its next part). HOME, or any other page button, leaves |
| **PRESETS** | The engine (as FX's PRESETS is the slot's effect), on every section; SEL + PRESETS the pattern, as everywhere |
| **ALGORITHM** | The break, as on every page (v1's MAIN / MORE bank is gone: the sections replace it) |
| **K1–K4** | The section's four (§2.1) |
| **White keys** | The scale's notes, mono, last note priority; held keys lit |
| **OCT− / OCT+** | The scale's octave, C1..C4 |
| **Black keys** | The pads, as on every page |
| **SEL alone** | The page's SEL combinations (B-47) |

### 2.1 The knob map (the design system's registry, §5)

| Section | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| ENGINE | ENGINE (SUB · 808 · REESE · ACID · FM · FOLD) | OCTAVE (C1..C4) | SCALE (MINOR · PHRYGIAN · DORIAN · CHROMATIC) | GLIDE (OFF, 4..400 MS; legato) |
| TONE | the engine's first | its second | its third | DRIVE |
| ENV | ATTACK (2 MS..0.5 S) | DECAY (25 MS..1.4 S) | SUSTAIN (%) | RELEASE (8 MS..1.1 S) |
| MOD | RATE (1/1 · 1/2 · 1/4 · 1/8 · 1/8T · 1/16 · 1/16T · 1/32) | DEPTH (OFF, %) | TARGET (TONE · PITCH · AMP) | SHAPE (SINE · SAW · SQUARE · RANDOM) |
| MIX | LEVEL (= MIXER LEVELS K4) | BUS (DRY, A–D: = ROUTE BASS K2; WET before the buses, PRD 8.5a) | SEND (= ROUTE BASS K3) | DUCK (OFF, %) |

TONE, by engine:

| Engine | K1 | K2 | K3 |
| --- | --- | --- | --- |
| SUB | SHAPE (sine → triangle) | OCT SUB | PUNCH (a pitch blip on the attack) |
| 808 | DROP (the pitch fall's depth) | DROP TIME | CLICK (the attack's overtone) |
| REESE | CUTOFF | DETUNE | RES |
| ACID | CUTOFF | RES | ENV (the filter envelope's depth) |
| FM | RATIO (x1.0..x4.0) | INDEX | OCT SUB |
| FOLD | FOLD | FOLD MOD | OCT SUB |

- MOD's RATE, TARGET and SHAPE are greyed while DEPTH is OFF (§3.1.2: still editable). MIX's SEND is greyed while
  WET is AROUND and SEND is 0 (it still throws when set: a send is taken before the chain).
- Every value is the setting itself (the MIX row's are the MIXER's own bytes): turning one on EDIT changes the
  MIXER, and the other way round.
- Steps: % controls 2 % a detent; enums one a detent, stopping at the ends (ENGINE, SCALE, TARGET, SHAPE round).

## 3. The screen: SUBWAY

The whole 240 × 240 screen, drawn in bands of 60 rows like HIGHWAY (`app_frame` gives it the screen; ~30 frames a
second), so there is no shared header or foot: SUBWAY draws its own, over the tunnel.

| Rows | What |
| --- | --- |
| 0–36 | The engine's name (amber, big); a knob turned or a control's message in its place for ~1 s; right: the note sounding and the tempo (`BPM` / `EXT`); under it the crumb `EDIT > BASS > TONE`, the section amber. A dark fade under them, the tunnel behind |
| 0–189 | **The tunnel** (below) |
| 190–203 | The five sections as tabs, the open one filled amber |
| 205–239 | K1–K4: name (amber; greyed off) and value (white; greyed off) |

The tunnel:
- **Rings** come from the far end every 16th at the tempo and fly at you (stopped: they still drift, at the tempo set).
  A ring is drawn from the bass's output at the moment it is born: one or two periods of the waveform, pitch-synced
  (the firmware keeps the last 128 samples of the bass, `bass_scope`), wrapped round the circle. Silence: a plain,
  dim blue ring. Lit rings are amber, toward orange with the DRIVE; their jaggedness grows with DRIVE.
- **Rails** (8) join the rings lengthwise; **stars** stream past.
- **The note bends the tunnel**: higher notes pull the far end up and round; GLIDE sets how slowly it follows.
  Lower notes make the lit rings wider.
- **The fog** is the tone (the engine's brightness: CUTOFF, RATIO, FOLD…): darker, you see less far.
- **REESE** draws each lit ring twice, the second turned by the DETUNE. **RES** (REESE, ACID) adds a white inner ring.
- **The duck**: on each kick slice the walls close in (the lit rings shrink by the DUCK) and the edges flush orange.
- **A new engine** (K1, PRESETS): a gate with its name flies at you down the tunnel; passing it flashes the screen.
- Colours: the theme's (a pack's theme recolours the amber), the blue rails and stars CHOPPAH's ice (`C_ICE`).
- SEL's help takes the screen as on every page. A pad pressed is said in the header for a moment; the tunnel stays.

## 4. Audio

- **The voice** (SDK): one `bass_context_t` (256 B, in the pool). The sound goes to the render through one
  seqlocked slot (`bass_cfg`: the engine set again only when it changes, so a knob never resets the filter), the
  notes through v1's bounded queue (8); `bass_render` in `app_render` before the chain.
- **`bass_mod_t`** (SDK, additive, BS-20): `attack` (an explicit ATTACK; v1's attack-on-tone stays for a consumer
  that never calls `bass_set_mod`), `sub_octave`, `lfo_hz`, `lfo_depth`, `lfo_target` (TONE / PITCH / AMP),
  `lfo_shape` (SINE / SAW / SQUARE / RANDOM), `legato`; `bass_set_lfo_phase` locks the wobble to the bar.
  The firmware sends the LFO's rate in Hz from the tempo and its phase from the transport at each block, so the
  wobble sits on the beat, follows tempo changes and an outside clock, and runs free while stopped.
- **The route**: the bass is ROUTE's source 1 (`brk_fx_sources_ctx`'s first bus, unused since the fills went): in at
  `rt_at[1]` (default slot 1), `rt_wet[1]` through (default 0: AROUND, as v1 sounded), `rt_send[1]` into the chain's
  DELAY / REVERB (default 0), `rt_dj` bit 1 the DJ filter (default off). Its level `bass_level` (default 80 %).
- **The duck**: `brk_role_events_ctx`'s slices begun in the block; a kick bit starts the duck at its sample: the gain
  goes to `1 - 0.9 × DUCK` over 2 ms, holds 25 ms, recovers in ~120 ms. Only while the break plays.
- **The meter**: `meter_bass`, the bass after its fader and the duck (the scenarios' `bass_meter`).
- Not recorded: bass notes don't go into patterns (§7), and the bass's settings are outside `rc_musical`.

## 5. Settings (appended, `settings_t`, CHP7)

`bass_engine`, `bass_oct`, `bass_scale`, `bass_glide`, `bass_level`, `bass_duck`, `bass_sec` (the open section),
`bass_rsv`, then `bass_p[6]` (one 12-byte patch per engine: the TONE three and DRIVE, A D S R, RATE, DEPTH, TARGET,
SHAPE, as bytes 0..100 or indexes). An older save gets the defaults (each engine's v1 starting sound, the wobble OFF at
1/8 on its TONE), `rt_dj` bit 1 cleared. RESET ALL: the defaults. A snapshot carries them (the
settings object). Packs don't (yet).

## 6. MIXER

- **LEVELS**: BREAK, LOOPS, SHOTS, **BASS**, MASTER. K4 is BASS (it was inactive).
- **ROUTE**: rows BREAK, LOOPS, SHOTS, **BASS**, MASTER; BASS's K1 LEVEL, K2 WET, K3 SEND, K4 DJ, PRESETS its IN AT,
  exactly as the other sources. (The FX page's slot lines keep naming B L S: no room for a fourth letter there.)

## 7. Out of scope (v2)

- MIDI notes to the bass (MIDI 48–63 stay the slices). (Recording bass notes into the patterns and a BASS track on
  SEQ came in v2.2: §11.)
- Polyphony, presets of its own, a pack's bass sound.

## 8. Requirements

| ID | Requirement | P |
| --- | --- | --- |
| BS-01 | SUBWAY on EDIT behind `CH_BASS_SUBWAY`: the tunnel, header, tabs, foot of §3; whole screen in 60-row bands | P0 |
| BS-02 | Sections and controls of §2; SELECT stops at the ends; EDIT again the next section; PRESETS the engine; ALGORITHM the break | P0 |
| BS-03 | The knob map of §2.1, greyed states as §3.1.2 | P0 |
| BS-04 | Per-engine recall and the settings of §5, saved; RESET ALL | P0 |
| BS-05 | Scale and octave on the white keys; OCT− / OCT+ the octave on EDIT | P0 |
| BS-06 | The bass as ROUTE source 1; MIXER LEVELS K4 and the ROUTE BASS row | P0 |
| BS-07 | The duck on the break's kick slices | P0 |
| BS-08 | The tempo-synced LFO (rate from the tempo, phase from the transport) | P1 |
| BS-09 | The rings from the bass's own output (`bass_scope`), the portal, the duck on screen | P1 |
| BS-10 | The screen reader: the section, the knobs, the engine and the note said; `sr_audit.sh` clean | P1 |
| BS-20 | SDK `bass_mod_t`, `bass_set_mod`, `bass_set_lfo_phase`: attack, legato, sub octave, LFO; component tests | P0 |

## 9. Validation

Host: `tests/scenarios/bass.txt` (sections, SELECT's ends, EDIT round, PRESETS the engine, recall across engines,
a note heard, the scale and octave, the duck pulling the bass down on kicks, LEVELS K4 and the ROUTE row, a save
and reload keeping it, screenshots of every section and the portal); `tests/scenarios/route.txt` (the BASS row);
the SDK's component test (attack, legato without a new attack, the sub octave, the LFO on each target).

Device acceptance (not claimed by host CI, `docs/HARDWARE_CHECK.md`): the render's load with the break, the full
chain and the bass through it; the tunnel's frame time with audio running; the duck by ear on AMEN at 172 BPM.

## 10. The bass in the SPLIT (v2.1, 20 Dec 2026)

Laurens, 20 Dec 2026: "add this bass to the split feature in the home", as **a part of the split modes there are**
(not a new MODE), and **in the split view's overlay** with the break, the way the A and B slices tear together.
**Feature flag:** `CH_SPLIT_BASS` (`app/app.h`, follows `CH_BASS_SUBWAY`). Requirement: PRD.md S-042.

### 10.1 Where

HOME's SPLIT gets a third part after MAIN and B: **BASS**. SELECT walks MAIN → B → BASS → GENERATOR (back up from
GENERATOR: BASS first); the parts' chip reads BASS while it is open; the guide and the reader name it SPLIT BASS.
SEL + a knob is B's own there too, as on MAIN.

### 10.2 Knobs (design system registry)

| Context | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| HOME / SPLIT BASS | FOLLOW: OFF · BREAK B · BREAK A | PLAYS: KICKS · HITS · HOLD · LINE | NOTE: the root C..B on EDIT's OCTAVE | UNDER: FULL · DUCK · OUT |

The bass's sound is EDIT's (its engine and that engine's TONE, ENV, MOD, MIX); the split only says when it plays and
on what root. Defaults: OFF, KICKS, C, DUCK. Saved (settings appended `sbass_follow` .. `sbass_under`; an older
save: OFF); the settings aren't recorded (the notes they make are: §11.2), RESET ALL puts them back.

### 10.3 What it plays, in every mode

The bass plays under **the slices whose audio is the followed break's**, whatever way the MODE laid the two bars out:
BAR, PHRASE and ROULETTE by half; BEAT by its parts (the parts that took turns are the other break's); ROLES by its
swaps (the swapped roles' slices are the other's). `split_load` keeps that as a mask beside each descriptor
(`sp_from`). A latched half follows from it: A latched and FOLLOW B, the bass rests.

- **KICKS**: a note on each kick slice of that break (the Slice Map), held until the next or until it leaves.
- **HITS**: a note on every slice of it.
- **HOLD**: one note while it sounds.
- **LINE**: every slice a note of root, root, octave, fifth.
- **UNDER**: while the bass is there, that break FULL, DUCKed (−12 dB) or OUT (the bass takes over: a drop). Eased in
  ~1 ms from the 16th the slice changed on. The bass's own duck skips those kicks (they are its notes).

Only while playing (STOP lets go); a bass key held on EDIT wins (the split waits until it is let go). One note action
a block, at its sample (the kick's offset, the 16th's).

### 10.4 Audio

No new bus: the bass stays ROUTE's source 1 with its MIXER fader, route and sends (§4, §6).

### 10.5 The split view: the bass in the overlay

While the split's bass sounds under its break (and a beat after its last note, so BEAT's eighths don't flicker it),
the split view (PRD S-041) shows on every page whose white keys are the slices (not EDIT, which is SUBWAY; a key or
pad held keeps its own view): **the break's slice top left** in its own colour (A amber, B orange) with "SLICE n" and
its name, **the bass bottom right in ice** (SUBWAY's colour): its own output from the render's scope as 50 bars, the
newest on the right, "BASS" + its note + its engine; the seam the break's colour, white and ice. A new slice jerks the
break's side and throws its tears; **a new bass note jerks the bass's side and throws ice tears** across the screen.
After 2,500 bars played the pair is INTERCHANGE instead (PRD S-043): the break's road and the bass's in ice, no tears.
The reader says "BREAK B. BASS C2". The A + B view (both breaks' keys) comes first when both are up.

### 10.6 The BASS part's panel

Rows: BASS + what it plays and under which break + the state (K1 TO FOLLOW, PLAY TO HEAR, WAITING, PLAYING, SPLIT
OFF); the sound (engine, root, UNDER); the two bars as their slices (A's audio amber, B's orange; the followed ones lit,
a dark middle for DUCK, hollow for OUT; the rest dim), the bass's notes under them in ice where PLAYS puts them, the
playhead and the slice sounding; the knobs' hint.

### 10.7 Requirements

| ID | Requirement | P |
| --- | --- | --- |
| BS-30 | SPLIT's BASS part: SELECT's order, the chip, the guide, the knob map of 10.2, saved, not recorded | P1 |
| BS-31 | The bass under the followed break's slices in every MODE (the mask), KICKS / HITS / HOLD / LINE, the root | P1 |
| BS-32 | UNDER FULL / DUCK / OUT on that break while the bass is there; only while playing; EDIT's keys win | P1 |
| BS-33 | The split view with the bass: the tear, its scope, jerks and ice tears on its notes; the reader | P1 |

Validation: `tests/scenarios/split_bass.txt` (the parts' order, defaults, the mask, notes only while playing, the
view on, OUT silencing the followed bar and back, HOLD, NOTE, STOP letting go, BEAT's mask in both bars, saved
across a reboot; screenshots). Device: the bass's timing on the kicks by ear; the view's frame time playing.

## 11. The bass in the session (v2.2, 20 Dec 2026)

Laurens, 20 Dec 2026: "the bass should also snap to the beat like the break and should also be integrated in the
session view for recording and viewing playing editing". His picks: ons and offs snap; a BASS track; EDIT's and the
split's notes both recorded; in the same PR (#280). **Feature flag:** `CH_BASS_SESSION` (`app/app.h`, follows
`CH_SPLIT_BASS`). Requirements: PRD.md R-12, PRD_TAKE_EDITOR TE-18.

### 11.1 SNAP

EDIT's notes, on and off, wait for the keys' SNAP grid while playing, exactly as the break's white keys do (GLOBAL >
PLAY K3 SNAP: OFF, 1/8 .. 4 slices; in 16ths of the break playing: a slice of a two-bar, 32-slice break is a 16th).
The grid's points are counted from PLAY's first 16th, so a beat or a bar lands on the beat or the bar. A grid finer
than a 16th, SNAP OFF, or stopped: at once. The render holds what waits (four at most) and plays it at the 16th's
sample: an on, then an off at the next point (a quick tap is one grid long); two ons, the last. The split's notes
(§10) follow the break's slices and don't snap.

### 11.2 Recording and playback

Two recorder ops, `RC_BASS_DN` and `RC_BASS_UP`, the note in the byte (`RC_BASS_EXACT`, 0x80: on a down, a note at its
own tick, the split's; on an up, legato: the next note follows, no off). The bass is mono, so a note is its down and
the up before the next. REC's lanes get **BASS** (`RL_BASS`; LANES ALL, FOCUS with the BASS track open, or BASS alone).

- **EDIT's keys** go in at the press, as a key does (the playback snaps them again, so they land where they sounded).
- **The split's notes** go in at their tick, worked out in the render at the note's sample (`sb_rec`, read by
  `rc_poll`), exact. Only a take or an overdub keeps them.
- **Playing back**: the notes go to the bass as they were played. While the pattern playing back has bass notes of its
  own, the split's bass stays quiet (`sb_mute`), so nothing plays twice; an overdub over a pattern that had none keeps
  the split's live and records it. STOP, a launch, the pattern's end let go of a note held.
- QUANT moves a bass note as it moves a hit.

### 11.3 SEQ's BASS track

The accordion's last track, **BASS**: a piano roll of the pattern's notes, a row a semitone (an octave at the least,
round them), each note a block in ice from its down to its up, its name in it where there is room, the split's marked
with a dot; the rows' Cs and the note a key puts in next named on the left. The header counts NOTES, lowest–highest.
The overview's BASS row, between SHOTS / LOOPS and AUTOMATION, draws each note as long as it plays, at its pitch (a row a semitone: TE-25, `CH_SEQ_ROLLS`).

| Context | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| SEQ / EVENT BASS | NOTE (a semitone a detent) | NUDGE | LENGTH | DEL/COPY (SEL + K4) |
| SEQ / BASS, empty place | NOTE (what a key puts in) | — | — | — |

In SEL EDIT a white key puts the note picked on an empty place (a 16th long, at most), picks a filled one, and takes
the picked one out; stopped, a note put in or picked is heard. Clearing, copying and undo work as on the other tracks.

### 11.4 HIGHWAY

The bass is a line painted on the road under the slices: each note a strip across the road by its pitch (low left,
high right), as long as it plays, ice; the one sounding white; a bar across where each begins. Not a rail.

### 11.5 Requirements

| ID | Requirement | P |
| --- | --- | --- |
| BS-40 | EDIT's notes, on and off, on the keys' SNAP grid while playing; at once stopped or without a grid | P1 |
| BS-41 | `RC_BASS_DN` / `RC_BASS_UP`, the BASS lane; EDIT's notes and the split's (exact) recorded; legato kept | P1 |
| BS-42 | Playback of the notes (snapped as played, exact as recorded); the split's bass quiet under a pattern's own | P1 |
| BS-43 | SEQ's BASS track: the piano roll, the overview row, put in / pick / take out, K1 NOTE, NUDGE, LENGTH, DEL/COPY | P1 |
| BS-44 | HIGHWAY's bass line | P2 |

Validation: `tests/scenarios/bass_session.txt` (SNAP: a note on and its off waiting for the beat; a take of five notes
with a legato pair; the playback sounding them; SEQ's BASS track at PATTERN, a note put in on EVENT and moved with
K1; HIGHWAY; the split's notes recorded exact into P3; saved across a reboot; P3 played back with the split quiet).
Device: the snap's timing by ear against the break's keys; the frame time of SEQ's BASS track and HIGHWAY.
