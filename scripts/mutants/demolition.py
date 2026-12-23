TEST = "check-demolition"
MUTANTS = [
    ("wall", "demolition.cpp", "before + 0x15", "before + 0x14"),
    ("junction", "demolition.cpp", "0xd43,0xd45", "0xd44,0xd45"),
    ("holes", "demolition.cpp", "part(i, j) != -1", "part(i, j) != -2"),
    ("indoor", "demolition.cpp", "0xb7 + (pick & 1)", "0xb7 + (pick & 2)"),
    ("light", "demolition.cpp", "dim(c.world, cell);", "if (false) dim(c.world, cell);"),
    ("radar", "demolition.cpp", "if (kind != 14) unmark", "if (kind != 13) unmark"),
    ("wreck", "demolition.cpp", "const bool odd = (y + n)", "const bool odd = (x + n)"),
    ("representative", "demolition.cpp", "i != id && other.i32(0)", "i == id && other.i32(0)"),
    ("notification", "mission_step.cpp", "base ? 240 : 300", "base ? 241 : 300"),
    ("alert", "demolition.cpp", "== team ? 0 : 2", "== team ? 2 : 0"),
    ("cooldown", "demolition.cpp", "s.field_803c48) + 10", "s.field_803c48) + 9"),
    ("post-clear", "demolition.cpp", "b.i32(4) ? 4 : 61", "kind ? 4 : 61"),
    ("fragment", "demolition.cpp", "px = x + int(random.mask(63)) - 32;", "px = x + int(random.mask(63)) - 31;"),
    ("command", "demolition.cpp", "order.set16(2, 0xffff)", "order.set16(2, 0xfffe)"),
]
