TEST = "check-repair"
MUTANTS = [
    ("stride", "mission_step.cpp", "i += 8) {\n            if (std::size_t(i)", "i += 7) {\n            if (std::size_t(i)"),
    ("entry", "mission_step.cpp", "vehicle ? 10 : 1", "vehicle ? 30 : 4"),
    ("debit", "mission_step.cpp", "vehicle ? 30 : 4", "vehicle ? 29 : 3"),
    ("edge", "mission_step.cpp", "b.u32(0x24) + !vehicle", "b.u32(0x24) + vehicle"),
    ("tag", "mission_step.cpp", "u.i16(0x656) >= 900", "u.i16(0x656) > 900"),
    ("order", "mission_step.cpp", "u.i16(0x62) == 3) u.set16", "u.i16(0x62) == 4) u.set16"),
    ("clamp", "mission_step.cpp", "if (u.i32(0x10) > limit)", "if (u.i32(0x10) < limit)"),
]
