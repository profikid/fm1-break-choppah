#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The pack the manual's clips show (JUNGLE KIT: four breaks, two loops, four one-shots, three themes, all made here: the
# breaks from breaks/classics, the rest synthesised), installed on a simulated FM-1 and kept as a flash image:
#   tools/manual_clips/demo_pack.sh OUT_DIR   ->  OUT_DIR/pack.flash (FM1B_FLASH for the host simulator)
set -e
cd "$(dirname "$0")/../.."
O=${1:-app/build/manual_clips}
mkdir -p "$O"
C=breaks/classics
H=app/build/host/choppah_host
python3 tools/cu_frames.py --out "$O/v1.bin" $C/bobby_byrd_hot_pants.wav 114.78 "HOT PANTS" \
    $C/james_brown_cold_sweat.wav 114 "COLD SWEAT" > /dev/null
node --input-type=module - "$O" <<'N'
const P = await import(process.cwd() + "/app/site/chpk.js");
import { readFileSync, writeFileSync } from "node:fs";
const o = process.argv[2], bk = P.readBank(new Uint8Array(readFileSync(`${o}/v1.bin`)));
const BPM = 160, bar = 240 / BPM, saw = (p) => 2 * (p - Math.floor(p + 0.5));
const enc = (n, rate, f) => { const x = Float32Array.from({ length: n }, (_, i) => f(i / rate)); let m = 1e-6; for (const v of x) m = Math.max(m, Math.abs(v)); return P.adpcmEncode(x.map((v) => 0.8 * v / m)); };
const len = (bars, r) => Math.round(bars * bar * r);
/* a rolling two-note bass, and stabbed minor chords */
const B = [0, null, 0, null, 0, 0, null, 3, null, 0, null, 0, 5, null, 3, null];
const bass = (t) => { const s = t / (bar / 8), i = Math.floor(s) % 16, u = (s % 1) * bar / 8, n = B[i]; if (n === null) return 0;
  const f = 55 * 2 ** ((n + (t > 2 * bar ? -2 : 0)) / 12); return Math.exp(-u * 7) * (saw(f * t) + saw(f * 1.01 * t) + Math.sin(6.283 * f * t)); };
const stab = (t) => { const u = t % (bar / 2), k = Math.floor(t / (bar / 2)) % 4, r = 220 * 2 ** ([0, 0, 3, -2][k] / 12);
  return Math.exp(-u * 5) * (saw(r * t) + saw(r * 1.189 * t) + saw(r * 1.498 * t)); };
const r = 11025, l1 = len(4, r), l2 = len(2, r);
const ov = { rate: r, len: l1, bpm: BPM, bars: 4, data: enc(l1, r, bass) };
const loops = [{ name: "ROLLER", rate: r, len: l1, bpm: BPM, bars: 4, quant: "bar" },
  { name: "STABS", rate: r, len: l2, bpm: BPM, bars: 2, quant: "bar", data: enc(l2, r, stab) }];
const sh = (name, sec, f, more = {}) => ({ name, rate: 11025, len: Math.round(sec * 11025), data: enc(Math.round(sec * 11025), 11025, f), ...more });
const shots = [
  sh("HORN", 0.6, (t) => Math.min(1, t * 30) * Math.exp(-t * 3) * (saw(233 * t) + saw(277 * t) + saw(349 * t))),
  sh("SIREN", 0.9, (t) => Math.exp(-t * 1.5) * Math.sin(6.283 * (700 * t - 40 * Math.cos(6.283 * 4 * t)))),
  sh("LASER", 0.35, (t) => Math.exp(-t * 8) * Math.sin(6.283 * 300 * Math.exp(-t * 9) * 8 * t)),
  sh("SUB DROP", 0.9, (t) => Math.exp(-t * 2) * Math.sin(6.283 * (90 * t - 28 * t * t)), { cut: true })];
const themes = [                              /* (first the FM-1's own colours: the manual's stills are all in them) */
  { name: "CHOPPAH", bg: "#000000", panel: "#18181e", text: "#a4a4ae", dim: "#4c4c58", hi: "#ffb846", mid: "#e8881e", wave: "#ffb846", warn: "#ff6848" },
  { name: "RAGGA", bg: "#0a1a0a", panel: "#16301a", text: "#e8f0d8", dim: "#4a6a40", hi: "#ffd21e", mid: "#e83a1e", wave: "#3cc84a", warn: "#ff3a1e" },
  { name: "NIGHT", bg: "#05050f", panel: "#141430", text: "#c8c8f0", dim: "#40406a", hi: "#7ad0ff", mid: "#b46aff", wave: "#7ad0ff", warn: "#ff6a8a" }];
const meta = { id: "7d1b6f0a-2a50-4c0e-9d3e-0c2f1a2b2026", name: "JUNGLE KIT", author: "CHOPPAH", slots: [{}, {}], themes };
const [b1, b2] = P.deviceBanks(bk.slots, 2, meta, { overlay: ov, loopChunk: P.loopChunk(loops, true), shotChunk: P.shotChunk(shots),
  padsChunk: P.padsChunk(P.factoryPads()), keysChunk: P.keysChunk(P.defaultKeys(loops.length, shots.length)) });
writeFileSync(`${o}/b1.bin`, b1); if (b2) writeFileSync(`${o}/b2.bin`, b2);
N
{
    printf 'wait 2600\n'
    python3 - "$O" <<'P'
import os, sys
sys.path.insert(0, "tools")
import cu_frames as c
o = sys.argv[1]
b = [open(p, "rb").read() for p in (o + "/b1.bin", o + "/b2.bin") if os.path.exists(p)]
for k, img in enumerate(b):
    for kind, f in c.frames(img, k + 1):
        print("sysex " + c.hexs(f)); print("wait 20" if kind == "data" else "wait 200")
P
    printf 'wait 3000\nexpect n_user 2\nexpect ly_nl 2\nexpect ly_ns 4\nexpect pk_themes 3\nturn K2 1 10\nwait 200\nturn K2 -1 10\ntap SAVE\nwait 500\nshot pack.png\nflash_dump out:pack.flash\n'
} > "$O/pack.txt"
"$H" "$O/pack.txt" "$O" | grep -v sysex | tail -12
