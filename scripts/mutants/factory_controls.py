TEST = "check-player-controls"
MUTANTS = [
    ("pages", "building_controls.cpp", "if (n >= 8)", "if (n >= 7)"),
    ("slide", "building_controls.cpp", "std::min(50,", "std::min(49,"),
    ("busy", "building_controls.cpp", "if (idle && idle == total)", "if (idle && total)"),
    ("speed", "building_controls.cpp", "std::min(2, idle)", "std::min(1, idle)"),
    ("redirect", "building_controls.cpp", "999, 999, I(x), I(y)", "999, 999, I(x+1), I(y)"),
    ("quantity", "building_controls.cpp", "1 << p.field_4e146c", "2 << p.field_4e146c"),
    ("icon", "building_controls.cpp", "digits[]{29, 30, 32, 36}", "digits[]{29, 30, 32, 35}"),
    ("jam", "building_controls.cpp", "c.world.field_6df3b0 & 3", "c.world.field_6df3b0 & 1"),
    ("discount", "building_controls.cpp", "cost / 2 : cost", "cost / 3 : cost"),
    ("cap", "building_controls.cpp", "if (rank >= 5)", "if (rank >= 4)"),
    ("cash", "building_controls.cpp", "r.field_834a00.at(team)) < cost", "r.field_834a00.at(team)) < -cost"),
    ("header", "building_controls.cpp", "const bool header = y < top + 8", "const bool header = y < top + 1"),
    ("command", "building_controls.cpp", "control_command(c, 9, id, 0)", "control_command(c, 9, id, 1)"),
    ("independent", "building_controls.cpp", "if (type <= 13) factory", "if (type <= 19) factory"),
    ("units", "building_controls.cpp", "> 180 / I(s.field_834f88)", ">= 180 / I(s.field_834f88)"),
]
