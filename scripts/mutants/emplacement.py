TEST = "check-emplacement"
MUTANTS = [
    ("limits", "emplacement.cpp", "d <= 34", "d < 34"),
    ("tie", "emplacement.cpp", "d > best", "d >= best"),
    ("vision", "emplacement.cpp", "u.i16(0x654) > 120", "u.i16(0x654) >= 120"),
    ("heading", "emplacement.cpp", "turn(d, angle)", "turn(b.u32(0xc4) - angle, angle)"),
    ("sweep", "emplacement.cpp", "130 + 4", "131 + 4"),
    ("timer", "emplacement.cpp", "b.i32(0x84) > 8", "b.i32(0x84) > 12"),
    ("random", "emplacement.cpp", "c.cursors.main.mask(15)", "c.cursors.effects.mask(15)"),
    ("aim", "emplacement.cpp", "2 * (y / 2 - ty / 2)", "y - ty"),
    ("overflow", "emplacement.cpp", "velocity(w.field_71b230, 0)", "return"),
    ("sound", "emplacement.cpp", "shot.i32(0x10) >> 21", "shot.i32(0x10) >> 20"),
    ("light", "emplacement.cpp", "std::min<unsigned>(254, light)", "std::min<unsigned>(255, light)"),
    ("image", "emplacement.cpp", "px - (side ? 13 : 0)", "px - (side ? 12 : 0)"),
]
