#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Build and publish CHOPPAH's site: front page, web installer, browser emulator, manual, firmware download.
#   scripts/publish_site.sh VERSION DEST
#     VERSION  X.Y[.Z]: the release (identity FM-1_86XXYYZZ)
#     DEST     where the site goes: a local folder (/var/www/choppa) or user@host:/path (rsync over SSH)
# Needs scripts/bootstrap.sh done (fm1-base, JieLi toolchain, SDK files); Zig, for the emulator, is
# fetched here (fm1-base's pinned one). ./build.sh builds the breaks marked in breaks/breaks.txt into both.
set -e
cd "$(dirname "$0")/.."
VER="${1:?usage: scripts/publish_site.sh VERSION DEST}"
DEST="${2:?usage: scripts/publish_site.sh VERSION DEST}"
base/tools/setup_toolchain.sh --only zig
PY="${PYTHON:-python3}"

./build.sh --release "$VER"
./build.sh --web --release "$VER"
rm -rf build/site
"$PY" base/tools/make_site.py app "app/build/choppah-$VER.fwsc" "$VER" build/site
"$PY" tools/site_style.py build/site          # CHOPPAH's look, and the control map in the manual

case "$DEST" in
    *:*) rsync -az --delete build/site/ "$DEST/" ;;
    *)   mkdir -p "$DEST" && rsync -a --delete build/site/ "$DEST/" ;;
esac
echo "published CHOPPAH $VER to $DEST"
