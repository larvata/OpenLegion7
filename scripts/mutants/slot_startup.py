TEST = "check-slot-startup"
MUTANTS = [
    ("clear", "mission_runtime.cpp", "simulation.field_835034 = 0xffff;\n        startup_files", "startup_files"),
    ("radar", "mission_start.cpp", 'if (restore_slot) restore_slot();\n    graphics.palette.append_log("DrawRadarMap()"',
     '(void)restore_slot; graphics.palette.append_log("DrawRadarMap()"'),
]
