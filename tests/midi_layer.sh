#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The pack's layer on a MIDI channel of its own (PRD M-014), in the host simulator: a pack with two loops and four
# one-shots, the last chromatic; GLOBAL > CHANNEL's PACK CH; a shot at its velocity (half as played: -12 dB), a loop latched
# by a short note and held by a long one, the chromatic shot at the notes' pitch, two at once; all let go by All Notes
# Off; recorded with its velocity and out again as notes with SEQ OUT on. Needs node, and ./build.sh --host first.
#   tests/midi_layer.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/midi_layer
mkdir -p "$O"
H=app/build/host/choppah_host
python3 tools/cu_frames.py --out "$O/v1.bin" breaks/classics/lyn_collins_think_about_it.wav 113.78 "P THINK" > /dev/null
node --input-type=module - "$O" <<'N'
const P = await import(process.cwd() + "/app/site/chpk.js");
import { readFileSync, writeFileSync } from "node:fs";
const o = process.argv[2], bk = P.readBank(new Uint8Array(readFileSync(`${o}/v1.bin`)));
const tone = (n, rate, hz, a = 0.5) => P.adpcmEncode(Float32Array.from({ length: n }, (_, i) => a * Math.sin(2 * Math.PI * hz * i / rate)));
const len = Math.round(2 * 240 / 113.78 * 11025);
const ov = { rate: 11025, len, bpm: 113.78, bars: 2, data: tone(len, 11025, 110) };
const loops = [{ name: "BASS", rate: 11025, len, bpm: 113.78, bars: 2, quant: "now" },
  { name: "PAD", rate: 11025, len, bpm: 113.78, bars: 2, quant: "now", data: tone(len, 11025, 330) }];
const sh = (name, n, hz, more = {}) => ({ name, rate: 16000, len: n, data: tone(n, 16000, hz, 0.7), ...more });
const shots = [sh("BOMBA", 8000, 600), sh("FILL", 9000, 200), sh("GATED", 30000, 900, { mode: "gate" }),
  sh("KEYS", 30000, 260, { mode: "loop", chromatic: true, root: 60, attack: 0, decayEnv: 10, sustain: 127, release: 5 })];
const meta = { id: P.uuid(), name: "MIDI LAYER", author: "CI", slots: [{}] };
const [b1, b2] = P.deviceBanks(bk.slots, 2, meta, { overlay: ov, loopChunk: P.loopChunk(loops, true), shotChunk: P.shotChunk(shots), shotExtChunk: P.shotExtChunk(shots) });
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
printf 'wait 2600\ntap HOME\nwait 300\n'
up "$O/b1.bin" 1; [ -f "$O/b2.bin" ] && up "$O/b2.bin" 2
cat <<S
expect ly_nl 2
expect ly_ns 4
wait 2700
tap HOME
wait 100
# PACK CH OFF: channel 3 plays the FM-1's own map
midi USB 92 30 64
wait 60
expect key 0
midi USB 82 30 00
wait 60
tap GLO
wait 100
spin K1 1
turn SELECT 1 10
wait 100
expect gpage 2
turn K3 3 10
wait 100
expect ly_ch 3
shot mlayer.png
tap HOME
wait 100
# a shot, not a slice; the same at velocity 8 of 16 is a quarter as loud
midi USB 92 24 7F
wait 60
expect key -1
expect ly_shots 1
expect ly_midi 1
midi USB 82 24 00
wait 60
expect ly_midi 0
wait 900
expect ly_shots 0
# GATE: on while its note is held
midi USB 92 26 40
wait 200
expect ly_shots 4
midi USB 82 26 00
wait 100
expect ly_shots 0
# a loop: a short note latches it, another lets it go; a long one plays while it is held
tap PLAY
wait 300
midi USB 92 21 64
wait 60
midi USB 82 21 00
wait 200
expect ly_on 2
midi USB 92 21 64
wait 60
midi USB 82 21 00
wait 200
expect ly_on 0
midi USB 92 21 64
wait 500
expect ly_on 2
midi USB 82 21 00
wait 200
expect ly_on 0
tap PLAY
wait 200
# the chromatic shot: two notes at once (65536 each held), All Notes Off
midi USB 92 3C 64
midi USB 92 43 64
wait 100
expect ly_midi 131072
expect ly_shots 8
midi USB 82 3C 00
wait 60
expect ly_midi 65536
midi USB B2 7B 00
wait 200
expect ly_midi 0
expect ly_shots 0
# a slice on another channel is still a slice, and its All Notes Off leaves the layer's
midi USB 92 43 64
midi USB 90 30 64
wait 60
expect key 0
midi USB B0 7B 00
wait 60
expect key -1
expect ly_midi 65536
midi USB 82 43 00
wait 100
# the chromatic shot is still one after a restart (the pack's SHEX)
tap SAVE
wait 800
reboot
wait 2600
midi USB 92 3E 64
wait 100
expect ly_midi 65536
midi USB 82 3E 00
wait 100
tap HOME
wait 60
# into a take, and out again
tap REC
wait 60
tap PLAY
wait 300
midi USB 92 25 40
wait 100
midi USB 82 25 00
wait 150
midi USB 92 40 64
wait 150
midi USB 82 40 00
wait 150
midi USB 92 20 64
wait 500
midi USB 82 20 00
wait 100
tap REC
wait 100
tap PLAY
wait 200
tap GLO
wait 100
turn SELECT 1 10
wait 100
expect gpage 2
press SEL
wait 60
turn K1 1 10
wait 60
release SEL
wait 60
expect seq_out 1
out
tap PLAY
wait 1900
expect_out USB 92 25 47
expect_out USB 82 25 00
expect_out USB 92 40 64
expect_out USB 82 40 00
expect_out USB 92 20 64
expect_out USB 82 20 00
tap PLAY
wait 200
expect out_held 0
expect ly_shots 0
S
} > "$O/s.txt"
"$H" "$O/s.txt" "$O" > "$O/s.log" 2>&1 || true
if grep -q "EXPECTATIONS FAILED\|^FAIL" "$O/s.log" || ! grep -q "ly_shots" "$O/s.log"; then grep FAIL "$O/s.log"; exit 1; fi
echo "midi_layer: shots at their velocity, loops tapped and held, chromatic notes, let go, recorded and out again"
