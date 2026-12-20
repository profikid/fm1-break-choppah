#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Exercise the same glyphs in trimmed, packed and cached packed fonts.
set -eu
cd "$(dirname "$0")/.."
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
py="${PYTHON:-python3}"
cc="${CC:-cc}"
for repertoire in standard full; do
    full=
    [ "$repertoire" != full ] || full="T XS S B M L"
    for format in trim pack cache; do
        mkdir -p "$out/$repertoire/$format"
        pack=
        cache=
        [ "$format" = trim ] || pack=1
        [ "$format" != cache ] || cache="-DAPP_FONT_CACHE=4096u"
        FM1_FONT_FULL="$full" FM1_FONT_TRIM=1 FM1_FONT_PACK="$pack" \
            "$py" base/tools/gen_font.py "$out/$repertoire/$format/felucca_font.h" >/dev/null
        # cache contains only compiler options set above.
        # shellcheck disable=SC2086
        "$cc" -std=c99 -O2 -Wall -Wextra -Werror -Wno-unused-function $cache \
            -Ibase/include -I"$out/$repertoire/$format" tests/scaled_text_test.c -o "$out/$repertoire/$format/test"
        echo "scaled text: $repertoire $format"
        "$out/$repertoire/$format/test"
    done
done
