TEST = "check-surface-commands"
MUTANTS = [
    ("rows", "battlefield.cpp", "i < r.height * 640", "i < 480 * 640"),
    ("clamp", "battlefield.cpp", "std::clamp(strength, 0, 16)", "std::clamp(strength, 0, 15)"),
    ("fade-scratch", "battlefield.cpp", "r.span_color.fill(tint)", "r.span_color.fill(tint + 1)"),
    ("fade", "battlefield.cpp", "blend(frame[i], tint, level)", "blend(frame[i], tint, level / 2)"),
    ("phase", "battlefield.cpp", "((radial >> 7) - strength)", "((radial >> 7) + strength)"),
    ("envelope", "battlefield.cpp", "tables[2][radial >> 9]", "tables[2][radial >> 10]"),
    ("table-boundary", "battlefield.cpp", "tables[2].at((at - 256) * 2)", "tables[1][255]"),
    ("writeback", "battlefield.cpp", "bim::store(data, i + 10, pair >> 16)", "bim::store(data, i + 10, pair)"),
    ("pitch", "battlefield.cpp", "320 * bim::dword(data, i + 4)", "300 * bim::dword(data, i + 4)"),
    ("full", "battlefield.cpp", "std::uint16_t(2 * half(src))", "src"),
    ("weight", "battlefield.cpp", "blend(dst, src, offset >> 5)", "blend(dst, src, offset >> 6)"),
]
