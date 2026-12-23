TEST = "check-victory-audio"
MUTANTS = [
    ("startup", "wave_output.cpp", "for (auto& voice : effects.voices) voice.channel.master = 0;",
     "for (auto& voice : effects.voices) voice.channel.master = 64;"),
    ("cue", "mission_step.cpp", "play_sample(context, 46); // 0x46f640", "play_sample(context, 45); // 0x46f640"),
    ("intermission", "music_playback.cpp", "wave->effects.voices = *saved_effects;",
     "wave->effects.voices = *saved_effects; wave->effects.voices[0].channel.pan = 0;"),
    ("start-tick", "music_playback.cpp", "saved_effects = wave->effects.voices;",
     "saved_effects = wave->effects.voices; (*saved_effects)[0].channel.group = 0;"),
]
