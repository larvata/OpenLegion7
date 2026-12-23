"""Stage Siege.ini import responses and reproducible single-player profiles."""
import configparser
import re
import struct

from launch import isolated_data, silent_settings
from probe import child


# CRT seed, GetTickCount, time(NULL), gamespeed, detail, brightness and depth.
# Direct orders and the opening use the same six configurations.
PROFILES = (
    (1, 123456, 0x347a1dca, 3, 1, 64, 1),
    (0, 0, 12345678, 2, 2, 68, 1),
    (42, 0x12345678, 1712272100, 1, 3, 32, 1),
    (0xffffffff, 0xffffff78, 0, 0, 1, 96, 0),
    (0x80001234, 0x40008000, 0x70000000, -1, 2, 42, 0),
    (1171099367, 0x10001, 0x55001231, -2, 3, 90, 0),
)


def startup_settings(app, boot):
    # Import responses only. The original formats the path, requests these
    # names and defaults, seeds its CRT and stores the results itself.
    ini = configparser.ConfigParser(inline_comment_prefixes=(";",), interpolation=None)
    ini.read(child(app, "siege.ini"), encoding="latin1")
    cursor = 0xf7000
    for section, fields in (
            ("debug", (("WinDirect", 0), ("SingleBuffer", 0), ("FullScreen", 2), ("UseSound", 1))),
            ("options", (("gamespeed", 1), ("detail", 3), ("musicvol", 64), ("soundvol", 128),
                         ("mixrate", 22050), ("mixtype", 1), ("brightness", 64), ("depth", 0),
                         ("res", 0)))):
        for key, default in fields:
            value = ini.getint(section, key, fallback=None)
            struct.pack_into("<8s24sIII", boot, cursor, section.encode(), key.encode(),
                             default, value is not None, (value or 0) & 0xffffffff)
            cursor += 48
    name = ini.get("options", "name", fallback=None)
    struct.pack_into("<I256s", boot, 0xf7300, name is not None, (name or "").encode("latin1")[:255])


def write_settings(original, app, params):
    _, ini = isolated_data(original, app)
    raw = silent_settings(original)
    for key, value in zip((b"gamespeed", b"detail", b"brightness", b"depth"), params[3:]):
        raw, count = re.subn(rb"(?im)^" + key + rb"=-?\d+", key + b"=" + str(value).encode(), raw)
        if count != 1:
            raise ValueError(f"Missing or repeated {key!r}")
    if params == PROFILES[0]:
        # Distinguish the two 64s in the installed file and preserve case.
        for key, value in ((b"musicvol", b"32"), (b"soundvol", b"96"), (b"name", b"NoVa 7")):
            raw, count = re.subn(rb"(?im)^" + key + rb"=[^\r\n]*", key + b"=" + value, raw)
            if count != 1:
                raise ValueError(f"Missing or repeated {key!r}")
    elif params == PROFILES[5]:
        # Exercise defaults supplied by the caller in the executable.
        raw = re.sub(rb"(?im)^(?:musicvol|soundvol|mixrate|mixtype|name)=[^\r\n]*", b"", raw)
    ini.write_bytes(raw)
