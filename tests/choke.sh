#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# CHOKE's shots (PRD PD-003a) in the host simulator: a pack with four one-shots, three of them at BREAK: CHOKE (a pack's
# cut). TAPE STOP at MODE CHOKE: each press plays one of the three, never the fourth and never the same twice running;
# ALGORITHM hits again while it is held (right: another, left: the same one) and doesn't change the break; REPEAT hits on
# the grid, at 1/8 eight times a bar, SHIFT early or late of it; ARP's K4 puts a shot in and takes it out; a take plays the same shots back, and
# without any the pad only mutes the break. Needs ./build.sh --host first.
#   tests/choke.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/choke
mkdir -p "$O"
H=app/build/host/choppah_host
python3 tools/cu_frames.py --out "$O/v1.bin" breaks/classics/the_winstons_amen_brother.wav 141.82 "P AMEN" > /dev/null
node --input-type=module - "$O" <<'N'
const P = await import(process.cwd() + "/app/site/chpk.js");
import { readFileSync, writeFileSync } from "node:fs";
const o = process.argv[2], bk = P.readBank(new Uint8Array(readFileSync(`${o}/v1.bin`)));
const sh = (name, hz, more = {}) => ({ name, rate: 16000, len: 2400, data: P.adpcmEncode(Float32Array.from({ length: 2400 }, (_, i) => 0.7 * (1 - i / 2400) * Math.sin(2 * Math.PI * hz * i / 16000))), ...more });
const shots = [sh("HORN", 500, { cut: true }), sh("SIREN", 900, { cut: true }), sh("PLAIN", 200), sh("BOMBA", 1400, { cut: true })];
const keys = P.fxKeys(); for (let i = 0; i < 4; i++) keys[i] = { kind: "shot", index: i };
const [b1, b2] = P.deviceBanks(bk.slots, 2, { id: P.uuid(), name: "CHOKE TEST", author: "CI", slots: [{}] }, { shotChunk: P.shotChunk(shots), keysChunk: P.keysChunk(keys) });
writeFileSync(`${o}/b1.bin`, b1); writeFileSync(`${o}/b2.bin`, b2 || "");
N
{
printf 'wait 2600\ntap HOME\nwait 300\n'
python3 - "$O/b1.bin" "$O/b2.bin" <<'P'
import sys; sys.path.insert(0, 'tools'); import cu_frames as c
for n in (1, 2):
    img = open(sys.argv[n], "rb").read()
    for kind, f in c.frames(img, n) if img else ():
        print("sysex " + c.hexs(f)); print("wait 20" if kind == "data" else "wait 200")
P
cat <<S
wait 3000
expect ly_ns 4
expect cho_pool 11
tap HOME
wait 200
tap PLAY
wait 500
# MODE to CHOKE: the pad's next press is CHOKE's
key b6 down
turn K1 2 10
key b6 up
wait 300
expect cho_hits 0
key b6 down
wait 60
expect cho_hits 1
expect ly_cut 1
shot ck_hit.png
wait 90
shot ck_kick.png
wait 400
shot ck_held.png
# ALGORITHM: again, and again; the break stays
turn ALGO 1
wait 60
turn ALGO 1
wait 60
turn ALGO -1
wait 60
expect cho_hits 4
expect brk 0
expect brk_next -1
key b6 up
wait 300
S
i=0; while [ $i -lt 12 ]; do printf 'key b6 down\nwait 70\nkey b6 up\nwait 90\n'; i=$((i+1)); done
cat <<S
expect cho_hits 16
# all three came up, PLAIN never did
expect cho_seen 11
# REPEAT 1/8: one every 187.5 ms at 160 BPM
key b6 down
turn K2 2 10
expect cho_rep 2
wait 50
shot ck_repeat.png
key b6 up
wait 400
choke_count 0 99
key b6 down
wait 3384
key b6 up
wait 200
choke_count 18 20
# a shot into the pool and out of it, ARP's K4
tap ARP
wait 200
key b2 down
wait 60
key b2 up
wait 300
turn K4 1
wait 50
expect cho_pool 15
shot ck_arp.png
turn K4 -1
wait 50
expect cho_pool 11
tap ARP
wait 200
shot ck_arp_more.png
# a take: the repeats are kept as shots on the grid, and no more are made as it plays back
tap HOME
wait 100
tap PLAY
wait 300
tap REC
wait 100
tap PLAY
wait 200
key b6 down
wait 1900
key b6 up
wait 1000
choke_count 0 99
tap PLAY
wait 300
choke_count 10 12 2
expect rec_on 0
tap PLAY
wait 1500
choke_count 0 0
expect rp_on 1
tap PLAY
wait 300
# SHIFT: the repeats a quarter of a 16th late (30 ticks of 120), recorded there
tap REC
wait 100
key b6 down
turn K4 5
key b6 up
wait 300
choke_count 0 99
tap PLAY
wait 200
key b6 down
wait 1900
key b6 up
wait 1000
tap PLAY
wait 300
choke_count 9 12
choke_count 9 11 2 30
# and early
key b6 down
turn K4 -10
shot ck_shift.png
key b6 up
wait 300
tap REC
wait 100
tap PLAY
wait 200
key b6 down
wait 1900
key b6 up
wait 1000
tap PLAY
wait 300
choke_count 9 13 2 -30
choke_count 0 99
# stopped, the pad plays one too, and repeats at the tempo
key b6 down
wait 1000
key b6 up
choke_count 4 6
S
} > "$O/a.txt"
"$H" "$O/a.txt" "$O" > "$O/a.log" 2>&1 || { grep -E "FAIL|rror" "$O/a.log"; exit 1; }
echo "choke: one of three shots a press, each in turn at random and never PLAIN; ALGORITHM hits again and leaves the break; REPEAT 1/8 on the grid; ARP's K4 puts a shot in the pool and takes it out"
