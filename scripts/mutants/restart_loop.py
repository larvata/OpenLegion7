TEST = "check-restart-loop"
MUTANTS = [
    ("lock", "loading_display.cpp", "locked = false", "locked = true"),
    ("progress", "mission_runtime.cpp", "state.reset.progress_90a278 = simulation.field_4d8580", "simulation.field_4d8580"),
    ("history", "mission_runtime.cpp", "palette.log_index = loop.history_index", "palette.log_index = 0"),
    ("deck", "mission_runtime.cpp", "world.shuffle_deck(cursors.main);", "world.deck = tables.initial_deck; world.shuffle_deck(cursors.main);"),
]
