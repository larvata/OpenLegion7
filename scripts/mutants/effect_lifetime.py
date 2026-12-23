TEST = "check-effect-lifetime"
MUTANTS = [
    ("forget", "music_playback.cpp", "wave->effects.voices = *saved_effects;", "wave->effects.voices = {};"),
    ("stop-active", "music_playback.cpp", "saved_effects = wave->effects.voices;",
     "saved_effects = wave->effects.voices;\n    for (auto& voice : *saved_effects) voice.channel.mask1 = 0;"),
    ("sample", "music_playback.cpp", "voice.samples = bytes;", "for (auto& byte : bytes) byte ^= 0xff; voice.samples = bytes;"),
    ("cursor", "music_playback.cpp", "voice.samples = bytes;", "voice.samples = bytes; voice.cursor = 0;"),
]
