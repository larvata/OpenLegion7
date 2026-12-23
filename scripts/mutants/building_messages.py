TEST = "check-mission-step"
MUTANTS = [
    ("receiver", "mission_step.cpp", "handler == 0x445bab ? 0x5c : 0x68", "handler == 0x445bab ? 0x68 : 0x5c"),
    ("sign", "mission_step.cpp", "0x5c : 0x68, std::uint32_t(std::int32_t(word(6)))", "0x5c : 0x68, std::uint16_t(word(6))"),
    ("cancel", "mission_step.cpp", "handler == 0x445bd0 && !word(6)", "handler == 0x445c1a && !word(6)"),
]
