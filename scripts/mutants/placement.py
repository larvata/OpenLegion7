TEST = "check-player-controls"
MUTANTS = [
    ("diagonal", "placement.cpp", "128 + y+i) & 1", "128 + y+j) & 1"),
    ("wall", "placement.cpp", "wall ? 10 : 5", "wall ? 2 : 5"),
    ("ground", "placement.cpp", "grid_8352f0.at(cell) != 1", "grid_8352f0.at(cell) > 2"),
    ("occupant", "placement.cpp", "if (tile(i, j) != -1 && grid.coordinate_types", "if (false && grid.coordinate_types"),
    ("tiles", "placement.cpp", "tile < 0x1088", "tile < 0x1087"),
    ("repeat", "placement.cpp", "const bool repeat = type == 6", "const bool repeat = type == 7"),
    ("cursor", "placement.cpp", "case 3: p.field_6dd230 = 3", "case 3: p.field_6dd230 = 4"),
    ("radar", "placement.cpp", "rx <= 128", "rx < 128"),
    ("marker", "placement.cpp", "draw(false, valid)", "draw(false, !valid)"),
    ("preview", "draw_list.cpp", "commands[count - 1].set16(24, 2)", "commands[count - 1].set16(24, 1)"),
    ("release", "placement.cpp", "if (!m.left && m.previous_left && valid)", "if (!m.left && m.previous_left)"),
    ("status", "placement.cpp", "constexpr char prefix[] = \"Constructing \"", "constexpr char prefix[] = \"Constructing!\""),
    ("clear", "placement.cpp", "s.field_4b5b40 = 15", "s.field_4b5b40 = 14"),
    ("redraw", "placement.cpp", "I(p.field_4c1dd0), width, height", "I(p.field_4c1dd0), width+1, height"),
]
