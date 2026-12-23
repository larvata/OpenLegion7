TEST = "check-language"
MUTANTS = [
    ("chord", "game_text.cpp", "!keys[0x17] || ", ""),
    ("held", "game_text.cpp", "language = 1;", "if (language) return false;\n    language = 1;"),
    ("suffix", "game_text.cpp", "constexpr char fallback[]", "rows = {};\n    constexpr char fallback[]"),
    ("slot", "game_text.cpp", "row.set16(0x24, 2);", "row.set16(0x24, 1);"),
    ("mission", "game_text.cpp", 'return "jivmis.ini"', 'return "Missions.ini"'),
]
