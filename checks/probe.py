"""Run the pinned PE as a QEMU multiboot payload. Never persist the image."""
import configparser
import hashlib
import os
import re
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
LOAD = 0x100000
BASE = 0x400000
# CRT states immediately before 0x4513b6, one for each low-three-bit result.
MUSIC_SEEDS = (3, 1, 6, 4, 9, 2, 0, 10)
TARGET = "efbb2e8c5f612b9b10bbd482763c9247ed4ba1c2b1052269ff9e1a3abea9a5b8"


def child(directory, name):
    return next(p for p in directory.iterdir() if p.name.casefold() == name.casefold())


def bootstrap(tmp, source):
    obj = tmp / "boot.o"
    subprocess.run(["clang", "-target", "i386-none-elf", "-c",
                    ROOT / "checks" / source, "-I", ROOT / "checks", "-o", obj], check=True)
    elf = obj.read_bytes()
    table, = struct.unpack_from("<I", elf, 32)
    stride, count = struct.unpack_from("<HH", elf, 46)
    code = []
    for i in range(count):
        _, kind, flags, _, offset, size = struct.unpack_from("<6I", elf, table + i * stride)
        if kind in (4, 9):
            raise ValueError("bootstrap must be relocation-free")
        if flags & 4:
            code.append(elf[offset:offset + size])
    text, = code
    return text


