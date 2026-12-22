# SPDX-License-Identifier: MPL-2.0
"""One clip of the manual: the real firmware in the host simulator, played by a short script, with the FM-1's controls
drawn under its screen (what is held, turned and lit), as an animated GIF and a still. Needs ffmpeg, and
cairocffi, numpy, opencv-python and Pillow; Barlow Semi Condensed (base/assets/fonts) installed as a system font.

    c = Clip("home-key-loop", "A held key loops its slice", pre="tap PLAY\\nwait 800")
    c.say("HOLD WHITE KEY 5"); c.down("w4"); c.w(1200); c.say("TURN K1: LENGTH"); c.turn("K1", -2); c.up("w4")

Controls: buttons as printed (FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT- OCT+), w0..w15, b0..b10, and the
encoders SELECT ALGO PRESET K1..K4. Times are the FM-1's own milliseconds; a frame every FRAME ms."""
import os
import re
import subprocess
from pathlib import Path

import cairocffi as cairo
import cv2
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
HOST = ROOT / "app/build/host/choppah_host"
BUILD = ROOT / "app/build/manual_clips"
FRAME = 80                                      # ms (GIF delays are hundredths of a second: 8)
W, SCREEN, PANEL = 480, 480, 220
AMBER, HOT, INK = (1, .729, .255), (1, 1, 1), (0, 0, 0)
BODY, TRAY, FACE, LINE, TEXT, DIM = (.094,) * 3, (.055,) * 3, (.17, .17, .19), (.27, .27, .3), (.93,) * 3, (.58, .58, .61)
GREEN, GREEN_DIM = (.3, .85, .4), (.12, .3, .16)
ROWS = [["OCT-", "FX", "SEL", "ENV", "LFO", "EDIT", "GLO"], ["OCT+", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC"]]
ENCS = {"SELECT": (34, 118), "PRESET": (92, 118), "ALGO": (150, 118),
        "K1": (60, 58), "K2": (180, 58), "K3": (300, 58), "K4": (420, 58)}
ENC_NAME = {"PRESET": "PRESETS", "ALGO": "ALGORITHM"}
BLACK_AFTER = [0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14]


class Clip:
    def __init__(self, name, title, pre="", pack=False, boot=False):
        self.name, self.title, self.pre, self.pack, self.boot = name, title, pre, pack, boot
        self.t, self.ev, self.notes, self.still = 0, [], [], None

    def cmd(self, s, cost=0):
        self.ev.append((self.t, s, cost)); return self

    def w(self, ms):
        self.t += ms; return self

    def say(self, s):
        self.notes.append((self.t, s)); return self

    def down(self, *cs):
        for c in cs:
            self.cmd(f"key {c} down" if re.fullmatch(r"[wb]\d+", c) else f"press {c}", 2)
        return self

    def up(self, *cs):
        for c in cs:
            self.cmd(f"key {c} up" if re.fullmatch(r"[wb]\d+", c) else f"release {c}", 2)
        return self

    def tap(self, c, ms=130):
        return self.down(c).w(ms).up(c).w(50)

    def turn(self, enc, n, gap=90):
        for _ in range(abs(n)):
            self.cmd(f"spin {enc} {1 if n > 0 else -1}", 1).w(gap)
        return self

    def shot(self):                             # the still: this moment (else the middle of the clip)
        self.still = self.t; return self

    # ------------------------------------------------------------------------------------------------- the capture
    def capture(self):
        out = BUILD / "raw" / self.name
        out.mkdir(parents=True, exist_ok=True)
        for f in out.glob("*.png"):
            f.unlink()
        L = ["" if self.boot else "wait 2600", self.pre.strip()]
        ev, i, now, n = self.ev, 0, 0, (self.t + FRAME - 1) // FRAME
        for k in range(n):
            end = (k + 1) * FRAME
            while i < len(ev) and ev[i][0] < end:
                at = max(ev[i][0], now)
                if at > now:
                    L.append(f"wait {at - now}")
                L.append(ev[i][1]); now = at + ev[i][2]; i += 1
            if end > now:
                L.append(f"wait {end - now}"); now = end
            L += [f"shot {k:04d}.png", "leds"]
        s = out / "script.txt"
        s.write_text("\n".join(x for x in L if x) + "\n")
        env = dict(os.environ)
        if self.pack:
            env["FM1B_FLASH"] = str(BUILD / "pack.flash")
        r = subprocess.run([str(HOST), str(s), str(out)], capture_output=True, text=True, env=env, errors="replace")
        leds = [x for x in r.stdout.splitlines() if x.startswith("  leds:")]
        bad = [x for x in r.stdout.splitlines() if x.startswith("FAIL") or x.startswith("line ")]
        if r.returncode < 0 or len(leds) != n or bad:
            raise SystemExit(f"{self.name}: simulator rc {r.returncode}, {len(leds)}/{n} frames, {bad[:3]}")
        return out, n, leds

    # --------------------------------------------------------------------------------------------------- the panel
    def state(self, k):
        t0, t1, held, turned, angle = k * FRAME, (k + 1) * FRAME, set(), {}, {}
        for at, s, _ in self.ev:
            if at >= t1:
                break
            p = s.split()
            if p[0] == "press": held.add(p[1])
            elif p[0] == "release":
                held.discard(p[1])
            elif p[0] == "key": (held.add if p[2] == "down" else held.discard)(p[1])
            elif p[0] == "spin":
                angle[p[1]] = angle.get(p[1], 0) + int(p[2])
                if at >= t0 - 160:
                    turned[p[1]] = int(p[2])
        note = ""
        for at, s in self.notes:
            if at < t1:
                note = s
        return frozenset(held), tuple(sorted(turned.items())), tuple(sorted(angle.items())), note

    def panel(self, st, led):
        held, turned, angle, note = st
        turned, angle = dict(turned), dict(angle)
        m = re.match(r"  leds: buttons(.*) \| white (\S+) black (\S+)", led)
        lit, white, black = set(m[1].split()), m[2], m[3]
        sf = cairo.ImageSurface(cairo.FORMAT_RGB24, W, PANEL); c = cairo.Context(sf)
        c.set_source_rgb(*BODY); c.paint()

        def text(x, y, s, size, col, centre=True):
            c.select_font_face("Barlow Semi Condensed", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
            c.set_font_size(size); e = c.text_extents(s)
            c.move_to(x - (e[2] / 2 + e[0] if centre else 0), y); c.set_source_rgb(*col); c.show_text(s); c.new_path()

        def box(x, y, w, h, col, ring=False):
            c.rectangle(x, y, w, h); c.set_source_rgb(*col); c.fill()
            if ring:
                c.rectangle(x - 2, y - 2, w + 4, h + 4); c.set_source_rgb(*HOT); c.set_line_width(3); c.stroke()

        c.rectangle(0, 0, W, 28); c.set_source_rgb(*TRAY); c.fill()          # what to do, in words
        if note:
            text(W / 2, 20, note, 17, AMBER)
        for e, (x, y) in ENCS.items():
            r, on = (17 if e[0] == "K" else 15), e in turned
            c.new_path(); c.arc(x, y, r, 0, 6.2832); c.set_source_rgb(*(AMBER if on else FACE)); c.fill_preserve()
            c.set_source_rgb(*(HOT if on else LINE)); c.set_line_width(2); c.stroke()
            a = -1.571 + angle.get(e, 0) * .42
            c.move_to(x + (r - 10) * np.cos(a), y + (r - 10) * np.sin(a)); c.line_to(x + (r - 3) * np.cos(a), y + (r - 3) * np.sin(a))
            c.set_source_rgb(*(INK if on else TEXT)); c.set_line_width(3); c.stroke()
            if on:                                                            # which way
                d = turned[e]; ax = x + d * (r + 11)
                c.move_to(ax + d * 7, y); c.line_to(ax - d * 2, y - 7); c.line_to(ax - d * 2, y + 7); c.close_path()
                c.set_source_rgb(*AMBER); c.fill()
            if e[0] == "K":
                text(x - 38, y + 6, e, 15, AMBER if on else DIM)
            else:
                text(x, y + r + 13, ENC_NAME.get(e, e), 10.5, AMBER if on else DIM)
        for j, row in enumerate(ROWS):
            for i, b in enumerate(row):
                x, y, on, h = 182 + i * 42, 90 + j * 29, b in lit, b in held
                col = (GREEN if on else GREEN_DIM) if b == "PLAY" else AMBER if on else FACE
                if b == "REC" and on:
                    col = (1, .33, .25)
                box(x, y, 38, 24, col, h)
                text(x + 19, y + 16.5, b, 12.5, INK if on else TEXT)
        x0, pitch = 10, (W - 20) / 16
        for i, a in enumerate(BLACK_AFTER):
            on = black[i]
            box(x0 + (a + 1) * pitch - 11, 158, 22, 20, AMBER if on == "#" else (.5, .37, .14) if on == "+" else (.33, .33, .36), f"b{i}" in held)
        for i in range(16):
            on = white[i]
            box(x0 + i * pitch + 2, 184, pitch - 4, 28, AMBER if on == "#" else (.62, .55, .42) if on == "+" else (.82, .82, .84), f"w{i}" in held)
            text(x0 + (i + .5) * pitch, 202, str(i + 1), 11, INK if on != "." else (.4,) * 3)
        a = np.frombuffer(sf.get_data(), np.uint8).reshape(PANEL, sf.get_stride() // 4, 4)[:, :W, :3]
        return a.copy()

    # --------------------------------------------------------------------------------------------------- the files
    def render(self, dest):
        out, n, leds = self.capture()
        dest = Path(dest); dest.mkdir(parents=True, exist_ok=True)
        gif, cache = dest / f"{self.name}.gif", {}
        still = min(n - 1, (self.still if self.still is not None else self.t // 2) // FRAME)
        ff = subprocess.Popen(["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "bgr24", "-s", f"{W}x{SCREEN + PANEL}",
                               "-r", str(1000 / FRAME), "-i", "-", "-filter_complex",
                               "[0]split[a][b];[a]palettegen=max_colors=64:stats_mode=full[p];[b][p]paletteuse=dither=none:diff_mode=rectangle",
                               "-loop", "0", str(gif)], stdin=subprocess.PIPE)
        for k in range(n):
            s = cv2.imread(str(out / f"{k:04d}.png"))
            st = self.state(k), leds[k]
            if st not in cache:
                cache[st] = self.panel(*st)
            f = np.vstack([cv2.resize(s, (W, SCREEN), interpolation=cv2.INTER_NEAREST), cache[st]])
            if k == still:
                cv2.imwrite(str(dest / f"{self.name}.png"), f)
            ff.stdin.write(f.tobytes())
        ff.stdin.close()
        if ff.wait():
            raise SystemExit(f"{self.name}: ffmpeg")
        for f in out.glob("*.png"):
            f.unlink()
        return n, gif.stat().st_size
