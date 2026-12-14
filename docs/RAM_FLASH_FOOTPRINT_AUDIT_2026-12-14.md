# FM-1 Firmware RAM and Flash Footprint Audit

**Audit date:** 2026-12-14  
**Repository:** `profikid/fm1-break-choppah`  
**Audited baseline:** `main` at `b1780d7b4b60c4e89dbe6402f74606625fcd95bb`  
**Scope:** firmware image/flash, runtime RAM and platform pool, DSP state, buffers, Bluetooth/platform features, generated assets and SDK integration.

## Executive summary

The source inventory below is supplemented by a completed PI32V2 target build at firmware commit `f824d5270e36acb5f5356888feb0633ab8d4dda6`, with an ELF section/symbol report archived by CI. That build pins SDK commit `b306a4917086b08423bea4288df86ad54617e272`, fm1-base `c8e05997ce970875038156d2bbd69e712eac1543`, and felucca-bsp `18eadadb8c364abd026accd2b1ea1c14ca347f06`. The source-declared pool lower bounds remain distinct from measured region totals and do not include runtime stack/heap high-water.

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

At the measured main build:
- `app/fm1.toml` includes `sdk/include` and explicitly compiles the engine and DSP translation units from `sdk/src/engine/*.c`.
- `app/app.h` includes the SDK `choppah/engine/brk.h` and `brk_fx.h` headers.
- The build log confirms `app/sdk` is checked out at `b306a4917086b08423bea4288df86ad54617e272`; the target ELF contains SDK FX symbols and the `fx_engine` state.
- `include = ["dsp", "sdk/include"]` remains because the `dsp` include directory provides app-local DSP support headers; it does not mean `dsp/*.c` are compiled.

The SDK is therefore the linked engine source of truth. The legacy API calls in `app/app.c` use the SDK's compatibility facade, not a second local DSP implementation. The 49,224-byte `fx_engine` symbol is the single SDK FX context state; moving to caller-owned contexts alone would not save RAM unless the same state can be safely overlaid with another lifetime.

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


## Expanded FM-1 source inventory and corrected accounting

### Platform pool: exact lower bound from declarations

The earlier 290,032-byte subtotal omitted the recorder event pool. Including the confirmed `rc_ev` allocation makes the explicit pool lower bound **297,696 bytes**, before the other pool-resident structures below.

| Allocation | Source declaration | Bytes | Notes |
|---|---|---:|---|
| Main decoded PCM | `pcm_a[106496]` int16 | 212,992 | 4.8 s at 22.05 kHz; split/handoff and gapless capacity |
| DUB delay line | `dub_line[30720]` int16 | 61,440 | Two halves/instances; caller-owned DSP line memory |
| External FX slot state | `6 * 2200` bytes | 13,200 | Two extra chain slots plus four pad voices |
| Recorder events | `rc_ev[1916]`, 4 bytes each | 7,664 | Recorder's active event buffer; separate from persistent XDATA0 copy |
| Full-break waveform cache | four 240-byte arrays | 960 | Peak and low/mid/high summaries |
| Per-slice waveform cache | `16 * 26` bytes | 416 | Peak-only compact cache |
| Routed shots bus | `float[256]` | 1,024 | One audio block |
| **Explicit pool lower bound** | | **297,696** | Excludes `chg`, `ev_b`, `ev_h`, `cv_lent`, alignment and platform allocations |

Other confirmed `PLAT_POOL` declarations include the incremental break-change state `chg`, two evacuation descriptors `ev_b`/`ev_h`, and `cv_lent`. Their exact target sizes and alignment must come from the ELF/map or compiler probe; they are deliberately not guessed.

### Non-pool static RAM candidates

- `app_render` owns six static float block arrays (`mono`, `l`, `r`, `echo`, `verb`, `ovl`), each 256 samples: **6,144 bytes** in static storage, not stack.
- The recorder's `pats` table is statically allocated and compile-time capped at 3,840 bytes.
- Other static state includes settings, pack descriptors, MIDI/clock queues, UI state, the local legacy DSP globals, and platform objects. Only the final section/symbol report can total them without double counting.

### DSP and application ownership

