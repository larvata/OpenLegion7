"""Exercise SDL translation and the state left by 0x4052c0."""
TEST = "check-window-input"
events = "../sdl3/mission_events.cpp"
runtime = "mission_runtime.cpp"
MUTANTS = [
    ("letter", events, "30, 48, 46, 32", "31, 48, 46, 32"),
    ("extended", events, "RCTRL: return 0x9d", "RCTRL: return 0x1d"),
    ("key-up", events, "code] = event.type == SDL_EVENT_KEY_DOWN", "code] = true"),
    ("motion", events, "event.motion.x);", "event.motion.y);"),
    ("button", events, "input.raw_right = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN", "input.raw_right = 1"),
    ("lost", events, "game.window_focus(false);", ""),
    ("restore", events, "game.window_focus(true);", "game.simulation.active_4aea54 = 1;"),
    ("release", runtime, "display.locked = false;", "display.locked = true;"),
    ("wait", runtime, "i < 100 && !display.inhibit_9e2570", "i < 99 && !display.inhibit_9e2570"),
    ("yield", runtime, "host.window_sleep(0);", ""),
    ("double", runtime, "&& simulation.inactive_4aea50 != 1", ""),
    ("paused", runtime, "if (state.field_6e5a60) {", "if (true) {"),
    ("inhibit", runtime, "i < 100 && !display.inhibit_9e2570", "i < 100"),
    ("gate", runtime, "state.input.field_5474a8 != 1 && simulation.inactive_4aea50 != 1",
     "simulation.inactive_4aea50 != 1"),
    ("counts", runtime, "loop.frames[i].count = queues[i].count = 0;", "loop.frames[i].count = queues[i].count;"),
    ("ready", runtime, "loop.frames[i].count = queues[i].count = 0;",
     "loop.frames[i].status = loop.frames[i].count = queues[i].count = 0;"),
    ("height", runtime, "renderer.height = 480;", "renderer.height = 416;"),
    ("bank", runtime, "renderer.cursor_bank = 0;", ""),
]
