// SPDX-License-Identifier: MPL-2.0
// Auto-warp: a loose loop onto the grid by itself. No DOM. It finds the hits, gives each slice its own, fills in the
// slices that have none, pulls them onto the grid (breakcut.js warp: the pitch and every attack kept) and then listens
// to what it made: a loop it doesn't make tighter comes back as it was.
//   1. findHits   three bands' energy, how much louder each gets (log), the peaks of that; each hit's attack to the sample
//   2. alignHits  one hit a slice at most, near its grid line, moving along with the drummer (the cheapest path)
//   3. fillMarks  a slice without a hit goes where the hits around it say; a stretch past STRETCH drops its weaker hit
//   4. autoWarp   warp, hear it again, keep it or not
// The same steps, number for number, are in tools/autowarp.py and the CHUNKER's core/autowarp.c: change all three.
export const AUTOWARP_VERSION = 1;
/* tight: a loop this near the grid (ms, on average) is left alone; least: the share of the slices that need a hit */
export const AW = { hop: 0.0029, pre: 0.001, reach: 0.45, tight: 3, least: 0.5, squeeze: 0.65, stretch: 1.5 };

/* -> [{at, s}]: where each hit starts (samples) and how much it stands out (the loop's strongest: 1) */
export function findHits(x, rate) {
  const n = x.length, hop = Math.max(16, Math.round(rate * AW.hop)), T = Math.floor(n / hop);
  if (T < 8) return [];
  const a1 = 1 - Math.exp(-2 * Math.PI * 180 / rate), a2 = 1 - Math.exp(-2 * Math.PI * 2500 / rate);
  const E = [new Float64Array(T), new Float64Array(T), new Float64Array(T)], sum = [0, 0, 0];
  let l0 = 0, l1 = 0, m0 = 0;
  for (let t = 0, i = 0; t < T; t++) {
    let a = 0, b = 0, c = 0;
    for (let k = 0; k < hop; k++, i++) {
      const v = x[i];
      l0 += a1 * (v - l0); l1 += a1 * (l0 - l1); m0 += a2 * (v - m0);
      a += l1 * l1; b += (m0 - l1) * (m0 - l1); c += (v - m0) * (v - m0);
    }
    E[0][t] = a; E[1][t] = b; E[2][t] = c; sum[0] += a; sum[1] += b; sum[2] += c;
  }
  const flux = new Float64Array(T), back = [8, 4, 3];     /* a low note's own ripple is slow: look further back there */
  for (let q = 0; q < 3; q++) {
    const mean = sum[q] / T + 1e-12, L = E[q].map((e) => Math.log(1 + 20 * e / mean));
    for (let t = 0; t < T; t++) {
      let p = 0;
      for (let k = 1; k <= back[q] && k <= t; k++) if (L[t - k] > p) p = L[t - k];
      if (L[t] > p) flux[t] += L[t] - p;
    }
  }
  const near = Math.round(0.03 * rate / hop), wide = Math.round(0.12 * rate / hop), out = [];
  let top = 0;
  for (let t = 0; t < T; t++) {
    let peak = flux[t] > 0, m = 0, c = 0;
    for (let k = Math.max(0, t - wide); k <= t + wide && k < T; k++) {
      m += flux[k]; c++;
      if (k !== t && Math.abs(k - t) <= near && (flux[k] > flux[t] || (flux[k] === flux[t] && k < t))) peak = false;
    }
    if (!peak || flux[t] < 0.35 + 1.5 * m / c) continue;
    out.push({ at: attack(x, rate, t * hop, hop), s: flux[t] });
    if (flux[t] > top) top = flux[t];
  }
  for (const h of out) h.s /= top;
  return out;
}
/* the sample the hit in hop at begins on: its sound's steps (x[k] - x[k-1]) first past what rang before */
function attack(x, rate, at, hop) {
  const lo = Math.max(1, at - hop), hi = Math.min(x.length, at + 2 * hop), pre = Math.max(1, lo - 2 * hop);
  let ring = 0, peak = 0;
  for (let k = pre; k < lo; k++) ring = Math.max(ring, Math.abs(x[k] - x[k - 1]));
  for (let k = lo; k < hi; k++) peak = Math.max(peak, Math.abs(x[k] - x[k - 1]));
  if (at === 0) return 0;
  if (peak <= ring) return at;
  const gate = ring + 0.2 * (peak - ring);
  for (let k = lo; k < hi; k++) if (Math.abs(x[k] - x[k - 1]) > gate) return Math.max(0, k - Math.round(rate * AW.pre));
  return at;
}