- The measured build compiles the SDK engine at `app/sdk`, not a duplicate local `app/dsp/*.c` engine.
- The linked SDK FX context is `fx_engine` (49,224 bytes in the baseline report); the break engine's separate `default_context` is 5,616 bytes. These are distinct state domains, not duplicate FX contexts.
- Each FX slot has four embedded chain states and six external states. The merged overlay removes 48 bytes per slot by sharing flanger/tape and EQ storage. The next SDK commit tightens the external slot stride from 2,200 to 2,152 bytes and adds an exact compile-time size assertion.
- The shared reverb delay array is 36,034 bytes in the linked SDK implementation. It remains shared by the chain and pad paths; no tail or capacity reduction is proposed.
- `app_render` static block arrays and the PCM/DUB/FX buffers are not interchangeable: each has a distinct lifetime and real-time concurrency requirement.

### BLE, USB and platform pool

- `app/fm1.toml` enables the custom BLE stack, BLE central count 3, USB MIDI host and USB audio input; Bluetooth audio output is disabled.
- The config comment estimates the custom BLE stack at about 40 KB and records a 2,048-byte pool spare setting. Those are configuration notes, not measured totals.
- The current source includes USB-host and USB-audio special handling; do not disable either to make a report look smaller. Attribute actual BLE, USB host, USB audio ring, MIDI queues and platform objects from the linked symbol/section report.
- The platform pool's total capacity and reserved margin are separate from `.data + .bss`; never add them together without respecting the actual memory regions in the platform linker script.

### Flash, generated banks and non-firmware files

- The FM-1 app slot is documented in `tools/size_report.py` as 581,564 bytes. The app image is the release/build log's reported image size; the .fwsc package byte size is not interchangeable with uncompressed image bytes.
- `app/bank_data.h` is generated from starred entries in `breaks/breaks.txt`. The generated bank contributes to firmware flash. Original WAVs in `breaks/` are source/provenance assets and are not automatically resident in device RAM or firmware.
- Web emulator files, docs, screenshots and tests are not firmware memory. Keep their package size reporting separate.
- Release workflow already attaches a full ELF section/symbol family report. This audit adds the same report to CI firmware artifacts so PR changes can be compared before release.

## Size reporter correction

The existing reporter classified `.data`, `.app_ram` and `.ram_text` as flash-only because they were absent from its RAM section list. That made RAM-resident data/code appear in the flash symbol-family totals. The audit branch now classifies those sections as runtime RAM and reports RAM-resident code separately; packaged image bytes remain the authority for flash fit because startup RAM images may be compressed by `boot_pack`.

Regression tests cover section classification and VMA/LMA parsing. The report still does not infer runtime heap/stack high-water marks or platform pool allocation ownership; those need target instrumentation.

## Follow-up audit matrix

| Domain | Confirmed | Next evidence |
|---|---|---|
| PCM | 212,992-byte fixed pool buffer | Maximum supported break + split/handoff concurrent read/write proof |
| DUB | 61,440-byte fixed pool line | Maximum delay/time and actual per-instance line usage |
| FX | 13,200-byte external state reservation plus embedded states | Target sizeof and per-effect state overlay matrix |
| Recorder | 7,664-byte pool event array plus persistent copy | Peak event count, compaction and overflow proof |
| Waveform/UI | 1,376-byte pool caches; 6,144-byte render block arrays | Linker placement, cache lifetime, draw parity |
| BLE | Custom stack; central count 3 | Actual stack/static symbols, task stack high-water and pool impact |
| USB | Host and USB audio input enabled | Host stack, endpoint/ring buffers, pool usage and peak concurrent load |
| Flash | Image slot 581,564 bytes; release report exists | PR-by-PR ELF/image deltas and largest retained code/data |
| Source bank | Generated bank built into firmware | Bank bytes vs source WAV assets and pack/user data separation |

## Measurement automation added with this audit

- CI captures the firmware build log, ELF sections and symbol table, then archives `choppah-memory-report.txt` with the PR firmware/emulator artifact.
- The report parser now distinguishes runtime RAM sections from flash-resident code/constants.
- `tests/test_size_report.py` guards the classification logic.
- No pool sizes, effect capacities, audio features or firmware behavior were changed in this audit.


### Additional pool allocations found in the UI and recorder

A repository-wide search for `PLAT_POOL` found additional declarations outside `app/app.c`:

