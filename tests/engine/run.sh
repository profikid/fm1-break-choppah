#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# CHOPPAH's engine tests compile the exact SDK sources pinned by the FM-1 submodule.
#   tests/engine/run.sh [OUTDIR]     WAV renders go to OUTDIR (default build/engine)
set -e
cd "$(dirname "$0")/../.."
OUT="${1:-build/engine}"
SDK=app/sdk
INCLUDE="-I$SDK/include"
mkdir -p "$OUT"
CC="${CC:-cc}"
CFLAGS="-std=c99 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Wfloat-conversion -Wno-unused-parameter"
# Build the same portable implementation used by firmware; there is no device-local DSP fallback.
for f in brk brk_fx adpcm brk_math brk_split; do
    # shellcheck disable=SC2086
    "$CC" $CFLAGS $INCLUDE -c "$SDK/src/engine/$f.c" -o "$OUT/$f.o"
done
# The tests' synthesised breaks are test fixtures, not part of the firmware.
# shellcheck disable=SC2086
"$CC" $CFLAGS $INCLUDE -Itests/engine -c tests/engine/brk_synth.c -o "$OUT/brk_synth.o"
# shellcheck disable=SC2086
"$CC" -std=c99 -O2 -Wall -I"$SDK/include" -Itests/engine tests/engine/test_engine.c "$OUT"/brk.o "$OUT"/brk_fx.o \
    "$OUT"/brk_synth.o "$OUT"/adpcm.o "$OUT"/brk_math.o "$OUT"/brk_split.o -lm -o "$OUT/test_engine"
"$OUT/test_engine" "$OUT"
