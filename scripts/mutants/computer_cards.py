TEST = "check-computer-cards"
MUTANTS = [
    ("scores", "mission_step.cpp", "const auto& a = card_row(world, previous);", "const auto& a = card_row(world, pick);"),
    ("ties", "mission_step.cpp", "std::int8_t(a.bytes[7]) > std::int8_t(b.bytes[6])", "std::int8_t(a.bytes[7]) >= std::int8_t(b.bytes[6])"),
    ("cooldown", "mission_step.cpp", "s.reset.counters_40f5f6[4].at(std::size_t(team))) > 0", "s.reset.counters_40f5f6[4].at(std::size_t(team))) > 1"),
    ("threshold", "mission_step.cpp", "if (scaled < 100) return -1;", "if (scaled <= 100) return -1;"),
    ("cash", "mission_step.cpp", "(16 + 4 * headquarters) * 125", "(16 + 4 * headquarters) * 126"),
    ("ratio", "mission_step.cpp", "ratio >= 0xa0000 ? 0x17", "ratio > 0xa0000 ? 0x17"),
    ("clear", "mission_step.cpp", "for (auto& row : s.rows_875170) row.set32(8, 0)", "for (auto& row : s.rows_875170) row.set32(8, 1)"),
    ("headquarters", "mission_step.cpp", "(kind == 13 && chain == 9)", "(kind == 13 && chain == 5)"),
    ("slot", "mission_step.cpp", "std::uint16_t(card + 0x384) | std::uint16_t(slot << 12)", "std::uint16_t(card + 0x384) | std::uint16_t(slot << 11)"),
    ("next", "mission_step.cpp", "s.field_875160.at(std::size_t(team)) = 0xfff6;", "s.field_875160.at(std::size_t(team)) = 0xfff7;"),
]
