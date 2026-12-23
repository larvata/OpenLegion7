TEST = "check-fragments"
MUTANTS = [
    ("cross", "object_frame.cpp", 'a * 128 + b, "Unknown terrain at 0x45ef72"',
     'a * 128 + b + (a == 128), "Unknown terrain at 0x45ef72"'),
    ("metal", "unit_update.cpp", "return bank_byte(p.metal3);", "return std::uint8_t(p.metal3 >> shift);"),
    ("flag", "unit_update.cpp", "flags[(address - 0x839310) / 4]", "flags[((address - 0x839310) / 4) ^ 1]"),
    ("angle", "object_frame.cpp", "rng.mask(31) * (metal ? 1 : 8)", "rng.mask(31) * (metal ? 1 : 7)"),
    ("delay", "object_frame.cpp", "s.set32(0x58, (index & 7) + 1)", "s.set32(0x58, (index & 3) + 1)"),
    ("slow", "object_frame.cpp", "s.i32(0x88) < 115", "s.i32(0x88) < 116"),
    ("bounce", "object_frame.cpp", "s.u32(0x64) - 0x3000", "s.u32(0x64) - 0x3001"),
    ("velocity", "object_frame.cpp", "s.u32(first ? 0x44 : 0x40)", "s.u32(first ? 0x40 : 0x44)"),
    ("child", "object_frame.cpp", "first ? 9 : 8", "first ? 9 : 7"),
    ("trail", "object_frame.cpp", "trail && detail == 3", "trail && detail == 2"),
    ("height", "object_frame.cpp", "submit(y - (s.i32(0x5c) >> 13) - 1)", "submit(y - (s.i32(0x5c) >> 13))"),
    ("bank", "object_frame.cpp", "p.frag1, p.frag2", "p.frag2, p.frag1"),
    ("burn", "object_frame.cpp", "field_6df3b0 & 12", "field_6df3b0 & 8"),
    ("image", "object_frame.cpp", "image += 56 + 24", "image += 55 + 24"),
]
