"""Change PCM submitted by the real SDL callback."""
TEST = "check-device-audio"
MUTANTS = [
    ("callback", "../sdl3/audio_stream.hpp", "if (!SDL_PutAudioStreamData(stream, pcm.data(), int(pcm.size())))",
     "if (!pcm.empty()) pcm[0] ^= 1;\n            if (!SDL_PutAudioStreamData(stream, pcm.data(), int(pcm.size())))"),
]
