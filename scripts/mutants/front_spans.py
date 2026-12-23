"""Disconnect the sound controls from the shared display descriptor."""
TEST = "check-front-menu"
MUTANTS = [
    ("slider", "menu.cpp", "w + 6, h, pointer.palette[1], display.renderer);",
     "w + 6, h, pointer.palette[1], nullptr);"),
]
