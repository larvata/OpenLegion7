"""Frame 26 of G13 compares byte one of the METAL3 pointer with 1."""
TEST = "check-profile-orders"
MUTANTS = [
    ("metal", "unit_update.cpp", "return bank_byte(p.metal3);", "return 1;"),
]
