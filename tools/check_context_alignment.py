#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Check the linked addresses and the room of the SDK context storage in a firmware ELF.

brk_fx_context_init() refuses memory that isn't 8-aligned. PI32V2 aligns a uint64_t to 4, so only the linked
firmware shows whether app/app.c's storage meets that: a host build always does. Exits 1 when it doesn't.

app_init also refuses a context bigger than its storage, and then there is no sound at all: the SDK's sizes are
measured with the device's compiler ($JIELI_TOOLCHAIN) from the SDK's private headers.

    tools/check_context_alignment.py app/build/choppah.elf
"""
import os
import struct
import subprocess
import sys
import tempfile

# what the SDK asks for: brk_engine_context_alignment() and brk_fx_context_alignment() on PI32V2
NEEDS = {"ch_engine_storage": 4, "ch_fx_storage": 8}
# storage -> the SDK's private header and the type it holds
HOLDS = {"ch_engine_storage": ("brk_internal.h", "struct brk_engine_context"),
         "ch_fx_storage": ("brk_fx_internal.h", "fx_engine_state_t")}
SHT_SYMTAB = 2


def symbols(data):
    """name -> (address, size) of every symbol in a 32-bit little-endian ELF"""
    if data[:6] != b"\x7fELF\x01\x01":
        raise ValueError("not a 32-bit little-endian ELF")
    shoff = struct.unpack_from("<I", data, 32)[0]
    shentsize, shnum = struct.unpack_from("<HH", data, 46)
    sections = [struct.unpack_from("<10I", data, shoff + i * shentsize) for i in range(shnum)]
    out = {}
    for s in sections:
        if s[1] != SHT_SYMTAB:
            continue
        strings = sections[s[6]][4]
        for off in range(s[4], s[4] + s[5], s[9]):
            name, value, size = struct.unpack_from("<III", data, off)
            start = strings + name
            out[data[start:data.index(b"\0", start)].decode("latin-1")] = (value, size)
    return out


def sizes():
    """storage name -> the bytes its context takes on the device; {} without the toolchain"""
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "app", "sdk")
    cc = os.path.join(os.environ.get("JIELI_TOOLCHAIN", os.path.expanduser("~/.jieli/toolchain")), "pi32v2/bin/clang")
    if not os.path.exists(cc):
        return {}
    with tempfile.TemporaryDirectory() as tmp:
        src, obj = os.path.join(tmp, "s.c"), os.path.join(tmp, "s.o")
        with open(src, "w") as f:
            f.write("".join(f'#include "internal/{h}"\nchar {n}[sizeof({t})] = {{1}};\n' for n, (h, t) in HOLDS.items()))
        subprocess.run([cc, "-target", "pi32v2", "-mcpu=r3", "-DBRK_ENGINE=1", "-I", os.path.join(root, "include"),
                        "-I", os.path.join(root, "src", "engine"), "-c", src, "-o", obj], check=True)
        with open(obj, "rb") as f:
            syms = symbols(f.read())
    return {n: syms[n][1] for n in HOLDS}


def problems(syms, need):
    bad = []
    for name, align in NEEDS.items():
        if name not in syms:
            bad.append(f"{name}: not in the firmware (renamed? update NEEDS here)")
        elif syms[name][0] % align:
            bad.append(f"{name}: at 0x{syms[name][0]:08x}, {syms[name][0] % align} mod {align}; the SDK refuses it")
        elif syms[name][1] < need.get(name, 0):
            bad.append(f"{name}: {syms[name][1]} B, the SDK's context takes {need[name]} (app.c CH_*_CONTEXT_BYTES)")
    return bad


def main(argv):
    if len(argv) != 2:
        raise SystemExit(__doc__)
    with open(argv[1], "rb") as f:
        syms = symbols(f.read())
    need = sizes()
    bad = problems(syms, need)
    for line in bad:
        print("FAIL  SDK contexts:", line, file=sys.stderr)
    if not bad:
        print("  ok    SDK contexts " + ", ".join(f"{n} 0x{syms[n][0]:08x}, {need.get(n, '?')} of {syms[n][1]} B"
                                               for n in NEEDS) + ": aligned, room enough")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
