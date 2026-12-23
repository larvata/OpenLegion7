TEST = "check-indoor-window"
MUTANTS = [
    ("restore", "player_controls.cpp", "s.field_78bd70 = W(*backup);", "s.field_78bd70 = 0xffff;"),
    ("pair", "player_controls.cpp", "s.field_858514 = s.field_78bd70;", "s.field_858514 = 0xffff;"),
]
