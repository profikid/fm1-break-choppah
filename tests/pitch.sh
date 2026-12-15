#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# GLOBAL > PLAY > PITCH: KEEP LENGTH, SPEED and the new independent Stretch control.
# Needs ./build.sh --host first.
set -e
cd "$(dirname "$0")/.."
O=app/build/pitch
mkdir -p "$O"
H=app/build/host/choppah_host
"$H" tests/scenarios/pitch.txt "$O" > "$O/run.log" 2>&1 || { tail -80 "$O/run.log"; exit 1; }
[ -s "$O/pitch_stretch_8x.wav" ] || { echo "pitch: the 8x Stretch render was not written"; tail -80 "$O/run.log"; exit 1; }
echo "pitch: KEEP LENGTH, SPEED, and 8x pitch-preserving Stretch scenario rendered"
