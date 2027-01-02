#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The manual's still screens (choppah.app/manual/): every page and part of the firmware, playing, as 240 x 240 PNGs, and
screens.json, what the screen reader says on each (its page, its four knobs and their values). The manual's build checks
its knob names against that file, so a renamed knob fails there and not in front of a reader.
    tools/manual_clips/screens.py OUT_DIR        (after ./build.sh --host)"""
import json
import os
import re
import subprocess
import sys
from pathlib import Path

from clip import BUILD, HOST, ROOT

PLAY = "tap PLAY\nwait 1500"
SETS = {}                                       # a boot each: [(name, what to do to get there)]
SETS["gen"] = (0, [("home-generator", PLAY + "\ntap HOME\nwait 300\ntap HOME\nwait 300\nturn K1 20 10")])
SETS["home"] = (0, [("home-perform", PLAY), ("home-split", "turn SELECT 1 10\nwait 200\nturn K1 1 10\nwait 1700"),
                    ("home-split-b", "turn SELECT 1 10"), ("home-split-bass", "turn SELECT 1 10\nturn K1 1 10"),
                    ("home-perform-split", "turn K1 -1 10\nturn SELECT -9 10\nwait 1500")])
SETS["key"] = (0, [("key-loop", PLAY + "\nkey w4 down\nwait 300\nturn K1 1 10"), ("key-slicefx", "tap FX\nturn K1 3 10\nturn K2 8 10")])
PADS = ["r8", "r16", "r32", "rev", "glt", "hlf", "stp", "gat", "rnd", "flt", "dub"]
L = []
for i, p in enumerate(PADS):
    L.append((f"pad-{p}", ("" if i else PLAY + "\n") + (f"key b{i - 1} up\nwait 500\n" if i else "") + f"key b{i} down\nwait 600"))
SETS["pads"] = (0, L)
SETS["pads2"] = (0, [("pad-glt-chromatic", PLAY + "\nkey b4 down\nwait 200\nturn K1 1 10\nwait 200\nkey w4 down"),
                     ("pad-hlf-double", "key w4 up\nkey b4 up\nwait 300\nkey b5 down\nturn K1 1 10\nwait 700"), ("pad-hlf-stretch", "turn K1 1 10\nwait 900"),
                     ("pad-hlf-s950", "turn K1 1 10\nwait 1400"),
                     ("pad-rnd-drift", "key b5 up\nwait 300\nkey b8 down\nturn K1 1 10\nwait 900"), ("pad-rnd-twist", "turn K1 1 10\nwait 900"),
                     ("pad-stp-scratch", "key b8 up\nkey b6 down\nturn K1 1 10\nkey b6 up\nwait 900\nkey b6 down\nwait 200\nturn ALGO 6 30")])
SETS["bass"] = (0, [("edit-engine", PLAY + "\ntap EDIT\nturn PRESET 2 10\nwait 1500\nkey w0 down\nwait 500\nkey w0 up\nkey w3 down\nturn SELECT -1 10"), ("edit-tone", "turn SELECT 1 10"),
                    ("edit-env", "turn SELECT 1 10"), ("edit-mod", "turn SELECT 1 10"), ("edit-mix", "turn SELECT 1 10")])
SETS["arp"] = (0, [("arp-main", PLAY + "\ntap ARP\nkey b0 down\nwait 400"), ("arp-more", "tap ARP"), ("arp-mod", "tap ARP\nturn K2 14 10")])
FX = ["filter", "crunch", "drive", "punch", "flanger", "ringmod", "tremolo", "reverb", "dub", "eq", None, "mbcomp", "clip", "bandgate", "shaper"]
PARTS = {"dub": ["preset", "core", "color", "motion", "utility"], "mbcomp": ["amount", "low", "mid", "high", "gain", "xover"]}
for i, f in enumerate(FX):
    if f:
        P = PARTS.get(f, ["main", "more", "mod"])
        SETS["fx-" + f] = (0, [(f"fx-{f}-{p}", "turn SELECT 1 10" if k else f"{PLAY}\ntap FX\nturn PRESET {i + 1} 10\nwait 900") for k, p in enumerate(P)])
THREE = "tap FX\nturn PRESET 3 10\nturn SELECT 3 10\nturn PRESET 1 10\nturn SELECT 3 10\nturn PRESET 8 10"     # DRIVE, FILTER, REVERB on bus A
SETS["fxbus"] = (0, [("fx-bus", PLAY + "\n" + THREE + "\nturn SELECT -6 10\nwait 500"), ("fx-sel", "press SEL\nwait 500")])
# a DUB on A whose echoes go to C, a FILTER there; the loops on B with a CRUNCH, half of them sent to C
WIRED = ("tap FX\nturn PRESET 9 10\npress SEL\nturn K2 2 60\nrelease SEL\ntap FX\nturn PRESET 2 10\ntap FX\nturn PRESET 1 10\n"
         "tap LFO\nwait 100\ntap LFO\nwait 200\nturn SELECT 1 10\nturn K2 1 60\nturn PRESET 3 60\nturn K3 25 10")
SETS["mixer"] = (1, [("lfo-levels", PLAY + "\ntap LFO"), ("lfo-route", WIRED), ("lfo-route-bus", "turn SELECT 5 10"), ("lfo-route-master", "turn SELECT 9 10\nturn SELECT -1 10"), ("lfo-groove", "turn SELECT 9 10")])
SETS["env"] = (0, [("env-tap", PLAY + "\ntap ENV\nwait 300\ntapkey w3\nwait 270\ntapkey w3\nwait 270\ntapkey w3")])
SETS["glo"] = (0, [("glo-midi", PLAY + "\ntap GLO\nturn K2 1 10"), ("glo-channel", "turn SELECT 1 10\nturn K2 2 10\nturn K3 3 10\nturn K4 1 10"), ("glo-channel-in", "press SEL\nwait 200\nturn K1 1 10\nwait 300"),
                   ("glo-in-note", "release SEL\nwait 200\nturn SELECT 1 10\nmidi USB 91 30 64\nmidi USB 81 30 00\nwait 1700"),
                   ("glo-in-knob", "midi USB B0 0E 20\nwait 100\nturn K1 8 10\nmidi USB B0 0E 30\nwait 1700"),
                   ("glo-pitch", "turn SELECT 1 10\ntap OCT+\ntap OCT+\ntap OCT+"), ("glo-voices", "turn SELECT 1 10"), ("glo-system", "turn SELECT 1 10")])
SETS["pack"] = (1, [("home-loop", PLAY + "\nturn SELECT 9 10\nturn K1 1 10\nwait 1500"), ("glo-pack", "tap GLO\ntap GLO\ntap GLO\ntap GLO"), ("glo-pack-themes", "turn SELECT 1 10"),
                    ("glo-pack-loops", "turn SELECT 3 10"), ("glo-pack-shots", "turn SELECT 2 10"), ("glo-pack-pads", "turn SELECT 4 10"), ("glo-pack-slices", "turn SELECT 11 10"),
                    ("arp-loop", "tap ARP\ntap b0\nwait 100\ntapkey b1\nwait 1700"), ("arp-loop-more", "tap ARP"), ("arp-shot", "tapkey b2\nwait 1100\ntapkey b2\nwait 1100\ntapkey b2"), ("arp-shot-more", "tap ARP\nwait 100\ntapkey b2")])
ROAD = "road_session\ntap SEQ\nwait 900"
SETS["seq"] = (0, [("seq-session", ROAD), ("seq-pattern", "tap SEQ"), ("seq-bar", "tap SEQ"), ("seq-event", "tap SEQ\nturn SELECT 1 10")])
SETS["seqrec"] = (0, [("seq-rec", "tap SEQ\nwait 100\npress REC\nwait 700\nrelease REC")])
SETS["seqroad"] = (0, [("seq-highway", ROAD + "\nturn ALGO -1 10\nwait 300\nturn SELECT 5 10\ntap PLAY\nwait 2600"), ("seq-choppers", "tap PLAY\nwait 300\nturn ALGO -1 10\nwait 1200")])


def main():
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else sys.exit(__doc__)
    out.mkdir(parents=True, exist_ok=True)
    subprocess.run([str(ROOT / "tools/manual_clips/demo_pack.sh")], check=True, stdout=subprocess.DEVNULL)
    said = {}
    for name, (pack, items) in SETS.items():
        s = "wait 2600\nlisten\nwait 300\n"
        for n, cmd in items:
            s += f"{cmd.replace('tap b', 'tapkey b')}\nwait 1300\nshot {n}.png\nsaid zzz\nwhere\nwait 300\nsaid zzz\n"
        p = BUILD / f"screens-{name}.txt"
        p.write_text(s)
        env = dict(os.environ, **({"FM1B_FLASH": str(BUILD / "pack.flash")} if pack else {}))
        r = subprocess.run([str(HOST), str(p), str(out)], capture_output=True, text=True, env=env, errors="replace")
        f = re.findall(r'not said "zzz" \(since the last check: (.*?)\)\n', r.stdout, re.S)
        if r.returncode < 0 or len(f) != 2 * len(items):
            sys.exit(f"{name}: rc {r.returncode}, {len(f)} of {2 * len(items)} answers\n" + r.stdout[-400:])
        for k, (n, _) in enumerate(items):
            t = [x.strip() for x in f[2 * k + 1].strip().splitlines() if ". " in x]
            said[n] = t[-1] if t else ""
    from PIL import Image
    for n in said:                              # (the simulator's PNGs are uncompressed)
        Image.open(out / f"{n}.png").convert("RGB").quantize(64, dither=Image.Dither.NONE).save(out / f"{n}.png", optimize=True)
    (out / "midi_out.txt").unlink(missing_ok=True)
    (out / "screens.json").write_text(json.dumps(said, indent=1) + "\n")
    print(f"screens: {len(said)} in {out}")


if __name__ == "__main__":
    main()
