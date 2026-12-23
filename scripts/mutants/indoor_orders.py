TEST = "check-indoor-orders"
MUTANTS = [
    ("vent-x", "player_controls.cpp", "coordinate(vents.indoor_x, address - 0xa236b0u)",
     "coordinate(vents.indoor_x, address - 0xa236acu)"),
    ("vent-y", "player_controls.cpp", "coordinate(vents.indoor_y, address - 0xa23840u)",
     "coordinate(vents.indoor_y, address - 0xa2383cu)"),
    ("bytes", "player_controls.cpp", "data.at(at + 1) << 8", "0"),
    ("radar", "player_controls.cpp", "const auto shift = 8 * (at & 2);", "const auto shift = 8 * ((at + 2) & 2);"),
    ("light", "player_controls.cpp", "return records(p.lights_9e0c10, address - 0x9e0c10u);", "return records(p.lights_9e0c10, address - 0x9e0c30u);"),
    ("building", "player_controls.cpp", "return records(w.buildings, address - 0x805df0u);", "return records(w.buildings, address - 0x805df0u + 2);"),
    ("owner", "player_controls.cpp", "return adjacent_word(c, address, site);", "return adjacent_word(c, address + (offset ? 0 : 2), site);"),
    ("queue", "player_controls.cpp", "p.display_queues[command / 0xe008].commands", "p.display_queues[0].commands"),
    ("old-kind", "player_controls.cpp", "const int kind = primary(2,", "const int kind = primary(0,"),
    ("empty-first", "player_controls.cpp", 'if (primary(0, "Unit outside 0x67fe10 at 0x462d0b")',
     'if (s.field_858514 != 0xffff && primary(0, "Unit outside 0x67fe10 at 0x462d0b")'),
    ("write", "player_controls.cpp", "else adjacent_word(c, address, site, value);", "else adjacent_word(c, address, site, W(0));"),
]