def image(app, tmp, trap, maps, assets, video=None, mixer=None, samples=None, xm=None, tracker=False, soundtrack=False, positions=None, scenario=None, language=0):
    exe = child(app, "legion.exe").read_bytes()
    if hashlib.sha256(exe).hexdigest() != TARGET:
        raise ValueError("unexpected legion.exe")
    pe, = struct.unpack_from("<I", exe, 0x3c)
    opt = pe + 24
    size, headers = struct.unpack_from("<II", exe, opt + 56)
    mapped = bytearray(size)
    mapped[:headers] = exe[:headers]
    sections, = struct.unpack_from("<H", exe, pe + 6)
    optional_size, = struct.unpack_from("<H", exe, pe + 20)
    for i in range(sections):
        rva, length, offset = struct.unpack_from("<III", exe, opt + optional_size + i * 40 + 12)
        mapped[rva:rva + length] = exe[offset:offset + length]

    wave_output = soundtrack or getattr(scenario, "wave_output", False)
    campaign_audio = soundtrack and xm[0].stem.lower().startswith("bgm")
    if campaign_audio:
        # End after the startup draw, the XM load and the order reset/start.
        for rva in (0x513c3, 0x136f3, 0x14cd7, 0x1cfb6):
            mapped[rva] = 0xc3
    if getattr(scenario, "movie_audio", False):
        # The PE's video loader needs its CRT fread. Redirect just the
        # tracker file adapters to the same library's memory variants.
        for rva, dest in ((0x6f827, 0x46f885), (0x9c410, LOAD + 32 + 1280),
                          (0x9c330, LOAD + 32 + 608)):
            struct.pack_into("<Bi", mapped, rva, 0xe9, dest - (BASE + rva + 5))
        for rva, dest in ((0x89f0c, 0x489f52), (0x89f25, 0x489f80)):
            struct.pack_into("<Bi", mapped, rva, 0xe8, dest - (BASE + rva + 5))
    elif soundtrack:
        # Return at video boundaries and after the menu click. Split menu
        # setup at 0x451439 to switch the loose file from Stats to Opclick.
        for rva in (0xe678, 0xe6ea, 0xe80d, 0x5136c, 0x51439, 0x514b1, 0xd601, 0xdbc5, 0xdc03):
            mapped[rva] = 0xc3
        # Skip the alternate archive name. Use the loose file callbacks.
        for rva, dest in [(0x6f827, 0x46f885), (0x9c410, LOAD + 32 + 1280),
                          (0x9c330, LOAD + 32 + 608), (0x9e870, 0x489f52), (0x9c980, 0x489f80)]:
            struct.pack_into("<Bi", mapped, rva, 0xe9, dest - (BASE + rva + 5))
    elif samples:
        # Stop after reading the four audio options and after setting levels.
        mapped[0x50f1d] = mapped[0x14cd7] = 0xc3
        mapped[0xd601] = mapped[0x6f56c] = 0xc3
        # fopen, fclose and error notification. Use the PE's own memory
        # seek/read callbacks behind the file wrappers.
        for rva, dest in [(0x9c410, LOAD + 32 + 576), (0x9c330, LOAD + 32 + 608),
                          (0x5060, LOAD + 32 + 640), (0x9e870, 0x489f52), (0x9c980, 0x489f80)]:
            struct.pack_into("<Bi", mapped, rva, 0xe9, dest - (BASE + rva + 5))
    elif mixer:
        # Stop before the sample cursor updates in both channel loops.
        for rva in (0x88ad3, 0x88d97):
            mapped[rva] = 0xc3
    elif video:
        for rva, offset in [(0x9c410, 512), (0x9c980, 608)]:
            struct.pack_into("<Bi", mapped, rva, 0xe9, LOAD + 32 + offset - (BASE + rva + 5))
    elif assets:
        mapped[0x75488] = 0xc3
        mapped[0x76d47] = 0xc3
    elif maps:
        struct.pack_into("<i", mapped, 0x2d95, LOAD + 32 + 1024 - 0x402d99)
        # Briefing palette setup, crest palette, and end of eight lines.
        for rva in (0xe981, 0xea20, 0xee9a, 0xef9b):
            mapped[rva] = 0xc3
        struct.pack_into("<Bi", mapped, 0x94a80, 0xe9, LOAD + 32 + 2048 - 0x494a85)
        # Skip the display flip after the heading, before entering the body loop.
        mapped[0xec97:0xec9c] = b"\x90" * 5
        mapped[0x2e07] = 0xc3  # Restored after the direct map pass.
        for rva, offset in [(0x9c410, 512), (0x9cc70, 640), (0x9c980, 704), (0x9c330, 800)]:
            struct.pack_into("<Bi", mapped, rva, 0xe9, LOAD + 32 + offset - (BASE + rva + 5))
    elif not xm and not scenario:
        mapped[0x50dfd] = 0xc3
    boot = bytearray(BASE - LOAD)
    source = next((name for enabled, name in (
        (xm, "xm.s"), (samples, "samples.s"), (mixer, "mixer.s"), (video, "ws1.s"),
        (assets, "assets.s"), (maps, "map.s")) if enabled), "probe.s")
    code = bootstrap(tmp, scenario.source if scenario else source)
    if len(code) + 32 > 0x10000:
        raise ValueError("bootstrap overlaps import stubs")
    boot[32:32 + len(code)] = code
    cursor = 0x10000
    desc, = struct.unpack_from("<I", exe, opt + 104)

    def string(start):
        return mapped[start:mapped.index(0, start)]

    while True:
        lookup, _, _, dll, slot = struct.unpack_from("<5I", mapped, desc)
        if not dll:
            break
        lookup = lookup or slot
        while True:
            entry, = struct.unpack_from("<I", mapped, lookup)
            if not entry:
                break
            name = f"#{entry & 65535}".encode() if entry >> 31 else string(entry + 2)
            adapters = {b"GetCurrentDirectoryA": 832, b"GetPrivateProfileIntA": 864,
                        b"GetPrivateProfileStringA": 1600}
            if soundtrack and name == b"Sleep":
                stub = struct.pack("<Bi", 0xe9, 32 + 1312 - cursor - 5)
            elif wave_output and name in (b"timeKillEvent", b"timeEndPeriod", b"waveOutReset", b"waveOutClose"):
                stub = bytes.fromhex("31 c0 c2 04 00")
            elif wave_output and name == b"waveOutUnprepareHeader":
                stub = bytes.fromhex("31 c0 c2 0c 00")
            elif (samples or wave_output) and name == b"waveOutGetPosition":
                stub = bytes.fromhex("8b 44 24 08 8b 0d 18 00 18 00 89 48 04 31 c0 c2 0c 00")
            elif (samples or wave_output) and name == b"timeBeginPeriod":
                stub = bytes.fromhex("31 c0 c2 04 00")
            elif (samples or wave_output) and name == b"timeSetEvent":
                stub = bytes.fromhex("b8 01 00 00 00 c2 14 00")
            elif (samples or wave_output) and name == b"waveOutOpen":
                stub = bytes.fromhex("31 c0 c2 18 00")
            elif (samples or wave_output) and name in (b"waveOutPrepareHeader", b"waveOutWrite"):
                stub = bytes.fromhex("31 c0 c2 0c 00")
            elif video and name == b"HeapAlloc":
                stub = struct.pack("<Bi", 0xe9, 32 + 544 - cursor - 5)
            elif maps and bytes(name) in adapters:
                stub = struct.pack("<Bi", 0xe9, 32 + adapters[bytes(name)] - cursor - 5)
            elif maps and name == b"PeekMessageA":
                stub = bytes.fromhex("31 c0 c2 14 00")
            elif name == b"GetTickCount" and not trap:
                stub = bytes.fromhex("a1 00 00 18 00 c3")
            else:
                message = b"unhandled " + string(dll) + b"!" + name
                stub = b"".join(bytes((0xb0, c, 0xe6, 0xe9)) for c in message)
                stub += bytes.fromhex("b0 03 e6 f4 f4")
            struct.pack_into("<I", mapped, slot, LOAD + cursor)
            boot[cursor:cursor + len(stub)] = stub
            cursor += len(stub)
            lookup += 4
            slot += 4
        desc += 20
    if cursor >= 0x80000:
        raise ValueError("import stubs overlap tick input")

    if scenario and not campaign_audio:
        scenario.prepare(app, boot, mapped)
    elif xm:
        boot[0x80004] = 2 if soundtrack else tracker
        if soundtrack:
            ini = configparser.ConfigParser(inline_comment_prefixes=(";",))
            ini.read(child(app, "siege.ini"), encoding="latin1")
            for key, address in (("musicvol", 0x507368), ("soundvol", 0x54749c), ("mixrate", 0x507470), ("mixtype", 0x547498)):
                struct.pack_into("<I", mapped, address - BASE, ini.getint("options", key))
        if campaign_audio:
            ini = child(child(app, "data"), "missions.ini").read_bytes()
            request = 0x81000
            for seed in MUSIC_SEEDS:
                for side in ("G", "B"):
                    for number in range(1, 16):
                        section = f"[{side}Mission {number}]".encode()
                        body = ini.split(section, 1)[1].split(b"[", 1)[0]
                        terrain, = re.findall(rb"(?m)^Terrain=(\d+)", body)
                        record = 0x85000 + 2 * (request - 0x81000)
                        struct.pack_into("<I", boot, request, LOAD + record)
                        struct.pack_into("<IHH", boot, record, seed, number, int(terrain))
                        request += 4
            boot[0x8003c] = 1
            # The visible G1 run resumes with the installed grassland palette.
            for address, filename in ((0x66cd44, "pal3.col"), (0xaa210c, "pal3.xfd")):
                struct.pack_into("<I", mapped, address - BASE, BASE + len(mapped))
                mapped.extend(child(child(app, "gfx"), filename).read_bytes())
            cursor = 0xa0000
            for sample in child(app, "sfx").iterdir():
                if sample.suffix.lower() not in (".wav", ".smp"):
                    continue
                name = ("sfx\\" + sample.name.lower()).encode()
                if len(name) >= 40 or cursor >= 0xa4000:
                    raise ValueError("Unexpected effect sample directory")
                struct.pack_into("<II40s", boot, cursor, BASE + len(mapped), 0, name)
                mapped.extend(sample.read_bytes())
                cursor += 48
            # Index and signed source coordinates. Camera origin (40, 30).
            events = [(i, 38 + i * 7 % 25, 29 + i * 13 % 19) for i in range(78)]
            events += [(8, x, y) for x, y in ((50,37),(50,35),(50,39),(94,37),
                       (95,37),(96,37),(49,37),(48,38),(52,36),(32767,-32768))]
            for i, event in enumerate(events):
                struct.pack_into("<Ihh", boot, 0x94000 + 8*i, *event)
            struct.pack_into("<I", boot, 0x94000 + len(events)*8, 0xffffffff)
        for index, path in enumerate(xm):
            if campaign_audio:
                struct.pack_into("<I", boot, 0x84000 + 4 * int(path.stem[3:]), BASE + len(mapped))
                mapped.extend(path.read_bytes())
                continue
            if soundtrack and path.name.lower() in ("stats.xm", "title.xm"):
                struct.pack_into("<I", boot, 0x80034, BASE + len(mapped))
                mapped.extend(child(path.parent, "opclick.wav").read_bytes())
                if path.name.lower() == "title.xm":
                    struct.pack_into("<I", boot, 0x80038, BASE + len(mapped))
                    mapped.extend(child(path.parent, "stats.xm").read_bytes())
                struct.pack_into("<I", boot, 0x82000 + index * 4, 0xffffffff)
            elif soundtrack:
                with child(path.parent, path.stem + ".ws1").open("rb") as movie:
                    frames = int.from_bytes(movie.read(16)[12:16], "big")
                struct.pack_into("<I", boot, 0x82000 + index * 4, frames)
                if positions and index == len(xm) - 1:
                    count = frames * 4 // 5 + 16 + int(frames % 5 != 0)
                    if len(positions) < count:
                        raise ValueError("Short device position trace")
                    struct.pack_into("<I", boot, 0x83000 + index * 4, LOAD + 0x90000)
                    struct.pack_into(f"<{count}I", boot, 0x90000, *positions[:count])
            struct.pack_into("<I", boot, 0x81000 + 4 * index, BASE + len(mapped))
            mapped.extend(path.read_bytes())
        if scenario:
            scenario.prepare(app, boot, mapped)
        if BASE + len(mapped) >= (0x5000000 if campaign_audio else 0x6000000):
            raise ValueError("XM data overlaps guest buffers")
    elif samples:
        ini = configparser.ConfigParser(inline_comment_prefixes=(";",))
        ini.read(child(app, "siege.ini"), encoding="latin1")
        for index, key in enumerate(("musicvol", "soundvol", "mixrate", "mixtype")):
            address = (0x4b978c, 0x4b9780, 0x4b9778, 0x4b9770)[index]
            assert string(address - BASE).lower() == key.encode()
            value = ini.getint("options", key, fallback=-1)
            struct.pack_into("<II", boot, 0x80020 + 8 * index, address, value & 0xffffffff)
        for index, path in enumerate(samples):
            if path.name.lower() in ("opclick.wav", "ok.smp"):
                slot = 0x80010 if path.name.lower() == "opclick.wav" else 0x80014
                struct.pack_into("<I", boot, slot, index + 1)
            data = path.read_bytes()
            address = BASE + len(mapped)
            name = ("SFX\\" + path.name).encode()
            if len(name) >= 56 or index >= 512 or address + len(data) >= 0x2000000:
                raise ValueError("Unexpected sample fixture")
            struct.pack_into("<II56s", boot, 0x81000 + index * 64, address, address, name)
            mapped.extend(data)
    elif mixer:
        if len(mixer) > 0x10000:
            raise ValueError("Mixer inputs overlap dispatch scratch")
        boot[0x80000:0x80000 + len(mixer)] = mixer
    elif video:
        struct.pack_into("<4I", boot, 0x80000, BASE + len(mapped), len(video), BASE + len(mapped), 0x41)
        mapped.extend(video)
    elif assets:
        gfx = child(app, "gfx")
        palette = child(gfx, "logo.col").read_bytes()
        if len(palette) != 768:
            raise ValueError("wrong LOGO.COL length")
        mapped.extend(palette)
        mapped.extend(child(gfx, "logo.bim").read_bytes())
    else:
        data = child(app, "data")
        for name in ["missions.ini", "gmaps0.ai", "mapt.000", "mapo.000", "mapl.000",
                     "mapovl.000", "mapct.000", "mapcx.000", "mapcy.000"]:
            content = child(data, name).read_bytes()
            mapped.extend(struct.pack("<I", len(content)) + content)
    if maps:
        gfx = child(app, "gfx")
        for stem, address, limit in [("newfont", 0x1a0000, 0x1b0000),
                                     ("leglog", 0x1b0000, 0x200000),
                                     ("cholog", 0x300000, 0x350000)]:
            palette = child(gfx, stem + ".col").read_bytes()
            bank = child(gfx, stem + ".bim").read_bytes()
            if len(palette) != 768 or address + len(palette) + len(bank) > limit:
                raise ValueError(f"unexpected {stem} asset size")
            boot[address - LOAD:address - LOAD + len(palette) + len(bank)] = palette + bank
        # CRT text mode translates CRLF before the original fscanf reads the stream.
        text = child(data, "gametext.txt").read_bytes().replace(b"\r\n", b"\n")
        if len(text) > 0x8000 or len(text.splitlines()) > 1024 or any(
                not row or len(row) >= 80 for row in text.splitlines()):
            raise ValueError("unsupported GameText fixture")
        struct.pack_into("<IIII", boot, 0x82000, 0x183000, len(text), 0x183000, 0x41)
        boot[0x83000:0x83000 + len(text)] = text
        struct.pack_into("<I", boot, 0x8000c, language)
        if language:
            alternate = child(data, "jivtext.txt").read_bytes().replace(b"\r\n", b"\n")
            if len(alternate) >= 0x4000 or len(text) > 0x4000:
                raise ValueError("Overlapping translated text fixture")
            struct.pack_into("<IIII", boot, 0x82040, 0x187000, len(alternate), 0x187000, 0x41)
            boot[0x87000:0x87000 + len(alternate)] = alternate
        cursor = 0x90000
        for index, number in enumerate([*maps, -2]):
            struct.pack_into("<i", boot, 0x81000 + index * 4, number)
            if number == -2:
                break
            for layer, size in [("MAPT", 32768), ("MAPL", 16384), ("MAPO", 16384),
                                ("MAPOVL", 32768), ("MAPCX", 6000), ("MAPCY", 6000),
                                ("MAPCT", 3000)]:
                name = f"{layer}.{number:03d}"
                content = child(data, name).read_bytes()
                if len(content) != size:
                    raise ValueError(f"unexpected {name} length")
                struct.pack_into("<24sII", boot, cursor, ("DATA\x5c" + name).encode(),
                                 len(content), BASE + len(mapped))
                mapped.extend(content)
                cursor += 32
        # Supply the profile reads for the stock campaign sections.
        filename = "jivmis.ini" if language else "Missions.ini"
        ini = child(data, filename).read_bytes()
        struct.pack_into("<24sII", boot, cursor, ("C:\\data\\" + filename).encode(), 0, 0)
        cursor += 32
        request = 0x81000 + (len(maps) + 1) * 4
        for side, letter in enumerate(("G", "B"), 1):
            for mission in range(1, 17):
                section = f"{letter}Mission {mission}".encode()
                struct.pack_into("<I", boot, request, side << 16 | mission)
                request += 4
                if mission == 16:
                    # No such campaign section. Serve the caller's default.
                    if b"[" + section + b"]" in ini:
                        raise ValueError("Unexpected mission 16")
                    struct.pack_into("<24sII", boot, cursor, section, 0, 0)
                    cursor += 32
                    continue
                body = ini.split(b"[" + section + b"]", 1)[1].split(b"[", 1)[0]
                values = []
                for key in (b"Map", b"Difficulty", b"Terrain", b"RuinType", b"RuinX", b"RuinY"):
                    matches = re.findall(rb"(?m)^" + key + rb"=(\d+)", body)
                    if not matches and key.startswith(b"Ruin"):
                        values.append(0)
                    else:
                        value, = matches
                        values.append(int(value))
                struct.pack_into("<24sII", boot, cursor, section, BASE + len(mapped), 0)
                mapped.extend(struct.pack("<6I", *values))
                for line in range(1, 9):
                    key = f"Brief{line}=".encode()
                    entries = [row[len(key):] for row in body.splitlines() if row.startswith(key)]
                    value, = entries or [b""]
                    mapped.extend(struct.pack("<60s", value.strip(b" \t")[:58]))
                cursor += 32
        struct.pack_into("<i", boot, request, -1)
    magic, flags = 0x1badb002, 0x10000
    end = BASE + len(mapped)
    struct.pack_into("<8I", boot, 0, magic, flags, -magic-flags & 0xffffffff,
                     LOAD, LOAD, end, end, LOAD + 32)
    return boot + mapped


