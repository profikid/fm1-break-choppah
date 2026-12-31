// node tests/autowarp.test.mjs: auto-warp (app/site/autowarp.js). A loop knocked off the grid by known amounts comes back
// onto it; a tight one, a pad and noise stay as they are; tools/autowarp.py gives the same marks and samples on real breaks
import { autoWarp, findHits, words } from "../app/site/autowarp.js";
import { warp, autoWarpEdit, makeBreak } from "../app/site/breakcut.js";
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { mkdtempSync, readFileSync, writeFileSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";

let seed = 5;
const rnd = () => ((seed = (Math.imul(seed, 1103515245) + 12345) & 0x7fffffff) / 0x7fffffff);
const rate = 22050, L = 88200, n = 16, g = (i) => i * L / n;
/* hits at these samples: a kick, a hat, a snare, a hat ..., over a little noise */
const loop = (at) => {
  const x = Float32Array.from({ length: L }, () => (rnd() - 0.5) * 0.004);
  at.forEach((a, i) => { if (a == null) return; for (let j = 0; j < 4000 && a + j < L; j++) { const t = j / rate;
    x[a + j] += i % 4 === 0 ? 0.8 * Math.exp(-t * 25) * Math.sin(2 * Math.PI * (50 * t + 4 * (1 - Math.exp(-t * 40)))) : (rnd() - 0.5) * (i % 4 === 2 ? 1.2 * Math.exp(-t * 30) : 0.4 * Math.exp(-t * 90)); } });
  return x;
};
const near = (marks, at, ms, what) => at.forEach((a, i) => { if (a != null) assert.ok(Math.abs(marks[i] - a) <= ms / 1000 * rate, `${what}: slice ${i + 1}: ${marks[i]}, the hit is at ${a}`); });

for (let rep = 0; rep < 20; rep++) {
  let d = 0; const at = Array.from({ length: n }, (_, i) => (d = 0.6 * d + (rnd() * 2 - 1) * 400, i ? Math.round(g(i) + d) : 0));
  const r = autoWarp(loop(at), rate, warp);
  assert.ok(r.ok, r.why); assert.equal(r.found, 16); near(r.marks, at, 3, "loose");
  assert.equal(r.pcm.length, L); assert.ok(r.after < 2.5, `${r.after} ms off after`);
}
/* late all over: the first slice too */
let at = Array.from({ length: n }, (_, i) => Math.round(g(i) + 330)), r = autoWarp(loop(at), rate, warp);
assert.ok(r.ok); near(r.marks, at, 3, "late"); assert.ok(r.marks[0] > 200, "the first slice starts on its hit");
/* slices without a hit go where the hits around them say, and a pull too far is left out */
at = Array.from({ length: n }, (_, i) => ([5, 6, 11].includes(i) ? null : Math.round(g(i) + (i ? 300 : 0)))); r = autoWarp(loop(at), rate, warp);
assert.ok(r.ok); assert.equal(r.found, 13); for (const i of [5, 6, 11]) assert.ok(Math.abs(r.marks[i] - g(i) - 300) < 70, `slice ${i + 1} is filled in`);
for (let i = 0; i < n; i++) assert.ok(r.marks[i + 1] > r.marks[i], "in order");
/* what stays as it is, and is the same samples */
const tight = loop(Array.from({ length: n }, (_, i) => Math.round(g(i))));
for (const [x, why] of [[tight, "tight"], [new Float32Array(L), "few"], [Float32Array.from({ length: L }, (_, i) => 0.3 * Math.sin(i / 20)), "few"], [loop([0, 5700, ...Array(14).fill(null)]), "few"]]) {
  r = autoWarp(x, rate, warp); assert.equal(r.ok, false); assert.equal(r.why, why); assert.equal(r.pcm, x); assert.match(words(r), /left as it is/);
}
assert.deepEqual(findHits(new Float32Array(40), rate), [], "too short to hear");
/* a sample's edit: the marks and warp, and the break it makes; the same edit back when there is nothing to do */
const opts = { resample: async (s) => s }, edit = { bpm: 120, level: false };
at = Array.from({ length: n }, (_, i) => Math.round(g(i) + (i % 2 ? 350 : 0)));
let e = await autoWarpEdit(loop(at), rate, edit, opts);
assert.equal(e.heard.ok, true); assert.equal(e.edit.warp, true); assert.equal(e.edit.marks.length, 17); assert.equal(e.heard.pcm, undefined);
const b = await makeBreak(loop(at), rate, e.edit, opts);
assert.deepEqual(b.slices, Array.from({ length: 17 }, (_, i) => Math.round(g(i))));
e = await autoWarpEdit(loop(Array.from({ length: n }, (_, i) => Math.round(g(i) + 330))), rate, edit, opts);
assert.ok(e.edit.marks[0] > 200); assert.equal((await makeBreak(loop(at), rate, { ...e.edit, warp: false }, opts)).slices[0], 0, "warp off again: the first slice at the loop's start");
e = await autoWarpEdit(tight, rate, edit, opts); assert.equal(e.edit, edit); assert.equal(e.heard.why, "tight");

/* the Python: real breaks, as float32 */
const dir = mkdtempSync(join(tmpdir(), "aw-")), tools = fileURLToPath(new URL("../tools", import.meta.url));
const py = (code, ...a) => execFileSync("python3", ["-c", code, ...a], { cwd: tools, maxBuffer: 1 << 28 }).toString();
try {
  for (const [f, bpm] of [["the_winstons_amen_brother", 141.82], ["skull_snaps_its_a_new_day", 94.81], ["incredible_bongo_band_apache", 114.78]]) {
    const o = JSON.parse(py(`
import sys, json, array, prep_breaks as pb, autowarp as aw
x, rate = pb.read_wav(sys.argv[1]); x = x[:int(rate * 480 / float(sys.argv[2]))]
x = array.array("f", pb.resample(x, rate, 22050)); x.tofile(open(sys.argv[3] + "/x", "wb")); r = aw.auto_warp(list(x), 22050)
array.array("f", r.pop("pcm")).tofile(open(sys.argv[3] + "/y", "wb")); print(json.dumps(r))`, `../breaks/classics/${f}.wav`, String(bpm), dir));
    const floats = (p) => { const u = readFileSync(join(dir, p)); return new Float32Array(u.buffer.slice(u.byteOffset, u.byteOffset + u.length)); };
    const j = autoWarp(floats("x"), 22050, warp), y = floats("y");
    assert.ok(j.ok, f); assert.deepEqual(o.marks, j.marks, `${f}: the same marks`); assert.equal(o.found, j.found);
    assert.ok(Math.abs(o.after - j.after) < 0.05); let d = 0; for (let i = 0; i < y.length; i++) d = Math.max(d, Math.abs(y[i] - j.pcm[i]));
    assert.ok(d < 1e-4, `${f}: the same sound (${d})`);
    console.log(`autowarp: ${f}: ${j.found} hits, ${j.before.toFixed(1)} ms off the grid before, ${j.after.toFixed(1)} after; the Python the same`);
  }
} finally { rmSync(dir, { recursive: true, force: true }); }
console.log("autowarp: loose and late loops onto the grid, empty slices filled in, tight and unclear ones left alone");
