TEST = "check-fire-span"
MUTANTS = [
    ("palette", "battlefield.cpp", "(index & 15) * 3", "(index & 14) * 3"),
    ("green", "battlefield.cpp", "rgb[base + 1] >> 2", "rgb[base + 1] >> 3"),
    ("level", "battlefield.cpp", "r.span_level[i] = index >> 4", "r.span_level[i] = index >> 5"),
    ("pairs", "battlefield.cpp", "r.span_level[i & ~1]", "r.span_level[i]"),
    ("short", "battlefield.cpp", "std::max(2, length & ~1)", "std::max(0, length & ~1)"),
    ("odd", "battlefield.cpp", "std::max(2, length & ~1)", "std::max(2, length)"),
]
