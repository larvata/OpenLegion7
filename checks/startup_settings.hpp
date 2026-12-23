#pragma once
#include "reference.hpp"
#include "siege.hpp"

inline void check_startup_settings(Reference& trace, const legion::SiegeSettings& config, bool sound = false) {
    trace.check(config.audio.use_sound, 2, "UseSound 0x494dc8");
    trace.check(config.speed, 2, "gamespeed 0x450e8a");
    trace.check(config.detail, 2, "detail 0x450ea5");
    trace.check(config.audio.music, 2, "musicvol 0x450ebf");
    trace.check(config.audio.sound, 2, "soundvol 0x450edc");
    trace.check(config.audio.rate, 4, "mixrate 0x450ef9");
    trace.check(config.audio.type, 4, "mixtype 0x450f18");
    trace.check(config.brightness, 2, "brightness 0x450f31");
    trace.check(config.depth, 4, "depth 0x450f4a");
    trace.check(config.resolution, 4, "res 0x450f62");
    trace.bytes({reinterpret_cast<const std::uint8_t*>(config.name.c_str()), config.name.size() + 1},
                "name 0x450f8c");
    trace.check(config.audio.music, 1, "initial music byte 0x450fae");
    trace.check(config.audio.sound, 1, "initial effects byte 0x450fcf");
    if (config.audio.use_sound != unsigned(sound) || config.resolution)
        throw std::runtime_error("Unexpected UseSound or res for this replay");
}
