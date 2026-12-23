TEST = "check-movie-audio"
MUTANTS = [
    ("initial-level", "music_playback.cpp", "tracker->volumes.ramps[0].current = 128", "tracker->volumes.ramps[0].current = options.music"),
    ("fade", "mission_flow.cpp", "menu.sleep(1000);", "menu.sleep(900);"),
    ("clock", "mission_flow.cpp", "Cinematic player(ticks());", "Cinematic player(ticks() + 1);"),
    ("side", "mission_flow.cpp", "? 2 : 0", "? 0 : 2"),
    ("movie-number", "mission_flow.cpp", ")) - 2, 0, 14", ")) - 1, 0, 14"),
    ("intro", "front_startup.cpp", "Cinematic movie(ticks());", "Cinematic movie(ticks() + 1);"),
    ("stop", "music_playback.cpp", "if (wave->tracker) wave->tracker->player.stop", "if (!wave) wave->tracker->player.stop"),
]
