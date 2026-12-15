#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# CHOPPAH's engine tests compile the exact SDK sources pinned by the FM-1 submodule.
#   tests/engine/run.sh [OUTDIR]     WAV renders go to OUTDIR (default build/engine)
set -e
cd "$(dirname "$0")/../.."
OUT="${1:-build/engine}"
SDK=app/sdk
mkdir -p "$OUT"
CC="${CC:-cc}"
CFLAGS="-std=c99 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Wfloat-conversion -Wno-unused-parameter"
SOURCES="
brk
brk_context
brk_defaults
brk_fx
brk_fx_chain
brk_fx_context
brk_fx_defaults
brk_fx_delay
brk_fx_filter
brk_fx_modulation
brk_fx_presets
brk_fx_render
brk_fx_reverb
brk_fx_slot_config
brk_generator
brk_handoff
brk_layer_api
brk_layer_render
brk_scheduler
brk_scratch
brk_voice
brk_voice_render
brk_modifier
brk_pad
brk_render
brk_math
adpcm
brk_split
"
for f in $SOURCES; do
    # shellcheck disable=SC2086
    "$CC" $CFLAGS -I"$SDK/include" -c "$SDK/src/engine/$f.c" -o "$OUT/$f.o"
done
# Run the SDK's canonical context-API regression suite. The old firmware-local copy used
# removed singleton wrappers; keeping one test source avoids testing a legacy API surface.
TESTS="$SDK/tests/engine"
# shellcheck disable=SC2086
"$CC" $CFLAGS -I"$SDK/include" -I"$TESTS" -c "$TESTS/brk_synth.c" -o "$OUT/brk_synth.o"
# shellcheck disable=SC2086
"$CC" -std=c99 -O2 -Wall -I"$SDK/include" -I"$TESTS" "$TESTS/test_engine.c" "$OUT"/*.o -lm -o "$OUT/test_engine"
"$OUT/test_engine" "$OUT"
