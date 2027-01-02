#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# External MIDI clock: fitted USB timestamps, no-Start transport pickup and long-run tempo stability (midi.txt); the
# map, the channel, song position and START / CONTINUE against the clock's 16ths (midimap.txt); two CHOPPAHs (or a DAW)
# on one link, the clock and the transport passed on but never back where they came from, a clock learnt in half a beat
# (midi_link.txt); CLOCK IN x2 (clock_x2.txt);
# a clock stopped and started again, or on two links at once (midi_restart.txt); NOTES, CC and PC IN (midi_in.txt); FOLLOW X2 by CC 45 (x2_cc.txt);
# the bass on its own channel, CC 70..76, nothing left stuck (midi_bass.txt); MIDI learn, the wheels, a pattern's notes out (midi_map.txt); MIDI IN, its page, and TAKEOVER (midi_play.txt).
# Needs ./build.sh --host.
set -e
cd "$(dirname "$0")/.."
mkdir -p app/build/scenarios
for s in midi midi_restart midimap midi_link clock_x2 midi_in x2_cc midi_bass midi_map midi_play; do
    status=0
    app/build/host/choppah_host tests/scenarios/$s.txt app/build/scenarios > app/build/scenarios/midi_clock_$s.log 2>&1 || status=$?
    if [ "$status" -ne 0 ] || grep -Eq "EXPECTATIONS FAILED|^FAIL" app/build/scenarios/midi_clock_$s.log; then
        grep FAIL app/build/scenarios/midi_clock_$s.log
        echo "midi_clock: $s.txt failed"
        exit 1
    fi
done
echo "midi_clock: clock in/out, no-Start pickup, long-run tempo, stopped and started again, two links at once, BLE route, the map, song position, a link without loops, CLOCK IN x2, NOTES / CC / PC IN, CC 45, the bass's channel, CC 70-76, no stuck notes, MIDI learn, the wheels, SEQ OUT, MIDI IN, TAKEOVER"
