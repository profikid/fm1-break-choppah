#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# USB audio capture source-path regression.
#
# The FM-1's USB Audio Class recording endpoint carries the app's stereo render.
# The host simulator has no USB controller/device stack, so this test records the
# exact render stream that feeds that endpoint and verifies real, stereo PCM.
# Descriptor enumeration, isochronous USB transfers and a physical host/DAW still
# require hardware acceptance; this test deliberately does not claim to emulate them.
#
# Needs ./build.sh --host first.
set -eu
cd "$(dirname "$0")/.."
O=app/build/usb-audio
H=app/build/host/choppah_host
mkdir -p "$O"
cat > "$O/capture.txt" <<'SCENARIO'
wait 2600
wav usb-capture.wav
tap PLAY
wait 3000
tap PLAY
wavstop
SCENARIO
"$H" "$O/capture.txt" "$O" > "$O/capture.log" 2>&1 || {
    cat "$O/capture.log"
    exit 1
}
"$H" tests/scenarios/usb_audio.txt "$O" > "$O/usb_audio.log" 2>&1 || {   # USB AUDIO: FOLLOW MASTER / FIXED
    tail -40 "$O/usb_audio.log"
    exit 1
}
python3 - "$O/usb-capture.wav" <<'PY'
import math
import struct
import sys
import wave

path = sys.argv[1]
with wave.open(path, "rb") as f:
    channels = f.getnchannels()
    width = f.getsampwidth()
    rate = f.getframerate()
    frames = f.getnframes()
    raw = f.readframes(frames)

assert channels == 2, f"expected stereo USB capture source, got {channels} channels"
assert width == 2, f"expected 16-bit PCM, got {width * 8}-bit"
assert rate == 44100, f"unexpected render rate: {rate}"
assert frames >= rate * 2, f"capture too short: {frames / rate:.2f}s"
samples = struct.unpack("<" + "h" * (len(raw) // 2), raw)
left, right = samples[0::2], samples[1::2]
rms = lambda xs: math.sqrt(sum(x * x for x in xs) / max(1, len(xs))) / 32768.0
peak = lambda xs: max((abs(x) for x in xs), default=0) / 32768.0
lr, rr = rms(left), rms(right)
lp, rp = peak(left), peak(right)
print(f"USB audio source: {frames / rate:.2f}s stereo PCM, L RMS {lr:.4f} peak {lp:.4f}, R RMS {rr:.4f} peak {rp:.4f}")
assert lr > 0.001 and rr > 0.001, "USB audio source is silent or missing one channel"
assert lp > 0.01 and rp > 0.01, "USB audio source peak too low"
print("USB audio source-path test passed (USB transport itself requires hardware)")
PY
