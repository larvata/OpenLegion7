TEST = "check-focus-restore"
MUTANTS = [
    ("minimized", "mission_step.cpp", "!step.active_4aea54 || step.inactive_4aea50", "!step.active_4aea54"),
    ("inhibit", "mission_step.cpp", "display.inhibit_9e2570 != 1", "display.inhibit_9e2570 == 0"),
    ("elapsed", "mission_step.cpp", "step.field_71b5f4 = 1;", "step.field_71b5f4 = 2;"),
    ("baseline", "mission_step.cpp", "loop.baseline = events.ticks();\n    s.field_6df0f8", "loop.baseline = events.ticks() + 1;\n    s.field_6df0f8"),
    ("palette", "mission_palette.cpp", "const bool first = terrain == 2", "const bool first = terrain == 1"),
    ("scale", "mission_palette.cpp", "byte <<= 2;", "byte <<= 1;"),
]
