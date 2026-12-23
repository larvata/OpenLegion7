TEST = "check-overrun"
MUTANTS = [
    ("moving", "unit_update.cpp", "if (u.u32(0x2c) || u.u32(0x30)) {", "if (u.u32(0x2c)) {"),
    ("distance", "unit_update.cpp", "pixels(u, v) <= 30", "pixels(u, v) < 30"),
    ("center", "unit_update.cpp", "crush(grid[cell], false)", "crush(grid[cell], true)"),
    ("armor", "unit_update.cpp", "!w.tables.units.at(v.u16(2)).i16(0x1c) && (!check", "w.tables.units.at(v.u16(2)).i16(0x1c) && (!check"),
    ("damage", "unit_update.cpp", "w.tables.units[9].i16(0xa) - 10", "w.tables.units[9].i16(0xa) - 9"),
    ("nearby", "unit_update.cpp", "x + 2) && !enemy", "x + 1) && !enemy"),
    ("fade", "unit_update.cpp", "tick * (1 + int(enemy))", "tick"),
    ("damage-fade", "unit_update.cpp", "u.i16(0x14) / 3 * 65536 >=", "u.i16(0x14) / 3 * 65536 >"),
    ("mine", "unit_update.cpp", "tile == 0x3e5 || tile == 0x3e6", "tile == 0x3e5"),
    ("debris", "unit_update.cpp", "debris[(x + id) & 7]", "debris[x & 7]"),
    ("sound", "unit_update.cpp", "c.world.audio.positional_effect(57,", "c.world.audio.positional_effect(56,"),
    ("mine-audio", "unit_update.cpp", "std::int16_t(32 * x), std::int16_t(32 * y))", "std::int16_t(x), std::int16_t(y))"),
    ("flash", "unit_update.cpp", "w.create(4, 1, std::int16_t(32 * x + 16)", "w.create(4, 1, std::int16_t(32 * x + 15)"),
]
