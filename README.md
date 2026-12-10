# CHOPPAH: a live breakbeat instrument for the M-VAVE FM-1

![CHOPPAH: Amen chopper for the FM-1](docs/img/choppah-banner.png)

CHOPPAH turns the [M-VAVE FM-1](https://www.m-vave.com/) into a hands-on live breakbeat instrument: a break cut into sixteen slices
on the white keys, momentary effect pads on the black keys, a generator that rearranges the break as it plays, and
a master effects chain (six slots, any of filter, crunch, drive, punch, flanger, ring mod, tremolo, reverb,
ping-pong delay, 3-band EQ, tape saturation, multiband compressor, clipper, a gate keyed on a frequency band, in
any order), effects per slice, 16 patterns with a step sequencer and recording, a Slice Map (the break's own kicks, snares and hats found by ear,
for the drum lanes and MIDI's drum notes), MIDI notes for the slices
and drums, a DJ filter on the break and a mixer. Every sound is the break's: nothing is synthesised. Built on
[fm1-base](https://github.com/charlesvestal/fm1-base) (MPL-2.0).

**Product identity and UI rules:** [CHOPPAH Product Identity & Firmware Design System](docs/CHOPPAH_DESIGN_SYSTEM.md) — the source of truth for page behaviour, knob assignments and visual consistency.

![CHOPPAH's screens: the splash, the start screen, the slicer view, playing, a slice held, a roll](docs/img/screens.png)

![Holding a pad shows its effect and puts its settings on K1-K4: roll, reverse, glitch, half/double, tape stop, gate, random, filter, dub](docs/img/pads.png)

- **Try it in your browser** (no FM-1 needed): <https://choppah.app/emu/>
- **Install it** (Chrome or Edge, with the FM-1 plugged in): <https://choppah.app/install/>
- **Read the manual**: <https://choppah.app/manual/> (source: [app/docs/MANUAL.md](app/docs/MANUAL.md))
- **Download the firmware**: [releases](https://github.com/profikid/fm1-break-choppah/releases), or from [choppah.app](https://choppah.app/)

Installing is at your own risk; the installer can put M-VAVE's own firmware back, and an FM-1 that fails to start
twice comes up in a safe mode the installer can still reach. If your FM-1 runs M-VAVE's FM1 Open firmware, restore
M-VAVE's original firmware first ([docs/FLASHING.md](docs/FLASHING.md)).

**Status: CHOPPAH 2.0 release planning.** The current default branch is a development snapshot, not a 2.0 release candidate or a hardware-validated release. See [the 2.0 release plan](docs/RELEASE_2.0.md), [release checklist](docs/FIRMWARE_RELEASE_TODOS.md) and [implementation status](docs/STATUS.md). Physical FM-1 CPU, timing, flash-write and long-soak acceptance is still required before release. The sample engine, slicer, performance pads, effects, patterns, the recorder, pack v2, themes, key maps and the Layer's core loops / one-shots are implemented and covered by host-side tests. The remaining firmware work is tracked in [the PRD status matrix](docs/STATUS.md) and [the firmware release TODOs](docs/FIRMWARE_RELEASE_TODOS.md). Physical FM-1 CPU, timing, flash-write and long-soak acceptance is still required before calling the release hardware-validated.

## Where to find CHOPPAH

| Where | What it is |
| --- | --- |
| [The Firmware Hub](https://thefirmwarehub.com) | The FM-1's firmware catalogue: install and update from one place |
| [mutant.cloud](https://mutant.cloud/#/p/choppah) | Self-serve catalogue: install over USB-MIDI in the browser, no account needed |
| [fm1-editor.com](https://fm1-editor.com/firmware/) | The community's firmware list with pictures |
| [awesome-fm-1](https://github.com/cicloid/awesome-fm-1) | The community's list of firmwares, tools and open-source work for the FM-1 |
| [awesome-music-gear-firmware](https://github.com/Lapin/awesome-music-gear-firmware) | Custom firmware for music gear, by maker |
| [FM-1 Firmware Atlas](https://github.com/wero1414/atlas-fm-1) | Every firmware with its features, compared |
| [aroum's FM-1 Resource Hub](https://github.com/aroum/fm1-custom-fw) | A directory of 40+ custom firmwares, plus SysEx docs and a flasher |
| [The FM-1 emulator](https://joakimeriksson.github.io/fm1-emu/) | Runs FM-1 firmwares in your browser: try CHOPPAH before you flash it |

**Questions, bugs or ideas:** [the repository's issues](https://github.com/profikid/fm1-break-choppah/issues) and
[discussions](https://github.com/profikid/fm1-break-choppah/discussions). The community's own places are
[r/MVaveFM1](https://www.reddit.com/r/MVaveFM1/) and the FM-1 Discord.

## Panel

| Control | Does |
| --- | --- |
| White keys 1–16 | Slices: at the next snap point while playing (1 slice by default), at once while stopped. **Hold to loop**: the key's view shows its window and playhead, and **K1–K4 set that key's loop**: length (1/64 … 2 bars), pitch, start, mode (loop, ping-pong, reverse, one shot); SEL resets it. **Key held + FX**: that slice's own effect instead (LO-PASS, HI-PASS, CRUNCH, DRIVE, RING MOD, ECHO / VERB throws, and its LEVEL) |
| Black keys 1–11 | Pads, while held: ROLL 1/8 · 1/16 · 1/32 · REVERSE · GLITCH · HALF / DOUBLE · TAPE STOP / SCRATCH · GATE · RANDOM · FILTER THROW · DUB (a throw into the delay). Each shows its own animation while held, and **K1–K4 tune it** (rate, decay, length, speed, pitch, feedback…). HALF's K4 pitch is independent of DOUBLE's. The rolls have a LEVEL for quiet ghost-note rolls, and their DECAY fades down or swells up |
| PLAY | Play / stop · HOME + PLAY: back to bar 1 |
| ALGORITHM | EDIT: timeline zoom, then SUPERZOOM; elsewhere, next / previous break; while the SCRATCH effect pad is held outside EDIT, jog the record |
| ENV | **TAP TEMPO**, the whole screen: tap ENV again or any white key in time (from the second tap, the average of the last eight); big digits, the bar's beats; K1 tempo · K2 fine · K3 half / double · K4 the metronome's click level (0: off) |
| SEL (the shift) | **SEL + PRESETS** the pattern, except on ARP where it selects the shown effect / loop / shot · **SEL + SAVE** undo the last pattern wipe (again: redo) · **SEL** pressed alone: the strip lists every combination |
| OCT− / OCT+ | Pitch in semitones (hold: faster) · both: 0 |
| SELECT | The page's menu; EDIT: navigate patterns in the overview, then select events and recenter the timeline at close zoom; HOME: its parts under the waveform |
| PRESETS | Its existing page-specific selection task; it no longer changes the break |
| PRESETS (SEQ) | The pattern, P1–P16 (playing: from the end of the loop) |
| SEQ | **PATTERN SEQUENCER**: the pattern's 32 break steps (each LOOP, a slice of its own, or off; K1 slice · K2 pitch · K3 hits ×1–×4 · K4 reverse) and its kick, snare and hat lanes (16 steps each: a hit puts the Slice Map's kick, snare or hat slice in the loop's place). SELECT (or SEQ again) picks the lane, the white keys edit it; on a drum lane K1 FILL (Euclidean hits) · K2 ROTATE · K3 clear / four on the floor · K4 copy the previous pattern's lane |
| REC | Record the white keys and MIDI notes into the pattern as the break plays · SEL + REC: clear (on SEQ the lane, else the pattern) |
| MIDI notes | 48–63 (C3–D#4) play slices 1–16; 36 a kick slice, 38 a snare, 42 / 44 / 46 a hat, 37 / 39 a perc one; any channel, recorded with REC |
| HOME | PERFORM: K1 **gate** (how much of every slice sounds: 100 % off, down to 5 % for tight, clipped chops) · K2 **DJ filter** on the break alone (left low-pass, right high-pass) · K3 FX · K4 complexity (mirrors of the MIXER's and the GENERATOR's) · **HOME again**: **the split**: bar 1 a bar of break A, bar 2 a bar of break B (B at A's tempo): K1 on / off, K2 break B, K3 / K4 which bar of each. Keys 1–8 are A's, 9–16 B's; a key latches its half (from the next bar line), SEL + key both again; a key of each half held plays both, layered; ALGORITHM turns the break of the bar latched (B with bar 2 latched, else A) · **HOME a third time**: GENERATOR, K1 complexity · K2 anchor · K3 roll · K4 fill · **HOME a fourth time**: the pack break's LOOP (length, from, pitch, gain) |
| LFO | **MIXER**: opens LEVELS with faders for BREAK / LOOPS / SHOTS and MASTER OUT. SELECT walks LEVELS, each ROUTE channel, then GROOVE; pressing LFO also cycles those sections. K1–K4 set source levels; PRESETS sets IN AT and SEL + K1–K4 edits the selected route. GROOVE's K1 sets swing |
| ARP | **EFFECT PADS**: the white keys play slices, each black key holds an effect of the FX library over everything (FILTER, CRUNCH, DRIVE, FLANGER, TREMOLO, TAPE, DELAY, REVERB …), on while held; **SEL + a black key** holds it on (any page). The key pressed last (or SELECT) is shown in the FX page's view: PRESETS its effect, K1–K3 its settings, K4 its mix, ARP again its MORE and MOD parts; four sound at once · SEL + ARP: a random pattern |
| FX | The **master FX chain**: six slots in series. SELECT (or FX again) picks a slot, PRESETS puts an effect in it (FILTER, CRUNCH, DRIVE, PUNCH, FLANGER, RING MOD, TREMOLO, REVERB, DELAY, EQ, TAPE, MB COMP, CLIP, BAND GATE, or EMPTY), K1–K3 its settings and K4 its mix, SEL + FX bypasses it, FX held + SELECT moves it along the chain. Every effect shows itself live (its response, a tone through it, its decay or its echoes) with its level in and out, and FX again steps its parts: MORE (extra knobs of its own) and MOD (a tempo-synced or envelope modulator on any of its settings); MB COMP has six parts (amounts, each band's threshold, ratio, attack and release, gains and solo, the splits, knee and output) |
| EDIT | **SESSION OVERVIEW**: all 16 pattern sections with compact SLICES, FX PADS and AUTOMATION activity; tracks with no events are hidden and only beat guides divide the sections. SELECT picks a pattern and EDIT zooms into its accordion tracks. FX pads use four related color groups; slice labels and colors follow the active break's Slice Map. K4's CLEAR TRACK / CLEAR PATTERN / CLEAR SESSION tools run with SEL + K4. See [the session editor specification](docs/PRD_TAKE_EDITOR.md) and [the design system](docs/CHOPPAH_DESIGN_SYSTEM.md). |
| GLO | GLOBAL, an accordion of four sections (SELECT walks their parts, GLO again opens the next). **CONNECT**: MIDI (K1 clock in, K2 clock out, K3 Bluetooth MIDI on / off: "CHOPPAH XXXX" in a MIDI app's Bluetooth page, K4 where MIDI goes), CHANNEL (the MIDI channel and what goes out, with the map), LINK (another CHOPPAH over Bluetooth). **PLAY**: PITCH (K1 KEEP LENGTH, the default, or SPEED, K2 grain, K3 **snap**: where a key pressed while playing lands), VOICES (the pack's loop and shot voices, a loop key's hold). **SYSTEM**: K4 **RESET ALL** (turn twice: every setting and pattern back to the start, pairings kept). **PACK**: the full-screen pack accordion; SELECT walks sections and items, SEL + SELECT changes the selected item's part, and K1–K4 edit it. New packs open here. ARP stays on the live keys and their performance controls. |
| SAVE | Keep the settings and the 16 patterns (a newer version keeps them: new settings start at their defaults) |

## Breaks

CHOPPAH has 6 breaks on ALGORITHM, 2 bars each at 22.05 kHz, from the records: The Winstons "Amen, Brother", James
Brown "Funky Drummer" and "Cold Sweat", Jimmy McGriff "The Worm", Lyn Collins "Think (About It)" and the Incredible
Bongo Band "Apache". The Amen is the record's bars 3 and 4, the crash in the second. (Bobby Byrd's "Hot Pants" went
out in 1.9, for GLO > PACK, and Lightnin' Rod's "Sport" in 2.0, for the fills: the flash has room for one or the
other.)

The recordings are in [`breaks/`](breaks/): those ten classic breaks (`classics/`, Rotary Connection and Skull Snaps
too, left out for room) and 60 royalty-free Amen loops by Dmitriy "Cyberworm" Vasilyev (`cw/`, `huge/`).
[`breaks/breaks.txt`](breaks/breaks.txt) lists them all and marks with `*` the 6 that go into the firmware (it has
400 KB for breaks). `./build.sh` builds the marked ones into `app/bank_data.h` (generated,
git-ignored) whenever the list or a WAV changes; to use other breaks, move the `*`s, or add WAVs and lines, and
build. `./build.sh bank` builds just the bank and says whether it fits ([breaks/README.md](breaks/README.md)).
A pack of up to sixteen breaks of your own goes beside them: the site's break manager ([Your breaks](https://choppah.app/breaks/),
`app/site/breaks.html`) makes each from a sample (or a page of the library) as `prep_breaks.py` would and writes the
pack over USB into two banks in the flash (344 KB), where it comes first and its first is the break CHOPPAH starts
with.

## Building

```
scripts/bootstrap.sh    # once: fm1-base (submodule), JieLi toolchain, AC79 SDK files, Python packages
./build.sh test         # the engine's tests, plain cc, no toolchain needed
./build.sh              # app/build/choppah.fwsc (macOS: the toolchain runs in Docker / OrbStack)
./build.sh --host       # the host simulator: app/build/host/choppah_host tests/scenarios/ui.txt OUTDIR
./build.sh --web        # the browser emulator (Emscripten)
./build.sh flash        # install over USB-MIDI (docs/FLASHING.md)
```

Clone with `--recursive` (fm1-base is a submodule in `base/`).

| Path | What |
| --- | --- |
| `app/` | The firmware: `app.c` (screens, controls, glue), `app.h`, `fm1.toml` (build and site settings) |
| `app/dsp/` | The engine, platform-free: `brk` (sequencer, generator, pads, voices), `brk_fx`, `adpcm`, `brk_synth`, `brk_bank.h` |
| `app/docs/`, `app/site/` | The manual and the site's front page |
| `tests/engine/` | Engine tests (plain cc), with WAV renders |
| `tests/scenarios/` | Host-simulator scripts: keys in, audio and screenshots out |
| `breaks/` | The recorded breaks (WAV) and `breaks.txt`, which of them go into the firmware |
| `tools/prep_breaks.py` | WAV → slices → IMA ADPCM bank (`--list breaks/breaks.txt`, as `./build.sh` runs it) |
| `docs/` | [PRD](docs/PRD.md), [flashing and recovery](docs/FLASHING.md), [the FM-1 Firmware Hub's submission](docs/hub/SUBMIT.md) |

## Publishing

**A release is a tag, not a merge.** A push to `main` builds and tests
([.github/workflows/ci.yml](.github/workflows/ci.yml)) and releases nothing; a tag `vX.Y` makes the release
([.github/workflows/release.yml](.github/workflows/release.yml)): the shared builder
(`zvenson/fm1-build@v1`) builds the firmware, signs the build provenance, publishes the release with
`choppah-X.Y.fwsc` attached and rebuilds the site from that same package. That signed build is what lets the
Firmware Hub show CHOPPAH as "Built from source on GitHub". No version edits by hand:

- **From GitHub:** Actions → **Release: patch, minor or major** ([bump.yml](.github/workflows/bump.yml)) → Run
  workflow, pick the kind: patch (1.2 → 1.2.1, fixes), minor (1.2 → 1.3, features) or major (1.2 → 2.0). It tags
  main's head and runs the release on that tag; "dry run" only prints the version.
- **From a computer:** `scripts/release.sh` tags the next minor and pushes it; `scripts/release.sh patch` (or `major`)
  the next of that kind; `scripts/release.sh 1.0` that version. `scripts/bump_version.sh patch|minor|major` prints
  what the next release would be.
- `VERSION` is the floor, not the current release: raise it only to start a new major. The first release, with no
  tags yet, is `VERSION` itself. The versions are `X.Y` or `X.Y.Z` (two digits each), the package identity
  `FM-1_86XXYYZZ`: 1.0 is `FM-1_86010000`, 1.2.1 `FM-1_86010201`.
- The release's notes are `docs/hub/notes_vXY.md` (1.0 → `notes_v100.md`), a patch's `notes_vXY_Z.md`
  (1.2.1 → `notes_v102_1.md`, `scripts/notes_path.sh`); without that file the release keeps
  GitHub's auto-changelog. Write them **before** the tag.
- `scripts/publish_site.sh VERSION DEST` builds and publishes the same site to any folder or server.

## Licence and credits

MPL-2.0 ([LICENSE](LICENSE)). Built on [fm1-base](https://github.com/charlesvestal/fm1-base) and
[felucca-bsp](https://github.com/hugelton/felucca-bsp), from [Felucca](https://github.com/hugelton/Felucca) by Leo
Kuroshita (Hügelton Instruments). The generator's behaviour follows the ideas of the Amen Break Generator app and BB
Gen; its code is new.

M-VAVE and FM-1 are trademarks of their owners. CHOPPAH is not affiliated with M-VAVE.

You can also try CHOPPAH in the browser, no flashing needed, in the free community [FM-1 Emulator](https://fm1-emulator.atst.tools/).
