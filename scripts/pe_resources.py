#!/usr/bin/env python3
"""Summarise a PE file's resources: count and total size per type, and the
names or IDs of each entry with --list.

Usage: python3 -I scripts/pe_resources.py FILE [--list TYPE]
TYPE is a standard name (DIALOG, BITMAP, STRING, MENU, ...) or a custom
type name as printed.
"""
import struct
import sys
from pathlib import Path

TYPES = {1: "CURSOR", 2: "BITMAP", 3: "ICON", 4: "MENU", 5: "DIALOG", 6: "STRING", 7: "FONTDIR",
         8: "FONT", 9: "ACCELERATOR", 10: "RCDATA", 11: "MESSAGETABLE", 12: "GROUP_CURSOR",
         14: "GROUP_ICON", 16: "VERSION", 17: "DLGINCLUDE", 19: "PLUGPLAY", 20: "VXD",
         21: "ANICURSOR", 22: "ANIICON", 23: "HTML", 24: "MANIFEST", 240: "DLGINIT", 241: "TOOLBAR"}


def main():
    path = Path(sys.argv[1])
    show = sys.argv[sys.argv.index("--list") + 1] if "--list" in sys.argv else None
    d = path.read_bytes()
    pe = struct.unpack_from("<I", d, 0x3c)[0]
    nsec = struct.unpack_from("<H", d, pe + 6)[0]
    optsize = struct.unpack_from("<H", d, pe + 20)[0]
    o = pe + 24
    rsrc_rva = struct.unpack_from("<I", d, o + 96 + 8 * 2)[0]
    secs = []
    s = o + optsize
    for _ in range(nsec):
        vsize, va, rsize, roff = struct.unpack_from("<IIII", d, s + 8)
        secs.append((va, max(vsize, rsize), roff))
        s += 40

    def off(rva):
        for va, size, roff in secs:
            if va <= rva < va + size:
                return roff + rva - va
        raise ValueError(hex(rva))

    root = off(rsrc_rva)

    def name(entry):
        if entry & 0x80000000:
            p = root + (entry & 0x7fffffff)
            n = struct.unpack_from("<H", d, p)[0]
            return d[p + 2:p + 2 + 2 * n].decode("utf-16-le")
        return entry

    def entries(table):
        named, ids = struct.unpack_from("<HH", d, table + 12)
        for i in range(named + ids):
            n, target = struct.unpack_from("<II", d, table + 16 + 8 * i)
            yield name(n), target

    def leaves(target):
        if target & 0x80000000:
            for n, t in entries(root + (target & 0x7fffffff)):
                for rest, size in leaves(t):
                    yield [n] + rest, size
        else:
            rva, size = struct.unpack_from("<II", d, root + target)
            yield [], size

    print(f"{path}")
    for tname, target in entries(root):
        label = TYPES.get(tname, tname) if isinstance(tname, int) else tname
        items = list(leaves(target))
        total = sum(size for _, size in items)
        print(f"  {str(label):14} {len(items):6} entries {total:10} bytes")
        if show and str(label) == show:
            for keys, size in items:
                print(f"      {keys[0]!s:>8}  lang {keys[1] if len(keys) > 1 else '-'}  {size} bytes")


if __name__ == "__main__":
    main()
