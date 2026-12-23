"""Continuity from the title and faction buttons through the first mission."""
TEST = "check-boot-audio"
LOAD = '    if (graphics) graphics->begin_audio(1, progress);'
MUTANTS = [
    ("clock", "music_playback.cpp", LOAD, "    ticks = tick_left = 0;\n" + LOAD),
    ("voices", "music_playback.cpp", LOAD, "    saved_effects.reset();\n" + LOAD),
    ("order", "music_playback.cpp", "    request_order(0);", "    request_order(1);"),
    ("level", "music_playback.cpp", "ramps[0].current = options.music; // 0x414cad",
     "ramps[0].current = options.music - 1; // 0x414cad"),
]
