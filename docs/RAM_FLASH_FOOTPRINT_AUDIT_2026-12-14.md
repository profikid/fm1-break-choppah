# FM-1 Firmware RAM and Flash Footprint Audit

**Audit date:** 2026-12-14  
**Repository:** `profikid/fm1-break-choppah`  
**Audited baseline:** `main` at `b1780d7b4b60c4e89dbe6402f74606625fcd95bb`  
**Scope:** firmware image/flash, runtime RAM and platform pool, DSP state, buffers, Bluetooth/platform features, generated assets and SDK integration.

## Executive summary

This is a source-level audit. No target build was executed during this pass and no linker map, ELF symbol table, or runtime high-water measurement was available. The byte totals below are exact for explicitly declared arrays, not a complete measurement of total SRAM or flash use.

The most important immediate finding is architectural: at this audited `main` revision, `app/fm1.toml` still compiles `dsp/*.c`, and the app includes local `brk.h` / `brk_fx.h`. The SDK submodule/migration work must be completed and validated before the SDK can be treated as the source of truth for the shipped FM-1 image. Do not count migration as a memory saving until the resulting firmware map proves the duplicate implementation is no longer linked.

## 1. Explicit platform-pool allocations

From `app/app.c` and `app/app.h`:

| Allocation | Declaration | Bytes | Purpose / status |
|---|---|---:|---|
| Main decoded PCM | `int16_t pcm_a[106496]` | 212,992 | 4.8 s mono PCM; core playback capacity |
| DUB delay line | `int16_t dub_line[30720]` | 61,440 | Delay storage shared by chain/pad paths |
| External FX state | `6 * 2200` | 13,200 | Chain slots 5/6 and four pad voices |
| Full-break waveform caches | `4 * 240` | 960 | Peak plus low/mid/high bands |
| Slice waveform cache | `16 * 26` | 416 | Per-slice peak shapes |
| Routed shot block | `float rt_shots[256]` | 1,024 | One audio block of shot bus |
| **Subtotal** | | **290,032** | **Explicit pool arrays only** |

The subtotal excludes the platform's own pool allocations, USB host/audio ring, SDK/engine state, the first four FX slot states, reverb memory, Bluetooth stack/state, UI/application globals, stack, and any alignment/padding. It is not a total RAM figure.

The PCM allocation is a large, deliberate capacity reserve. Do not shrink it without proving the longest supported break, pack load, active playback, break handoff and split use remain valid. The DUB line and FX pool are also feature capacity, not automatically waste.

## 2. Major non-pool / engine memory

### DSP FX

The FX implementation's reverb delay array resolves to **18,017 int16 samples = 36,034 bytes**, excluding scalar state and alignment. It is a single reverb engine shared by the FX chain, not one reverb allocation per slot.

The six externally allocated slot states reserve 13,200 bytes in the pool. The first four slot states are embedded in the FX engine state. Each state is compile-time constrained to at most 2,200 bytes; actual target size must be measured.

### Engine contexts and compatibility state

The SDK provides caller-owned, allocation-free engine and FX contexts, while retaining legacy default-context facades. The final FM-1 link must be checked for accidental retention of both the legacy default state and a separately allocated context. The map file is the authority.

### UI and rendering

The waveform caches are explicitly placed in the pool because main RAM has no room left for them. A second per-slice RGB/band cache was explicitly rejected in code comments because it costs too much RAM. Keep the current no-FFT/off-audio-path waveform summary unless a replacement has a better measured cost.

## 3. Flash/image and repository-file distinctions

- `app/fm1.toml` sets DSP translation units to `-Oz`, while the platform/app/UI use `unity_opt = "z"`. The comments state the image had been 200 bytes over the FM-1 slot. This is a tight flash constraint and must be tracked in CI.
- `boot_pack = true` packs startup RAM images; verify actual package and decompressed RAM effects separately.
- `breaks/` contains multi-megabyte WAV source assets. Their Git/repository sizes are not RAM usage. Determine exactly which sources are selected by `breaks/breaks.txt`, how `build.sh` converts them to generated bank data, and which bytes land in the firmware image versus installable/user pack storage. Preserve original source WAV libraries; optimize generated representation or build inputs only when the shipping artifact proves a saving and provenance is retained.
- Browser/site assets and documentation screenshots are not automatically part of the FM-1 firmware image. Keep web/emulator payload accounting separate from device flash.

