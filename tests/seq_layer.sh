#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# SEQ's SHOTS / LOOPS track (docs/PRD_TAKE_EDITOR.md TE-17, app/ui/edit.c) in the host simulator, on layer_seq.sh's pack
# (two loops of two bars, three shots; black keys 1-2 the loops, 3-5 the shots): SELECT right of SLICES; the white keys put
# the sound in, K1 (or its black key) picks it; a loop is in for its bars, one block, from bar line to bar line; NUDGE,
# LENGTH, SOUND, copy, delete; played back the shots fire and the loop comes on, runs through the pattern's rounds without
# a gap, and is off when another pattern is launched and at STOP; the clears and their undo take a loop whole; SAVE and a
# reboot keep it all; a pack without a layer: it says so, the black keys stay the pads.
# Needs ./build.sh --host first.
#   tests/seq_layer.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/seq_layer
mkdir -p "$O" app/build/scenarios
C=breaks/classics
H=app/build/host/choppah_host
python3 tools/cu_frames.py --out "$O/v1.bin" $C/lyn_collins_think_about_it.wav 113.78 "P THINK" $C/the_winstons_amen_brother.wav 141.82 "P AMEN" > /dev/null
node --input-type=module - "$O" <<'N'
const P = await import(process.cwd() + "/app/site/chpk.js");
import { readFileSync, writeFileSync } from "node:fs";
const o = process.argv[2], bk = P.readBank(new Uint8Array(readFileSync(`${o}/v1.bin`)));
const tone = (n, rate, hz, a = 0.5) => P.adpcmEncode(Float32Array.from({ length: n }, (_, i) => a * Math.sin(2 * Math.PI * hz * i / rate)));
const l1 = Math.round(2 * 240 / 113.78 * 11025);
const loops = [{ name: "BASS", rate: 11025, len: l1, bpm: 113.78, bars: 2, quant: "bar", level: 90, data: tone(l1, 11025, 110) },
  { name: "PAD", rate: 11025, len: l1, bpm: 113.78, bars: 2, quant: "bar", level: 70, data: tone(l1, 11025, 330) }];
