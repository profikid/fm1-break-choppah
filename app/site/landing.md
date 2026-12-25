# CHOPPAH

CHOPPAH turns the M-VAVE FM-1 into a breakbeat instrument: a break cut into sixteen slices on the white keys,
performance pads on the black keys (rolls, reverse, glitch, half speed, double time and stretch, tape stop and scratch,
gate, random, filter, dub), two breaks split across the bar, a generator that rearranges the break as it plays, loops and
one-shots from your packs, a mono bass with six engines, a 128-bar session you record and edit, and six effects on four
buses.

![CHOPPAH playing: the break's waveform with the slice sounding lit, sixteen slice blocks below, the pads and the knobs](manual/img/screen-slicer.png "CHOPPAH's slicer view")

Version {{VERSION}}. Installing is at your own risk; the installer can put M-VAVE's own firmware back. The public
build has 4 classic breaks, 2 bars each: Amen, Funky Drummer, Think, Apache. Six more are in the Classic Breaks pack.

- [Try it in the browser](emu/): the same code the FM-1 runs, with sound. No FM-1 needed.
- [Install](install/): from Chrome or Edge, with the FM-1 connected by USB.
- [Manual](manual/): the slicer, the pads, the session, the bass, the effects.
- [Download {{PKG}}](firmware/{{PKG}}): for the command-line installer, `python3 tools/fm1_install.py {{PKG}}`.

Built on fm1-base and felucca-bsp, from Felucca by Leo Kuroshita, Hügelton Instruments. MPL-2.0.
M-VAVE and FM-1 are trademarks of their owners. CHOPPAH is not affiliated with M-VAVE.
