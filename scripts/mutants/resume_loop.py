"""Check continuity through the mission cursor, SaveGame and two device opens."""
TEST = "check-resume-loop"
MUTANTS = [
    ("cursor", "mission_options.cpp", "menu.display.flip(&game.graphics);", "menu.flip();"),
    ("slot", "save_game.cpp", "write_bytes(*output, label.bytes);",
     "label.bytes[0] ^= 32; write_bytes(*output, label.bytes);"),
    ("profile", "mission_options.cpp", "    events.persist(config);", ""),
    ("device", "front_menu.cpp", "    events.persist(settings);\n    events.reopen(audio);",
     "    events.persist(settings);"),
]
