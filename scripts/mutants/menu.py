TEST = "check-menu"
MUTANTS = [
    ("limit", "menu.cpp", "code <= 0x35 && position < 20", "code <= 0x35 && position < 19"),
    ("repeat", "menu.cpp", "code == key", "code == key && !code"),
    ("edge", "menu.cpp", "r.i16(4) + r.i16(8) > x", "r.i16(4) + r.i16(8) >= x"),
    ("load", "menu.cpp", "if (opened.at(choice))", "if (!opened.at(choice))"),
    ("release", "menu.cpp", "if (left || previous != 1)", "if (left || previous == 1)"),
    ("center", "menu.cpp", "640 - w", "639 - w"),
    ("case", "menu.cpp", "label[0] != '[' && ", ""),
    ("escape", "menu.cpp", "copy(data, string(labels.at(field_4c4e78)))", "copy(data, \"\")"),
    ("blink", "menu.cpp", "if (!blink && editing)", "if (blink && editing)"),
    ("blend", "battlefield.cpp", "pixel = blend(pixel, value, 2);", "pixel = blend(pixel, value, 3);"),
    ("cursor", "menu.cpp", "pen + 1, y + 4", "pen, y + 4"),
]
