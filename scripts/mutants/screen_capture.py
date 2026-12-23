TEST = "check-screen-capture"
MUTANTS = [
    ("shift", "screen_capture.cpp", "if (!input.field_716632)", "if (input.field_716632)"),
    ("counter", "screen_capture.cpp", "if (!high) ++number", "if (!high) --number"),
    ("combined", "screen_capture.cpp", "g = 0;", "g = 0; return;"),
    ("key", "screen_capture.cpp", "g = 0;", "g = 1;"),
    ("held", "screen_capture.cpp", "if (high) raw16", "input.keys_71b3e0[0x1f] = 0; if (high) raw16"),
    ("row", "screen_capture.cpp", "y == 480 ?", "y >= 479 ?"),
    ("expand", "screen_capture.cpp", "(p >> 11) << 3", "(p >> 11) << 2"),
    ("gif", "screen_capture.cpp", "palette.first(768)", "palette.first(767)"),
    ("prefix", "screen_capture.cpp", "codes.put(256, width);\n    for", "codes.put(257, width);\n    for"),
    ("width", "screen_capture.cpp", ">= (1u << width)", "> (1u << width)"),
    ("tail", "screen_capture.cpp", "0xcd,0xbf", "0xce,0xbf"),
    ("fopen", "screen_capture.cpp", "raw16(file, stream)", "raw16(file, stream+4)"),
    ("fwrite", "screen_capture.cpp", "eax = 1;", "eax = 2;"),
    ("pixel", "screen_capture.cpp", "Byte((x+1) >> shift)", "Byte((x+2) >> shift)"),
    ("palette", "screen_capture.cpp", "palette.data() + 3*", "palette.data() + 1 + 3*"),
]