## 4. Bluetooth and platform configuration

Current config explicitly selects `ble_stack = "own"` (commented as approximately 40 KB), enables `ble_central = 3`, and disables Bluetooth audio. USB MIDI host and USB audio input are enabled. `pool_spare = 2048` reserves a reduced pool margin, with comments documenting the USB host/audio trade-off.

These are configuration comments, not measured section totals. The audit must capture Bluetooth stack, central connections, pairing/settings state, USB host, USB audio ring and platform buffers in the target linker map and pool report. Do not migrate to a larger stack or disable product features based on assumptions.

## 5. SDK integration is a prerequisite for trustworthy attribution

At the audited `main` baseline:
- `app/fm1.toml` has `include = ["dsp"]` and `o2 = ["dsp/*.c"]`.
- `app/app.h` includes local `brk.h` and `brk_fx.h`.
- Local `app/dsp/` implementation files are present.
- The repo has an SDK submodule, but this main-branch build configuration still compiles local DSP sources.

Therefore the SDK migration PRs and their current branch changes must be assessed separately from this main baseline. Do not remove local DSP sources or claim SDK footprint until the FM-1 target build actually links the pinned SDK revision and passes firmware install, host/audio tests and device acceptance.

## 6. Prioritized opportunities

| Priority | Area | Potential | Proof required |
|---|---|---|---|
| P0 | Reproducible target memory report | Makes every later saving measurable | ELF/map, section totals, symbol report, pool report |
| P0 | SDK migration/link ownership | Avoid duplicate implementation and inconsistent builds | SDK commit in image, link inputs, map proof, parity tests |
| P1 | PCM capacity/lifetime | Largest explicit pool allocation (212,992 B) | Max break and handoff concurrency; no audible truncation |
| P1 | FX state sizing | 13,200 B external plus four embedded states | Actual target `sizeof(slot_st_t)`; active-effect union analysis |
| P1 | Reverb storage | 36,034 B delay samples | Parameter-range proof, tail tests, no quality loss |
| P1 | DUB delay capacity | 61,440 B | Maximum supported delay/time/rate and audio tests |
| P2 | Bluetooth/USB platform allocations | Potentially material, currently not in explicit app totals | Platform map symbols and pool accounting |
| P2 | Waveform/UI caches | 1,376 B explicit | UI parity and cache lifetime proof |
| P2 | Flash constants/strings/tables | Potentially useful under tight slot limit | `.text/.rodata` map and LTO/GC comparison |
| P3 | Source WAV / generated bank encoding | Repository and firmware package can differ significantly | Generated image/package manifest and byte attribution |

## 7. Required CI measurement

For the same FM-1 target configuration, emit and archive:

- Exact source commits (firmware, SDK, fm1-base, toolchain and vendor SDK).
- ELF and linker map.
- `.text`, `.rodata`, `.data`, `.bss`, custom `.app_ram`, load/run addresses and firmware package size.
- Largest symbols per section, including DSP state, reverb, PCM, DUB, FX pool, USB/audio and BLE.
- Platform pool total, allocated bytes, free bytes and high-water mark.
- Stack/heap limits and runtime high-water marks where supported.
- A baseline-vs-PR delta in bytes and percentage, failing only on agreed thresholds after a stable baseline exists.

Do not use host build sizes as a proxy for PI32V2. Do not report source WAV blob sizes as device RAM. Do not compare builds with different toolchains, feature flags, linker scripts or break-bank inputs.

## Guardrails

- Keep original WAV source libraries and pack compatibility.
- Preserve all currently supported audio features and behaviour.
- Do not reduce PCM, DUB, reverb, FX slot/pad, voice, queue or BLE capacity without a proven supported-maximum analysis.
- Keep render paths allocation-free and non-blocking.
- Preserve audio timing, tails, split/handoff, USB recording and BLE MIDI/central behaviour.
- Make one measured optimization per change where practical; no speculative "KB saved" claims.