const sh = (name, n, hz, more = {}) => ({ name, rate: 16000, len: n, data: tone(n, 16000, hz, 0.7), ...more });
const shots = [sh("BOMBA", 8000, 600, { pitch: 2 }), sh("FILL", 30000, 200), sh("GATED", 30000, 900, { mode: "gate" })];
const keys = P.fxKeys();
keys[0] = { kind: "loop", index: 0 }; keys[1] = { kind: "loop", index: 1 };
keys[2] = { kind: "shot", index: 0 }; keys[3] = { kind: "shot", index: 1 }; keys[4] = { kind: "shot", index: 2 };
for (const [name, id] of [["a", P.uuid()], ["b", P.uuid()]]) {
  const meta = { id, name: "LAYER " + name.toUpperCase(), author: "CI", slots: [{}, {}] };
  const [b1, b2] = P.deviceBanks(bk.slots, 2, meta, { loopChunk: P.loopChunk(loops), shotChunk: P.shotChunk(shots),
    padsChunk: P.padsChunk(P.factoryPads()), keysChunk: P.keysChunk(keys) });
  writeFileSync(`${o}/${name}1.bin`, b1); if (b2) writeFileSync(`${o}/${name}2.bin`, b2);
}
N
up() {  # a bank image -> its upload frames
python3 - "$1" "$2" <<'P'
import sys; sys.path.insert(0, 'tools'); import cu_frames as c
img = open(sys.argv[1], "rb").read()
for kind, f in c.frames(img, int(sys.argv[2])):
    print("sysex " + c.hexs(f)); print("wait 20" if kind == "data" else "wait 200")
P
}
no() {  # a scenario, without the layer
cat <<S
wait 2600
tap SEQ
wait 100
turn ALGO 5 10
wait 100
press SEL
turn SELECT 1 10
release SEL
wait 100
expect ed_focus 3
tapkey w0
wait 100
expect pat_evs 0
shot sl_none.png
key b1 down
wait 100
expect pads >0
key b1 up
S
}
yes() {
printf 'wait 2600\ntap HOME\nwait 300\n'
up "$O/a1.bin" 1; [ -f "$O/a2.bin" ] && up "$O/a2.bin" 2
cat <<S
expect ly_nl 2
expect ly_ns 3
wait 2700
tap SEQ
wait 100
# two bars, then one (SEL EDIT: a key a 16th)
turn ALGO 4 10
wait 100
turn ALGO 1 10
wait 100
press SEL
turn SELECT 1 10
release SEL
wait 200
expect ed_focus 3
shot sl_empty.png
# the pack's first sound, L1, on bar 1: one block, two bars
tapkey w0
wait 100
expect pat_evs 2
expect ed_on 1
shot sl_loop.png
# K3 LENGTH a beat a detent, K2 NUDGE
turn K3 -4 10
wait 100
shot sl_loop_bar.png
turn K3 4 10
wait 100
# black key 4 (S2): heard, and it is what goes in next; stopped, a shot put in is heard
peakreset
tapkey b3
wait 300
expect peak_db_min -40
wait 2500
tapkey w4
wait 100
expect pat_evs 4
tapkey b2
wait 100
tapkey w8
tapkey w12
wait 100
expect pat_evs 8
shot sl_shots.png
# K1 SOUND: S1 to S2, and on to a loop and back (put in anew)
turn K1 1 10
wait 100
expect pat_evs 8
turn K1 -2 10
wait 100
expect pat_evs 8
turn K1 -1 10
wait 100
expect pat_evs 8
shot sl_sound.png
turn K1 2 10
wait 100
expect pat_evs 8
# again on the picked one: away
tapkey w12
wait 100
expect pat_evs 6
# an empty place: K1 picks the sound, nothing goes in
tapkey w15
wait 50
tapkey w15
wait 50
expect pat_evs 6
turn K1 1 10
wait 50
expect pat_evs 6
# SLICES beside it: its own events
press SEL
turn SELECT -1 10
release SEL
wait 100
expect ed_focus 2
tapkey w2
wait 100
expect pat_evs 8
press SEL
turn SELECT 1 10
release SEL
wait 100
# the whole pattern, and the overview
turn ALGO -1 10
wait 100
shot sl_pattern.png
turn ALGO -4 10
wait 100
shot sl_overview.png
# played: the shots fire, the loop on, through the pattern's round and round
tap PLAY
wait 1000
expect ly_on 1
expect ly_starts >0
wait 1000
expect ly_on 1
tap PLAY
wait 300
expect ly_on 0
# LOOPS route: P1 round by itself (LINKS); the loop never lets go at the seam
turn K2 1 10
wait 100
tap PLAY
wait 14000
expect pattern 0
expect ly_on 1
expect ly_offs 1
# P2 launched: the loop of P1 is off
tapkey w1
wait 2600
expect pattern 1
expect ly_on 0
tap PLAY
wait 300
tapkey w0
wait 200
expect pattern 0
# CLR the view: the loop goes with its off, and comes back whole
press SEL
tap LFO
wait 300
tap LFO
wait 200
expect pat_evs 2
tap SAVE
wait 200
expect pat_evs 8
release SEL
wait 100
tap SAVE
wait 600
reboot
wait 2600
expect pat_evs 8
tap PLAY
wait 600
expect ly_on 1
tap PLAY
wait 200
S
}
fail=0
for k in no yes; do
    $k > "$O/$k.txt"
    "$H" "$O/$k.txt" "$O" > "$O/$k.log" 2>&1 || true
    grep "^FAIL" "$O/$k.log" && fail=1
    grep -q "EXPECTATIONS FAILED" "$O/$k.log" && fail=1
done
[ "$fail" = 0 ] && tests/highway_gems.sh || fail=1   # (the same pack's one-shots on HIGHWAY)
[ "$fail" = 0 ] && echo "seq_layer: one-shots and overlay loops put in, changed, played, cleared and kept on SEQ's SHOTS / LOOPS"
exit "$fail"
