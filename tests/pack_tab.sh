#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# ARP's PACK tab (docs/PRD_LAYER.md 3.7) in the host simulator: a pack with two themes, two loops (the overlay as L1),
# shots and its own pads comes in. When "PACK LOADED" goes, ARP shows its PACK tab; the pack is on: its overlay plays
# from PLAY with no key (L1's AUTO), and its theme, pads and overlay stay on under a built-in break too. K2 picks its
# second theme, K1 turns the whole pack off (the FM-1's own colours and pads, no layer) and on again, and both are
# kept through SAVE and a reboot. Pressing ARP from another page opens on the PACK tab; ALGORITHM walks on to the keys.
# Needs ./build.sh --host first.
#   tests/pack_tab.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/pack_tab
mkdir -p "$O"
C=breaks/classics
H=app/build/host/choppah_host
python3 tools/cu_frames.py --out "$O/v1.bin" $C/lyn_collins_think_about_it.wav 113.78 "P THINK" $C/the_winstons_amen_brother.wav 141.82 "P AMEN" > /dev/null
node --input-type=module - "$O" <<'N'
const P = await import(process.cwd() + "/app/site/chpk.js");
import { readFileSync, writeFileSync } from "node:fs";
const o = process.argv[2], bk = P.readBank(new Uint8Array(readFileSync(`${o}/v1.bin`)));
const tone = (n, rate, hz, a = 0.5) => P.adpcmEncode(Float32Array.from({ length: n }, (_, i) => a * Math.sin(2 * Math.PI * hz * i / rate)));
const ovLen = Math.round(4 * 240 / 113.78 * 11025), l2 = Math.round(2 * 240 / 113.78 * 11025);
const ov = { rate: 11025, len: ovLen, bpm: 113.78, bars: 4, data: tone(ovLen, 11025, 110) };
const loops = [{ name: "BASS", rate: 11025, len: ovLen, bpm: 113.78, bars: 4, quant: "bar" },
  { name: "PAD", rate: 11025, len: l2, bpm: 113.78, bars: 2, quant: "bar", data: tone(l2, 11025, 330) }];
const shots = [{ name: "BOMBA", rate: 16000, len: 8000, data: tone(8000, 16000, 600, 0.7) }];
const pads = P.factoryPads(); pads[0] = { ...P.padDefaults(8), mix: 0.6 };
const themes = [
  { name: "RAGGA", bg: "#0a1a0a", panel: "#16301a", text: "#e8f0d8", dim: "#4a6a40", hi: "#ffd21e", mid: "#e83a1e", wave: "#3cc84a", warn: "#ff3a1e" },
  { name: "NIGHT", bg: "#05050f", panel: "#141430", text: "#c8c8f0", dim: "#40406a", hi: "#7ad0ff", mid: "#b46aff", wave: "#7ad0ff", warn: "#ff6a8a" }];
const meta = { id: P.uuid(), name: "RAGGA JUNGLE", author: "SELECTAH", slots: [{}, {}], themes };
const [b1, b2] = P.deviceBanks(bk.slots, 2, meta, { overlay: ov, loopChunk: P.loopChunk(loops, true),
  shotChunk: P.shotChunk(shots), padsChunk: P.padsChunk(pads), keysChunk: P.keysChunk(P.defaultKeys(loops.length, shots.length)) });
