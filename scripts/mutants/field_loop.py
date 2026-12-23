TEST = "check-field-loop"
MUTANTS = [
    ("stock", "mission_step.cpp", "amount = b.u32(4) * delta * 4", "amount = b.u32(4) * delta * 5"),
    ("dock", "carrier.cpp", "b.set32(0x6c, 120)", "b.set32(0x6c, 121)"),
    ("picture", "mission_step.cpp", "panels.mineanim), 38, -4", "panels.mineanim), 39, -4"),
]
