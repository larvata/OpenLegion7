TEST = "check-next-audio"
MUTANTS = [
    ("tracker-only", "mixer.cpp", "auto rows : {voices, reserved}", "auto rows : {voices, reserved.first(0)}"),
    ("always-effects", "effects.cpp", "c.group = tick;", "c.group = tick ? tick : 1;"),
    ("mute-reserved", "tracker.cpp", "volumes.ramps[voice.channel.group != 0].current >> 1", "0"),
    ("released", "save_state.cpp", "bank >= memory.blocks.size() || ", ""),
]