| Allocation | Source | Bytes / formula | Notes |
|---|---|---:|---|
| Key waveform cache | `app/ui/keys.c`: four arrays of 232 bytes | 928 | Cached peak and low/mid/high bands for the key view |
| Split-view tear animation | `app/ui/keys.c`: 24 `gt_tear_t` records | 384 | Each record is 16 bytes on the current C layout (4 int16, 4 uint8, 1 uint32); target map remains authoritative |
| SysEx scratch | `app/ui/main.c`: `sysex_buf[576]` | 576 | Shared decode/transfer scratch |
| Recorder shadow | `app/ui/rec.c`: `settings_t rc_shadow` | `sizeof(settings_t)` | A second settings snapshot for record/overdub semantics |
| Recorder fold map | `app/ui/rec.c`: `rc_fold[sizeof(settings_t)/4]` | `ceil(sizeof(settings_t)/4)` bytes | Byte-level change folding for overdub |
| Screen-reader scratch | `app/ui/main.c`: `sp_buf_storage[ANN_MAX + 1]` | `ANN_MAX + 1` | The platform announcement limit is defined outside this source file |

Adding only the three exact byte-sized arrays (928 + 384 + 576) to the previously documented 297,696-byte explicit pool subtotal gives a **299,584-byte known pool lower bound**. It still excludes recorder shadow/fold arrays, screen-reader scratch, break-change/evacuation descriptors and platform-owned pool allocations. Do not call 299,584 bytes the pool's total usage.

The search also found `gt_t[GT_N]` and the UI key caches; these are important because the app already uses the platform pool for waveform caches rather than main SRAM. The existing release report's `.pool` section is the final aggregate measurement.


## TAPE removal and mutually exclusive FX state overlay

### PI32V2 target result — TAPE-free build

The merged PR #225 target build confirms the expected reduction. Compared with the valid separate-state baseline above:

| Metric | Baseline | TAPE-free build | Change |
|---|---:|---:|---:|
| `fx_engine` (static RAM) | 49,224 B | 49,032 B | −192 B |
| Static RAM (`.data + .bss`) | 96,484 B | 96,292 B | −192 B |
| `pfx_mem` (platform pool) | 13,200 B | 12,912 B | −288 B |
| Platform pool | 337,852 B | 337,564 B | −288 B |
| Combined allocated-state reduction | — | — | **480 B** |

The same target report records app flash at 558,812 B (22,752 B free), static RAM at 96,292 B (2,012 B free), platform pool at 337,564 B (6,500 B free), and RAM-resident code at 18,120 B. The target build, emulator, engine tests, host acceptance, pack-builder tests, RAM/flash report, size-report parser tests, and artifact publishing all passed. This is the first valid target-measured 480-byte reduction from removing TAPE and overlaying only mutually exclusive FLANGER versus EQ/MULTIBAND state. It is not attributable to the earlier invalid overlay.



### PI32V2 target result — per-effect state overlay (PR #228)

SDK PR #151 overlays the remaining per-effect state fields inside the 2,152-byte slot. Shared modulation phases stay outside the union; FILTER retains both cascade stages, MBCOMP retains both split filters and its detector/gain state, and BAND GATE retains its filter, envelope, gain, hold counter and trigger cursor. Slot initialization still clears the complete state on effect-type changes and initializes only the active effect's non-zero defaults. The exact compile-time size assertion now enforces a 2,064-byte slot.

FM-1 PR #228 pins SDK commit `c6f85a4bfc28f5e104286f5f212214791f566481`. Its successful PI32V2 report at firmware commit `7318653a1c0f4e7301e26a33b4d1f7927debfaa8` measures:

| Metric | TAPE-free baseline | Per-effect overlay | Change |
|---|---:|---:|---:|
| `fx_engine` (static RAM) | 49,032 B | 48,680 B | −352 B |
| Static RAM (`.data + .bss`) | 96,292 B | 95,940 B | −352 B |
| `pfx_mem` (platform pool) | 12,912 B | 12,384 B | −528 B |
| Platform pool | 337,564 B | 337,036 B | −528 B |
| Combined allocated-state reduction | — | — | **880 B** |

The report also records app flash at 558,440 B (23,124 B free) and RAM-resident code at 17,740 B (15,028 B free). Static RAM headroom is 2,364 B and platform-pool headroom is 7,028 B. Firmware/emulator, engine tests, host acceptance, UX recovery, screen-reader audit, pack-builder tests, RAM/flash report, size parser tests and artifact publishing all passed.

Across all three valid optimizations, the measured reduction from the original separate-TAPE-state baseline is **2,384 B**: 1,568 B from static RAM and 816 B from the platform pool. This is the combined result of removing TAPE (480 B), compacting the remaining per-effect slot state (880 B), and reusing the mono input buffer as the left FX output (1,024 B). It does not include the earlier invalid TAPE delay/EQ overlay.


### PI32V2 target result — in-place left FX output (PR #229)

