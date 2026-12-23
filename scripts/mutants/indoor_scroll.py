TEST = "check-indoor-scroll"
MUTANTS = [
    ("mapcy", "player_controls.cpp", "return bytes(w.layers.cy, address - 0x6e5c50u);", "return W(1);"),
    ("effect", "player_controls.cpp", "if (address == 0x804310) return s.field_804310;\n    if (address == 0x80431c) return 0;",
     "if (address == 0x804310 || address == 0x80431c) return W(1);"),
    ("dependency", "player_controls.cpp", "return bytes(w.tables.vdepend.bytes, address - 0x8532e0u);", "return W(1);"),
    ("allocation", "player_controls.cpp", "if (index >= memory.blocks.size()) return 0;", "if (index >= memory.blocks.size()) return W(1);"),
    ("description", "player_controls.cpp", "address < 0xa23500) return 0;", "address < 0xa23500) return W(1);"),
]
