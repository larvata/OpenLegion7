TEST = "check-mission-step"
MUTANTS = [
    ("alias", "mission_step.cpp", "if (std::int32_t(owner) != team) return -1;", "if (std::int32_t(owner) == team) return -1;"),
    ("width", "mission_step.cpp", "std::uint32_t(list.bit_x[345])", "std::uint32_t(0)"),
]
