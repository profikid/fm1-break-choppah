#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The manual's animated clips (choppah.app/manual/): each a short performance on the real firmware in the host
simulator. Needs ./build.sh --host; tools/manual_clips/demo_pack.sh is run for the ones with a pack.
    tools/manual_clips/clips.py OUT_DIR [NAME ...]        all of them, or the ones named (a prefix is enough)
    tools/manual_clips/clips.py --sheet OUT_DIR NAME ...  and a contact sheet of six moments each (OUT_DIR/sheet.png)
A clip that no longer runs (a renamed control, a crash) stops the script: re-shoot them after a change to the UI."""
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

from clip import BUILD, Clip, ROOT

ALL = []
PLAYING = "tap PLAY\nwait 900"


def clip(name, title, pre="", **k):
    c = Clip(name, title, pre, **k); ALL.append(c); return c


# ------------------------------------------------------------------------------------------------ finding your way
c = clip("start-boot", "Power on, then PLAY", boot=True)
c.say("POWER ON").w(2700).say("PRESS PLAY").shot().tap("PLAY").w(2300)

c = clip("start-first-groove", "Slices, a roll and another break, over a running loop")
c.say("PRESS PLAY").tap("PLAY").w(1000).say("TAP WHITE KEYS: SLICES").tap("w2", 180).w(200).tap("w6", 180).w(200).tap("w10", 180).w(250)
c.say("HOLD ONE: IT LOOPS").down("w4").w(1200).up("w4").w(300).say("HOLD R16: A ROLL").down("b1").w(800).up("b1").w(300)
c.say("TURN ALGORITHM: ANOTHER BREAK").turn("ALGO", 1).w(2300)

c = clip("start-sel-help", "Hold SEL and the screen lists the page's combinations", PLAYING)
c.say("HOLD SEL ON HOME").down("SEL").w(1500).up("SEL").w(500).say("OPEN FX, HOLD SEL AGAIN").tap("FX").w(500).down("SEL").w(1500).shot().w(300).up("SEL").w(500)
c.say("SEQ: DIFFERENT AGAIN").tap("SEQ").w(500).down("SEL").w(1500).up("SEL").w(400)

c = clip("start-guide", "SEL + ENV: a guide that follows you", PLAYING)
c.say("SEL + ENV: THE PAGE GUIDE").down("SEL").w(120).tap("ENV", 100).up("SEL").w(1500).say("IT STAYS WHILE YOU MOVE").tap("LFO").w(1300).shot().tap("ARP").w(1300)
c.say("SEL + ENV: CLOSE IT").down("SEL").w(120).tap("ENV", 100).up("SEL").w(900)

c = clip("start-play-mode", "SEL + PLAY: SONG or PLAY mode", PLAYING)
c.say("SONG MODE: PATTERNS PLAY").w(900).say("SEL + PLAY: PLAY MODE").down("SEL").w(150).tap("PLAY").up("SEL").w(2600).shot().w(400)
c.say("SEL + PLAY: BACK TO SONG").down("SEL").w(150).tap("PLAY").up("SEL").w(1900)

# ------------------------------------------------------------------------------------------------------------- HOME
c = clip("home-perform", "PERFORM: the four knobs you ride", PLAYING)
c.say("K1: GATE").turn("K1", -8, 70).w(700).turn("K1", 8, 40).say("K2: DJ FILTER, LEFT = LOW-PASS").turn("K2", -28, 45).w(500).say("RIGHT = HIGH-PASS").turn("K2", 56, 35).w(400).turn("K2", -28, 25)
c.say("K4: COMPLEXITY, THE GENERATOR").turn("K4", 18, 60).w(1500)

c = clip("home-key-loop", "A held key loops its slice; K1 to K4 shape that loop", PLAYING)
c.say("HOLD WHITE KEY 5").down("w4").w(1000).say("K1: LENGTH, SHORTER").turn("K1", -1, 500).turn("K1", -1, 700).say("K2: PITCH UP").turn("K2", 5, 130).w(500)
c.say("K3: START").turn("K3", 6, 90).w(400).say("K4: PING-PONG").turn("K4", 1).shot().w(1000).say("LET GO: BACK IN TIME").up("w4").w(1100)

c = clip("home-slice-fx", "Key held + FX: an effect on that one slice", PLAYING)
c.say("HOLD KEY 3, PRESS FX").down("w2").w(500).tap("FX").w(500).say("K1: PICK THE EFFECT").turn("K1", 1, 500).turn("K1", 1, 500).turn("K1", 1, 500).say("K2: AMOUNT").turn("K2", 12, 60).shot().w(700)
c.say("LET GO: THE SLICE KEEPS IT").up("w2").w(1900)

c = clip("home-generator", "GENERATOR: the loop rewrites itself", PLAYING + "\ntap HOME\nwait 200\ntap HOME\nwait 500")
c.say("K1: COMPLEXITY").turn("K1", 20, 60).w(1500).say("K2: ANCHOR LOWER = WILDER").turn("K2", -14, 60).w(1300).say("K3: ROLL").turn("K3", 14, 50).shot().w(1200).say("K4: FILL").turn("K4", 12, 50).w(1200)

c = clip("home-split", "SPLIT: bar 1 from one break, bar 2 from another", PLAYING)
c.say("HOME AGAIN: SPLIT").tap("HOME").w(600).say("K1: MODE BAR").turn("K1", 1).w(1700).say("K2: BREAK B").turn("K2", 1).w(1700).say("BACK TO PERFORM: A ON TOP, B BELOW").turn("SELECT", -1).w(1000)
c.say("KEY 11: B'S BAR ROUND AND ROUND").tap("w10", 200).w(2600).shot().w(300).say("KEY 3: A'S BAR").tap("w2", 200).w(2200).say("SEL + KEY: BOTH AGAIN").down("SEL").w(100).tap("w0").up("SEL").w(900)

c = clip("home-split-modes", "The split's modes", PLAYING + "\ntap HOME\nwait 200\nturn K1 1 10\nwait 1800")
c.say("BAR: A, THEN B").w(1500).say("BEAT: THEY TAKE TURNS").turn("K1", 1).w(2600).say("ROLES: SNARES SWAPPED").turn("K1", 1).shot().w(2600).say("PHRASE: A A A B").turn("K1", 1).w(3000).say("ROULETTE: A NEW B EVERY 8 BARS").turn("K1", 1).w(1700)

c = clip("home-split-layer", "One key from each half: both loops, torn together", PLAYING + "\ntap HOME\nwait 200\nturn K1 1 10\nwait 300\nturn SELECT -1\nwait 1800")
c.say("HOLD A KEY OF A").down("w2").w(1100).say("ADD A KEY OF B").down("w12").w(1200).shot().w(1300).up("w12").w(500).down("w10").w(1400).up("w10").say("LET GO").w(300).up("w2").w(700)

c = clip("home-split-bass", "The bass under one of the two breaks", PLAYING + "\ntap HOME\nwait 200\nturn K1 1 10\nwait 300\nturn SELECT 2\nwait 1800")
c.say("K1: FOLLOW BREAK B").turn("K1", 1).w(3200).say("K2: PLAYS EVERY HIT").turn("K2", 1).w(2400).say("K4: UNDER OUT, THE BASS TAKES OVER").turn("K4", 1).w(1500).shot().w(1600)

c = clip("home-loop", "LOOP: a pack break's own window", "tap PLAY\nwait 900\nturn SELECT 9 10\nwait 700", pack=True)
c.say("K1: LENGTH, HALF A BAR").turn("K1", 1, 1300).turn("K1", 1, 1300).say("K2: FROM").turn("K2", 8, 90).shot().w(1700).say("SEL + K1: THE PACK'S OWN BACK").down("SEL").w(150).turn("K1", 1).up("SEL").w(1500)

# ------------------------------------------------------------------------------------------------------------- pads
c = clip("pads-roll", "The rolls, with decay and pitch", PLAYING)
c.say("HOLD R8").down("b0").w(900).up("b0").w(150).say("R16").down("b1").w(700).say("K2: DECAY").turn("K2", -8, 70).w(400).say("K3: PITCH RISES").turn("K3", 10, 60).shot().w(800).up("b1").w(200).say("R32").down("b2").w(700).up("b2").w(500)

c = clip("pads-rev-gate", "REVERSE and GATE", PLAYING)
c.say("HOLD REV").down("b3").w(1700).up("b3").w(300).say("HOLD GAT").down("b7").w(800).say("K1: RATE").turn("K1", 1).w(700).say("K2: LENGTH").turn("K2", -8, 60).shot().w(700).up("b7").w(400)

c = clip("pads-glitch", "GLITCH: the bar in parts, each its own treatment", PLAYING)
c.say("HOLD GLT").down("b4").w(2300).say("K2: FINER GRID").turn("K2", -1).w(1500).shot().say("K3: MORE PARTS").turn("K3", 8, 60).w(1200).say("K4: ANOTHER PATTERN").turn("K4", 2, 400).w(1200).up("b4").w(400)

c = clip("pads-chromatic", "CHROMATIC: a slice on 26 keys", PLAYING)
c.tap("w2", 200).w(200).say("HOLD GLT, K1: CHROMATIC").down("b4").w(400).turn("K1", 1).w(700).say("KEEP GLT, PLAY THE REST")
for k in ("w0", "w2", "w4", "w7", "w9", "w7", "w4", "w2"):
    c.down(k).w(230).up(k).w(40)
c.shot().say("K3: SCALE").turn("K3", 2, 350).w(500)
for k in ("w0", "w3", "w5", "w8"):
    c.down(k).w(230).up(k).w(40)
c.up("b4").w(500)

c = clip("pads-half-double-stretch", "HLF: three pads in one", PLAYING)
c.say("HOLD HLF: HALF SPEED").down("b5").w(1700).say("K1: DOUBLE").turn("K1", 1).w(1900).say("K1: STRETCH, SAME PITCH").turn("K1", 1).w(2300).shot().say("K2: RATE, UP TO X32").turn("K2", 60, 20).w(2000).say("LET GO: ON THE BEAT").up("b5").w(900)

c = clip("pads-tape-scratch", "TAPE STOP, and the record under your hand", PLAYING)
c.say("HOLD STP: TAPE STOP").down("b6").w(1700).say("LET GO: IT SPINS UP").up("b6").w(1100).say("HOLD STP, K1: SCRATCH").down("b6").w(250).turn("K1", 1).w(250).up("b6").w(500).down("b6").w(500).say("KEEP IT: ALGORITHM MOVES THE RECORD")
for d in (5, -5, 7, -7, 4, -4):
    c.turn("ALGO", d, 32).w(60)
c.shot().say("ANOTHER BLACK KEY: THE CROSSFADER")
for _ in range(3):
    c.down("b9").turn("ALGO", 2, 40).up("b9").turn("ALGO", 3, 40)
c.w(300).say("LET GO").up("b6").w(1200)

c = clip("pads-random", "RANDOM: three ways to roll the dice", PLAYING)
c.say("HOLD RND: SHUFFLE").down("b8").w(2300).say("K1: DRIFT, CLOSE TO THE GROOVE").turn("K1", 1).w(2400).say("K1: TWIST, REELS").turn("K1", 1).w(1500).shot().w(1200).up("b8").w(400)

c = clip("pads-filter-dub", "FILTER throw and DUB throw", PLAYING)
c.say("HOLD FLT").down("b9").w(1200).say("LET GO: IT SWEEPS BACK").up("b9").w(800).say("HOLD DUB ON A SNARE").down("b10").w(900).shot().up("b10").say("THE ECHOES RING ON").w(1300).say("HOLD DUB, K1: ANOTHER PRESET").down("b10").w(200).turn("K1", 2, 400).w(900).up("b10").w(900)

# -------------------------------------------------------------------------------------------------------------- ENV
c = clip("env-tap", "Tap the tempo", PLAYING)
c.say("ENV: TAP TEMPO").tap("ENV").w(700).say("TAP ANY WHITE KEY, IN TIME")
for _ in range(7):
    c.down("w7").w(90).up("w7").w(262)
c.shot().w(500).say("K1: FINE-TUNE, ONE BPM A CLICK").turn("K1", 4, 120).w(400).say("K4: METRONOME CLICK").turn("K4", 6, 70).w(1000)

c = clip("env-hold", "Hold ENV anywhere: the tempo, for as long as you hold", PLAYING)
c.say("ON HOME, HOLD ENV").down("ENV").w(1000).say("SELECT: WHOLE BPM").turn("SELECT", 8, 90).w(400).shot().say("ALGORITHM: TENTHS").turn("ALGO", 5, 90).w(500).say("LET GO: BACK WHERE YOU WERE").up("ENV").w(1200)

# ------------------------------------------------------------------------------------------------------------- EDIT
c = clip("edit-bass", "SUBWAY: play the bass from the white keys", PLAYING + "\ntap EDIT\nwait 300\nturn PRESET 2 10\nwait 900")
c.say("WHITE KEYS: THE SCALE")
for k, d in (("w0", 500), ("w0", 200), ("w3", 350), ("w2", 350), ("w4", 700)):
    c.down(k).w(d).up(k).w(110)
c.say("OCT+: UP AN OCTAVE").tap("OCT+").down("w0").w(700).shot().up("w0").w(150).tap("OCT-").say("K1: CUTOFF").down("w0").w(300).turn("K1", 24, 40).w(400).up("w0").w(500)

c = clip("edit-engines", "PRESETS: six engines", PLAYING + "\ntap EDIT\nwait 700")
for n in ("808", "REESE", "ACID", "FM", "FOLD"):
    c.say("PRESETS: " + n).turn("PRESET", 1).w(500).down("w0").w(480).up("w0").w(60).down("w2").w(330).up("w2").w(120)
c.still = 2600

c = clip("edit-duck", "MIX: the kick pushes the bass down", PLAYING + "\ntap EDIT\nwait 300\nturn PRESET 2 10\nturn SELECT 4 10\nwait 700")
c.say("HOLD A NOTE").down("w0").w(1000).say("K4: DUCK").turn("K4", 16, 70).w(2600).shot().w(400).up("w0").w(500)

# -------------------------------------------------------------------------------------------------------------- ARP
c = clip("arp-pads", "ARP: eleven effects under one hand", PLAYING + "\ntap ARP\nwait 600")
c.say("HOLD A BLACK KEY: LOW-PASS").down("b0").w(900).say("K1: ITS CUTOFF").turn("K1", 14, 60).w(300).say("STACK MORE").down("b4").w(700).down("b7").w(1000).shot().up("b7").w(100).up("b4").w(200).up("b0").w(300)
c.say("SEL + BLACK KEY: LATCHED").down("SEL").w(120).tap("b6").up("SEL").w(1200).say("CHOP WITH THE OTHER HAND").tap("w4", 250).w(100).tap("w10", 250).w(100).tap("w6", 250).w(400)

c = clip("arp-pack", "A pack's loops and shots on the black keys", "tap GLO\nwait 100\ntap GLO\nwait 100\nturn SELECT 1\nturn K1 1\ntap GLO\nwait 100\ntap GLO\nwait 100\nturn K3 -1\ntap ARP\nwait 100\ntap PLAY\nwait 700", pack=True)
c.say("TAP L1: IT WAITS FOR THE BAR").tap("b0").w(2700).say("IT RUNS UNDER THE KEYS").w(900).say("TAP L2: STABS ON TOP").tap("b1").w(2400).say("S1: A HORN, MARKED ON THE LANE").tap("b2", 200).w(1100)
c.say("HOLD AN EFFECT OVER IT ALL").down("b7").w(700).tap("b2", 150).w(150).shot().w(700).up("b7").w(300).say("S4: SUB DROP, CUTS THE BREAK").tap("b5", 200).w(1200).say("TAP L1 AGAIN: OUT").tap("b0").w(1700)

# --------------------------------------------------------------------------------------------------------------- FX
c = clip("fx-build", "Build a bus", PLAYING + "\ntap FX\nwait 700")
c.say("PRESETS: AN EFFECT IN THE SLOT").turn("PRESET", 1, 500).turn("PRESET", 1, 500).turn("PRESET", 1, 700).say("K1: DRIVE IT").turn("K1", 10, 70).w(500).say("SELECT: ON TO THE EMPTY SLOT").turn("SELECT", 3, 350).w(500).say("PRESETS: FILTER").turn("PRESET", 1).w(500)
c.say("K1: CUTOFF").turn("K1", -22, 50).shot().w(900).say("FX AGAIN: BUS B").tap("FX").w(1300)

c = clip("fx-echoes", "Only the echoes go through the filter", PLAYING + "\ntap FX\nwait 200\nturn PRESET 9 10\nwait 900")
c.say("A DUB ON BUS A").w(900).say("SEL + K2: ITS ECHOES TO BUS C").down("SEL").w(350).turn("K2", 2, 420).w(600).up("SEL").w(700).say("FX, FX: BUS C").tap("FX").w(500).tap("FX").w(600).say("PRESETS: A FILTER THERE").turn("PRESET", 1).w(500)
c.say("K1: ONLY THE ECHOES CHANGE").turn("K1", -24, 60).shot().w(500).turn("K1", 20, 60).w(900)

FILT = PLAYING + "\ntap FX\nwait 200\nturn PRESET 1 10\nwait 300\nturn K1 -14 10\nturn K2 10 10\nwait 300\n"
c = clip("fx-mod", "MOD: make a knob move on the tempo", FILT)
c.say("SELECT: MORE, THEN MOD").turn("SELECT", 1, 600).turn("SELECT", 1, 600).say("K2: DEPTH").turn("K2", 26, 50).w(1700).say("K1: RATE").turn("K1", 2, 300).w(1500).shot().say("PRESETS: SHAPE").turn("PRESET", 1, 700).turn("PRESET", 1, 700).turn("PRESET", 1, 700).w(700)

c = clip("fx-order", "Bypass, compare, move", FILT + "turn SELECT 3 60\nwait 200\nturn PRESET 3 10\nwait 300\n")
c.say("SEL + FX: BYPASS").down("SEL").w(120).tap("FX").up("SEL").w(1200).say("SEL + FX: BACK ON").down("SEL").w(120).tap("FX").up("SEL").w(1100).shot().say("ALGORITHM: MOVE IT UP THE BUS").turn("ALGO", -1).w(1400).say("AND DOWN AGAIN").turn("ALGO", 1).w(1300)

c = clip("fx-ab", "SEL + LFO: A against B", FILT)
c.say("SEL + LFO: THIS IS A").down("SEL").w(120).tap("LFO").up("SEL").w(900).say("CHANGE THE SOUND").turn("K1", 24, 45).w(200).turn("K2", 8, 50).w(500).say("SEL + LFO: BACK TO A").down("SEL").w(120).tap("LFO").up("SEL").w(1300).shot().say("AGAIN: B").down("SEL").w(120).tap("LFO").up("SEL").w(1300)

c = clip("fx-mbcomp", "MB COMP: three bands you can see", PLAYING + "\ntap FX\nwait 200\nturn PRESET 12 10\nwait 800")
c.say("K1: MORE ON THE LOWS").turn("K1", 14, 70).w(900).say("K3: LESS ON THE HIGHS").turn("K3", -20, 50).w(800).shot().say("SELECT: THE LOW BAND").turn("SELECT", 1).w(500).say("K1: THRESHOLD").turn("K1", -10, 70).w(900).say("GAIN, K4: SOLO THE LOWS").turn("SELECT", 3, 120).turn("K4", 1).w(1500)

c = clip("fx-bandgate", "BAND GATE: a gate that listens to one band", PLAYING + "\ntap FX\nwait 200\nturn PRESET 14 10\nwait 800")
c.say("K2: THE BAND IT HEARS").turn("K2", 24, 60).w(700).say("K1: THRESHOLD").turn("K1", 12, 70).w(1200).shot().say("MORE, K4: STEP TRIGGER").turn("SELECT", 1).w(300).turn("K4", 2, 300).w(700).say("MAIN, K1: PATTERN").turn("SELECT", -1).w(300).turn("K1", 3, 400).w(1400)

c = clip("fx-dub", "DUB: the delay", PLAYING + "\ntap FX\nwait 200\nturn PRESET 9 10\nwait 900")
c.say("K1: TWELVE SOUNDS").turn("K1", 1, 1100).turn("K1", 1, 1100).turn("K1", 1, 1100).shot().say("SELECT: CORE").turn("SELECT", 1).w(400).say("K1: TIME").turn("K1", -1, 700).w(600).say("MOTION, K4: FREEZE").turn("SELECT", 2, 200).turn("K4", 1).w(1800)

# ------------------------------------------------------------------------------------------------------------ MIXER
c = clip("lfo-levels", "The MIXER's faders", "tap PLAY\nwait 2600\ntap LFO\nwait 700", pack=True)
c.say("K1: THE BREAK DOWN").turn("K1", -40, 35).w(700).say("K2: THE PACK'S LOOPS").turn("K2", -18, 50).w(300).turn("K2", 18, 40).shot().say("K1: AND BACK").turn("K1", 40, 35).w(800)

c = clip("lfo-route", "ROUTE: which bus each sound goes to", "tap FX\nwait 100\nturn PRESET 3 10\ntap FX\nwait 100\nturn PRESET 1 10\ntap FX\nwait 100\nturn PRESET 9 10\ntap PLAY\nwait 1000\ntap LFO\nwait 100\ntap LFO\nwait 700", pack=True)
c.say("SELECT: THE LOOPS").turn("SELECT", 1).w(700).say("K2: ONTO BUS B").turn("K2", 1).w(1100).say("PRESETS: ITS SEND GOES TO C").turn("PRESET", 3, 300).w(600).say("K3: HOW MUCH").turn("K3", 25, 45).shot().w(900).say("SELECT: THE SHOTS").turn("SELECT", 1).w(400).say("K2: DRY, NO EFFECTS").turn("K2", -1).w(1300)

c = clip("lfo-groove", "GROOVE: swing", PLAYING + "\ntap LFO\nwait 100\ntap LFO\nwait 100\ntap LFO\nwait 600")
c.say("K1: SWING").turn("K1", 12, 90).w(1500).shot().turn("K1", -6, 90).w(1100)

# -------------------------------------------------------------------------------------------------------------- SEQ
ROAD = "road_session\ntap SEQ\nwait 900\n"
c = clip("seq-zoom", "ALGORITHM zooms from 128 bars to one hit", ROAD)
c.say("SEQ: ALL 128 BARS").w(900).say("ALGORITHM RIGHT: CLOSER")
for _ in range(7):
    c.turn("ALGO", 1).w(650)
c.shot().w(300).say("SUPERZOOM").turn("ALGO", 8, 110).w(1300).say("ALGORITHM LEFT: BACK OUT").turn("ALGO", -15, 70).w(900)

EMPTY = "tap SEQ\nwait 200\ntap SEQ\nwait 200\ntap SEQ\nwait 200\ntap SEQ\nwait 700\n"
c = clip("seq-write", "Write a beat with the white keys", EMPTY)
c.say("ONE BAR: A WHITE KEY = A 16TH").w(900).say("PRESS A KEY: A SLICE GOES IN").tap("w0").w(500).tap("w3").w(450).tap("w6").w(450).say("K1: ANOTHER SLICE").turn("K1", 2, 220).w(400).tap("w4").w(400).tap("w12").w(500).shot()
c.say("PRESS IT AGAIN: OUT").tap("w6").w(300).tap("w6").w(600).say("PLAY").tap("PLAY").w(3200)

c = clip("seq-event", "Change one hit", ROAD + "turn ALGO 6 10\nwait 900")
c.say("SELECT: HIT BY HIT").turn("SELECT", 1, 450).turn("SELECT", 1, 450).say("K1: ANOTHER SLICE").turn("K1", 3, 260).w(300).say("K2: NUDGE LATER").turn("K2", 6, 90).w(300).say("K3: LONGER").turn("K3", 6, 90).shot().w(300).say("K4: SOFTER").turn("K4", -8, 80).w(700)
c.say("SEL + K4: DELETE").down("SEL").w(150).turn("K4", -1).up("SEL").w(1000)

c = clip("seq-nudge", "Hold a white key: that part goes round", ROAD + "turn ALGO 3 10\nwait 300\ntap PLAY\nwait 1500")
c.say("PLAYING, 16 BARS IN VIEW").w(700).say("HOLD KEY 5: THAT BAR LOOPS").down("w4").w(3300).shot().w(1200).say("LET GO: THE SESSION GOES ON").up("w4").w(2300)

c = clip("seq-launch", "Launch patterns, or chain them", ROAD + "tap PLAY\nwait 700")
c.say("128 BARS: A KEY = A PATTERN").w(500).say("TAP KEY 3: P3 NEXT BAR").tap("w2").w(2300).shot().say("SEL + KEYS: A CHAIN").down("SEL").w(200).tap("w0").w(250).tap("w3").w(250).tap("w5").w(300).up("SEL").w(900).say("ROUTE SAYS CHAIN BY ITSELF").w(1600)

c = clip("seq-clear", "Clear what you see, and take it back", ROAD + "turn ALGO 2 10\nwait 700")
c.say("SEL + LFO: IT ASKS").down("SEL").w(150).tap("LFO").w(1500).shot().say("LFO AGAIN: GONE").tap("LFO").w(150).up("SEL").w(1300).say("SEL + SAVE: BACK").down("SEL").w(150).tap("SAVE").up("SEL").w(1500)

c = clip("seq-shots", "SHOTS / LOOPS: a pack's sounds on the timeline", EMPTY + "press SEL\nturn SELECT 1 10\nrelease SEL\nwait 700", pack=True)
c.say("BLACK KEY: PICK A SHOT").tap("b2", 200).w(700).say("WHITE KEYS: PUT IT IN").tap("w0").w(500).tap("w6").w(500).tap("w12").w(600).say("BLACK KEY 1: A LOOP").tap("b0", 200).w(500).say("WHITE KEY: ONE BLOCK").tap("w2").w(900).shot().say("PLAY").tap("PLAY").w(3000)

c = clip("seq-bass", "BASS: the notes as a piano roll", "tap EDIT\nwait 200\nturn PRESET 2 10\ntap REC\nwait 100\ntap PLAY\nwait 200\nkey w0 down\nwait 500\nkey w0 up\nwait 200\nkey w3 down\nwait 300\nkey w3 up\nwait 100\nkey w4 down\nwait 500\nkey w4 up\nwait 200\nkey w2 down\nwait 400\nkey w2 up\nwait 200\ntap REC\nwait 200\ntap PLAY\nwait 300\ntap SEQ\nwait 200\ntap SEQ\nwait 200\npress SEL\nturn SELECT 3 10\nrelease SEL\nwait 700")
c.say("WHAT YOU PLAYED ON EDIT").w(1200).say("ZOOM IN").turn("ALGO", 1).w(800).say("SELECT: A NOTE").turn("SELECT", 1).w(500).say("K1: ITS PITCH").turn("K1", 5, 160).shot().w(500).say("K3: ITS LENGTH").turn("K3", 5, 120).w(600).say("PLAY").tap("PLAY").w(2700)

c = clip("seq-highway", "HIGHWAY: the session as a road", ROAD + "turn ALGO -1 10\nwait 300\nturn SELECT 4 10\nwait 200\ntap PLAY\nwait 1200")
c.say("ALGORITHM LEFT OF 128 BARS").w(2400).say("SELECT: CLOSER = FASTER").turn("SELECT", 1).w(1800).shot().say("A PAD BENDS THE ROAD").down("b3").w(1100).up("b3").w(1000)

c = clip("seq-choppers", "CHOPPERS: the game on that road", ROAD + "turn ALGO -1 10\nwait 700\nturn ALGO -1 10\nwait 900")
c.say("THE TITLE: LIVES, AND WHO YOU RIDE AGAINST").w(1700).say("PLAY: A BAR OF COUNT-IN").tap("PLAY").w(1900).say("K1: STEER   K2: GAS")
for d in (2, -3, 1, 3, -2, -2, 3, -1):
    c.turn("K1", d, 90).w(260).turn("K2", 1, 60)
c.shot().w(900)

# ------------------------------------------------------------------------------------------------------- recording
c = clip("rec-take", "A take: REC, PLAY, play", "")
c.say("REC: ARMED").tap("REC").w(700).say("PLAY: THE TAKE STARTS").tap("PLAY").w(600).say("EVERYTHING YOU DO GOES IN")
for k, d in (("w4", 260), ("w4", 180), ("b1", 420), ("w10", 260), ("w2", 260), ("b9", 520)):
    c.down(k).w(d).up(k).w(150)
c.turn("K2", -14, 35).turn("K2", 14, 35).shot().say("REC AGAIN: DONE, IT PLAYS BACK").tap("REC").w(2600).say("SEQ: THERE IT IS").tap("SEQ").w(1600)

c = clip("rec-setup", "Hold REC: how the next recording goes", "")
c.say("HOLD REC").down("REC").w(700).up("REC").w(700).say("K2: MERGE OR REPLACE").turn("K2", 1, 700).w(300).turn("K2", 1, 700).turn("K2", -2, 200).w(300).say("K3: WHICH LANES").turn("K3", 2, 400).shot().w(300).turn("K3", -2, 200).say("K4: COUNT-IN, 1 BAR").turn("K4", 1).w(900)
c.say("REC, PLAY: IT COUNTS YOU IN").tap("REC").w(250).tap("PLAY").w(2700)

TAKE = "tap REC\nwait 50\ntap PLAY\nwait 250\ntapkey w2\nwait 400\ntapkey w6\nwait 400\ntapkey w10\nwait 1000\ntap REC\nwait 300\ntap PLAY\nwait 200\ntap SEQ\nwait 100\nturn SELECT -9 10\nwait 50\nturn K2 1 10\nwait 50\nturn SELECT 1 10\nwait 50\ntap SEQ\nwait 400\n"
c = clip("rec-overdub", "MERGE: add to what plays, round and round", TAKE)
c.say("MODE IS MERGE. PLAY").tap("PLAY").w(1000).say("REC: OVERDUB").tap("REC").w(500).say("ADD ROLLS OVER THE HITS").down("b1").w(450).up("b1").w(700).tap("w12", 200).w(500).down("b2").w(400).up("b2").w(700).shot().say("NEXT ROUND: ADD MORE").tap("w4", 200).w(800).tap("w14", 200).w(700).say("REC: DONE").tap("REC").w(1500)

c = clip("rec-punch", "A punch: one bar, in and out by itself", TAKE + "turn SELECT 1 10\nwait 200")
c.say("PICK A BAR WITH SELECT").w(700).say("SEL + REC: PUNCH IT").down("SEL").w(150).tap("REC").up("SEL").w(900).shot().say("PLAY: IT WAITS FOR THE BAR").tap("PLAY").w(1500).say("PLAY YOUR FIX").tap("w8", 200).w(200).tap("w9", 200).w(150).down("b1").w(400).up("b1").say("OUT BY ITSELF").w(1900)

c = clip("rec-tidy", "Tighten it and stretch it out: QUANT, DOUBLE, NEXT", TAKE)
c.say("K3: QUANT, PULLED TO THE GRID").turn("K3", 20, 50).w(900).say("K4: PICK A TOOL, DOUBLE").turn("K4", -1, 300).w(500).shot().say("SEL + K4: DOUBLE, FOUR BARS").down("SEL").w(200).turn("K4", 1).up("SEL").w(1300).say("K2: WHAT PLAYS NEXT").turn("K2", 1, 500).w(700)

# --------------------------------------------------------------------------------------------------------- the guides
c = clip("guide-jungle", "A minute of jungle, in twelve seconds", "tap ENV\nwait 100\nturn K1 10 10\ntap HOME\nwait 100\ntap PLAY\nwait 700")
c.say("LET IT RUN: TWO BARS")
c.w(1300).say("SNARES ON KEYS 3, 8, 11, 16").tap("w10", 160).w(180).tap("w10", 160).w(200).tap("w2", 160).w(560)
c.say("HOLD ONE, K1 SHORTER: A SNARE RUSH").down("w10").w(350).turn("K1", -1, 330).turn("K1", -1, 330).turn("K1", -1, 300).up("w10").w(700)
c.say("A ROLL INTO THE ONE").down("b1").w(520).up("b1").down("b2").w(520).up("b2").shot().w(500).say("REV, THEN A TAPE STOP").down("b3").w(560).up("b3").w(500).down("b6").w(800).up("b6").w(500)
c.say("SWITCH THE BREAK ON THE BAR").turn("ALGO", 2, 120).w(2300)

c = clip("guide-dub", "Only the snare goes into the echo", PLAYING + "\ntap FX\nwait 200\nturn PRESET 9 10\nwait 200\nturn K4 -60 10\nwait 300\ntap HOME\nwait 500")
c.say("A DUB ON FX, ITS MIX AT 0").w(900).say("HOLD A SNARE, PRESS FX").down("w2").w(350).tap("FX").w(300).say("K1: ECHO").turn("K1", 6, 140).w(300).say("K2: HOW MUCH IS THROWN").turn("K2", 10, 60).shot().w(400).up("w2").say("LET GO: EVERY TIME IT PLAYS, IT ECHOES").w(3000)

# -------------------------------------------------------------------------------------------------------------- GLO
c = clip("glo-walk", "GLOBAL: four tabs", PLAYING + "\ntap GLO\nwait 500")
for s in ("CONNECT: MIDI", "CHANNEL", "MIDI IN", "PLAY: PITCH", "VOICES", "SYSTEM"):
    c.say("SELECT: " + s).w(1000).turn("SELECT", 1)
c.still = 3300
c.w(400)

c = clip("glo-pitch", "The pitch: longer and shorter, or not", PLAYING + "\ntap GLO\nwait 100\ntap GLO\nwait 500")
c.say("OCT+: UP A SEMITONE A PRESS").tap("OCT+").w(150).tap("OCT+").w(150).tap("OCT+").w(700).say("K1: SPEED, AS A RECORD DOES").turn("K1", -1).w(1300).shot().say("K3: SNAP, WHERE KEYS LAND").turn("K3", -1, 600).turn("K3", -1, 600).w(500).say("BOTH OCT: BACK TO 0").down("OCT-", "OCT+").w(150).up("OCT-", "OCT+").w(1000)

c = clip("glo-pack", "GLO > PACK: everything the pack brought", "tap GLO\nwait 50\ntap GLO\nwait 50\ntap GLO\nwait 50\ntap GLO\nwait 50\ntap PLAY\nwait 900", pack=True)
c.say("K2: ANOTHER THEME").w(500).turn("K2", 1).w(1300).turn("K2", -1).w(900).say("SELECT: THEMES, LOOPS, SHOTS ...")
for _ in range(3):
    c.turn("SELECT", 1).w(500)
c.shot().w(300)
for _ in range(3):
    c.turn("SELECT", 1).w(350)
c.turn("SELECT", 3, 120).w(700).say("SEL + SELECT: ITS OTHER PART").down("SEL").w(150).turn("SELECT", 1).up("SEL").w(900).say("BACK UP, K1: THE PACK OFF").turn("SELECT", -20, 30).w(300).turn("K1", -1).w(1300).turn("K1", 1).w(800)


def main():
    a = sys.argv[1:]
    sheet = "--sheet" in a
    a = [x for x in a if x != "--sheet"]
    if not a:
        sys.exit(__doc__)
    dest, want = a[0], a[1:]
    todo = [c for c in ALL if not want or any(c.name.startswith(w) for w in want)]
    if any(c.pack for c in todo):
        subprocess.run([str(ROOT / "tools/manual_clips/demo_pack.sh")], check=True, stdout=subprocess.DEVNULL)
    with ThreadPoolExecutor(2) as ex:
        got = list(ex.map(lambda c: (c, c.render(dest)), todo))
    from PIL import Image
    for c, _ in got:
        f = f"{dest}/{c.name}.png"
        Image.open(f).convert("RGB").quantize(96, dither=Image.Dither.NONE).save(f, optimize=True)
    for c, (n, size) in got:
        print(f"{c.name:28s} {n * .08:5.1f} s {size / 1024:7.0f} KB  {c.title}")
    print(f"{len(got)} clips, {sum(s for _, (_, s) in got) / 1048576:.1f} MB")
    if sheet:
        im = Image.new("RGB", (6 * 246, 356 * len(todo)), (70, 70, 80))
        for r, (c, (n, _)) in enumerate(got):
            g = Image.open(f"{dest}/{c.name}.gif")
            for k in range(6):
                g.seek(int((k + .6) * n / 6))
                im.paste(g.convert("RGB").resize((240, 350), Image.LANCZOS), (k * 246, r * 356))
        im.save(f"{dest}/sheet.png")


if __name__ == "__main__":
    main()
