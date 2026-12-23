TEST = "check-opening-audio"
MUTANTS = [
    ("devices", "front_startup.cpp", "audio(Audio::reopen_device); // 0x451246",
     "// omit 0x451246"),
    ("effects", "music_playback.cpp", "tracker->volumes.ramps[1].current = options.sound;",
     "tracker->volumes.ramps[1].current = 128;"),
    ("clock", "music_playback.cpp", "wave->tick_left = tick_left;\n    if (auto& tracker",
     "wave->tick_left = 0;\n    if (auto& tracker"),
    ("menu", "effects.cpp", "play(sample, tick, 0, 64, 21200, 64);",
     "play(sample, tick, 0, 64, 22000, 64);"),
    ("reopen", "music_playback.cpp", "wave->reopen(app, options);", "wave->reopen(app, options); played = 1;"),
]
