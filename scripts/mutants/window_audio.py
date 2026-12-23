"""Detect altered callback scheduling, format and delivered PCM."""
TEST = "check-window-audio"
stream = "../sdl3/audio_stream.hpp"
MUTANTS = [
    ("bytes", stream, "pcm.resize(offset + bytes);", "pcm.resize(offset + bytes + 4);"),
    ("sample", stream, "elapsed = until;", "if (!pcm.empty()) pcm.back() ^= 1;\n            elapsed = until;"),
    ("timer", stream, "next += sound.period_ms;", "next += sound.period_ms + 1;"),
    ("volume", stream, "sound.music_level().set(level, speed);", "sound.music_level().set(level, speed + 1);"),
]
