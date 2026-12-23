TEST = "check-particle-light"
MUTANTS = [
    ("motion", "battlefield.cpp", "Extended(-0.02)", "Extended(-0.021)"),
    ("life", "battlefield.cpp", "(bits >> 6) + 20", "(bits >> 6) + 21"),
    ("slot", "battlefield.cpp", "i < smoke.size()", "i + 1 < smoke.size()"),
    ("shade", "battlefield.cpp", "half(half(half(pixel)))", "0"),
    ("age", "battlefield.cpp", "p.age * 13 / 84", "p.age * 13 / 85"),
    ("span", "battlefield.cpp", "515 - k", "514 - k"),
    ("drop", "battlefield.cpp", "strength - drop", "strength - drop - 1"),
    ("edge", "battlefield.cpp", "count <= 3", "count <= 6"),
]
