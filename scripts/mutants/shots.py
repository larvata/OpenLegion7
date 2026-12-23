TEST = "check-shots"
MUTANTS = [
    ("laser drift", "weapon.cpp", "o.i32(0x40) / 10", "o.i32(0x40) / 11"),
    ("laser impact", "weapon.cpp", "(w.random.draw() & 3) == 1", "(w.random.draw() & 3) == 2"),
    ("octant", "weapon.cpp", "((angle >> 4) - 1)", "((angle >> 4) + 1)"),
    ("ray", "weapon.cpp", "0, 16, 59", "0, 15, 59"),
    ("acceleration", "weapon.cpp", "o.i32(0x88) > 126", "o.i32(0x88) > 136"),
    ("reuse", "projectile.cpp", "if (o.i32(4) != 41) burst(c, x, y);\n        c.s.reset", "if (kind != 41) burst(c, x, y);\n        c.s.reset"),
    ("indoor", "weapon.cpp", "w.mission.terrain == 3", "w.mission.terrain != 3"),
    ("trail", "weapon.cpp", "!(o.u32(0x88) & 1)", "!(o.u32(0x88) & 2)"),
    ("crater", "removal.cpp", "from_unit ? value : choice", "from_unit ? value : value"),
    ("flash", "weapon.cpp", "o.i32(0x60) - 16", "o.i32(0x60) - 15"),
    ("spiral", "weapon.cpp", "o.u32(0x58) + 6", "o.u32(0x58) + 7"),
    ("colour", "weapon.cpp", "queue.animation7(c.panels.bang1", "queue.animation(c.panels.bang1"),
    ("missile", "weapon.cpp", "c.panels.rocket, ((angle >> 3) + 9)", "c.panels.rocket, ((angle >> 3) + 8)"),
    ("radius", "weapon.cpp", "o.u32(0x40) + 0xc000", "o.u32(0x40) + 0xb000"),
]
