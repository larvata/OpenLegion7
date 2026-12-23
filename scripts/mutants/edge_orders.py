"""Test the off-grid light values that affect the rightmost 32 pixels."""
TEST = "check-edge-orders"
MUTANTS = [
    ("pointer", "battlefield.cpp", "std::uint16_t(pointer >> (16 * row))", "std::uint16_t(pointer & 0)"),
    ("saved", "battlefield.cpp", "if (row >= 8) return s.commands.field_67ad90", "if (row >= 8) return 255 + s.commands.field_67ad90"),
]
