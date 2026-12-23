"""Detect missed drags, selection and grouping via the running game."""
TEST = "check-window-orders"
events = "../sdl3/mission_events.cpp"
MUTANTS = [
    ("move", events, "std::int16_t(event.motion.x)", "std::int16_t(event.motion.x + 1)"),
    ("drag", events, "input.raw_left = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN",
     "input.raw_left = 0"),
    ("order", events, "input.raw_right = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN",
     "input.raw_right = 0"),
    ("group", events, "LCTRL: return 29", "LCTRL: return 0"),
]
