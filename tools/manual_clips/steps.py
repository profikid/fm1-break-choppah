#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""A still for every step of the manual (choppah.app/manual/, the hub's `manual_steps`): each procedure's own script is
played on the host simulator, and the screen is kept at the end of each step. The scripts are written beside the words, in
choppah-hub's docs/manuals/v3/*.md, and come here as its public/manual/steps/steps.json (npm run manual:steps there), the
same file the browser's play-along runs in the emulator: the text, the picture and the lesson can't drift apart.
    tools/manual_clips/steps.py ../choppah-hub/public/manual/steps [ID ...]      (after ./build.sh --host)
Writes ID-N.png (240 x 240), shots.json (what is lit and held, and what the screen reader says, at each picture) and the two
starting points the play-along loads: start-pack.bin and start-session.bin (gzip: see `start()`).

The script's words (one step's, parted by ";"):
    tap X · hold X MS · down X · up X · turn E N · wait MS · shot (the picture here, not at the end)
    SEL+X (a press with it held) · SEL+K2 N (a turn with it held) · OCT-&OCT+ (both at once)
X: a button as printed, w1..w16, b1..b11 or a pad's name (R8 .. DUB); E: SELECT ALGORITHM PRESETS K1..K4."""
import gzip
import json
import os
import re
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import cv2

from clip import BUILD, HOST, ROOT

PADS = ["R8", "R16", "R32", "REV", "GLT", "HLF", "STP", "GAT", "RND", "FLT", "DUB"]
ENC = {"SELECT": "SELECT", "ALGORITHM": "ALGO", "PRESETS": "PRESET", "K1": "K1", "K2": "K2", "K3": "K3", "K4": "K4"}
SETTLE = 450


def key(x):
    if x in PADS:
        return f"b{PADS.index(x)}"
    m = re.fullmatch(r"([wb])(\d+)", x)
    return f"{m[1]}{int(m[2]) - 1}" if m else None


def down(x):
    return f"key {key(x)} down" if key(x) else f"press {x}"


def up(x):
    return f"key {key(x)} up" if key(x) else f"release {x}"


def turn(e, n):
    gap = 60 if abs(n) <= 12 else 25
    return [c for _ in range(abs(n)) for c in (f"spin {ENC[e]} {1 if n > 0 else -1}", f"wait {gap}")]


def play(script, shot=None):
    """the script as the simulator's commands; with shot, the picture's commands put in where they belong"""
    out, done = [], shot is None
    parts = [p.split() for p in script.split(";") if p.strip()]
    last_hold = max((i for i, p in enumerate(parts) if p[0] == "hold"), default=-1)
    own = any(p[0] == "shot" for p in parts)
    while_held = all(p[0] == "wait" for p in parts[last_hold + 1:])        # (a hold is the last thing done: the picture is of it)
    for i, p in enumerate(parts):
        a = p[0]
        if a == "shot":
            if not done:
                out += shot; done = True
        elif a == "wait":
            out.append(f"wait {p[1]}")
        elif a == "midi":                       # what your gear sends
            out += [f"midi USB {p[1]} {p[2]} {p[3]}", "wait 120"]
        elif a == "tap":
            out += [down(p[1]), "wait 140", up(p[1]), "wait 120"]
        elif a == "hold":
            ms = int(p[2])
            out += [down(p[1]), f"wait {ms * 4 // 5}"]
            if not done and not own and i == last_hold and while_held:
                out += shot; done = True
            out += [f"wait {ms - ms * 4 // 5}", up(p[1]), "wait 120"]
        elif a == "down":
            out += [down(p[1]), "wait 120"]
        elif a == "up":
            out += [up(p[1]), "wait 120"]
        elif a == "turn":
            out += turn(p[1], int(p[2]))
        elif "+" in a and "&" not in a:
            m, x = a.split("+", 1)
            out += [down(m), "wait 300" if m == "ENV" else "wait 160"] + (turn(x, int(p[1])) if x in ENC else [down(x), "wait 120", up(x)]) + ["wait 120"]
            if m == "ENV" and not done and not own and all(q[0] == "wait" for q in parts[i + 1:]):   # (the tempo shows while it is held)
                out += ["wait 200"] + shot; done = True
            out += [up(m), "wait 80"]
        elif "&" in a:
            x, y = a.split("&")
            out += [down(x), down(y), "wait 160", up(x), up(y), "wait 120"]
        else:
            raise SystemExit(f"steps: {' '.join(p)}?")
    if not done:
        out += [f"wait {SETTLE}"] + shot
    return out


