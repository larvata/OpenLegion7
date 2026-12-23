TEST = "check-orders-loop"
MUTANTS = [
    ("highlight", "player_controls.cpp", "76, 6, -7", "76, 6, -8"),
    ("drag", "player_controls.cpp", "p.field_4c1dd4 = mx;", "p.field_4c1dd4 = mx + 1;"),
    ("release", "player_controls.cpp", "I(p.field_4e0d5c), y = I(p.field_4e1578);\n    if (!radar", "I(m.x), y = I(m.y);\n    if (!radar"),
    ("recall", "player_controls.cpp", "int(m.field_67fdbc) - 2", "int(m.field_67fdbc) - 1"),
    ("view", "player_controls.cpp", "cell - size / 2", "cell - size / 3"),
]
