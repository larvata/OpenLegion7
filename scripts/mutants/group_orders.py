TEST = "check-group-orders"
MUTANTS = [
    ("empty", "unit_update.cpp", "return messages.i32(index);", "return std::int32_t(0);"),
    ("reverse", "unit_update.cpp", "return messages.i32(index);", "return messages.i32(index ^ 4);"),
    ("shift", "unit_update.cpp", "position(0x18) >> 21", "position(0x18) >> 20"),
    ("leader", "player_controls.cpp", "find_good_dest(s, w, index, x, y)", "find_good_dest(s, w, I(index == 799 ? s.field_858514 : index), x, y)"),
    ("cursor", "player_controls.cpp", "result = kind == 17 &&", "result = kind == 18 &&"),
    ("center", "player_controls.cpp", "const auto x = coordinate(0x18,", "const auto x = coordinate(0x1c,"),
    ("reservation", "player_controls.cpp", "return c.step.field_9014a0[cell];", "return c.step.field_9014a0[cell + 1];"),
    ("weapon", "player_controls.cpp", "c.step.field_9014a0[cell] = value;", "c.step.field_9014a0[cell] = 0;"),
    ("formation", "player_controls.cpp", "if (terrain_byte(c, cell,", "if (cell < 0 || terrain_byte(c, cell,"),
]
