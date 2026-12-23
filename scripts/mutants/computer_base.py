TEST = "check-computer-base"
MUTANTS = [
    ("start", "computer_base.cpp", "int x = 7 * rng.mask(15)", "int x = 6 * rng.mask(15)"),
    ("side", "computer_base.cpp", "15 - 2 * pass", "14 - 2 * pass"),
    ("distance", "computer_base.cpp", "field_716640.at(i) + 3", "field_716640.at(i) + 4"),
    ("divide", "computer_base.cpp", "nearest / 1000 + 10", "nearest / 1001 + 10"),
    ("ties", "computer_base.cpp", "if (open && score > best)", "if (open && score >= best)"),
    ("row", "computer_base.cpp", "y += 2;", "y += 3;"),
    ("passes", "computer_base.cpp", "pass < 6", "pass < 7"),
    ("cursor", "computer_base.cpp", "if (!rng.mask(1))", "if (rng.mask(1))"),
    ("choice", "computer_base.cpp", "rng.mask(3) == 2", "rng.mask(3) == 0"),
    ("anchor", "computer_base.cpp", "std::uint16_t(x + 2)", "std::uint16_t(x + 3)"),
    ("tiles", "buildings.cpp", "0x491 + 10*j + i", "0x491 + 9*j + i"),
    ("flag", "buildings.cpp", "(x + width + 1) * 32", "(x + width + 2) * 32"),
    ("refresh", "computer_base.cpp", "field_8564ec = 1", "field_8564ec = 0"),
    ("mode", "mission_step.cpp", "establish_computer_base(context);\n            reset();", "establish_computer_base(context);"),
]