SDK PR #160 documents and tests that the FX renderer consumes every source sample at index `i` before writing the corresponding left output sample `l[i]`; therefore `left` may alias the primary input, while the right output remains a separate buffer. FM-1 PR #229 pins SDK commit `98eabb61d1ab5279de2c32ac88e5fb09ebce9d62` and reuses `app_render.mono` as both the primary break input and left output. The separate `app_render.l[APP_BLOCK]` buffer (256 floats / 1,024 bytes) is removed; metronome click injection and final PCM conversion now use the reused mono/left buffer.

The successful PI32V2 report at firmware commit `8ac3cb8b7ab169a8e41c9ad25c30facc0d635c06` confirms:

| Metric | Before alias | After alias | Change |
|---|---:|---:|---:|
| `app_render.l` | 1,024 B | removed | −1,024 B |
| Static RAM (`.data + .bss`) | 95,940 B | 94,916 B | −1,024 B |
| Static RAM headroom | 2,364 B | 3,388 B | +1,024 B |
| Platform pool | 337,036 B | 337,036 B | unchanged |

Final memory totals are app flash 558,696 B (22,868 B free), static RAM 94,916 B (3,388 B free), platform pool 337,036 B (7,028 B free), and RAM-resident code 17,740 B (15,028 B free). The report's RAM symbols show `app_render.echo`, `mono`, `ovl`, `r` and `verb` at 1,024 B each; `app_render.l` is absent. SDK alias regression, engine tests, layer acceptance, UX recovery, screen-reader audit, pack-builder tests, firmware/emulator, RAM/flash report, size parser and artifact publishing all passed; the browser-pack job passed on a retry after a 30-second page wait timeout.


SDK PR #133 removes the TAPE DSP path because its wow delay and head-bump EQ state run concurrently and prevented the previous overlay. The `FXT_TAPE` numeric ID is retained as a reserved, always-bypassed legacy value so later effect IDs and saved settings do not shift. The FM-1 ARP key previously assigned to TAPE is now EQ.

With TAPE removed, the SDK overlays the FLANGER delay buffer (`float[2][FL_LEN]`, 2,048 bytes) with EQ/MULTIBAND filter state (`svf_t[3][2]`, 48 bytes). Those effect types are mutually exclusive within one slot. This reduced the slot stride from 2,200 to 2,152 bytes and the PI32V2 report above measured 480 bytes saved across four embedded and six external slot states.


## PI32V2 target measurement — valid separate-state baseline

The completed FM-1 main build (`f824d5270e36acb5f5356888feb0633ab8d4dda6`) reports:

| Region | Measured use | Capacity | Free |
|---|---:|---:|---:|
| App flash image | 560,036 B | 581,564 B | 21,528 B |
| Static RAM (`.data + .bss`) | 96,484 B | 98,304 B | 1,820 B |
| Platform pool | 337,852 B | 344,064 B | 6,212 B |
| RAM-resident code (`.app_ram + .ram_text`) | 19,620 B | 32,768 B | 13,148 B |

Largest measured RAM symbols include PCM `pcm_a` 212,992 B, DUB line `dub_line` 61,440 B, SDK FX engine `fx_engine` 49,224 B, screen drawing buffer `cv_px` 28,800 B, external FX states `pfx_mem` 13,200 B, recorder events `rc_ev` 7,664 B, break engine `default_context` 5,616 B, and six `app_render` float buffers totalling 6,144 B. The platform pool and `.data + .bss` are distinct memory regions; do not add them together.

This is the historical pre-optimization baseline with separate TAPE delay and EQ state. It remains the comparison point for all three measured optimizations. Subsequent PI32V2 reports confirm the 2,152-byte TAPE-free slot, the 2,064-byte per-effect slot, and the additional 1,024-byte in-place output-buffer saving.


## Withdrawn intermediate measurement

The earlier 480-byte reduction from overlaying TAPE's concurrent wow-delay and head-bump EQ state remains withdrawn and must not be used. The valid 480-byte reduction documented above is measured in the merged TAPE-free PI32V2 target build: TAPE's FX-slot DSP path is removed, its numeric ID remains reserved for compatibility, and only mutually exclusive FLANGER versus EQ/MULTIBAND state is overlaid. This does not remove the separate Effect Pad TAPE STOP mode; that pad retains its TAPE, SCRATCH and CHOKE stop behaviors. The subsequent 880-byte per-effect state overlay and the 1,024-byte in-place output-buffer reuse are independently confirmed by PI32V2 target reports.
