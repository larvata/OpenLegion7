TEST = "check-player-controls"
MUTANTS = [
    ("edge", "player_controls.cpp", "a <= width && b <= height", "a < width && b < height"),
    ("start", "player_controls.cpp", "p.field_4c1dd4 = mx;", "p.field_4c1dd4 = mx + 1;"),
    ("threshold", "player_controls.cpp", "if (dx < 4 && dy < 4)", "if (dx <= 4 && dy <= 4)"),
    ("redraw", "player_controls.cpp", "mark_rectangle(left, top, w, 1)", "mark_rectangle(left, top, w, 2)"),
    ("group", "player_controls.cpp", "u.u16(0x62) == order", "u.u16(0x62) != order"),
    ("shift", "player_controls.cpp", "m.previous_right_8056c0 = 0;", "m.previous_right_8056c0 = 1;"),
    ("edge pair", "player_controls.cpp", "2 * (u.i16(0x666) >> 1)", "u.i16(0x666)"),
    ("rescue", "player_controls.cpp", "if (u.u16(0) == 99) u.set16", "if (u.u16(0) == 98) u.set16"),
    ("building", "player_controls.cpp", "0x2c) ? 0xffff : 0", "0x2c) ? 0 : 0xffff"),
    ("click", "player_controls.cpp", "    left = u.i16(0x65e) + u.i16(0x662) / 8", "    left = u.i16(0x65e) + u.i16(0x662) / 4"),
    ("owner", "player_controls.cpp", "21, u.i16(0), 0, 0, 0", "21, u.i16(0), 1, 0, 0"),
    ("indoor", "player_controls.cpp", "350, 500, 420", "350, 500, 410"),
    ("name", "player_controls.cpp", "post_status(c.s, data, 80)", "post_status(c.s, data, 81)"),
    ("recall", "player_controls.cpp", "int(m.field_67fdbc) - 2", "int(m.field_67fdbc) - 1"),
]
