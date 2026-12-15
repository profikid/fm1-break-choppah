#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Check the linked addresses of the SDK context storage in a firmware ELF.

brk_fx_context_init() refuses memory that isn't 8-aligned. PI32V2 aligns a uint64_t to 4, so only the linked
firmware shows whether app/app.c's storage meets that: a host build always does. Exits 1 when it doesn't.

    tools/check_context_alignment.py app/build/choppah.elf
"""
import struct
import sys

# what the SDK asks for: brk_engine_context_alignment() and brk_fx_context_alignment() on PI32V2
NEEDS = {"ch_engine_storage": 4, "ch_fx_storage": 8}
SHT_SYMTAB = 2


def symbols(data):
    """name -> address of every symbol in a 32-bit little-endian ELF"""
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
            name, value = struct.unpack_from("<II", data, off)
            start = strings + name
            out[data[start:data.index(b"\0", start)].decode("latin-1")] = value
    return out


def problems(syms):
    bad = []
    for name, align in NEEDS.items():
        if name not in syms:
            bad.append(f"{name}: not in the firmware (renamed? update NEEDS here)")
        elif syms[name] % align:
            bad.append(f"{name}: at 0x{syms[name]:08x}, {syms[name] % align} mod {align}; the SDK refuses it")
    return bad


def main(argv):
    if len(argv) != 2:
        raise SystemExit(__doc__)
    with open(argv[1], "rb") as f:
        syms = symbols(f.read())
    bad = problems(syms)
    for line in bad:
        print("FAIL  context alignment:", line, file=sys.stderr)
    if not bad:
        print("  ok    SDK contexts " + ", ".join(f"{n} 0x{syms[n]:08x}" for n in NEEDS) + ": aligned")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
