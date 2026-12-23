TEST = "check-player-chat"
MUTANTS = [
    ("owner", "player_controls.cpp", "&& b.i32(0)) p.field_859524", "&& !b.i32(0)) p.field_859524"),
    ("delay", "player_controls.cpp", "I(p.field_4e0d3c) < 40", "I(p.field_4e0d3c) <= 40"),
    ("repeat", "player_controls.cpp", "p.field_4e1654 -= 4", "p.field_4e1654 -= 3"),
    ("filter", "player_controls.cpp", "I(recipient) > I(s.field_803c40)", "I(recipient) >= I(s.field_803c40)"),
    ("key", "player_controls.cpp", "code <= 53", "code < 53"),
    ("limit", "player_controls.cpp", "length < 22", "length < 21"),
    ("delete", "player_controls.cpp", "if (length) --length;", "if (length > 1) --length;"),
    ("caret", "player_controls.cpp", "line.at(length) = '-';", "line.at(length) = '+';"),
    ("recipient", "player_controls.cpp", "format_row(c.text, 188)", "format_row(c.text, 187)"),
    ("ascii", "player_controls.cpp", "line[i] += 32;", "line[i] += 31;"),
    ("fog", "player_controls.cpp", "grid.grid_672d80.fill(255);", "grid.grid_672d80.fill(1);"),
    ("sender", "player_controls.cpp", "order.bytes[29] =", "order.bytes[28] ="),
    ("empty", "player_controls.cpp", "if (!n) return;", "if (n == 1) return;"),
]
