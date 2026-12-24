#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# SEQ, the session editor (docs/PRD_TAKE_EDITOR.md) in the host simulator: tests/scenarios/edit.txt records a take and
# walks it level by level (SESSION, PATTERN, BAR, EVENT), edits a hit, adds one, copies a bar, doubles the pattern and
# copies it into the next empty one; recording on SEQ (record.txt: the REC item, a count-in, MIDI at its velocity,
# MERGE, REPLACE, a punch); the pages that open SEQ (pages.txt, controls.txt, seq.txt) with it;
# the white keys at every zoom (edit_keys.txt), held: the nudge (edit_loop.txt); every hit where it is put
# (edit_timing.txt); the routes, the walk, PLAY from a bar, the break on each pattern's bar 1 (seq_routes.txt); ORDER
# through every bar (edit_order.txt); HIGHWAY, left of SESSION (edit_highway.txt); CHOPPERS, the game left of that
# (chopper.txt); the clears and their undo (edit_clear.txt, edit_clear_tools.txt); SEL + PLAY, SONG or PLAY mode
# (play_mode.txt); the map over the open track, every slice with its role (seq_map.txt); SESSION's piano rolls
# (seq_rolls.txt).
# Needs ./build.sh --host first.
#   tests/edit.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/edit
H=app/build/host/choppah_host
mkdir -p "$O"
fail=0
for s in edit record record_focus_automation pages controls seq edit_128 edit_keys edit_loop edit_timing seq_routes edit_order edit_highway chopper edit_clear edit_clear_tools play_mode seq_map seq_rolls; do
    D="$O/$s"
    mkdir -p "$D"
    if ! "$H" "tests/scenarios/$s.txt" "$D" > "$D/$s.log" 2>&1 || grep -q "^FAIL" "$D/$s.log"; then
        grep "^FAIL" "$D/$s.log" || tail -3 "$D/$s.log"
        echo "edit: $s.txt failed"
        fail=1
    fi
done
[ "$fail" = 0 ] && echo "edit: the session editor, every level, held"
exit "$fail"
