TEST = "check-removal"
MUTANTS = [
    ("selection", "removal.cpp", "r.field_6df160[0];", "r.field_6df160[1];"),
    ("tail", "removal.cpp", "12 * i + j, false", "12 * i + j, true"),
    ("count", "removal.cpp", "u.u16(2) <= 1", "u.u16(2) < 1"),
    ("follower", "removal.cpp", "entry.bytes[0x38] = 2", "entry.bytes[0x38] = 3"),
    ("links", "removal.cpp", "node(same).set32(4, entry.u32(4))", "node(same).set32(4, 0)"),
    ("reserved", "removal.cpp", "reserved == id", "reserved == id + 1"),
    ("partner", "removal.cpp", "v.set16(0x684, 0)", "v.set16(0x684, 1)"),
    ("air", "removal.cpp", "air == id + 1", "air == id"),
    ("cooldown", "removal.cpp", "s.field_803c48) + 10", "s.field_803c48) + 9"),
    ("owner", "removal.cpp", "s.field_6df1b0.u16(2 * team - 0x70)", "0"),
    ("crater", "removal.cpp", "tile(at) > 0x824", "tile(at) >= 0x824"),
    ("pieces", "removal.cpp", "pieces *= 2", "pieces += 2"),
    ("command", "removal.cpp", "order, 11,", "order, 12,"),
    ("alert", "removal.cpp", "level) + 48", "level) + 49"),
    ("respawn", "removal.cpp", "c.step.field_4b6528 & 1) + 1", "c.step.field_4b6528 & 1) + 0"),
]
