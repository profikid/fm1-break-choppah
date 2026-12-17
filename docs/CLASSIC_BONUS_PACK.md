# Classic Breaks factory and bonus pack

CHOPPAH keeps four classic breaks embedded in the firmware factory bank:

- Amen
- Drummer
- Think
- Apache

The separate **Classic Breaks** pack contains the six other classic breaks:

- The Worm
- Cold Sweat
- Hot Pants
- Sport
- Life Could
- New Day (one bar; the FM-1's per-break sample buffer cannot hold two bars at its original tempo)

The site release build generates the CHB1 bank from `breaks/classic_bonus.txt`, wraps it as a named `.chpk` with `tools/build_classic_bonus.mjs`, and publishes both the bank used by the updater and the importable pack at `/firmware/classic-breaks.chpk`.

After a firmware update, the installer queries the FM-1's user-pack storage. It installs Classic Breaks only when both user-pack banks are empty and the device is stopped. If either bank contains breaks, the updater leaves it untouched and tells the user where to get the importable pack. The embedded factory bank is independent and is not rewritten by this pack-install step.

The PR CI check asserts the factory/bonus manifest counts and builds and verifies the bonus bank and distributable pack.
