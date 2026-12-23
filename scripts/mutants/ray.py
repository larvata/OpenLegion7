TEST = "check-ray"
MUTANTS = [
    ("left", "battlefield.cpp", "clip(0, x, y, begin", "clip(1, x, y, begin"),
    ("gradient", "battlefield.cpp", "other - light", "other - light + 1"),
    ("length", "battlefield.cpp", "std::max(dx, dy);", "std::max(dx, dy) - 1;"),
    ("error", "battlefield.cpp", "error = minor - n", "error = -n"),
    ("step", "battlefield.cpp", "if (error > 0)", "if (error >= 0)"),
    ("color", "battlefield.cpp", "4 * 257 * index", "4 * 256 * index"),
    ("bolt", "battlefield.cpp", "spread < 30 ? 6096", "spread < 30 ? 0"),
    ("noise", "battlefield.cpp", "((x + u - spread) >> 1)", "((x + u - spread + 2) >> 1)"),
]
