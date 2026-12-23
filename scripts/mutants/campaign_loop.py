TEST = "check-campaign-loop"
MUTANTS = [
    ("motion", "ground_motion.cpp", "velocity(offset + 32)", "velocity(offset + 32) + 1"),
    ("sprite", "emplacement.cpp", "b.u32(0xc4) - 12", "b.u32(0xc4) - 11"),
    ("high index", "mission_step.cpp", "world.update(std::int16_t(s.field_6df0f8), &context);",
     "world.last = std::int16_t(s.field_804310); world.update(std::int16_t(s.field_6df0f8), &context);"),
    ("pair", "battlefield.cpp", "r.span_level[i & ~1]", "r.span_level[i]"),
    ("radar", "mission_step.cpp", "world.teams.bytes[std::size_t(team)];", "world.tables.initial_teams.bytes[std::size_t(team)];"),
]