def run(app, trap=False, maps=None, assets=False, mixer=None, samples=None, xm=None, tracker=False,
        soundtrack=False, positions=None, scenario=None, language=0, *, output=None):
    """Return the trace or append it to an open binary file in bounded memory."""
    with tempfile.TemporaryDirectory() as directory:
        tmp = Path(directory)
        kernel = tmp / "probe.multiboot"
        payload = image(app, tmp, trap, maps, assets, mixer=mixer, samples=samples, xm=xm, tracker=tracker, soundtrack=soundtrack, positions=positions, scenario=scenario, language=language)
        # trace_buffer.inc keeps large byte-for-byte comparisons practical.
        # The original debug port is also usable without a file-backed VM.
        buffered = getattr(scenario, "buffered_trace", None)
        if maps:
            buffered = (0x4000000, 256)
        elif xm:
            buffered = (0x8000000, 384)  # XM heap can reach 0x7f00000
        shared = buffered and os.environ.get("LEGION_PROBE_STDIO") != "1"
        memory = []
        if buffered:
            if any(payload[0xfff0:0xfff8]):
                raise ValueError("trace cursor overlaps fixture")
            if shared:
                start, mib = buffered
                end = mib << 20
                if not LOAD + len(payload) <= start < end:
                    raise ValueError("trace region overlaps multiboot payload or exceeds RAM")
                struct.pack_into("<II", payload, 0xfff0, start, end)
                ram = tmp / "ram"
                path = str(ram).replace(",", ",,")
                memory = ["-m", str(mib), "-object",
                          f"memory-backend-file,id=ram,size={mib}M,mem-path={path},share=on",
                          "-machine", "memory-backend=ram"]
        kernel.write_bytes(payload)
        direct = output is not None and not shared
        if direct:
            output.flush()
            origin = output.tell()
        result = subprocess.run(["qemu-system-i386", "-accel", "tcg", "-display", "none",
                                 "-no-reboot", "-serial", "none", "-monitor", "none",
                                 "-debugcon", "stdio", "-device", "isa-debug-exit,iobase=0xf4,iosize=1",
                                 *memory, "-kernel", kernel], stdout=output if direct else subprocess.PIPE,
                                timeout=max(600 if tracker or (buffered and not shared) else 0,
                                            getattr(scenario, "timeout", 150)))
        if result.returncode != (7 if trap else 3):
            if direct:
                length = output.tell() - origin
                output.seek(origin + max(0, length - 100))
                raise RuntimeError((result.returncode, length, output.read(100)))
            raise RuntimeError((result.returncode, len(result.stdout), result.stdout[-100:]))
        if shared:
            cursor, = struct.unpack("<I", result.stdout)
            if not start <= cursor <= end:
                raise ValueError("invalid QEMU trace cursor")
            with ram.open("rb") as file:
                file.seek(start)
                if output is not None:
                    # A complete window replay exceeds two GiB. Only copy
                    # bytes actually emitted, never guest RAM past the cursor.
                    remaining = cursor - start
                    while remaining:
                        chunk = file.read(min(remaining, 1024 * 1024))
                        if not chunk:
                            raise ValueError("truncated QEMU trace")
                        output.write(chunk)
                        remaining -= len(chunk)
                    return
                trace = file.read(cursor - start)
            if len(trace) != cursor - start:
                raise ValueError("truncated QEMU trace")
            return trace
        return result.stdout


if __name__ == "__main__":
    app = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / "gamedata"
    reference = run(app)
    if len(reference) != 10240 or run(app, True) != reference[:2048] + b"unhandled KERNEL32.dll!GetTickCount":
        sys.exit("unexpected QEMU trace or import trap")
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "rng.bin"
        path.write_bytes(reference)
        subprocess.run([sys.argv[1], "--verify-diff", path], check=True)
