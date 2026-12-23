TEST = "check-profile-loop"
MUTANTS = [
    ("ini", "siege.cpp", 'parse("soundvol=", result.audio.sound);',
     'parse("soundvol=", result.audio.music);'),
    ("ini-name", "siege.cpp", "result.name = original.substr(5, 255);",
     "result.name = line.substr(5, 255);"),
    ("animation", "mission_start.cpp", "if (input.field_5474a0 == 1) s.field_71b5f8 = 0;",
     "if (input.field_5474a0 == 2) s.field_71b5f8 = 0;"),
    ("speed", "mission_start.cpp", "s.field_4afbe0 = 3;\n        s.field_507478 = 1;",
     "s.field_4afbe0 = 3;\n        s.field_507478 = s.field_80315e;"),
    ("seed", "mission_start.cpp", "(tick_count + epoch_seconds) & 0xfff",
     "(tick_count + epoch_seconds) & 0x3ff"),
    ("detail", "mission_runtime.cpp", "settings.field_5474a0 = config.detail;",
     "settings.field_5474a0 = 3;"),
]
