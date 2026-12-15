#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# HALF SPEED in STRETCH, and slices played on the keys, in the host simulator (tests/scenarios/stretch.txt): the ratio
# asked for is the ratio heard, and no silence between slices played, with the pad held or without it.
# Needs ./build.sh --host first.
#   tests/stretch.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/stretch
mkdir -p "$O"
app/build/host/choppah_host tests/scenarios/stretch.txt "$O" > "$O/run.log" 2>&1 || { grep -a "FAIL" "$O/run.log" || tail -40 "$O/run.log"; exit 1; }
python3 - "$O/keys.wav" "$O/pad_keys.wav" "$O/time.wav" <<'P'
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
echo "stretch: the ratio asked for is the ratio heard (8x, 32x, on the way with TIME, off when let go); no holes between slices"
