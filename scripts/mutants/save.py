TEST = "check-save"
MUTANTS = [
    ("bits", "save_game.cpp", "group[0] |= 1u << bit", "group[0] |= 1u << (7 - bit)"),
    ("dictionary", "save_game.cpp", "(a << 7) ^ b", "(a << 7) | b"),
    ("label", "save_game.cpp", "std::min<std::size_t>(19, title.size())", "std::min<std::size_t>(20, title.size())"),
    ("inclusive", "save_game.cpp", "i <= last", "i < last"),
    ("effect", "save_game.cpp", "0x10, 0x98, 12", "0x10, 0x98, 8"),
    ("four", "save_game.cpp", "field_71b5e0.begin(), 4", "field_71b5e0.begin(), 3"),
    ("repeat", "save_game.cpp", "write_bytes(*raw, bytes(field));",
     "if (field.address != 0x6df3b0) write_bytes(*raw, bytes(field));"),
]
