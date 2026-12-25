# CHOPPAH — the breakbeat instrument for the M-VAVE FM-1

![CHOPPAH](docs/img/choppah-banner.png)

CHOPPAH turns the M-VAVE FM-1 into a hands-on, sample-first breakbeat performance instrument. Chop and loop slices, rearrange breaks live, layer sample loops and one-shots, build patterns, record performances, and shape the sound with a deep effects chain and flexible source routing.

**The break is the instrument's centre.** CHOPPAH is built around recorded audio and live sample manipulation, with an optional six-engine mono bass instrument on EDIT—not a general-purpose groovebox.

## CHOPPAH 2.0 and beyond

CHOPPAH began as an Amen break chopper. Version 2.0 is a major evolution of that idea: a more complete performance instrument for turning breaks and samples into live, evolving music.

The 2.0 feature set is organised around four things musicians want to do:

- **PERFORM** — chop breaks into sixteen slices, loop and rearrange them live, play performance pads, and split two breaks across the bar.
- **SHAPE** — layer loops and one-shots, build a six-slot master FX chain, use per-slice and pad effects, route sources, and play the optional SUB, 808, REESE, ACID, FM and FOLD bass engines from EDIT.
- **CAPTURE** — build patterns, record live performances and edit takes in SEQ.
- **CONNECT** — record CHOPPAH's stereo master output over USB straight into a DAW; sync and control gear over USB MIDI or Bluetooth MIDI; back up the device over USB; and build, organise and share sound packs through the CHOPPAH Hub.


The project will keep evolving beyond 2.0, but its identity stays break-first and sample-led: perform breaks and layered samples, or switch to EDIT for the optional SUB, 808, REESE, ACID, FM and FOLD bass engines.

**2.0 status:** released. The engine, the host simulator's scenarios and the pack tools are covered by automated tests; the physical-device acceptance record is still open in [the hardware check](docs/HARDWARE_CHECK.md). See the [release notes](docs/hub/notes_v200.md).

## Start here

- **[CHOPPAH manual](https://choppah.app/manual/)** — controls, workflows, installation and troubleshooting.
- **[Install CHOPPAH](https://choppah.app/install/)** — install or update from a browser with your FM-1 connected.
- **[CHOPPAH on the web](https://choppah.app/)** — packs, tools and the project home.
- **[Firmware releases](https://github.com/profikid/fm1-break-choppah/releases)** — published firmware builds and release notes.

## Development

This repository contains the FM-1 firmware, its sample/DSP engine, host tests, browser emulator build and site components.

```sh
scripts/bootstrap.sh   # set up the toolchain and dependencies
./build.sh test        # fast engine tests
./build.sh             # build firmware
./build.sh --host      # build and run the host simulator
```

Clone with submodules:

```sh
git clone --recursive https://github.com/profikid/fm1-break-choppah.git
```

Useful project documents:

- [Product requirements](docs/PRD.md)
- [EDIT six-engine bass instrument](docs/PRD_BASS.md)
- [2.0 release plan and release gates](docs/RELEASE_2.0.md)
- [Implementation status](docs/STATUS.md)
- [Firmware release checklist](docs/FIRMWARE_RELEASE_TODOS.md)
- [Shared CHOPPAH brand and interaction system](https://choppah.app/hub/developers/#design-system)
- [FM-1 design-system extension](docs/CHOPPAH_DESIGN_SYSTEM.md)

For day-to-day use, refer to the [online manual](https://choppah.app/manual/) rather than duplicating the control reference here.

## Community and third-party resources

- **[CHOPPAH ecosystem register](docs/ecosystem/README.md)** — distribution listings, forks and derivatives, and public community feedback.
- [The Firmware Hub](https://thefirmwarehub.com/) — FM-1 firmware catalogue.
- [mutant.cloud](https://mutant.cloud/#/p/choppah) — community firmware catalogue and browser installer.
- [fm1-editor.com](https://fm1-editor.com/firmware/) — community firmware directory.
- [FM-1 Emulator](https://fm1-emulator.atst.tools/) — try FM-1 firmware in your browser.
- [awesome-fm-1](https://github.com/cicloid/awesome-fm-1) — FM-1 firmware, tools and open-source projects.
- [awesome-music-gear-firmware](https://github.com/Lapin/awesome-music-gear-firmware) — open firmware for music gear.
- [FM-1 Firmware Atlas](https://github.com/wero1414/atlas-fm-1) — feature comparison across FM-1 firmware.
- [aroum's FM-1 Resource Hub](https://github.com/aroum/fm1-custom-fw) — firmware directory, SysEx documentation and tools.
- [r/MVaveFM1](https://www.reddit.com/r/MVaveFM1/) — community discussion.

## Credits and licence

CHOPPAH is released under the [Mozilla Public License 2.0](LICENSE).

Built on [fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp), from [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments). The generator takes inspiration from the ideas behind the Amen Break Generator app and BB Gen; its implementation is original.

Contributors: [@sarahnvanweeren](https://github.com/sarahnvanweeren) (the RESAMPLE pitch mode) and [@a4180p](https://github.com/a4180p) (USB audio recorded before MASTER). Thank you!

M-VAVE and FM-1 are trademarks of their respective owners. CHOPPAH is an independent, community project and is not affiliated with M-VAVE.
