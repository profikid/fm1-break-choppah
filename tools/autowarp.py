# SPDX-License-Identifier: MPL-2.0
"""Auto-warp, for prep_breaks.py --auto-warp: app/site/autowarp.js and breakcut.js's warp, step for step (what each does is
told there). tests/autowarp.test.mjs holds the two to the same marks and the same samples. Standard library only."""
import math

HOP, PRE, REACH, TIGHT, LEAST, SQUEEZE, STRETCH = 0.0029, 0.001, 0.45, 3.0, 0.5, 0.65, 1.5


def rnd(v):
    """JavaScript's Math.round"""
    return math.floor(v + 0.5)


def attack(x, rate, at, hop):
    lo, hi = max(1, at - hop), min(len(x), at + 2 * hop)
    pre = max(1, lo - 2 * hop)
    ring = max((abs(x[k] - x[k - 1]) for k in range(pre, lo)), default=0.0)
    peak = max((abs(x[k] - x[k - 1]) for k in range(lo, hi)), default=0.0)
    if at == 0:
        return 0
    if peak <= ring:
        return at
    gate = ring + 0.2 * (peak - ring)
    for k in range(lo, hi):
        if abs(x[k] - x[k - 1]) > gate:
            return max(0, k - rnd(rate * PRE))
    return at


def find_hits(x, rate):
    """[(at, strength)]"""
    n, hop = len(x), max(16, rnd(rate * HOP))
    t_n = n // hop
    if t_n < 8:
        return []
    a1, a2 = 1 - math.exp(-2 * math.pi * 180 / rate), 1 - math.exp(-2 * math.pi * 2500 / rate)
    en = [[0.0] * t_n for _ in range(3)]
    l0 = l1 = m0 = 0.0
    i = 0
    for t in range(t_n):
        a = b = c = 0.0
        for _ in range(hop):
            v = x[i]
            i += 1
            l0 += a1 * (v - l0)
            l1 += a1 * (l0 - l1)
            m0 += a2 * (v - m0)
            a += l1 * l1
            b += (m0 - l1) * (m0 - l1)
            c += (v - m0) * (v - m0)
        en[0][t], en[1][t], en[2][t] = a, b, c
    flux = [0.0] * t_n
    for q, back in enumerate((8, 4, 3)):
        total = 0.0
        for e in en[q]:                      # (added one by one, as the JavaScript does: sum() is more exact since 3.12)
            total += e
        mean = total / t_n + 1e-12
        lv = [math.log(1 + 20 * e / mean) for e in en[q]]
        for t in range(t_n):
            p = max(lv[max(0, t - back):t], default=0.0)
            if lv[t] > p:
                flux[t] += lv[t] - p
    near, wide = rnd(0.03 * rate / hop), rnd(0.12 * rate / hop)
    out = []
    for t in range(t_n):
        f = flux[t]
        if f <= 0:
            continue
        lo, hi = max(0, t - near), min(t_n, t + near + 1)
        if any(flux[k] > f or (flux[k] == f and k < t) for k in range(lo, hi) if k != t):
            continue
        a, b = max(0, t - wide), min(t_n, t + wide + 1)
        m = 0.0
        for k in range(a, b):
            m += flux[k]
        if f < 0.35 + 1.5 * m / (b - a):
            continue
        out.append((attack(x, rate, t * hop, hop), f))
    top = max((s for _, s in out), default=1.0)
    return [(at, s / top) for at, s in out]


def align(hits, length, n, steps):
    """the hit of each slice, or None"""
    reach, skip, st = REACH * length / steps, 0.6, []     # st: (slice, offset, hit, cost, from)
    for i in range(n):
        g = i * length / n
        for h in hits:
            o = (h[0] - g) / reach
            if abs(o) > 1:
                continue
            best, frm = skip * i, -1
            for k, s in enumerate(st):
                if s[0] >= i:
                    break
                d = o - s[1]
                c = s[3] + skip * (i - s[0] - 1) + 1.5 * d * d / (i - s[0])
                if c < best:
                    best, frm = c, k
            st.append((i, o, h, best + (0.5 * o * o - 0.8 * h[1]), frm))
    got, end, best = [None] * n, -1, skip * n
    for k, s in enumerate(st):
        c = s[3] + skip * (n - 1 - s[0])
        if c < best:
            best, end = c, k
    while end >= 0:
        got[st[end][0]] = st[end][2]
        end = st[end][4]
    return got


