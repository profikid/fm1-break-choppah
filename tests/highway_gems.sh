#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# HIGHWAY's one-shots (docs/PRD_TAKE_EDITOR.md TE-26, CH_HW_GEMS, app/ui/highway.c hw_gem) in the host simulator, on
# seq_layer.sh's pack (S1 0.5 s, S2 and S3 1.9 s): a stone over the middle of the road for each, in the view for as long as
# it sounds, burst when it is over; none of it without one-shots. Run tests/seq_layer.sh first (it makes the pack).
# Needs ./build.sh --host first.
#   tests/highway_gems.sh
set -e
cd "$(dirname "$0")/.."
B=app/build/seq_layer
O=app/build/highway_gems
mkdir -p "$O"
[ -f "$B/a1.bin" ] || tests/seq_layer.sh
up() {  # a bank image -> its upload frames
python3 - "$1" "$2" <<'P'
import sys; sys.path.insert(0, 'tools'); import cu_frames as c
img = open(sys.argv[1], "rb").read()
for kind, f in c.frames(img, int(sys.argv[2])):
    print("sysex " + c.hexs(f)); print("wait 20" if kind == "data" else "wait 200")
P
}
{
printf 'wait 2600\ntap HOME\nwait 300\n'
up "$B/a1.bin" 1; [ -f "$B/a2.bin" ] && up "$B/a2.bin" 2
cat <<S
wait 2700
# no one-shots: none on the road
road_session
tap SEQ
wait 200
turn ALGO -1 10
wait 100
turn SELECT 1 10
wait 1500
expect ed_road 1
expect hw_gems 0
# one every bar in every other pattern: P1's first on beat 2, two bars seen
roll_session
wait 300
expect hw_gems >1
shot hg_ahead.png
tap PLAY
wait 420
shot hg_near.png
wait 140
# S1 sounding, at the playhead
expect hw_bursts 0
shot hg_on.png
wait 360
# over: burst
expect hw_bursts 1
shot hg_burst.png
wait 3300
shot hg_later.png
expect hw_bursts >1
tap PLAY
wait 100
# from above, small ones
turn SELECT -4 10
wait 1500
expect hw_gems >3
shot hg_32.png
turn SELECT -5 10
wait 1500
shot hg_128.png
turn SELECT 12 10
wait 1500
shot hg_quarter.png
# CHOPPERS has none
turn ALGO -1 10
wait 1500
expect ed_road 2
expect hw_gems 0
S
} > "$O/gems.txt"
app/build/host/choppah_host "$O/gems.txt" "$O" > "$O/gems.log" 2>&1 || true
if grep "^FAIL" "$O/gems.log" || ! grep -q "ok hw_gems" "$O/gems.log"; then
    tail -3 "$O/gems.log"
    exit 1
fi
echo "highway_gems: the one-shots over the middle of the road, at the playhead while they sound, burst when over"
