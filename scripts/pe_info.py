#!/usr/bin/env python3
"""Print the PE layout of legion.exe (or another 32-bit PE): file identity,
header, sections, data directories and imports with their import address
table slots.

Some linkers write sections with VirtualSize 0. The mapped size is then the
raw size rounded up to the section alignment, capped at the next section.

Usage: python3 -I scripts/pe_info.py [gamedata/legion.exe]
"""
import datetime
import hashlib
import struct
import sys
from pathlib import Path


def main():
    path = Path(sys.argv[1] if len(sys.argv) > 1 else Path(__file__).resolve().parent.parent / "gamedata/legion.exe")
    d = path.read_bytes()
    print(f"file      {path}  {len(d)} bytes")
    print(f"sha256    {hashlib.sha256(d).hexdigest()}")

    pe = struct.unpack_from("<I", d, 0x3c)[0]
    if d[pe:pe + 4] != b"PE\0\0":
        sys.exit("not a PE file")
    machine, nsec, stamp, _, _, optsize, chars = struct.unpack_from("<HHIIIHH", d, pe + 4)
    o = pe + 24
    magic = struct.unpack_from("<H", d, o)[0]
    if magic != 0x10b:
        sys.exit(f"not PE32 (magic {magic:#x})")
    linker = (d[o + 2], d[o + 3])
    entry, = struct.unpack_from("<I", d, o + 16)
    base, sec_align, file_align = struct.unpack_from("<III", d, o + 28)
    image_size, = struct.unpack_from("<I", d, o + 56)
    subsystem, = struct.unpack_from("<H", d, o + 68)
    ndirs, = struct.unpack_from("<I", d, o + 92)
    dirs = [struct.unpack_from("<II", d, o + 96 + 8 * i) for i in range(ndirs)]
    when = datetime.datetime.fromtimestamp(stamp, datetime.timezone.utc)
    print(f"machine   {machine:#x}  characteristics {chars:#x}  subsystem {subsystem}")
    print(f"linked    {stamp:#x} ({when:%Y-%m-%d %H:%M:%S} UTC)  linker {linker[0]}.{linker[1]}")
    print(f"base      {base:#x}  entry RVA {entry:#x} (VA {base + entry:#x})  image size {image_size:#x}")
    print(f"align     section {sec_align:#x}  file {file_align:#x}")

    # Sections, with the mapped size derived when VirtualSize is 0.
    s = o + optsize
    raw = []
    for _ in range(nsec):
        name = d[s:s + 8].rstrip(b"\0").decode("latin1")
        vsize, va, rsize, roff = struct.unpack_from("<IIII", d, s + 8)
        flags, = struct.unpack_from("<I", d, s + 36)
        raw.append((name, va, vsize, roff, rsize, flags))
        s += 40
    sections = []
    print("\nsections  name      VA          vsize     mapped    raw off   raw size  flags")
    for i, (name, va, vsize, roff, rsize, flags) in enumerate(raw):
        mapped = vsize or -(-rsize // sec_align) * sec_align
        limit = raw[i + 1][1] if i + 1 < len(raw) else image_size
        mapped = min(mapped, limit - va) if vsize == 0 else mapped
        sections.append((name, va, mapped, roff, rsize))
        print(f"          {name:8}  {base + va:#010x}  {vsize:#8x}  {mapped:#8x}  {roff:#8x}  {rsize:#8x}  {flags:#010x}")

    def offset(rva):
        for _, va, mapped, roff, rsize in sections:
            if va <= rva < va + mapped:
                return roff + rva - va if rva - va < rsize else None
        return None

    def cstr(off):
        return d[off:d.index(b"\0", off)].decode("latin1")

    names = ["export", "import", "resource", "exception", "security", "basereloc", "debug", "copyright",
             "globalptr", "tls", "load_config", "bound_import", "iat", "delay_import", "com", "reserved"]
    print("\ndirectories")
    for i, (rva, size) in enumerate(dirs):
        if rva or size:
            print(f"          {names[i] if i < len(names) else i:13} RVA {rva:#x}  size {size:#x}")

    # Imports: each function with the VA of its import address table slot.
    print("\nimports   (IAT slot VA, function)")
    i = offset(dirs[1][0]) if ndirs > 1 and dirs[1][0] else None
    while i is not None:
        lookup, _, _, name_rva, iat = struct.unpack_from("<IIIII", d, i)
        if name_rva == 0:
            break
        thunks = offset(lookup or iat)
        funcs = []
        k = 0
        while True:
            v, = struct.unpack_from("<I", d, thunks + 4 * k)
            if v == 0:
                break
            fn = f"#{v & 0xffff}" if v & 0x80000000 else cstr(offset(v) + 2)
            funcs.append((base + iat + 4 * k, fn))
            k += 1
        print(f"  {cstr(offset(name_rva))} ({len(funcs)})")
        for slot, fn in funcs:
            print(f"          {slot:#010x}  {fn}")
        i += 20


if __name__ == "__main__":
    main()
