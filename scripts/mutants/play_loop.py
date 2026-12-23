TEST = "check-play-loop"
MUTANTS = [
    ("unit", "player_controls.cpp", "play_sample(c, !roll ? 11 : roll", "play_sample(c, !roll ? 59 : roll"),
    ("card", "battle_cards.cpp", "sound(59, 160)", "sound(59, 32)"),
    ("spatial", "music_playback.cpp", "wave->tick, index, camera_x, camera_y, x, y);", "wave->tick, index, camera_x + 8, camera_y, x, y);"),
    ("construction", "placement.cpp", "28 + (column & 1)", "29 - (column & 1)"),
    ("building", "mission_step.cpp", "play_sample(c, 25);", "play_sample(c, 26);"),
    ("level", "mission_step.cpp", "c.sounds.channels.at(index), level,", "c.sounds.channels.at(index), level - 1,"),
    ("power", "mission_step.cpp", "play_sample(context, 24);", "play_sample(context, 23);"),
    ("time", "music_playback.cpp", "wave->effects.play(*sample, wave->tick, std::uint8_t(channel)", "wave->effects.play(*sample, wave->tick + 1, std::uint8_t(channel)"),
]
