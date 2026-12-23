TEST = "check-orders-loop"
MUTANTS = [
    ("hand", "mission_step.cpp", "step.field_9e2574 = player;", "step.field_9e2574 = player + 1;"),
    ("cursor", "mission_step.cpp", "s.input.x - 0xf),", "s.input.x - 0xe),"),
    ("placement", "mission_step.cpp", "std::uint16_t(v + 0x384)", "std::uint16_t(v + 0x385)"),
]
