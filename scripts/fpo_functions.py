#!/usr/bin/env python3
"""List the functions described by a PE file's FPO debug records.

legion.exe keeps its Microsoft debug directory: a CodeView NB10 pointer to
the original PDB (not shipped), a small COFF header, and FPO records (frame
pointer omission data, debug type 3). Each FPO record gives a function's
start, its length, its locals and parameter sizes, the prologue length and
the registers it saves, so it doubles as a function table for the
disassembly.

Usage: python3 -I scripts/fpo_functions.py [gamedata/legion.exe] [--csv]
"""
import struct
import sys
from pathlib import Path


def main():
    args = [a for a in sys.argv[1:] if a != "--csv"]
    csv = "--csv" in sys.argv
    path = Path(args[0] if args else Path(__file__).resolve().parent.parent / "gamedata/legion.exe")
    d = path.read_bytes()
    pe = struct.unpack_from("<I", d, 0x3c)[0]
    nsec, = struct.unpack_from("<H", d, pe + 6)
    optsize, = struct.unpack_from("<H", d, pe + 20)
    o = pe + 24
    base, = struct.unpack_from("<I", d, o + 28)
    debug_rva, debug_size = struct.unpack_from("<II", d, o + 96 + 8 * 6)
    sections = []
    s = o + optsize
    for _ in range(nsec):
        vsize, va, rsize, roff = struct.unpack_from("<IIII", d, s + 8)
        sections.append((va, max(vsize, rsize), roff))
        s += 40
    off = lambda rva: next(roff + rva - va for va, size, roff in sections if va <= rva < va + size)
    if not debug_rva:
        sys.exit("no debug directory")
    fpo = None
    for i in range(0, debug_size, 28):
        _, _, _, _, kind, size, _, ptr = struct.unpack_from("<IIHHIIII", d, off(debug_rva) + i)
        if kind == 2 and d[ptr:ptr + 4] == b"NB10":
            pdb = d[ptr + 16:d.index(b"\0", ptr + 16)].decode("latin1")
            print(f"# PDB: {pdb}", file=sys.stderr)
        if kind == 3:
            fpo = (ptr, size)
    if not fpo:
        sys.exit("no FPO records")
    ptr, size = fpo
    frame_types = {0: "fpo", 1: "trap", 2: "tss", 3: "nonfpo"}
    if csv:
        print("va,length,locals_bytes,params_bytes,prolog,saved_regs,uses_seh,uses_bp,frame")
    else:
        print(f"# {size // 16} FPO records; VA = image base {base:#x} + offset")
        print("# VA          length  locals  params  prolog  regs  seh  bp  frame")
    for i in range(size // 16):
        start, length, locals_dw, params_w, prolog, bits = struct.unpack_from("<IIIHBB", d, ptr + 16 * i)
        regs = bits & 7
        seh = (bits >> 3) & 1
        bp = (bits >> 4) & 1
        frame = frame_types.get(bits >> 6, "?")
        va = base + start
        if csv:
            print(f"{va:#x},{length},{locals_dw * 4},{params_w * 4},{prolog},{regs},{seh},{bp},{frame}")
        else:
            print(f"{va:#010x}  {length:6}  {locals_dw * 4:6}  {params_w * 4:6}  {prolog:6}  {regs:4}  {seh:3}  {bp:2}  {frame}")


if __name__ == "__main__":
    main()
