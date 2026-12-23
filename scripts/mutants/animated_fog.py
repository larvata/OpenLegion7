TEST = "check-panels"
MUTANTS = [
    ("reduced", "fog.cpp", "auto origin = ", "if (bim::word(bank, dest) == 16) return; auto origin = "),
    ("phase", "fog.cpp", "x + 0x4000", "x + 0x4001"),
    ("offset", "fog.cpp", "dest += 4", "dest += 2"),
    ("transpose", "fog.cpp", "second + u * 160 + v", "second + v * 160 + u"),
    ("tile", "fog.cpp", "(x & 3)", "(x & 2)"),
    ("blend", "fog.cpp", "(a + b) >> 1", "(a + b + 1) >> 1"),
]
