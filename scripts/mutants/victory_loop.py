TEST = "check-victory-loop"
MUTANTS = [
    ("exit-cell", "mission_step.cpp", "if (left <= x && right >= x && top <= y && bottom >= y) state = 2;",
     "if (left < x && right >= x && top <= y && bottom >= y) state = 2;"),
    ("notice", "mission_step.cpp", "if (timer >= 0xf0) notice(15, 5, 2);", "if (timer > 0xf0) notice(15, 5, 2);"),
    ("advance", "mission_step.cpp", "if (s.field_9e2d84 == 1) ++step.globals.mission_8574f8;",
     "if (s.field_9e2d84 == 1) step.globals.mission_8574f8 += 2;"),
    ("intermission", "mission_flow.cpp", "? 2 : 0", "? 0 : 2"),
]