def fill(got, length):
    """n + 1 marks, and the hits kept"""
    n, use = len(got), list(got)
    while True:
        m = [0] * n + [length]
        for i in range(n):
            g = i * length / n
            if use[i]:
                m[i] = use[i][0]
                continue
            a = next((k for k in range(i - 1, -1, -1) if use[k]), -1)
            b = next((k for k in range(i + 1, n) if use[k]), n)
            oa = use[a][0] - a * length / n if a >= 0 else 0.0
            ob = use[b][0] - b * length / n if b < n else 0.0
            pa = max(a, 0)
            m[i] = max(0, rnd(g + oa + (ob - oa) * ((i - pa) / max(1, b - pa))))
        bad = -1
        for i in range(n):
            r = (length / n) / max(1, m[i + 1] - m[i])
            if r > STRETCH or r < SQUEEZE:
                a, b = use[i], use[i + 1] if i + 1 < n else None
                if a or b:
                    bad = i if not b or (a and a[1] < b[1]) else i + 1
                    break
        if bad < 0:
            return m, use
        use[bad] = None


HANN = [0.5 - 0.5 * math.cos(2 * math.pi * i / 512) for i in range(512)]


def wsola(x, out_len):
    size, step, tol = 512, 256, 128
    if len(x) < size + 2 * tol or out_len < size:
        r, y = len(x) / max(1, out_len), []
        at = lambda k: x[k] if k < len(x) else 0.0
        for i in range(out_len):
            p = i * r
            k = int(p)
            y.append(at(k) * (1 - (p - k)) + at(k + 1) * (p - k))
        return y
    y, w = [0.0] * (out_len + size), [0.0] * (out_len + size)
    frames = math.ceil((out_len - size) / step) + 1
    ha, prev = (len(x) - size) / max(1, frames - 1), 0
    for k in range(frames):
        o, nominal = k * step, rnd(k * ha)
        best = min(max(nominal, 0), len(x) - size)
        nat = prev + step
        if k and nat + step <= len(x):
            top, want = -math.inf, x[nat:nat + step:2]
            for d in range(-tol, tol + 1, 2):
                p = nominal + d
                if p < 0 or p + size > len(x):
                    continue
                c = 0.0
                for u, v in zip(x[p:p + step:2], want):
                    c += u * v
                if c > top:
                    top, best = c, p
        for j in range(size):
            y[o + j] += x[best + j] * HANN[j]
            w[o + j] += HANN[j]
        prev = best
    return [y[i] / w[i] if w[i] > 1e-3 else y[i] for i in range(out_len)]


def warp(x, marks, rate):
    n, length = len(marks) - 1, len(x)
    y, head, fade = [0.0] * length, rnd(rate * 0.008), rnd(rate * 0.002)
    for i in range(n):
        g0 = rnd(i * length / n)
        slot = rnd((i + 1) * length / n) - g0
        seg = x[marks[i]:marks[i + 1]]
        if len(seg) == slot:
            y[g0:g0 + slot] = seg
            continue
        a = min(head, len(seg), slot)
        y[g0:g0 + slot] = seg[:a] + wsola(seg[a:], slot - a)
        for j in range(min(fade, slot)):
            y[g0 + slot - 1 - j] *= j / fade
    return y


def auto_warp(x, rate, n=16, steps=None):
    """{ok, why, pcm, marks, found, before, after}: as autowarp.js"""
    length, steps = len(x), steps or 2 * n
    marks, used = fill(align(find_hits(x, rate), length, n, steps), length)
    off = [abs(h[0] - i * length / n) for i, h in enumerate(used) if h]
    before = sum(off) / len(off) / rate * 1000 if off else 0.0
    r = {"ok": False, "why": "", "pcm": x, "marks": marks, "found": len(off), "before": before, "after": before}
    if len(off) < LEAST * n:
        r["why"] = "few"
    elif before < TIGHT:
        r["why"] = "tight"
    else:
        y = warp(x, marks, rate)
        hits, s = find_hits(y, rate), 0.0
        for i, h in enumerate(used):
            if h:
                s += min([REACH * length / steps] + [abs(k[0] - i * length / n) for k in hits])
        after = s / len(off) / rate * 1000
        if after >= 0.7 * before:
            r["why"] = "worse"
        else:
            r.update(ok=True, pcm=y, after=after)
    return r
