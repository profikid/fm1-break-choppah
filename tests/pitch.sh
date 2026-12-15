#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# GLOBAL pitch controls plus HALF SPEED pad modes, including pitch-preserving Stretch.
# Needs ./build.sh --host first.
set -e
cd "$(dirname "$0")/.."
O=app/build/pitch
mkdir -p "$O" "$O/pads"
H=app/build/host/choppah_host
"$H" tests/scenarios/pitch.txt "$O" > "$O/run.log" 2>&1 || { tail -80 "$O/run.log"; exit 1; }
"$H" tests/scenarios/pads.txt "$O/pads" > "$O/pads.log" 2>&1 || { tail -100 "$O/pads.log"; exit 1; }
[ -s "$O/pads/p_stretch.png" ] || { echo "pads: the Stretch effect-pad screenshot was not written"; tail -100 "$O/pads.log"; exit 1; }
echo "pitch: GLOBAL pitch controls and HALF SPEED HALF / DOUBLE / STRETCH pad scenarios passed"
