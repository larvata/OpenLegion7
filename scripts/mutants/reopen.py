TEST = "check-menu-audio"
MUTANTS = [
    ("tick", "wave_output.cpp", "tracker->rate = device.rate;", "tracker->rate = device.rate; tracker->tick_left = 0;"),
    ("tempo", "wave_output.cpp", "device.rate * 5 / (2 * tracker->tempo)", "device.rate * 5 / 251"),
    ("voice", "wave_output.cpp", "effects.rate = device.rate;", "effects.rate = device.rate; effects.voices = {};"),
    ("level", "music_playback.cpp", "ramps.at(channel).current = level", "ramps.at(channel).current = level ^ 1"),
    ("position", "music_playback.cpp", "played = 0;\n    wave->reopen", "wave->reopen"),
]