def run(script, name, flash=None, out=None):
    p = BUILD / f"steps-{name}.txt"
    p.write_text("\n".join(script) + "\n")
    env = dict(os.environ, **({"FM1B_FLASH": str(flash)} if flash else {}))
    r = subprocess.run([str(HOST), str(p), str(out or BUILD)], capture_output=True, text=True, env=env, errors="replace")
    if r.returncode < 0 or re.search(r"^(line \d+|FAIL .*unknown)", r.stdout, re.M):
        raise SystemExit(f"{name}: simulator rc {r.returncode}\n{r.stdout[-600:]}{r.stderr[-300:]}")
    return r.stdout


AREA = 0x93000, 0xFC000                         # the emulator's data area (web_data_base, web_data_len)
FLASH = {"pack": BUILD / "pack.flash", "session": BUILD / "session.flash"}


def start(out):
    """the FM-1 as a lesson finds it: with the clips' demo pack, or with a full session. For the browser: the emulator's store
    objects and its data area out of the flash image (a u32 count, then per object u32 number, u32 length, bytes; then the data)"""
    subprocess.run([str(ROOT / "tools/manual_clips/demo_pack.sh")], check=True, stdout=subprocess.DEVNULL)
    run(["wait 2600", "road_session", "wait 300", "tap SAVE", "wait 900", f"flash_dump {FLASH['session']}"], "session")
    for name, path in FLASH.items():
        img, objs = path.read_bytes(), {}
        for at in range(0, len(img), 0x1000):
            if img[at:at + 4] == b"X0X0" and struct.unpack_from("<I", img, at + 28)[0] != 0xFFFFFFFF:
                n = struct.unpack_from("<H", img, at + 4)[0]
                objs.setdefault(n, img[at + 256:at + 256 + struct.unpack_from("<I", img, at + 12)[0]])
        blob = struct.pack("<I", len(objs)) + b"".join(struct.pack("<II", n, len(b)) + b for n, b in sorted(objs.items())) + img[AREA[0]:AREA[1]]
        (out / f"start-{name}.bin").write_bytes(gzip.compress(blob, 9, mtime=0))
        print(f"start-{name}: {len(objs)} objects, {(out / f'start-{name}.bin').stat().st_size // 1024} KB")


def one(item):
    id, p, out = item
    raw = BUILD / "raw-steps"; raw.mkdir(parents=True, exist_ok=True)
    s = ["wait 2600", "listen", "wait 300"] + play(p.get("pre", ""))
    for i, st in enumerate(p["steps"], 1):
        s += play(st["do"], [f"shot {id}-{i}.png", "leds", "said zzz", "where", "wait 60", "said zzz"])
    txt = run(s, id, FLASH.get(p.get("from")), raw)
    leds = re.findall(r"  leds: buttons(.*) \| white (\S+) black (\S+)", txt)
    said = re.findall(r'not said "zzz" \(since the last check: (.*?)\)\n', txt, re.S)
    said = [f"{a} | {b}" for a, b in zip(said[0::2], said[1::2])]      # (what was said on the way, and the screen at the picture)
    n = len(p["steps"])
    if len(leds) != n or len(said) != n:
        raise SystemExit(f"{id}: {len(leds)} lights, {len(said)} texts for {n} steps\n{txt[-500:]}")
    got = []
    for i in range(n):
        im = cv2.imread(str(raw / f"{id}-{i + 1}.png"))
        cv2.imwrite(str(out / f"{id}-{i + 1}.png"), im, [cv2.IMWRITE_PNG_COMPRESSION, 9])
        got.append({"lit": leds[i][0].split(), "white": leds[i][1], "black": leds[i][2], "said": " ".join(said[i].split())})
    return id, got


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    out, want = Path(sys.argv[1]), sys.argv[2:]
    P = json.loads((out / "steps.json").read_text())
    BUILD.mkdir(parents=True, exist_ok=True)
    if not want or not all(f.exists() for f in FLASH.values()):
        start(out)
    old = json.loads((out / "shots.json").read_text()) if (out / "shots.json").exists() else {}
    todo = [(k, v, out) for k, v in P.items() if not want or k in want]
    with ThreadPoolExecutor(2) as ex:
        old.update(dict(ex.map(one, todo)))
    shots = {k: old[k] for k in P if k in old}
    keep = {f"{k}-{i + 1}.png" for k, v in P.items() for i in range(len(v["steps"]))}
    for f in out.glob("*.png"):
        if f.name not in keep:
            f.unlink()
    (out / "shots.json").write_text(json.dumps(shots, indent=0) + "\n")
    print(f"{len(todo)} procedures, {sum(len(v['steps']) for _, v, _ in todo)} steps")


if __name__ == "__main__":
    main()
