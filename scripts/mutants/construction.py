TEST = "check-orders-loop"
MUTANTS = [
    ("mobile", "mission_step.cpp", "std::int16_t(x - 2), std::int16_t(y - 1)) != -1", "std::int16_t(x - 1), std::int16_t(y - 1)) != -1"),
    ("terrain", "buildings.cpp", "s.field_4adb30 == 1 ? layers.l.at(cell) : s.grid_8352f0.at(cell)", "layers.l.at(cell)"),
    ("rally", "building_controls.cpp", "I(s.field_7168ce) + (I(s.input.x) >> 5)", "I(s.field_7168ce) + (I(s.input.x) >> 5) + 1"),
    ("pause", "building_controls.cpp", "if (action == 2) return control_command(c, 9, id, 4)", "if (action == 2) return control_command(c, 9, id, 0)"),
    ("owner", "buildings.cpp", "owner = std::uint8_t(team);", "owner = 0;"),
]
