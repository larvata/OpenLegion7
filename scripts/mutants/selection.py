# S80..85 in check-mission-step. Each change must alter a captured byte.
MUTANTS = [
    ("width", "mission_step.cpp", "right - x - 15", "right - x - 14"),
    ("high", "mission_step.cpp", "high ? 6 : low ? 12 : 10", "high ? 7 : low ? 12 : 10"),
    ("low", "mission_step.cpp", "high ? 0x35 : low ? 0x10 : 0x36", "high ? 0x35 : low ? 0x11 : 0x36"),
    ("owner", "mission_step.cpp", "if (u.i16(0) == 0x63) u.set16(0, s.field_668ccc);", ""),
    ("enemy", "mission_step.cpp", 'own ? "%s" : format_row(context.text, 291)', 'own ? "%s" : "%s"'),
    ("narrow", "mission_step.cpp", "if (b.i32(0x20) > 2) draw", "if (b.i32(0x20) >= 2) draw"),
    ("repair", "mission_step.cpp", "const auto px = frame.right - 72", "const auto px = frame.right - 71"),
]
