TEST = "check-transition-audio"
MUTANTS = [
    ("carry", "music_playback.cpp", "saved_levels = levels();", "saved_levels = {};"),
    ("step", "music_playback.cpp", "tracker->volumes.ramps = saved_levels;", "tracker->volumes.ramps = saved_levels; tracker->volumes.ramps[0].step = 0;"),
    ("equal", "mixer.cpp", "if (level != current)", "if (level != current || step)"),
    ("remainder", "music_playback.cpp", "tracker->tick_left = tick_left;", "tracker->tick_left = 0;"),
    ("clock", "music_playback.cpp", "tracker->ticks = ticks;", "tracker->ticks = 0;"),
    ("fade", "mission_flow.cpp", "menu.sleep(1200);", "menu.sleep(1000);"),
    ("credits", "mission_flow.cpp", "menu.sleep(3000);", "menu.sleep(2500);"),
    ("waits", "mission_flow.cpp", "i < 400", "i < 390"),
    ("stop", "mission_flow.cpp", "menu.sleep(1000);", "menu.sleep(890);"),
    ("module", "mission_flow.cpp", "bgm17.xm", "bgm18.xm"),
]
