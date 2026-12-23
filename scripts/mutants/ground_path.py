TEST = "check-ground-path"
MUTANTS = [
    ("budget", "ground_path.cpp", "iteration < 15", "iteration < 14"),
    ("frontier", "ground_path.cpp", "score < limit", "score <= limit"),
    ("slot", "ground_path.cpp", "rows[i].i16(0) != -1", "rows[i].i16(0) == -1"),
    ("retrace", "ground_path.cpp", "n >= 299", "n >= 298"),
    ("cost", "ground_path.cpp", "p.u16(cost_at(k)) < best", "p.u16(cost_at(k)) <= best"),
    ("range", "ground_path.cpp", "u.i16(0x92) > range", "u.i16(0x92) >= range"),
    ("mines", "ground_path.cpp", "tile == 0x3e5", "tile == 0x3e7"),
    ("influence", "ground_path.cpp", "4u * std::uint32_t(influence)", "3u * std::uint32_t(influence)"),
    ("yield", "ground_path.cpp", "other.i16(0x62) != 5", "other.i16(0x62) != 6"),
    ("search-limit", "ground_path.cpp", "last >= 1492", "last >= 1460"),
]
