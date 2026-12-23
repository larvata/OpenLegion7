TEST = "check-jive-orders"
MUTANTS = [
    ("placement", "mission.cpp", "x = (x + p.roll_28 + i) & 63;", "x = (x + p.roll_28 + i + 1) & 63;"),
    ("rules", "mission.cpp", "const auto lines = profile_lines(app, section, options.language);",
     "const auto lines = profile_lines(app, section, 0);"),
    ("briefing", "mission_runtime.cpp", "options.number, options.language);",
     "options.number, 0);"),
    ("cash", "mission.cpp", "s.field_6ccad8 = options.variant == 2 ? 0 : cash;",
     "s.field_6ccad8 = options.variant == 2 || options.language ? 0 : cash;"),
]
