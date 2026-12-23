TEST = "check-effect-motion"
MUTANTS = [
    ("life", "object_frame.cpp", "0x45bcd0 ? 28", "0x45bcd0 ? 27"),
    ("debris", "object_frame.cpp", "rng.mask(255) * 4", "rng.mask(127) * 4"),
    ("speed", "object_frame.cpp", "s.i32(0x40) / 32", "(s.i32(0x40) >> 5)"),
    ("jump", "object_frame.cpp", "s.u32(0x60) - 0x2000", "s.u32(0x60) - 0x1000"),
    ("stop", "object_frame.cpp", "== 30) divisor = 3", "== 30) divisor = 2"),
    ("delay", "object_frame.cpp", "s.i32(0x58) < 30", "s.i32(0x58) < 36"),
    ("explosion delay", "object_frame.cpp", "slot.u32(0x40) - delta", "slot.u32(0x40) - delta - 1"),
    ("explosion offset", "object_frame.cpp", "x - 48, y - 184", "x - 48, y - 183"),
    ("timer", "object_frame.cpp", "slot.i32(0x88) < 0) release(i);\n            break;", "slot.i32(0x88) < -4) release(i);\n            break;"),
    ("splash", "object_frame.cpp", "x + origin_x - 8, y + origin_y - 8", "x + origin_x - 9, y + origin_y - 8"),
    ("burst", "object_frame.cpp", "burst(*frame, slot.i16(0x12),", "burst(*frame, slot.i16(0x12) + 1,"),
]
