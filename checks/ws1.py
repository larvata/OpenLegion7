import struct
import subprocess
import sys
import tempfile
from pathlib import Path
from probe import LOAD, ROOT, child, image

app = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "gamedata"
names = ["LA", "CA", "LB", "CB", *(f"Tease{i}" for i in range(1, 9)),
         *(f"ANIM{i:02}{side}" for i in range(1, 16) for side in "CG"), "intro"]

def menu_payload(tmp, seed, frames):
    clips = [child(child(app, "anim"), f"tease{i}.ws1").read_bytes() for i in range(1, 9)]
    data = b"".join(clips)
    if len(data) > 16000000:
        raise ValueError("Menu clips overlap probe heap")
    payload = image(app, tmp, False, None, False, data)
    cursor = LOAD + len(payload) - len(data)
    for i, clip in enumerate(clips):
        struct.pack_into("<II", payload, 0x81000 + i * 8, cursor, len(clip))
        cursor += len(clip)
    struct.pack_into("<II", payload, 0x80038, frames, seed)
    for address, offset in [(0x478f80, 1024), (0x49c410, 1280)]:
        struct.pack_into("<Bi", payload, address - LOAD, 0xe9, LOAD + 32 + offset - address - 5)
    # Omit two outer pops, retain the index store at 0x4756ec, then return.
    payload[0x4756ea - LOAD:0x4756ec - LOAD] = b"\x90\x90"
    # Stop before UI overlays. Close leaves allocations in the temporary guest heap.
    for address in (0x4756f1, 0x476d1a, 0x4790b0):
        payload[address - LOAD] = 0xc3
    return payload


def script_clock(payload, scenario):
    # The first sample precedes the first message pump.
    pattern = [50] if scenario in ("outer", "inner") else [150, 101, 49, -99, 1, 360, 0, 0, 40]
    if scenario == "late":
        pattern = [200]
    cancel = {"outer": 1, "inner": 12}.get(scenario, 0xffffffff)
    struct.pack_into("<I", payload, 0x80048, cancel)
    tick = 0xffffffd0
    for i in range(4096):
        struct.pack_into("<I", payload, 0xb0000 + i * 4, tick)
        tick = (tick + pattern[i % len(pattern)]) & 0xffffffff
    for address, offset in [(0xac4658, 1408), (0xac45fc, 1856),
                            (0xac45b4, 1984), (0xac45c4, 2016)]:
        struct.pack_into("<I", payload, address - LOAD, LOAD + 32 + offset)
    for address, offset in [(0x494060, 1536),
                            (0x40e799, 1600), (0x40e7a9, 1664)]:
        struct.pack_into("<Bi", payload, address - LOAD, 0xe9, LOAD + 32 + offset - address - 5)


def run(name):
    original = name
    name, _, scenario = name.partition(":")
    menu = name.startswith("menu-")
    if menu:
        frames = 320
    else:
        video = child(child(app, "anim"), name + ".ws1").read_bytes()
        frames, = struct.unpack_from(">I", video, 12)
        if len(video) > 48000000 or not 0 < frames <= 2200:
            raise ValueError("Movie exceeds guest memory layout")
        if name.startswith("Tease"):
            q = (int(name[-1]) - 1) % 4
            params = (0x478e50, 20000, 200000, q // 2 * 240, q % 2 * 320)
        else:
            params = (0x478d30, 40000 if len(name) == 2 else 35000, 400000, 0, 0)
    size = f"{68 + ((frames + 1) * 614476 >> 20)}M"
    with tempfile.TemporaryDirectory() as directory:
        tmp = Path(directory)
        kernel = tmp / "probe.multiboot"
        if menu:
            payload = menu_payload(tmp, int(name[5:]), frames)
        else:
            payload = image(app, tmp, False, None, False, video)
            struct.pack_into("<5I", payload, 0x80020, *params)
        if scenario:
            script_clock(payload, scenario)
        kernel.write_bytes(payload)
        ram = tmp / "ram"
        result = subprocess.run(["qemu-system-i386", "-accel", "tcg", "-display", "none",
            "-no-reboot", "-serial", "none", "-monitor", "none", "-debugcon", "stdio",
            "-device", "isa-debug-exit,iobase=0xf4,iosize=1", "-m", size,
            "-object", f"memory-backend-file,id=ram,size={size},mem-path={ram},share=on",
            "-machine", "memory-backend=ram", "-kernel", kernel], timeout=180)
        if result.returncode != 3:
            raise RuntimeError(result.returncode)
        subprocess.run([sys.argv[1], "--verify-diff", "ws1", ram, app, original], check=True)


for name in sys.argv[3:] or [*names, "menu-0", "menu-9", "ANIM01C:mixed",
                             "ANIM01C:outer", "ANIM01C:inner", "ANIM10C:late", "ANIM12G:late"]:
    run(name)
