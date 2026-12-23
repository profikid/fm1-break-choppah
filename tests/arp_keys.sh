#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# ARP as its black keys (docs/PRD_LAYER.md 3.4b, CH_ARP_KEYS, app/ui/keybed.c) in the host simulator: a pack with two
# loops (4 and 2 bars), two one-shots and the FM-1's own pads on the rest. What sounds is open; a running loop has a
# lane under the keys and the keys make room; a shot fired is marked on it; a pad held, latched and let go; a held
# slice's view over the page and the keys back after it; EDIT (whose memory the waveforms share) and back; the pack
# off. Needs ./build.sh --host first.
#   tests/arp_keys.sh [outdir]
set -e
cd "$(dirname "$0")/.."
O=app/build/arp_keys
S=${1:-app/build/scenarios}
mkdir -p "$O" "$S"
H=app/build/host/choppah_host
python3 tools/cu_frames.py --out "$O/v1.bin" breaks/classics/the_winstons_amen_brother.wav 141.82 "P AMEN" > /dev/null
node --input-type=module - "$O" <<'N'
const P = await import(process.cwd() + "/app/site/chpk.js");
import { readFileSync, writeFileSync } from "node:fs";
const o = process.argv[2], bk = P.readBank(new Uint8Array(readFileSync(`${o}/v1.bin`)));
const mk = (n, f) => P.adpcmEncode(Float32Array.from({ length: n }, (_, i) => f(i)));
const R = 11025, bar = 240 / 141.82 * R, n4 = Math.round(4 * bar), n2 = Math.round(2 * bar), T = 2 * Math.PI;
const hits = [0, 3, 4, 6, 8, 11, 12, 13, 14, 15, 16, 19, 20, 22, 24, 27, 28, 30].map((h) => h * bar / 8);
const bass = mk(n4, (i) => { const h = hits.filter((x) => x <= i).pop(), t = (i - h) / R; return 0.8 * Math.exp(-t * 5) * Math.sin(T * 55 * t); });
const pad = mk(n2, (i) => 0.4 * (0.25 + 0.75 * Math.abs(Math.sin(T * i / n2 * 1.5))) * Math.sin(T * 330 * i / R));
const loops = [{ name: "BASS", rate: R, len: n4, bpm: 141.82, bars: 4, quant: "bar" },
  { name: "PAD", rate: R, len: n2, bpm: 141.82, bars: 2, quant: "bar", data: pad }];
const sh = (name, n, f, more = {}) => ({ name, rate: 16000, len: n, data: mk(n, f), ...more });
const shots = [sh("HORN", 12800, (i) => 0.7 * Math.exp(-i / 4500) * Math.sign(Math.sin(T * 233 * i / 16000))),
  sh("SIREN", 16000, (i) => 0.5 * Math.min(1, (16000 - i) / 3000) * Math.sin(T * (600 * i / 16000 + 12 * Math.sin(T * 5 * i / 16000))), { cut: true })];
const keys = P.fxKeys();
keys[0] = { kind: "loop", index: 0 }; keys[1] = { kind: "loop", index: 1 };
keys[2] = { kind: "shot", index: 0 }; keys[3] = { kind: "shot", index: 1 }; keys[10] = { kind: "off" };
const meta = { id: P.uuid(), name: "KEYS TEST", author: "CI", slots: [{}] };
const ov = { rate: R, len: n4, bpm: 141.82, bars: 4, data: bass };
const [b1, b2] = P.deviceBanks(bk.slots, 1, meta, { overlay: ov, loopChunk: P.loopChunk(loops, true),
  shotChunk: P.shotChunk(shots), keysChunk: P.keysChunk(keys) });
