TEST = "check-mission-flow"
MUTANTS = [
    ("fade", "mission_flow.cpp", "i < 32", "i < 31"),
    ("movie", "mission_flow.cpp", ")) - 2, 0, 14", ")) - 1, 0, 14"),
    ("side", "mission_flow.cpp", "? 2 : 0", "? 0 : 2"),
    ("audio", "mission_flow.cpp", "const bool sound = step.sound_4d85a0 == 1", "const bool sound = true"),
    ("release", "mission_flow.cpp", "menu.sleep(1200)", "menu.sleep(1000)"),
    ("credits", "mission_flow.cpp", "screen <= 4", "screen <= 3"),
    ("delay", "mission_flow.cpp", "i < 400", "i < 399"),
    ("result", "mission_flow.cpp", "step.field_4b95e8 = 321", "step.field_4b95e8 = 123"),
    ("dispatch", "mission_flow.cpp", "step.field_4b95e8 == 123", "step.field_4b95e8 == 321"),
    ("pointer", "mission_flow.cpp", "display.pointer_bank_4c4e70 = 0", "display.pointer_bank_4c4e70 = 1"),
    ("stack", "mission_flow.cpp", "game.loop.leave();", "(void)game.loop;"),
    ("load", "mission_flow.cpp", "&& step.field_835034 == 0xffff", "&& step.field_835034 != 0xffff"),
    ("exit", "mission_flow.cpp", "if (step.field_4b95e4 == 666)", "if (step.field_4b95e4 == 777)"),
]
