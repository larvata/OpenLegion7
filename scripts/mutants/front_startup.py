TEST = "check-front-startup"
MUTANTS = [
    ("delay", "front_startup.cpp", "sleep(500); // 0x451026", "sleep(499); // 0x451026"),
    ("terrain", "menu.cpp", "std::to_string(terrain + 1)", "std::to_string(1 + 0 * terrain)"),
    ("opening", "front_startup.cpp", "Screen::opening", "Screen::credits5"),
    ("last", "front_startup.cpp", "i < 250", "i < 249"),
    ("double", "front_startup.cpp", "display.flip();\n    display.flip();", "display.flip();"),
    ("key", "front_startup.cpp", "menu.input.keys_71b3e0[1], ticks", "movie.state()[1] != 0, ticks"),
    ("menu", "front_startup.cpp", "menu.sleep(500)", "menu.sleep(501)"),
    ("fade", "front_startup.cpp", "menu.sleep(3000)", "menu.sleep(1000)"),
    ("exit", "front_startup.cpp", "Screen::credits5", "Screen::credits4"),
]