/* one hit a slice, or null. The cheapest way through them: near the grid line, strong, and as far off it as the hit
   before was (a drummer drifts, he doesn't jump) */
export function alignHits(hits, len, n, steps = 2 * n) {
  const reach = AW.reach * len / steps, SKIP = 0.6, st = [];
  for (let i = 0; i < n; i++) {
    const g = i * len / n;
    for (const h of hits) {
      const o = (h.at - g) / reach;
      if (Math.abs(o) > 1) continue;
      const own = 0.5 * o * o - 0.8 * h.s;
      let best = SKIP * i, from = -1;
      for (let k = 0; k < st.length && st[k].i < i; k++) {
        const d = o - st[k].o, c = st[k].c + SKIP * (i - st[k].i - 1) + 1.5 * d * d / (i - st[k].i);
        if (c < best) { best = c; from = k; }
      }
      st.push({ i, o, h, c: best + own, from });
    }
  }
  const got = new Array(n).fill(null);
  let end = -1, best = SKIP * n;
  for (let k = 0; k < st.length; k++) { const c = st[k].c + SKIP * (n - 1 - st[k].i); if (c < best) { best = c; end = k; } }
  for (let k = end; k >= 0; k = st[k].from) got[st[k].i] = st[k].h;
  return got;
}

/* n + 1 marks from what alignHits found. A slice with no hit: between its neighbours' */
export function fillMarks(got, len) {
  const n = got.length, use = got.slice();
  for (;;) {
    const m = new Array(n + 1);
    m[n] = len;
    for (let i = 0; i < n; i++) {
      const g = i * len / n;
      if (use[i]) { m[i] = use[i].at; continue; }
      let a = i - 1, b = i + 1;
      while (a >= 0 && !use[a]) a--;
      while (b < n && !use[b]) b++;
      const oa = a >= 0 ? use[a].at - a * len / n : 0, ob = b < n ? use[b].at - b * len / n : 0;
      const pa = Math.max(a, 0), w = (i - pa) / Math.max(1, b - pa);          /* the loop's two ends stay where they are */
      m[i] = Math.max(0, Math.round(g + oa + (ob - oa) * w));
    }
    let bad = -1;
    for (let i = 0; i < n && bad < 0; i++) {
      const r = (len / n) / Math.max(1, m[i + 1] - m[i]);
      if (r > AW.stretch || r < AW.squeeze) {
        const a = use[i], b = i + 1 < n ? use[i + 1] : null;
        if (a || b) bad = !b || (a && a.s < b.s) ? i : i + 1;
      }
    }
    if (bad < 0) return { marks: m, used: use };
    use[bad] = null;
  }
}
const spread = (used, len) => {                 /* how far off the grid the hits are, on average (samples) */
  let s = 0, c = 0;
  used.forEach((h, i) => { if (h) { s += Math.abs(h.at - i * len / used.length); c++; } });
  return c ? s / c : 0;
};
/* -> {ok, why, pcm, marks, found, before, after (ms)}: ok false: pcm is x itself, marks its best slice points.
   warp(x, marks, rate) is breakcut.js's */
export function autoWarp(x, rate, warp, n = 16, steps = 2 * n) {
  const len = x.length, { marks, used } = fillMarks(alignHits(findHits(x, rate), len, n, steps), len);
  const found = used.filter(Boolean).length, before = spread(used, len) / rate * 1000;
  const r = { ok: false, why: "", pcm: x, marks, found, before, after: before };
  if (found < AW.least * n) { r.why = "few"; return r; }
  if (before < AW.tight) { r.why = "tight"; return r; }
  const y = warp(x, marks, rate), hits = findHits(y, rate);
  let s = 0;                                    /* each hit it moved: is one on the line now? */
  used.forEach((h, i) => {
    if (!h) return;
    let d = AW.reach * len / steps;
    for (const k of hits) d = Math.min(d, Math.abs(k.at - i * len / n));
    s += d;
  });
  r.after = s / found / rate * 1000;
  if (r.after >= 0.7 * before) { r.why = "worse"; r.after = before; return r; }
  r.ok = true; r.pcm = y;
  return r;
}
/* what it did, in words */
export const words = (r) => r.ok ? `auto-warp: ${r.found} hits, off the grid by ${r.before.toFixed(1)} ms before, ${r.after.toFixed(1)} ms now`
  : { few: "auto-warp: too few clear hits, left as it is", tight: `auto-warp: tight already (${r.before.toFixed(1)} ms), left as it is`,
    worse: "auto-warp: it didn't get tighter, left as it is" }[r.why];
