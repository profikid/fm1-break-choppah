#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# HALF SPEED in STRETCH, and slices played on the keys, in the host simulator (tests/scenarios/stretch.txt): the ratio
# asked for is the ratio heard, and no silence between slices played, with the pad held or without it, and the
# sequence in time once the pad is let go.
# Needs ./build.sh --host first.
#   tests/stretch.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/stretch
mkdir -p "$O"
app/build/host/choppah_host tests/scenarios/stretch.txt "$O" > "$O/run.log" 2>&1 || { grep -a "FAIL" "$O/run.log" || tail -40 "$O/run.log"; exit 1; }
app/build/host/choppah_host tests/scenarios/stretch_release.txt "$O" > "$O/release.log" 2>&1 || { grep -a "FAIL" "$O/release.log" || tail -40 "$O/release.log"; exit 1; }
python3 - "$O/keys.wav" "$O/pad_keys.wav" "$O/time.wav" "$O/release.wav" <<'P'
import sys, wave, array
bad = 0
for f in sys.argv[1:]:
    w = wave.open(f); ch, r = w.getnchannels(), w.getframerate()
    assert w.getsampwidth() == 2
    v = array.array("h", w.readframes(w.getnframes()))[::ch]
    n = r // 200; run = worst = 0                        # 5 ms windows under -50 dBFS
    for i in range(0, len(v) - n, n):
        rms = (sum(x * x for x in v[i:i + n]) / n) ** 0.5 / 32768
        run = run + 5 if rms < 0.00316 else 0
        worst = max(worst, run)
    print("stretch: %s: the longest silence %d ms" % (f.split("/")[-1], worst))
    bad |= worst > 20
sys.exit(bad)
P
for p in with without; do
    if [ $p = with ]; then sed 's/^PAD //' tests/scenarios/stretch_seq.txt; else grep -v '^PAD ' tests/scenarios/stretch_seq.txt; fi > "$O/seq_$p.txt"
    app/build/host/choppah_host "$O/seq_$p.txt" "$O" | grep -a '^seq ' > "$O/seq_$p.log"
done
python3 - "$O/seq_with.log" "$O/seq_without.log" <<'P'
import sys
def steps(f):                           # each step's slice (a look may fall either side of a step in the two runs)
    d = {}
    for l in open(f):
        _, st, sl = l.split()
        d.setdefault(int(st), set()).add(int(sl))
    return d
a, b = steps(sys.argv[1]), steps(sys.argv[2])
fills = {(k - 1) // 32 for k in b if (k - 1) % 32 // 2 not in b[k]}   # (the GENERATOR's fills: dice)
both = {k for k in a.keys() & b.keys() if (k - 1) // 32 not in fills}
bad = sorted(k for k in both if a[k] != b[k])
print("stretch: the pad let go: %d steps, %d on another slice than without it" % (len(both), len(bad)))
sys.exit(1 if bad or len(both) < 60 or abs(max(a) - max(b)) > 1 else 0)
P
echo "stretch: the ratio asked for is the ratio heard (8x, 32x, on the way with TIME, off when let go); the loop and a key's loop slowed by it and in time after; no holes between slices; RELEASE falls back, bounces twice and is off, nothing quiet on the way"
