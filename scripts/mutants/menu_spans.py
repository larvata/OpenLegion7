"""Disconnect the menu drawing helpers from the shared display descriptor."""
TEST = "check-menu"
MUTANTS = [
    ("field", "menu.cpp", "w, h, pointer.palette[1], display.renderer);",
     "w, h, pointer.palette[1], nullptr);"),
]
