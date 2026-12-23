TEST = "check-player-controls"
MUTANTS = [
    ("owner", "building_controls.cpp", "if (own && I(m.x) >= 4", "if (own && I(m.x) > 4"),
    ("edge", "building_controls.cpp", "I(m.y) >= bottom + 7", "I(m.y) > bottom + 7"),
    ("repair", "building_controls.cpp", "b.u32(0x5c) == 0", "b.u32(0x5c) == 1"),
    ("primary", "building_controls.cpp", "if (primary) {", "if (!primary) {"),
    ("mark", "building_controls.cpp", "mark_rectangle(b.i16(0x18), b.i16(0x18)", "mark_rectangle(b.i16(0x18), b.i16(0x1c)"),
    ("notice", "building_controls.cpp", "hp < max/4", "hp <= max/4"),
    ("number", "building_controls.cpp", "rows[]{160, 162, 161, 163}", "rows[]{160, 161, 162, 163}"),
    ("cancel", "building_controls.cpp", "control_command(c, 10, id, 4)", "control_command(c, 10, id, 2)"),
    ("aim", "building_controls.cpp", "u.set16(0x66c, 90)", "u.set16(0x66c, 91)"),
    ("missile", "building_controls.cpp", "effect.set32(0x68, target.first)", "effect.set32(0x68, target.first + 1)"),
    ("power", "building_controls.cpp", "I(r.field_763380.at(team)) >", "I(r.field_763380.at(team)) >="),
    ("stock", "building_controls.cpp", "--r.field_71b330.at(team)", "++r.field_71b330.at(team)"),
    ("missile exit", "building_controls.cpp", "y >= 386 && y < 396", "y > 386 && y < 396"),
]
