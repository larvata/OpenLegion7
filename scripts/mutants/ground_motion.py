TEST = "check-ground-motion"
MUTANTS = [
    ("passes", "ground_motion.cpp", "m.advance() && m.fast", "m.advance() && !m.fast"),
    ("heading", "ground_motion.cpp", "0x3ff000", "0x3f0000"),
    ("signed", "ground_motion.cpp", "std::int32_t((std::int64_t(axis)", "std::uint32_t((std::int64_t(axis)"),
    ("snap", "ground_motion.cpp", "at == 0x34 || u.i16(2) == 19", "at == 0x34"),
    ("arrival", "ground_motion.cpp", "(speed >> 16) >> fast", "(speed >> 16)"),
    ("edge", "ground_motion.cpp", "if (x || (u.i32(0x1c)", "if (!x || (u.i32(0x1c)"),
    ("obstruction", "ground_motion.cpp", "other.i32(0x2c) && !other.i32(0x30)", "other.i32(0x2c) || !other.i32(0x30)"),
    ("indoor", "ground_motion.cpp", "mission.terrain == 3", "mission.terrain == 2"),
]
