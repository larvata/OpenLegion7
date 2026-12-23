TEST = "check-save-orders"
MUTANTS = [
    ("active", "save_state.cpp", "if (!value) continue;", "if (!value || offset == 0x3c) continue;"),
    ("previous", "save_state.cpp", "if (!value) continue;", "if (!value || offset == 0x40) continue;"),
    ("index", "save_state.cpp", "b.set32(offset, std::uint32_t(bank));", "b.set32(offset, value);"),
    ("coordinate-count", "mission_start.cpp", "layers.coordinate_count = 0;", "layers.coordinate_count += 0;"),
]
