# CHOPPAH FM-1 Design System Extension

**Status:** FM-1-specific extension of the shared CHOPPAH design system<br>
**Shared foundation:** [CHOPPAH brand and interaction system](https://choppah.app/hub/developers/#design-system)<br>
**Scope:** FM-1 controls, firmware page architecture, knob assignments, rendering constraints and as-built behavior<br>
**Applies to:** FM-1 firmware pages, controls, tutorials, pack-driven UI and firmware feature PRDs

The shared design system owns CHOPPAH's product identity, brand voice, semantic visual roles and cross-product interaction contract. This extension applies that foundation to the FM-1's physical controls, firmware architecture and 240 × 240 display. It records current behavior; it does not silently redesign existing controls.

---

## 0. Authority and documentation contract

The [shared CHOPPAH design system](https://choppah.app/hub/developers/#design-system) is the authority for cross-product identity, shared interaction meanings and semantic visual roles. This document is the authority for their FM-1-specific application: physical controls, page architecture, knob assignments and hardware rendering limits. Documentation must describe firmware that exists, not an earlier release, an abandoned proposal or an assumed implementation.

The source-verified page-by-page implementation audit is [`docs/audits/FIRMWARE_PAGE_UX_AUDIT_2026-12-08.md`](audits/FIRMWARE_PAGE_UX_AUDIT_2026-12-08.md). It records current behavior, confirmed gaps and implementation priorities; it is an audit record, not a second specification.

- **Shared CHOPPAH design system:** product identity, brand voice, semantic visual roles and cross-product interaction contract.
- **This FM-1 extension:** physical control contract, page architecture, as-built knob map and firmware rendering boundaries.
- **`docs/PRD.md`:** FM-1 product scope, goals, non-goals and feature requirements.
- **Feature PRDs:** detailed intent and acceptance criteria for one feature; they must follow the shared contract and document the FM-1 adaptation without redefining global interaction meanings.
- **`app/docs/MANUAL.md`:** user-facing instructions for the current firmware. Its labels, page names, navigation and knob maps must match the shipped implementation.
- **`docs/STATUS.md`:** implementation state and evidence. A requirement is not "done" because a PRD describes it.
- **`docs/HARDWARE_CHECK.md` and release checklists:** physical-device acceptance and release gates, not alternate product specifications.
- **README, release notes, tutorials and video briefs:** user-facing claims must match current scope and implementation. Historical release notes must state their comparison window and explicitly identify features later removed.
- **`docs/archive/`:** historical specifications only. Archive documents must never be treated as current implementation guidance.

When firmware behaviour changes, update the implementation, this extension's control registry where relevant, the affected PRD/STATUS evidence, and the manual in the same change. Do not leave contradictory knob maps, navigation descriptions, screenshots or feature claims behind. If implementation and documentation disagree, inspect the current handler and renderer; do not assume either document is correct.

---

## 1. Shared product foundation

The shared design system defines CHOPPAH as a hands-on breakbeat instrument and sets the language, semantic colors, typography, accessibility expectations and interaction contract used across the Hub, FM-1, CHOPPAH Boy and other independent applications. Keep those meanings consistent when documenting or changing FM-1 behavior.

Shared rules include making the current context visible, separating navigation from editing, giving immediate feedback, making risky actions recoverable, identifying unavailable controls and keeping audio timing ahead of decoration. Refer to the Hub-hosted shared system for the full product-wide contract; do not duplicate or redefine it here.

## 2. FM-1 adaptation

The FM-1 extension maps the shared instrument language to its physical panel and constrained display. Its exact key, button, knob, modifier and page behavior is defined in the following control contract and as-built registries. Keep these details local to firmware documentation; an independent application defines its own target controls while preserving the shared interaction meanings.

- Make the active page, selected object, modifier and current K1–K4 assignments legible on the 240 × 240 display.
- Keep slice triggering and other performance gestures direct on the FM-1's physical keys.
- Use the firmware's theme system and hardware colors to express the shared semantic roles described by the Hub-hosted system.
- Respect the device's audio, memory, CPU and partial-redraw constraints.
- Every voice the sequencer plays is sample-derived. The sequencer schedules and transforms sample events; there is no synthesized drum voice and no generic MIDI-note instrument. The one synthesized voice is EDIT's mono bass (4.7, `docs/PRD_BASS.md`), played by hand from the white keys and not sequenced.
- Do not use the removed MATHCORE feature set or its terminology as current identity, navigation, UI language or feature rationale. It stays in `docs/archive/` as history. The Slice Map is sample analysis, not a remnant of it.

---

## 3. Physical control contract

### 3.1 K1–K4

K1–K4 are **contextual parameter controls**, not universal semantic roles such as “K1 always amount” or “K4 always output”. The current firmware already uses them differently on different pages and selected objects. Do not impose a made-up universal mapping.

Instead, enforce this contract:

1. Each page + subpage + selected-object type has one explicit K1–K4 assignment.
2. The assignment is documented in the page's knob matrix below and in the page's UI/foot labels.
3. The order must remain stable while the user is in that context.
4. If the context changes, the display must make the new context and assignments obvious before or at the same time as the knobs take effect.
5. Related objects use the same positions for equivalent controls wherever practical. Example: an FX slot and an ARP effect pad both expose three effect parameters on K1–K3 and MIX on K4.
6. K4 is not automatically “mix” or “output”; it is whatever the documented context says.
7. Unused controls are explicitly inactive. They must not be assigned meaningless or accidental behaviour.
8. Never silently repurpose a knob because a parameter or pack item is missing.
9. Parameter range, step size, direction, acceleration, default and persistence must be documented for any new assignment.
10. A modifier (SEL, held key, etc.) may change the assignment only when the modifier is visibly represented and the resulting mapping is discoverable.

### 3.1.1 More than four parameters — standard MORE tab

The FM-1 exposes four knobs. Any page, object or feature that needs more than four simultaneously relevant parameters must use the same two-bank pattern:

- The primary parameter bank is shown under its normal tab (for example **MAIN**).
- A **MORE** tab is displayed alongside the primary tab at all times. It must be visible even when MAIN is selected; do not hide it in a menu, require repeated page-button presses to discover it, or make users infer that extra controls exist.
- Selecting MORE exposes the next parameter bank, still mapped left-to-right to K1–K4. Returning to the primary tab restores its bank.
- Keep tab position, styling, selection indication and switching behaviour consistent across pages and objects.
- Use MORE only when there are additional meaningful parameters. Do not show an empty MORE page; if the feature has no extra parameters, omit the tab.
- The tab must identify the active bank clearly. Knob labels and values must update atomically with the bank switch so the display never shows labels from one bank while the knobs control another.
- A parameter that is not available in the current mode remains visibly inactive; do not shift other parameters into its position just to fill all four knobs.
- This convention applies equally to FX, ARP effect pads, loops, one-shots, and any future feature with more than four controls. A feature-specific exception requires an explicit product decision documented here.

### 3.1.2 Disabled-feature control state

When a feature or module is OFF, every knob that controls that feature must be visibly greyed out:

- Grey out the knob label, displayed value and associated control indicator using one shared off-state treatment.
- OFF does not automatically mean uneditable. If the current context still permits parameter editing while bypassed (for example, editing an FX slot while its effect is bypassed), the knob remains adjustable but is visually greyed out to communicate that the feature is not currently affecting the sound.
- If a control is genuinely unavailable in the current mode, it must be non-interactive as well as greyed out. Never leave an apparently active control that silently does nothing.
- Keep the feature's own enable/bypass control visually distinct and usable. Controls belonging to unrelated active features remain normal.
- If only part of a feature is unavailable, grey out only the affected controls; do not mute the entire bank unnecessarily.
- Restore the normal active styling immediately when the feature is enabled. No page revisit or delayed refresh should be required.
- Apply the same off-state treatment across FX, ARP, MIXER, GLOBAL and contextual held-key views. Use colour plus an explicit state cue; do not rely on colour alone.
- OFF, selected, inactive-by-design, unavailable-in-this-mode and zero-valued are different states and must not share one ambiguous visual treatment.

### 3.2 SELECT, ALGORITHM, PRESETS and page buttons

- **SELECT** walks the current page's menu, accordion sections and items. It stops at the ends; it does not wrap unexpectedly. On SEQ, SELECT navigates session items at overview zoom; once the selected pattern timeline is open, it selects the next event in the focused track, the view turning to that event's page. The footer identifies `SEL NAV` / `SEL EDIT`.
- **ALGORITHM** changes to the next / previous break on every page (EDIT's bass page included) except SEQ, where it zooms the session timeline through SUPERZOOM. SUPERZOOM removes header, tabs and effect pads, leaving the full-screen editor and compact knob labels. Break changes are quantised to the next bar while playing and immediate while stopped; the selected break is identified in the header. While the **SCRATCH effect pad** is held outside SEQ, ALGORITHM temporarily becomes the scratch jog instead.
- Tempo is set on the dedicated **TAP page**. When the shared header is shown, the current numeric tempo stays visible at its top right, labeled **BPM** or **EXT** when an outside clock owns it.
- **PRESETS** never changes the break. It retains the page task: FX type / shape, route IN AT, EDIT's bass engine, or pattern selection; with SEL held it selects the pattern, except on ARP where it selects the shown effect, loop or shot.
- A page button opens its page; pressing it again may cycle its documented sections/parts.
- HOME's parts, FX's chain/parts, MIXER's sections and GLOBAL's tabs should share the same navigation grammar: SELECT walks; the page button advances its documented section.
- Navigation must stop at boundaries unless wrapping is explicitly part of the task (for example a cyclic effect library).
- Do not use SELECT as both an invisible focus change and a destructive action.

### 3.3 SEL modifier

- SEL is the shift/modifier key.
- While SEL is held, show the current page's combinations full screen with its shifted knob names and values; releasing SEL returns to the page.
- The full-screen combinations view must identify the current page or section and remain current as the user navigates while holding SEL.
- SEL + control may expose a secondary operation, but the normal and modified operation must remain unambiguous.
- Holding SEL must never cause a control to change meaning without immediate visual indication.

### 3.3a PLAY, SONG mode and PLAY mode

- PLAY starts and stops the transport on every page. SEL + PLAY switches between **SONG** (patterns, session and recorder; the default) and **PLAY** (the break and the hands alone). It never starts or stops the transport.
- The header shows `PLAY` in the pattern's place while PLAY mode is on; in SONG it shows the pattern (`P3`, `P3>` while one waits for its bar or loop end).
- In PLAY mode nothing is recorded: REC, the punch and the pattern clear say `SONG MODE ONLY`. SEQ stays editable.
- The mode can't change while REC is armed or recording.

### 3.4 White keys and black keys

- White keys are the primary slice-performance surface except in explicitly documented contexts such as SEQ or TAP. On SEQ the sixteen keys are always the sixteen parts of what the view shows, at every zoom; their LEDs show where the open track has events.
- Holding a white key may expose that slice's loop controls; FX + held white key exposes its slice effect controls. The display must clearly identify which layer is active.
- Black keys are performance pads / pack-mapped performance actions. ARP gives them their dedicated page behaviour; pack mappings may supply loops or one-shots. With SEQ's SHOTS / LOOPS track open they are ARP's keys too (the strip shows the key map), so the sounds that track holds can be played and picked there.
- A tap, hold, latch and release are distinct gestures. Their behaviour and visual state must be consistent across pages.
- A key's held view takes visual priority over background content; the underlying page must not paint over it.

---

## 4. Canonical page architecture

Every page specification must define: purpose, entry/exit, sections, selection/focus, K1–K4, ALGORITHM break-selection behaviour, PRESETS, SELECT, page-button repeat behaviour, SEL combinations, white/black key behaviour, feedback, unavailable states and persistence.

### 4.1 HOME — performance surface

Purpose: the primary live break-playing view.

Parts: **PERFORM → SPLIT (MAIN / B / BASS) → GENERATOR**, with **LOOP** added while the selected break belongs to a pack.

- PERFORM is the default playable view.
- SPLIT presents two breaks as a performance relationship, not as a separate instrument. Each half identifies its current LIVE / SOLO / MUTED / OFF state; a break change waiting for the bar line is explicitly marked NEXT BAR.
- GENERATOR rearranges the currently loaded break while retaining the break as the sound source.
- GENERATOR K3 ROLL and K4 FILL report OFF at zero and remain editable so they can be re-enabled; K1 COMPLEXITY and K2 ANCHOR remain ordinary numeric controls at zero. Do not dim the whole page or treat zero as unavailable.
- LOOP exposes the pack break's own loop window and its K1–K4 controls; it is absent for built-in breaks.
- SELECT walks the available parts and their sub-items; HOME advances through those parts. If the selected break changes
  to a built-in break while LOOP is open, HOME returns to PERFORM.
- A held slice or pad view has priority over the background page.

### 4.2 FX — master effects chain

Purpose: build and perform the master processing chain.

- Six slots over four buses A–D and MASTER (24 Dec 2026): a tab a bus; SELECT walks the open bus's slots and parts, then the next bus; FX advances the bus.
- PRESETS selects the effect type for the focused slot.
- Normal slot view: K1–K3 are the effect's three primary parameters; K4 is MIX.
- MORE and MOD are explicit subpages, not unrelated screens.
- MOD uses K1 RATE, K2 DEPTH, K3 TARGET and K4 MIX; PRESETS selects SHAPE.
- SEL + K1–K4: BUS, FX TO (the slot's own sound in line, or alone to another bus), DRY, MIX. The open slot draws both halves' ways.
- Effect-specific parameter labels and ranges must be generated from the effect definition, not separately invented in each page.

### 4.3 ARP — performance pads and pack performance

Purpose: perform effects and pack-provided loops / one-shots while retaining the white-key slice surface.

- The focused black key determines the shown object.
- For an effect pad, K1–K3 are the selected effect's parameters and K4 is its mix; ARP advances MAIN / MORE / MOD as implemented.
- For a loop or one-shot, K1–K4 follow that object's documented MAIN / MORE controls.
- SELECT stays on ARP's black keys; white keys remain slices. Pack selection and settings live in GLO > PACK.
- The page **is** the black keys (PRD_LAYER 3.4b): eleven columns grouped as they lie (3 2 3 2 1). What sounds is open, and the shown key; the others are slim. Kinds differ by mark and colour: loop a ring in `C_AMB`, one-shot an arrow in white, effect no mark in `C_HI`, nothing an outline.
- A running loop comes out of the foot of its key as an opaque lane under all the keys, at most two; one-shots are marked on the lanes. The keys give up the height; nothing is ever drawn over an open key.
- The header is the shown key (number, name once, state, TARGET) with the tempo, REC and EXT; a break change is announced there as a message. There is no key strip and no tab row: the parts (MAIN / MORE / MOD) are the foot's first row, where other pages have the pads.
- Knob values are the foot's alone, not repeated in the picture. An effect pad's knobs are dimmed while the pad is off, lit while it sounds.
- Do not label this page as a synth arpeggiator.

### 4.3a GLO > PACK — pack pages and settings

Purpose: inspect and configure the loaded pack without interrupting the ARP performance surface.

- PACK takes GLO's full content area and uses the pack accordion: SELECT walks sections and items; SEL + SELECT changes the selected item's part.
- K1–K4 edit the selected pack, theme, loop, one-shot, effect pad, slice, pattern or MIDI setting.
- The header (on opening) names the selected pack or its section, item and part, the open section shows them; the row under the header is GLOBAL's tabs; each section supplies concise controls for its item type.
- Loading a pack opens GLO > PACK. ARP remains on the live keys and performance controls.

### 4.4 MIXER — levels, routing and groove

Purpose: make signal flow and levels understandable and controllable.

Tabs (24 Dec 2026): **LEVELS → ROUTE (BREAK / LOOPS / SHOTS / BASS / A–D / MASTER) → GROOVE**.

- LEVELS: K1 BREAK, K2 LOOPS, K3 SHOTS, K4 BASS (EDIT's bass, ROUTE's source 1). The view also displays FX as a signal path element.
- ROUTE source row: K1 LEVEL, K2 BUS, K3 SEND, K4 DJ filter; SEL + K2 WET.
- ROUTE bus row: K1 LEVEL, K2 WET, K3 INTO; K4 inactive.
- ROUTE MASTER row: K1 FX, K2 PADS, K3 CLICK, K4 OUT.
- GROOVE: K1 SWING; K2–K4 inactive in the current implementation.
- PRESETS on a source row selects where its SEND goes: ECHO or a bus.
- On LEVELS, SEL + K1–K4 edits the selected route row; on ROUTE K1–K4 do.
- The UI must make the selected row and signal path obvious; never show a generic knob label when the source-specific meaning is known.
- ROUTE draws a wire from each source to its bus, a thin one for its SEND, an effect's own sound down the right edge; the selected row lights its whole way.

### 4.5 GLOBAL — system and connectivity

Purpose: configure connectivity and playback/system behaviour, not mix or perform.

Tabs (23 Dec 2026): **CONNECT (MIDI / CHANNEL / MIDI IN) → PLAY (PITCH / VOICES) → SYSTEM (PITCH RANGE, RESET ALL, the bars played) → PACK**. SELECT walks the first three sections' items; GLO advances sections. PACK uses the full content area for pack pages and settings.

The four sections are equal tabs in the row under the header, the open one filled; its parts are a second line, the open one underlined: two levels, two treatments. The break's name is not repeated there. SYSTEM leads with one large thing (BARS PLAYED and its waveform); a label and its value never share a row's pixels. RESET ALL lives in the foot, and its question takes the whole body in `th_warn`.

| Context | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| MIDI | CLOCK IN | CLOCK OUT | BLUETOOTH (SEL: USB HOST) | MIDI TO |
| CHANNEL | BREAK CH (SEL: SEQ OUT) | BASS CH (SEL: NOTES IN) | PACK CH (SEL: CC IN) | SEND (SEL: PC IN) |
| MIDI IN, a note | PLAYS | inactive | inactive | BACK (SEL: TAKEOVER) |
| MIDI IN, a knob | DOES | FROM | TO | BACK (SEL: TAKEOVER) |
| PITCH | PITCH MODE (KEEP LENGTH / SPEED / RESAMPLE) | inactive | SNAP | inactive |
| VOICES | LOOP VOICES | SHOT VOICES | LOOP HOLD | inactive |
| SYSTEM | PITCH RANGE (±12 / 24 / 36 / 48 semitones) | DEBUG | SPLIT VIEW (CLASSIC / SPLIT / INTERCHANGE), once INTERCHANGE is unlocked; inactive until then. SEL + K3: USB AUDIO, FOLLOW MASTER (the foot: MASTER) / FIXED | RESET ALL confirmation |
| PACK | ACTIVE | THEME | AUTO | Changes with the selected pack item |

LINK (pairing two CHOPPAHs over Bluetooth) is gone since 29 Dec 2026.

### 4.6 SEQ — session editor

Purpose: put in and edit what the patterns play, at the appropriate level of detail. On the SEQ button since 16 Dec 2026 (EDIT's until then).

Levels: **SESSION → PATTERN → BAR → EVENT**. SEQ zooms in, SEL + SEQ out; SELECT walks, SEL + SELECT opens a track (20 Dec 2026: as on every page, SELECT is the walk).

Tracks, one open at a time, in this order: **FX PADS, SLICES, SHOTS / LOOPS, AUTOMATION, BASS** (the overview shows its row between SHOTS / LOOPS and AUTOMATION).

The overview (TE-25): what has a pitch or a sound of its own is a piano roll, never a single lane: SLICES its sixteen, SHOTS / LOOPS a row a sound used in the session (loops below shots), BASS a row a semitone (an octave at the least). Only FX PADS and AUTOMATION are one line, events on it beside their name, two fifths a roll's height. The rows are the whole session's, so they stay put from page to page.

BASS (TE-18): EDIT's bass notes as a piano roll in ice (SUBWAY's colour), a row a semitone, each note from its down to its up, the split's dotted; Cs and the note a key puts in next named on the left. White keys put in, pick and take out as on SLICES; K1 picks the note on an empty place. HIGHWAY paints the notes as a line across the road by pitch.

SHOTS / LOOPS (TE-17): the pack's loops (L1–L4) and one-shots (S1–S16), a row for each one used and for the one a key puts in next; nothing used yet, all the pack has. The black keys are ARP's; a loop or shot pressed is the sound the white keys put in. A one-shot's block is as long as its key is held, with a thin line for how long it sounds. A loop is one block from its on to its off, its bars marked, a white frame when picked (it is too wide to fill white). Without sounds in the pack: `NO SHOTS OR LOOPS`, and the black keys stay the pads.

HIGHWAY (TE-14) is the page left of SESSION's 128 bars: ALGORITHM left or SEL + SEQ opens it, ALGORITHM right or SEQ goes back; SEQ always opens on SESSION. It owns the whole screen: no header, tabs, pads or foot; a control's result shows at the bottom for the message's time. It is a view, not an editor: SELECT zooms it, everything else keeps SESSION's 128-bar job. A held pad stays in its picture (no pad view over it).

On HIGHWAY what is played stands on or over the road, what is moved beside it: slices are blocks in their lanes, the bass a line, pads gates, one-shots (TE-26) a spinning stone over the middle with its sounding length as its tail; only automation and loops are rails. The stone floats, so the slices under it stay readable.

CHOPPERS (TE-16) is the page left of HIGHWAY, reached and left the same way: a game on the same road, the whole screen. Its knobs are the riders' (K1 / K3 STEER, K2 / K4 GAS), PLAY or any knob begins a ride, PLAY ends it, PRESETS picks alone or against the machine, SEL + PRESETS the bikes once the RACER is unlocked (PRD R-12; until then the riders too), SELECT the lives on the title and the zoom on a ride (4 bars to 1/4), the white keys play the slices, REC is refused out loud. The title says the goal, what is good and what is bad, a card at a time, with the two choices and their controls named under it; on a ride only the scores, the lives, the level and one line saying what just happened are drawn over the road. Points won are shown in the winner's colour: its score lit, +N beside it, a strip down its side, a ring round its bike.

The map (TE-24): at pattern zoom and closer, `SEL NAV` and `SEL EDIT`, the open track has the map over it: the session's 16 patterns, then the pattern's eight bars, a bar 25 px, events in the track's colours, the view a white frame, the playhead `th_warn`. State about bars outside the view (a short pattern's blank ones: `BREAK ONLY`) belongs on the map, never in a box over the grid. The other tracks are one line of tabs under the grid, in their colour where they have events, grey where empty. A slice is never a number alone: number and role (`5 HAT`, two roles `1 K+S`, too quiet for a role `16 GHOST`).

White keys: a key is a 16th of the view, its column on screen (128 bars: P1–P16; one bar: the 16ths). `SEL NAV`: pick the place. `SEL EDIT`: put a slice on an empty place, pick a filled one, remove the picked one by pressing it again (the first press on a slice never removes it); SEL + key only picks. At every zoom a key held is a nudge: its part loops while it is held, and the session plays on in its ROUTE when it is let go; SELECT turned while it is held takes the part before or after instead of changing the track. A nudge never edits: in `SEL EDIT` a key edits on release. ORDER plays every bar of the timeline; the playhead does not skip blank bars.

Clearing (TE-15): **SEL + LFO** asks to clear what the view shows of the track in focus (ALL included, 128–16 bars); the part turns red (`th_warn`) and the foot becomes the question with its count. The same control again, at least 250 ms later, does it; SEL let go or any other control is a no. While a clear is asked or just done, the SEL combinations are not drawn over it and the view doesn't follow the playhead. SEL + K4's CLR tools and BAR's SEL + K3 left use the same step. **SEL + SAVE** on SEQ undoes and redoes the last clear. Any new destructive action on SEQ goes through `ed_ask`.

The knob map is level- and event-specific; see [PRD_TAKE_EDITOR.md](PRD_TAKE_EDITOR.md). SESSION K3 is intentionally unassigned in the current firmware. MIDI session playback output remains future scope in that PRD and must not be presented as a working control until implemented and tested. Do not flatten the editor into one universal four-knob map.

### 4.7 EDIT — the bass (SUBWAY)

Purpose: play and shape the one synthesized voice, a mono bass, by hand (`docs/PRD_BASS.md` v2). SEQ's old page (HITS and the KICK, SNARE and HAT lanes) is gone; its lanes are not to come back as a second sequencer beside 4.6, and the bass is not sequenced.

- The whole screen is SUBWAY: a tunnel drawn from the bass's own output, its own header (engine, note, tempo, crumb), the sections as tabs and the K1–K4 foot over it, in 60-row bands like HIGHWAY.
- Sections **ENGINE → TONE → ENV → MOD → MIX**: SELECT walks them and stops at the ends; EDIT again advances, round. HOME (or any other page button) leaves.
- PRESETS: the engine (SUB, 808, REESE, ACID, FM, FOLD), on every section; SEL + PRESETS the pattern. ALGORITHM: the break.
- White keys: the scale's notes (MINOR, PHRYGIAN, DORIAN, CHROMATIC) from the octave; OCT− / OCT+ the octave (not the break's pitch here). Black keys: the pads.
- Each engine keeps its own TONE, ENV and MOD. MIX's LEVEL, WET and SEND are the MIXER's own BASS bytes.
- Off-state: MOD's RATE / TARGET / SHAPE greyed while DEPTH is OFF; MIX's SEND greyed while WET is AROUND and SEND is 0.

### 4.8 TAP — tempo entry

Purpose: set tempo by tapping and see the beat/transport.

- K1 TEMPO, K2 FINE, K3 HALF / DOUBLE, K4 CLICK LEVEL.
- When external clock owns tempo, tempo knobs report that the external clock is in control rather than pretending to edit the tempo.

### 4.9 Context views — held slice, held pad, SPLIT and LOOP

These are not permission to invent a new UI grammar. They are contextual views with explicit contracts:
- Held slice loop: K1 LENGTH, K2 PITCH, K3 START, K4 MODE.
- Held slice effect (FX + white key): K1 EFFECT, K2 AMOUNT, K3 TONE, K4 LEVEL.
- Held black-key pads: the pad's named parameter set; assignments are per pad and must be declared in `pad_knob_name()` / the pad map. Never assume every pad uses all four knobs.
- DUB is the full-screen exception: while held, its picture fills 44–191 on every page, covering the waveform where one is normally shown; releasing it restores the waveform. Other held pad pictures keep H-006's layout.
- SPLIT MAIN: K1 SPLIT mode, K2 BREAK B, K3 BAR OF A, K4 BAR OF B.
- SPLIT B context (SEL or B selected): K1 mode OPTION, K2 B TEMPO, K3 B PITCH, K4 B LEVEL.
- SPLIT BASS (the third part): K1 FOLLOW (OFF / BREAK B / BREAK A), K2 PLAYS (KICKS / HITS / HOLD / LINE), K3 NOTE (the root on EDIT's OCTAVE), K4 UNDER (FULL / DUCK / OUT); SEL + a knob is B's, as on MAIN. Its panel is the two bars as slices by origin, the followed ones lit (DUCK a dark middle, OUT hollow), the bass's notes under them in ice. While the split's bass sounds, the split view tears between the break's slice (its own colour) and the bass (ice, SUBWAY's colour); its notes jerk its side and throw ice tears (PRD_BASS §10.5).
- Pack LOOP: K1 LENGTH, K2 FROM, K3 PITCH, K4 GAIN. SEL + a knob restores the pack's own setting.
- Split and loop contexts must be clearly shown in the page tabs and knob labels.

---

## 5. Knob assignment registry — source of truth

The following registry is the current as-built baseline, not a claim that every existing assignment is already ideal. Any intentional change must update this table and the implementation in the same change.

| Page / context | K1 | K2 | K3 | K4 | Notes |
|---|---|---|---|---|---|
| HOME / PERFORM | GATE | FILTER | FX | CMPLX | K1: OFF (no gate) down to 0 % (a silent break; keys and rolls still sound). K3 rides master FX wet; labels match the current on-device foot |
| HOME / GENERATOR | COMPLEXITY | ANCHOR | ROLL | FILL | ROLL/FILL at zero display OFF; knobs remain editable to re-enable |
| HOME / SPLIT MAIN | SPLIT MODE | BREAK B | BAR OF A | BAR OF B | Main split context |
| HOME / SPLIT B or SEL + knob | OPTION | B TEMPO | B PITCH | B LEVEL | Secondary context must be indicated |
| HOME / SPLIT BASS | FOLLOW | PLAYS | NOTE | UNDER | The bass under a break of the split (PRD_BASS §10) |
| HOME / LOOP | LENGTH | FROM | PITCH | GAIN | Pack break only |
| FX / slot MAIN | effect-specific | effect-specific | effect-specific | MIX / SEND / FREQ | Exact names by effect are listed below |
| FX / slot MORE | effect-specific | effect-specific | effect-specific | effect-specific / MIX | Use effect metadata and foot labels |
| FX / slot MOD | RATE | DEPTH | TARGET | MIX | PRESETS selects SHAPE |
| FX / slot, SEL held | BUS | FX TO | DRY | MIX | All six used and none on the open bus: inactive, the page says so |
| ARP / effect pad MAIN | PARAM 1 | PARAM 2 | PARAM 3 | MIX | Same parameter semantics as FX |
| ARP / effect pad MORE / MOD | effect-specific | effect-specific | effect-specific | effect-specific / MIX | Must match FX page |
| ARP / loop or shot | object-specific | object-specific | object-specific | object-specific | Live performance controls; pack settings are in GLO > PACK |
| MIXER / LEVELS | BREAK LEVEL | LOOPS LEVEL | SHOTS LEVEL | BASS LEVEL | FX is shown in the mix picture |
| MIXER / ROUTE source | LEVEL | BUS (SEL: WET) | SEND | DJ FILTER | PRESETS = the send's target; sources BREAK, LOOPS, SHOTS, BASS |
| MIXER / ROUTE bus | LEVEL | WET | INTO | inactive | A, B, C, D |
| MIXER / ROUTE MASTER | FX | PADS | CLICK | OUT | Master after FX chain |
| MIXER / GROOVE | SWING | inactive | inactive | inactive | K1 only |
| GLOBAL / MIDI | CLOCK IN | CLOCK OUT | BLUETOOTH | MIDI TO | CLOCK IN: OFF / FOLLOW / FOLLOW X2 (M-008; CC 45, M-010). The header's tempo label: BPM, EXT, EXT X2, TO X2 / TO X1 while CC 45 waits for the bar |
| GLOBAL / CHANNEL | BREAK CH (SEL: SEQ OUT) | BASS CH (SEL: NOTES IN) | PACK CH (SEL: CC IN) | SEND (SEL: PC IN) | PRD M-018, M-009, M-015. A lane whose channel another has: in `th_warn`, saying who has it |
| GLOBAL / MIDI IN | PLAYS (a note) / DOES (a knob) | FROM (a knob) | TO (a knob) | BACK (SEL: TAKEOVER) | PRD M-018, M-019. The message shown is the object the knobs edit; nothing come in yet: only K4 |
| GLOBAL / PITCH | PITCH MODE | inactive | SNAP | inactive | GRAIN is the STRETCH pad's |
| GLOBAL / VOICES | LOOP VOICES | SHOT VOICES | LOOP HOLD | inactive | |
| GLOBAL / SYSTEM | PITCH RANGE | DEBUG | SPLIT VIEW (once unlocked, PRD S-044); SEL + K3 USB AUDIO | RESET ALL | K4 requires two-turn confirmation |
| GLOBAL / PACK | ACTIVE | THEME | AUTO | Item-specific settings in the selected pack section |
| SEQ / SESSION REC | SOURCE | MODE | LANES | COUNT-IN | |
| SEQ / SESSION | LAUNCH | ROUTE | HOLD | FX | SEL + K3 picks a tool, SEL + K4 runs it; LAUNCH, ROUTE, HOLD and the CHAIN are kept with the settings |
| SEQ / HIGHWAY | as SESSION | as SESSION | as SESSION | as SESSION | no foot: the knob turned shows at the bottom for a moment |
| SEQ / CHOPPERS | STEER, player 1 | GAS, player 1 | STEER, player 2 | GAS, player 2 | no foot; the first turn of K3 or K4 puts player 2 in; SEL changes no knob |
| SEQ / PATTERN | BARS | NEXT | QUANT | TOOLS | |
| SEQ / BAR | SHIFT | SWING | DEL / COPY | PUNCH | SEL + K3 invokes bar tool |
| SEQ / EVENT HIT | SLICE | NUDGE | LENGTH | VELOCITY | SEL changes nudge/delete/copy semantics |
| SEQ / EVENT PAD | PAD | NUDGE | LENGTH | inactive | |
| SEQ / EVENT SHOT | SOUND | NUDGE | LENGTH | DEL/COPY | SEL + K4 acts; a chromatic note: K1 NOTE |
| SEQ / EVENT LOOP | SOUND | NUDGE | LENGTH (beats) | DEL/COPY | SEL + K4 acts; a copy goes in after the loop itself |
| SEQ / SHOTS / LOOPS, empty place | SOUND | — | — | — | K1 picks what a white key puts there; nothing is added |
| SEQ / EVENT BASS | NOTE | NUDGE | LENGTH | DEL/COPY | SEL + K4 acts; NOTE a semitone a detent (PRD_BASS §11.3) |
| SEQ / BASS, empty place | NOTE | — | — | — | K1 picks the note a white key puts in; heard when stopped |
| SEQ / EVENT MOVE | — | SHIFT | — | VALUE | K1 and K3 are unassigned until implemented |
| EDIT / ENGINE | ENGINE | OCTAVE | SCALE | GLIDE | PRESETS = ENGINE on every section; GLIDE > 0 is legato |
| EDIT / TONE | engine-specific | engine-specific | engine-specific | DRIVE | SUB SHAPE / OCT SUB / PUNCH; 808 DROP / DROP TIME / CLICK; REESE CUTOFF / DETUNE / RES; ACID CUTOFF / RES / ENV; FM RATIO / INDEX / OCT SUB; FOLD FOLD / FOLD MOD / OCT SUB |
| EDIT / ENV | ATTACK | DECAY | SUSTAIN | RELEASE | Per engine |
| EDIT / MOD | RATE | DEPTH | TARGET | SHAPE | Tempo-synced LFO; RATE / TARGET / SHAPE greyed while DEPTH is OFF |
| EDIT / MIX | LEVEL | BUS | SEND | DUCK | LEVEL / BUS / SEND = MIXER's BASS; DUCK on the break's kick slices |
| TAP | TEMPO | FINE | HALF / DOUBLE | CLICK LEVEL | External clock locks tempo editing |
| Held white key / loop | LENGTH | PITCH | START | MODE | SEL resets |
| Held white key + FX | EFFECT | AMOUNT | TONE | LEVEL | Per-slice effect |
| Held black key / ROLL 1/8, 1/16, 1/32 | RATE | DECAY | PITCH | LEVEL | Shared roll settings |
| Held black key / REVERSE | SPEED | inactive | inactive | inactive | |
| Held black key / GLITCH (GLITCH mode) | MODE | GRID | AMOUNT | PATTERN | One bar; K1 switches to CHROMATIC |
| Held black key / GLITCH (CHROMATIC mode) | MODE | ROOT | SCALE | OCTAVE | Active slice on the other 26 keys; animated scale keyboard; K1 switches to GLITCH |
| Held black key / HALF | MODE | SPEED | inactive | PITCH | |
| Held black key / DOUBLE | MODE | RATE | STYLE | PITCH | HALF SPEED in DOUBLE mode |
| Held black key / STRETCH | MODE | RATE (x2.0–x32.0) | GRAIN (10–80 ms) | TIME (OFF, 1/16–4 BARS) | HALF SPEED in STRETCH mode; GRAIN also sets KEEP LENGTH's; SEL + K4 = RELEASE (OFF, 1/16–4 BARS), the picture staying on. Let go, the picture stays until it is back, the knobs already the page's |
| Held black key / S950 | MODE | RATIO (25–2000 %) | D-TIME (20–2000 samples) | AUTO-D (OFF / ON) | HALF SPEED in S950 mode; SEL + K4 = TYPE (MONO / POLY), the picture staying on; turning D-TIME takes AUTO-D off |
| Held black key / TAPE STOP | MODE | STOP | SPIN UP | inactive | MODE selects TAPE / SCRATCH / CHOKE |
| Held black key / CHOKE | MODE | REPEAT (OFF, 1/4, 1/8, 1/16) | NEW SHOT (HIT / PRESS) | SHIFT (−50–50 %) | TAPE STOP in CHOKE mode; SHIFT only with a REPEAT; ALGORITHM hits again: right another shot, left the same one |
| Held black key / GATE | RATE | LENGTH | inactive | inactive | |
| Held black key / RANDOM | MODE | AMOUNT | PITCH | mode-dependent | K4 inactive in SHUFFLE, RANGE in DRIFT, TWIST in TWIST |
| Held black key / FILTER | TARGET | RESO | SPEED | inactive | |
| Held black key / DUB | PRESET | FEEDBACK | TONE | MIX | The pad's own DUB (its own settings, line and tail); K1 picks one of the 12 presets (`*`: edited); never edits a chain slot. A time longer than its share of the delay pool shows `TIME n MS` |
| ARP / LOOP MAIN | LEVEL | FILTER | QUANT | AUTO | |
| ARP / LOOP MORE | BARS | FROM | GROUP | inactive | |
| ARP / SHOT MAIN | LEVEL | PITCH | DECAY | BREAK (OVER / CHOKE) | If chromatic mode is on: ATTACK / DECAY / SUSTAIN / RELEASE |
| ARP / SHOT MORE | MODE | GROUP (OFF, 1–4) | QUANT | CHROMA | |
| ARP / PACK | ACTIVE | THEME | AUTO | inactive | Section-dependent; other sections inherit their object's map |


### 5.1 FX MAIN parameter names

The selected effect's metadata defines the labels. Current MAIN assignments:

| Effect | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| FILTER | CUTOFF | RESO | MODE (LP / BP / HP) | MIX |
| CRUNCH | BITS | RATE | DRIVE | MIX |
| DRIVE | GAIN | TONE | LEVEL | MIX |
| PUNCH | AMOUNT | ATTACK | RELEASE | MIX |
| FLANGER | RATE | DEPTH | FEEDBK | MIX |
| RING MOD | FREQ | SPREAD | inactive | MIX |
| TREMOLO | RATE | DEPTH | PAN | MIX |
| REVERB | SIZE | TONE | PRE | MIX |
| DUB (a chain DELAY: CORE) | TIME | FEEDBACK | TONE | MIX |
| DELAY (a black key's) | inactive | inactive | inactive | SEND |
| 3-BAND EQ | LOW | MID | HIGH | FREQ (mid-band frequency) |
| TAPE | DRIVE | WARMTH | WOW | MIX |
| MB COMP | LOW | MID | HIGH | MIX |
| CLIP | DRIVE | KNEE | CEILING | MIX |
| BAND GATE | THRESH / PATTERN / ROLE | KEY | GATES | MIX |
| SHAPER | ATTACK | SUSTAIN | LENGTH | MIX |

BAND GATE keeps threshold, key, gates and mix on MAIN; K1 changes to PATTERN or ROLE for STEP and SLICE. MORE maps RANGE, ATTACK, RELEASE and TRIGGER to K1–K4. Its focused view has two columns of three compact slots above the full detail, with a keyed-band response, live input/threshold meter (or pattern / role for STEP / SLICE), gate-scope map and release contour down to RANGE. New slots start at −40 dB.

SHAPER's ATTACK and SUSTAIN go either way about 0 % in the middle. Its picture is two hits' levels: what comes in dotted, what comes out filled.

A chain DELAY is DUB: PRESETS cycles its effect like any other FX slot, SEL + PRESETS picks the pattern, and SELECT walks PRESET, CORE, COLOR, MOTION and UTILITY. A DUB open under the cursor keeps its own view, as an MB COMP does: the six slots fold into two columns of short lines and the DUB's own view takes the rest. PRESET is first; its body is the live echo visual over that whole view, with the selected sound's name on it (its `*` once edited) and the visual in that sound's own colours; K1 selects a sound, and K1's value shows its full name, left under the knob's name. CORE's TIME turns from 1/16 into stepped 0.1–80 ms choices at its short end; if a tempo division is capped by the delay pool, K1 shows the time it plays. The echo taps orbit with short trails; wet level kicks radial bursts, and turning a knob briefly shifts the colours. In COLOR, K3 selects FILTER mode and K4 sweeps CUTOFF; the cutoff peak is drawn on the orbit, and the feedback filter has linked, fixed resonance. The chain DUB's K4 MIX is a send (the sound untouched, the echoes at full). The chain plays one DUB: a second DELAY passes the sound on and shows `OFF: ONE DUB` (in the folded strip too, where it stands where the slot's mix would be); PRESETS can change it. Trying to add DELAY in another slot while a DUB is active skips over DELAY (`ONE DUB IN THE CHAIN`). A black key's DELAY is a send (K4 SEND) into the DUB: the chain's when it plays, else the DUB pad's. EQ's K4 is the mid-band frequency. An empty effect or an effect parameter with no label must expose no active control.


### 5.2 FX MORE and MB COMP detail maps

MORE is not a generic fourth knob page. Each effect supplies up to four additional parameters. K1–K4 use these names in order; when an effect has fewer than four MORE parameters, K4 remains MIX. Where a fourth MORE parameter exists, it takes K4 instead of MIX.

| Effect | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| FILTER | DRIVE | SLOPE | SPREAD | MIX |
| CRUNCH | TONE | DITHER | inactive | MIX |
| DRIVE | SHAPE | BIAS | LOW CUT | MIX |
| PUNCH | RATIO | MAKE-UP | SC HPF | MIX |
| FLANGER | DELAY | SPREAD | SYNC | MIX |
| RING MOD | WAVE | MODE | inactive | MIX |
| TREMOLO | SHAPE | SMOOTH | inactive | MIX |
| REVERB | WIDTH | LOW CUT | MOD | DIFFUSE |
| DUB PRESET | Selected preset's full name | inactive | inactive | MIX |
| DUB COLOR | DRIVE | WIDTH | FILTER (OFF / LOW-PASS / HIGH-PASS) | CUTOFF |
| DUB MOTION | MOD RATE | MOD DEPTH | FB PAN | FREEZE |
| DUB UTILITY | SAFE | INPUT | OUTPUT | DUCK |
| 3-BAND EQ | LOW F | MID Q | HIGH F | LEVEL |
| TAPE | FLUTTER | WOW RATE | HISS | MIX |
| MB COMP | — | — | — | — |
| CLIP | BIAS | OUTPUT | inactive | MIX |
| BAND GATE | RANGE | ATTACK | RELEASE | TRIGGER |
| SHAPER | SC HPF | OUTPUT | CLIP (OFF / SOFT) | MIX |

An em dash means there is no MORE page for that effect; MB COMP has its own six-page detail map below. A missing K1–K3 parameter position is inactive; K4 remains MIX unless a fourth MORE parameter exists.

**MOD (all supported effects):** K1 RATE, K2 DEPTH, K3 TARGET, K4 MIX. PRESETS selects SHAPE. TARGET selects which of the effect's four base settings is modulated.

**MB COMP detail pages:**

| Part | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| AMOUNT | LOW amount | MID amount | HIGH amount | MIX |
| LOW | THRESH | RATIO | ATTACK | RELEASE |
| MID | THRESH | RATIO | ATTACK | RELEASE |
| HIGH | THRESH | RATIO | ATTACK | RELEASE |
| GAIN | LOW gain | MID gain | HIGH gain | SOLO |
| X-OVER | LOW X | HIGH X | KNEE | OUTPUT |

The effect name, part name and parameter labels must always identify the current context. FX and ARP must use the same definitions and ranges for the same effect.

**Important audit note:** the implementation has additional modifier-dependent behaviour, per-effect MORE controls, per-pad assignments and pack-dependent loop/shot controls. The table is a map, not a substitute for checking `knob_turn()`, `fx_knob_turn()`, `pad_knob_name()`, `ly_turn()`, `global_turn()`, `ed_turn()`, `seq_turn()` and their value/label renderers.

---

## 6. FM-1 visual extension

### 6.1 Overall feel

Follow the shared design system's visual roles and interaction feedback. On the FM-1, express them through a compact, flat, high-contrast instrument display; avoid decorative UI that competes with the sound or obscures a physical control's state.

### 6.2 Visual hierarchy

1. **Sound / performance state** — waveform, slice blocks, playhead, active pads and transport.
2. **Current context** — page, section, selected break / slot / key / lane.
3. **Actionable controls** — K1–K4 labels and values, selected item, modifier state.
4. **Supporting information** — clock source, MIDI state, pack state, status and hints.

A selected object must be visually obvious. A live state must not be confused with a selected state. A disabled state must not look active.

Use one disabled-control style across firmware pages: dim the knob labels, values and indicators owned by an OFF feature while leaving its enable/bypass control interactive. Pair color with a visible state cue as required by the shared interaction contract.

### 6.3 Colour

The shared design system defines semantic color roles; the firmware theme maps them to the FM-1 palette. With no pack theme on, the firmware draws these (`theme_apply` in `app/app.c`, and fm1-base's AMBER palette, `APP_PALETTE`). The screen is 16-bit, so it shows the nearest RGB565 value.

| Role | Default | In the code |
| --- | --- | --- |
| Ground | `#000000` | `th_bg` |
| Slice blocks | `#18181E` | `th_block` |
| Rules, separators | `#222228` | `C_LINE` |
| Inactive, empty steps, units | `#4A4A52` | `C_DIM` |
| Labels | `#96969E` | `C_GRAY` |
| Secondary text | `#E8881E` | `C_AMB` |
| Values, curves | `#FFB846` | `C_HI` |
| Lit slice blocks | `#FFB846` | `th_block_hi` |
| Warning | `#FF6848` | `th_warn` |

The brand palette for artwork and video (`#3F3735`, `#B44C31`, `#F3CD82`, `#619483`, `#BF5F2D`) is not the firmware's theme.

Keep each value assigned to the same semantic role throughout the firmware. Do not hard-code a color where the theme system supplies the role. Pack themes may change the rendered values, but must preserve contrast and the shared meanings for selected/focused, active/sounding, inactive/dimmed, warning/destructive and supporting information.

### 6.4 Waveforms and slice blocks

- The waveform is a functional performance display, not decoration.
- The playing region, playhead, slice boundaries and selection must remain distinguishable.
- Use the shared waveform renderer and slice-block conventions rather than one-off page drawings.
- Slice role markings, when present, describe detected sample content; they do not imply synthesized voices.
- Split views must preserve each break's identity and make A/B state immediately legible.

### 6.5 FM-1 feedback and motion

Keep motion and feedback consistent with the shared interaction contract. On the FM-1:

- **Living waveforms** — waveforms communicate the break's playback, slice structure and movement. They should feel alive because the audio is moving, not because decorative noise is being added.
- **Reactive meters** — meters respond to real signal / engine state, with clear attack, decay and peak behaviour. They must not be arbitrary animations.
- **Smooth transitions** — page, section, selection and performance-state changes should feel continuous and intentional. Avoid abrupt visual resets.
- **Tactile feedback** — keys, pads, knobs and modifiers should have immediate, legible visual feedback that reinforces the physical action and its audible result.

Do not use random flashing or decorative motion that competes with the break.

The demo (PRD 12.4) is the one place for show: still the break's own slices, Slice Map and tempo, drawn with the pages' own functions, its lights following the same hits; it has no controls and any touch ends it.

### 6.6 Animation and rendering constraints

- Use one shared graphics / animation system for common waveform, meter, transition and interaction behaviours. Pages may supply state and content; they must not invent competing animation engines.
- Prefer dirty-region redraws and retained visual state. Do not clear and repaint the full screen for ordinary parameter or animation updates.
- Do not introduce a full-screen framebuffer. Preserve the existing constrained canvas / strip rendering model.
- No flashing, strobing or flicker as a substitute for state indication.
- No animation work in the audio callback / interrupt. Audio timing must never depend on animation timing.
- No buffer races: drawing and audio must have clear ownership and synchronisation for any shared data.
- A visual transition must never block, interrupt or destabilise audio playback.
- Partial redraws must not leave stale pixels or allow one view to paint over a higher-priority held-key view.
- Respect the 240 × 240 display and 240 × 60 canvas strip constraints.

### 6.7 Text

- Use concise, hardware-friendly labels.
- Use the same parameter name in the knob label, value announcement, manual and documentation.
- Avoid abbreviations unless they are established and understandable (FX, BPM, MIDI, DJ).
- Never rely on colour alone to communicate a state.

---

## 7. FM-1 components and implementation boundaries

- Common drawing, text, graphics and animation helpers belong in shared UI infrastructure, not copied into page files.
- Reuse the shared waveform renderer, reactive meter primitives, transition behaviour, slice block renderer, selection treatment, knob foot/labels, accordion pattern and held-key/pad view rules.
- Effect parameter names/ranges should come from shared effect metadata.
- Every page owns its state and input handler, but it must conform to the shared interaction contract and the FM-1 control contract above.
- Avoid page-specific alternate implementations of a component that already exists.
- Keep audio engine / DSP code independent from UI presentation and platform APIs, following the repository's existing architecture.
- Pack-provided content may add objects and labels, but cannot silently redefine global control semantics.

---

## 8. Feature and PR requirements

Every new or materially changed UI feature must include:

1. Shared identity or interaction rule it extends, and why this FM-1 adaptation belongs in CHOPPAH.
2. Page / section and navigation path.
3. Exact K1–K4 map, including labels, ranges, steps and inactive controls.
4. SELECT, PRESETS, page-button and SEL behaviour.
5. White-key / black-key behaviour, including tap / hold / latch / release.
6. Visual states: idle, selected, active, held, disabled, unavailable, warning and confirmation as applicable.
7. Audio / timing implications and FM-1 resource cost.
8. Persistence / compatibility impact.
9. Host scenario coverage for interaction and regression.
10. Documentation updates to this design system and the relevant PRD/manual.

A feature is not design-complete if its knob map or navigation is undocumented.

---

## 9. Consistency audit checklist

### Documentation audit

- [ ] README and product overview describe the current sample-only break instrument and current feature set.
- [ ] Manual and interactive site control map (`app/site/controlmap.html`) page names, navigation, knob labels, ranges, modes and screenshots match the current renderers and handlers.
- [ ] Every feature PRD links to this design system and does not introduce conflicting global control conventions.
- [ ] PRD and STATUS agree on current scope, implementation state and evidence.
- [ ] Hardware checks and release TODOs exercise current features, not removed engines or obsolete stress procedures.
- [ ] Release notes state their historical comparison window and do not imply removed features are currently available.
- [ ] Screen-reader words, tutorials, video briefs, screenshots and promotional copy show only current firmware behaviour.
- [ ] Archive-only specifications are clearly labelled historical and are not linked as current guidance.


Use this for every page and during the full-firmware audit.

- [ ] Page identity and purpose match the product identity.
- [ ] The page has a clear default / entry state and exit path.
- [ ] SELECT and page-button navigation follow the shared grammar.
- [ ] Every K1–K4 assignment is present in the registry and visible on-device.
- [ ] Knob meaning does not change without an explicit, visible context change.
- [ ] Inactive controls are visibly inactive; no silent no-ops.
- [ ] Any context with more than four parameters exposes a persistent, visible MORE tab beside its primary tab; both banks use consistent K1–K4 positions.
- [ ] Controls belonging to an OFF feature are greyed out; they remain adjustable when the current context supports editing while OFF, and are non-interactive only when genuinely unavailable. The enable/bypass control remains usable and re-enabling restores active styling immediately.
- [ ] Equivalent controls use equivalent positions and labels across pages.
- [ ] PRESETS and ALGORITHM have the documented page-independent roles.
- [ ] SEL combinations are discoverable and their effects are visible.
- [ ] White / black key tap, hold, latch and release states are consistent.
- [ ] Held-key and held-pad views have correct visual priority.
- [ ] Parameter names and values agree across screen, speech, manual and docs.
- [ ] Selected, active, sounding and disabled states are visually distinct.
- [ ] No flicker, stale redraw, overlapping view or misleading animation.
- [ ] No removed MATHCORE terminology or concepts re-enter the current UI.
- [ ] Host scenarios cover the changed page and shared interaction patterns.
- [ ] Audio, clock, flash, RAM and CPU constraints remain satisfied.

---

## 10. Known follow-up audit work

### Confirmed as-built deviations (source inspected 8 Dec 2026)

These are implementation findings, not proposed behaviour:

1. **MORE tab discoverability is not implemented yet.** `app/ui/main.c:draw_tabs()` shows the currently active FX/ARP part in the trailing crumb (for example, FILTER MORE); it does not keep MAIN and MORE visible together. The persistent paired-tab rule above is the target and needs a firmware implementation.
2. **FX bypass styling is only partial.** `app/ui/main.c:draw_foot()` dims the parameter label for a bypassed FX slot, but still draws its value in white. The value and associated indicator must use the shared OFF styling too. Editing a bypassed slot remains allowed; greyed is a status cue, not an automatic lock.
3. ~~**SEQ SESSION K3**~~ Closed 20 Dec 2026: K3 is HOLD (what a held pattern key loops), as `ed_turn()` does.
4. **Documentation contained retired product claims.** The player manual, release TODOs, hardware stress procedure, Layer / Packs PRDs and video catalogue had stale feature or control descriptions. This branch has corrected the known high-impact examples; continue the cross-document pass before marking the audit complete.


This first pass establishes the product identity and documents the as-built control map from the current source. The confirmed deviations above mean the firmware is **not yet fully compliant**; the page-by-page audit remains open.

The next audit pass should inspect and reconcile, in this order:

1. **Knob labels vs behaviour:** compare each handler with the foot/value renderer; resolve any stale or missing labels.
2. **Inactive controls:** replace silent no-ops with explicit inactive states or remove their misleading affordance.
3. ~~**SEQ SESSION K3**~~ Closed 20 Dec 2026: HOLD.
4. ~~**SEQ lane map**~~ Closed 16 Dec 2026: the lanes are gone.
5. **Layer map:** extract exact loop and one-shot MAIN / MORE assignments from `ly_turn()` and pack metadata.
6. **FX detail map:** inventory each effect's MAIN / MORE / MOD controls and ensure ARP and FX match.
7. **Pad map:** inventory all eleven black-key pads, their actual knob labels, unused controls and mode-dependent assignments.
8. **Navigation audit:** verify SELECT boundaries, repeated page-button behaviour, focus restoration and modifier discoverability.
9. **Visual audit:** compare all pages for hierarchy, colour semantics, selection, held views, labels and redraw correctness.
10. **Manual alignment:** ensure the user manual describes the final, not historical, behaviour.

Do not make broad control remaps as part of a documentation-only change. Propose a specific mapping change with its usability reason, affected pages and migration implications before changing firmware behaviour.

---

## 11. Source references

Current implementation references (verify paths before refactoring):
- Interactive manual control map: `app/site/controlmap.html` (its `PAGES` registry must match `app/ui/main.c` and this document)
- Shared UI state / waveform / colour helpers: `app/ui/common.c`
- Header, waveform and slice blocks: `app/ui/screen.c`
- Physical controls and page dispatch: `app/ui/main.c`
- FX chain and effect parameter handling: `app/ui/fx.c`
- Black-key pad parameter map: `app/ui/pads.c`
- White-key loop and slice-effect controls: `app/ui/keys.c`
- GLOBAL and SPLIT controls: `app/ui/global.c`
- ARP and pack performance context: `app/ui/arp.c`
- SEQ, the session editor's controls: `app/ui/edit.c` (its events: `app/ui/rec.c`)
- MIXER levels and routing: `app/ui/mixer.c`
- Product requirements: `docs/PRD.md`
- Layer controls: `docs/PRD_LAYER.md`
- Session editor: `docs/PRD_TAKE_EDITOR.md`
- Manual: `app/docs/MANUAL.md`

This document is the design authority. Feature PRDs may add detail, but must not contradict it without an explicit product decision and an update here.
