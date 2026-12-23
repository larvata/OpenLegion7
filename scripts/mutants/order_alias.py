TEST = "check-order-alias"
MUTANTS = [
    ("air", "unit_update.cpp", "return c.s.grid_83a4d0[address - 0x83a4d0u];", "return 0;"),
    ("keys", "unit_update.cpp", "address - 0x8564f0u < 0x1000) return 0;",
     "address - 0x8564f0u < 0x1000) return 1;"),
    ("gap", "unit_update.cpp", "address < 0x87a3a0) return 0;", "address < 0x87a3a0) return 1;"),
    ("overlay", "unit_update.cpp", "c.world.layers.ovl[address - 0x84a500u]", "c.world.layers.ovl[address - 0x84a500u + 1]"),
    ("dependency", "unit_update.cpp", "dependencies[address - 0x8532e0u]", "dependencies[address - 0x8532e0u + 1]"),
    ("selector", "unit_update.cpp", "grid_83e4e0.bytes[address - 0x83e4e0u]", "grid_83e4e0.bytes[address - 0x83e4e0u + 1]"),
    ("macro", "mission_step.cpp", "macros[address - 0x6d7990u]", "macros[address - 0x6d7990u + 1]"),
    ("radar", "unit_update.cpp", "grid_85a760[address - 0x85a760u]", "grid_85a760[address - 0x85a760u + 1]"),
    ("fire", "unit_update.cpp", "c.step.fire_852510.bytes[address - 0x852510u]", "c.step.fire_852510.bytes[address - 0x852510u + 1]"),
    ("text", "unit_update.cpp", "c.text.rows[offset / 80][offset % 80]", "c.text.rows[offset / 80][(offset+3) % 80]"),
    ("path", "mission_step.cpp", "s.rows_6e75c0[offset / 0x2ef4].bytes[offset % 0x2ef4]", "s.rows_6e75c0[offset / 0x2ef4].bytes[(offset+3) % 0x2ef4]"),
    ("owner", "unit_update.cpp", "grid_8464f0[address - 0x8464f0u]", "grid_8464f0[address - 0x8464f0u + 1]"),
    ("empty", "mission_step.cpp", "0x4241c2\") != 1 || occupied()", "0x4241c2\") == 1 || occupied()"),
    ("scale", "mission_step.cpp", "x = std::int16_t(std::uint16_t(found) << 5);\n            y = std::int16_t(std::uint16_t(found >> 16) << 5);\n        }\n    }\n    u.set16(0x7e", "x = std::int16_t(std::uint16_t(found) << 4);\n            y = std::int16_t(std::uint16_t(found >> 16) << 5);\n        }\n    }\n    u.set16(0x7e"),
]