writeFileSync(`${o}/b1.bin`, b1); if (b2) writeFileSync(`${o}/b2.bin`, b2);
N
up() {  # a bank image -> its upload frames
python3 - "$1" "$2" <<'P'
import sys; sys.path.insert(0, 'tools'); import cu_frames as c
img = open(sys.argv[1], "rb").read()
for kind, f in c.frames(img, int(sys.argv[2])):
    print("sysex " + c.hexs(f)); print("wait 20" if kind == "data" else "wait 200")
P
}
{
printf 'wait 2600\ntap HOME\nwait 300\n'
up "$O/b1.bin" 1; [ -f "$O/b2.bin" ] && up "$O/b2.bin" 2
cat <<S
expect n_user 2
expect ly_nl 2
expect pk_themes 2
wait 2700
expect page 9
expect arp_kind 3
expect pk_on 1
expect pk_theme 0
expect th_pack 1
tap PLAY
wait 2300
expect ly_on 1
expect ov_loud 1
tap HOME
wait 200
turn ALGO 1
turn ALGO 1
wait 400
expect brk 2
expect th_pack 1
expect ly_pads 1
expect ly_on 1
tap PLAY
wait 300
tap ARP
wait 200
expect page 9
expect arp_kind 3
turn K2 1
wait 200
expect pk_theme 1
expect th_pack 1
turn K1 -1
wait 200
expect pk_on 0
expect th_pack 0
expect ly_nl 0
expect ly_pads 0
tap PLAY
wait 2300
expect ly_on 0
tap PLAY
wait 200
turn K1 1
wait 200
expect pk_on 1
expect th_pack 1
expect ly_nl 2
turn K1 -1
wait 200
tap SAVE
wait 500
reboot
wait 2600
tap HOME
wait 300
expect pk_on 0
expect pk_theme 1
expect th_pack 0
tap HOME
wait 200
tap ARP
wait 200
expect page 9
expect arp_kind 3
turn K1 1
wait 200
expect pk_on 1
expect pk_theme 1
expect th_pack 1
turn ALGO 1
wait 200
expect pk_section 1
expect pk_nav 1
expect arp_kind 3
# ALGORITHM traverses actual accordion sections and nested pages.
# THEMES has two entries before OVERLAY.
turn ALGO 1
wait 100
expect pk_section 1
turn ALGO 1
wait 100
expect pk_section 2

# OVERLAY: L1 and L2 each expose MAIN and MORE.
turn ALGO 1
wait 100
expect pk_section 2
turn ALGO 1
wait 100
expect pk_section 2
turn ALGO 1
wait 100
expect pk_section 2
turn ALGO 1
wait 100
expect pk_section 3

# FX PADS: the first populated pad exposes MAIN, MORE and MOD;
# the remaining ten factory pads are empty single-stop entries.
turn ALGO 1
wait 100
expect pk_section 3
turn ALGO 1
wait 100
expect pk_section 3
turn ALGO 1
wait 100
expect pk_section 3
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
wait 100
expect pk_section 4

# SLICES: MAIN and SLICE FX are separate pages for each of the 16 slices.
turn ALGO 1
wait 100
expect pk_section 4
turn ALGO 1
wait 100
expect pk_section 4
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
turn ALGO 1
wait 100
expect pk_section 5

# Empty/read-only content sections must still be reachable and wrap cleanly.
turn ALGO 1
wait 100
expect pk_section 6
turn ALGO 1
wait 100
expect pk_section 7
turn ALGO 1
wait 100
expect pk_section 0

# Reverse traversal returns through the same section order.
turn ALGO -1
wait 100
expect pk_section 7
turn ALGO -1
wait 100
expect pk_section 6
turn ALGO -1
wait 100
expect pk_section 5

tap ARP
wait 100
expect pk_nav 0
turn ALGO 1
wait 100
expect arp_kind 1

# The same guide must include its optional pack path when a pack is active.
press SEL
tap ENV
release SEL
wait 100
expect guide_step 0
tap PLAY
wait 100
expect guide_step 1
tapkey w0
wait 100
expect guide_step 2
key w1 down
wait 450
key w1 up
wait 100
expect guide_step 3
tapkey b0
wait 100
expect guide_step 4
key w0 down
tap FX
wait 100
turn K1 1 10
wait 100
tap FX
key w0 up
wait 100
expect guide_step 5
turn ALGO 1 10
wait 300
expect guide_step 6
tap SEQ
wait 100
expect guide_step 7
tapkey w0
wait 100
expect guide_step 8
turn K1 1 10
wait 100
expect guide_step 9
tap SAVE
wait 300
expect guide_step 10
tap EDIT
wait 100
expect guide_step 11
tapkey b0
wait 100
expect guide_step 12
tap EDIT
wait 100
expect guide_step 13
tapkey w0
wait 100
expect guide_step 14
tap HOME
wait 100
expect guide_step 15
key b1 down
wait 450
key b1 up
wait 100
expect guide_step 16
tap ARP
wait 200
expect guide_step 17
tapkey b0
wait 100
expect guide_step 18
tap SAVE
wait 300
expect guide_step 19
press SEL
tap ENV
release SEL
wait 100
expect guide_step -1
expect page 9
expect arp_kind 1
expect pk_on 1
S
} > "$O/s.txt"
$H "$O/s.txt" app/build/scenarios > "$O/run.log" 2>&1 || { grep -E "FAIL|host:" "$O/run.log"; exit 1; }
grep -q "EXPECTATIONS FAILED" "$O/run.log" && { grep FAIL "$O/run.log"; exit 1; }
echo "pack_tab: a pack with two themes comes in; the pack's accordion sections, theme, overlay and pads; ALGORITHM opens a section, ARP returns to the key map; SAVE and reboot keep its theme and active state"
