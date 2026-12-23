TEST = "check-jive-loop"
MUTANTS = [
    ("handoff", "../sdl3/mission_window.cpp", "game.options.language = game.campaign.language;",
     "game.options.language = 0;"),
]
