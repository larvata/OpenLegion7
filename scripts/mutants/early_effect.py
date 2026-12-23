TEST = "check-early-effect"
MUTANTS = [
    ("skip-scalar", "mixer.cpp",
     "return render_music<std::uint32_t>(tables, voices, tick_left, frames, next_tick, reserved);",
     "return render_music<std::uint32_t>(tables, voices, tick_left, frames, next_tick, reserved.first(0));"),
    ("skip-stereo", "mixer.cpp",
     "return render_music<StereoFrame>(tables, voices, tick_left, frames, next_tick, reserved);",
     "return render_music<StereoFrame>(tables, voices, tick_left, frames, next_tick, reserved.first(0));"),
    ("effect-ramp", "tracker.cpp", "volumes.ramps[voice.channel.group != 0]", "volumes.ramps[1]"),
    ("keep-music", "effects.cpp", "c.group = tick;", "c.group = tick & 0;"),
]