writeFileSync(`${o}/b1.bin`, b1); if (b2) writeFileSync(`${o}/b2.bin`, b2);
N
up() {
python3 - "$1" "$2" <<'P'
import sys; sys.path.insert(0, 'tools'); import cu_frames as c
img = open(sys.argv[1], "rb").read()
for kind, f in c.frames(img, int(sys.argv[2])):
    print("sysex " + c.hexs(f)); print("wait 20" if kind == "data" else "wait 200")
P
}
{
cat <<S
wait 2600
# no pack: the eleven effect pads, slim but the one shown
tap ARP
wait 1500
expect page 9
expect kb_open 1
expect kb_lanes 0
expect kb_h 149
shot ak_pads.png
tap PLAY
wait 600
key b0 down
wait 200
key b4 down
wait 60
key b7 down
wait 400
expect kb_open 3
expect pfx_voices 3
shot ak_three.png
turn K1 2 20
wait 60
shot ak_turn.png
key b0 up
key b4 up
key b7 up
wait 1600
expect kb_open 1
press SEL
tapkey b8
release SEL
wait 500
expect pfx_latched 256
shot ak_latched.png
press SEL
tapkey b8
release SEL
tap ARP
wait 300
shot ak_more.png
# the shown key back to key 1, a pad: the pack will put a loop on it
tapkey b0
wait 100
expect arp_kind 0
tap PLAY
wait 200
tap HOME
wait 300
S
up "$O/b1.bin" 1; [ -f "$O/b2.bin" ] && up "$O/b2.bin" 2
cat <<S
wait 2700
turn K3 -1
wait 100
# GLO > VOICES: two loops at once
tap GLO
wait 100
tap GLO
wait 100
turn SELECT 1 10
wait 200
expect gpage 3
turn K1 1
wait 100
tap ARP
wait 1500
expect ly_nl 2
expect ly_ns 2
expect arp_kind 1
expect arp_key 0
expect kb_read 20
expect kb_lanes 0
shot ak_pack.png
tap PLAY
wait 700
# loop 1 tapped: it waits for the bar, its lane out already; then it runs
key b0 down
wait 60
key b0 up
wait 300
expect kb_lanes 1
shot ak_next.png
wait 2600
expect ly_on 1
expect kb_h 124
shot ak_loop.png
key b2 down
wait 60
key b2 up
wait 60
expect kb_marks 1
shot ak_shot.png
wait 1200
key b1 down
wait 60
key b1 up
wait 2200
expect ly_on 3
expect kb_lanes 2
expect kb_h 99
key b4 down
wait 60
key b7 down
wait 300
key b2 down
wait 60
key b2 up
wait 40
expect kb_marks 2
expect kb_open 3
shot ak_all.png
key b4 up
key b7 up
wait 900
key b3 down
wait 60
key b3 up
wait 60
expect ly_cut 1
shot ak_cut.png
wait 1500
key b10 down
wait 500
key b10 up
expect arp_kind 3
shot ak_nothing.png
# a slice held: its own view over the page, then the keys again
key w3 down
wait 500
shot ak_slice.png
key w3 up
wait 600
shot ak_back.png
# EDIT's tunnel has the same memory: into it and back, the waveforms read again
tap EDIT
wait 800
shot ak_edit.png
tap ARP
wait 1500
expect kb_read 20
expect kb_marks 0
shot ak_again.png
# both loops off: the keys take their room back
key b0 down
wait 60
key b0 up
key b1 down
wait 60
key b1 up
wait 2600
expect ly_on 0
expect kb_h 149
shot ak_off.png
S
} > "$O/s.txt"
$H "$O/s.txt" "$S" > "$O/run.log" 2>&1 || { grep -E "FAIL|host:" "$O/run.log" || tail -5 "$O/run.log"; exit 1; }
grep -q "EXPECTATIONS FAILED" "$O/run.log" && { grep FAIL "$O/run.log"; exit 1; }
echo "arp_keys: the pads slim but the shown one, three held open together, one latched; a pack's loop with its lane from its tap on, two loops two lanes and the keys shorter, the shots marked on them, a CUT one, an empty key; a held slice's view and the keys back; EDIT and back, the waveforms read again; the loops off, the keys full height again"
