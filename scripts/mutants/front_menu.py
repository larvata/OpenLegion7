TEST = "check-front-menu"
MUTANTS = [
    ("side", "front_menu.cpp", "x >= 103", "x > 103"),
    ("frame", "front_menu.cpp", "0, 0, 1, 2, 1, 0", "0, 0, 1, 1, 1, 0"),
    ("media", "front_menu.cpp", "if (!accepted && !events.media())", "if (!accepted && !events.media() && false)"),
    ("version", "front_menu.cpp", "624 - w", "625 - w"),
    ("cpu", "front_menu.cpp", '== 2 ? "PRO"', '== 2 ? "PII"'),
    ("apostrophe", "draw_list.cpp", "2 * std::int32_t(glyph))))", "2 * std::int32_t(glyph & 255))))"),
    ("click", "front_menu.cpp", "if (transition == 1", "if (transition == 2"),
    ("slider", "front_menu.cpp", "r->set16(0x18, 128)", "r->set16(0x18, 127)"),
    ("rate", "front_menu.cpp", "audio.rate = 11000;", "audio.rate = 11025;"),
    ("bit", "front_menu.cpp", "1 | (get(1) ? 2 : 0)", "1 | (get(1) ? 0 : 2)"),
    ("write", "siege.cpp", 'write("mixrate"', 'write("MIXRATE"'),
]
