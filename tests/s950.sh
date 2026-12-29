#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# HALF SPEED in S950 in the host simulator (tests/scenarios/s950.txt): the ratio heard, its own settings beside
# STRETCH's, off when let go, and no silence between slices played with it held.
# Needs ./build.sh --host first.
#   tests/s950.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/s950
mkdir -p "$O"
app/build/host/choppah_host tests/scenarios/s950.txt "$O" > "$O/run.log" 2>&1 || { grep -a "FAIL" "$O/run.log" || tail -40 "$O/run.log"; exit 1; }
python3 - "$O/keys.wav" <<'P'
import sys, wave, array
w = wave.open(sys.argv[1]); ch, r = w.getnchannels(), w.getframerate()
v = array.array("h", w.readframes(w.getnframes()))[::ch]
n = r // 200; run = worst = 0                            # 5 ms windows under -50 dBFS
for i in range(0, len(v) - n, n):
    rms = (sum(x * x for x in v[i:i + n]) / n) ** 0.5 / 32768
    run = run + 5 if rms < 0.00316 else 0
    worst = max(worst, run)
print("s950: slices played with it held: the longest silence %d ms" % worst)
sys.exit(worst > 20)
P
echo "s950: 25 % to 2000 % as asked, D-TIME, AUTO-D and TYPE; STRETCH's settings untouched; off when let go"
