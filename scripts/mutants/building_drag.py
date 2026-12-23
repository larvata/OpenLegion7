TEST = "check-building-drag"
MUTANTS = [
    ("clipped", "mission_step.cpp", "step.drag.headquarters = step.visible_edi;",
     "step.drag.headquarters = 0;"),
    ("visible", "building_controls.cpp", "p.drag.headquarters = offset;", "p.drag.headquarters = offset + 1;"),
    ("stack", "building_controls.cpp", "guest_esp = 0x3fed68", "guest_esp = 0x3bed68"),
    ("terminator", "building_controls.cpp", "80*rows[item] + n", "80*rows[item] + n - 1"),
    ("primary", "building_controls.cpp", "p.drag.building = offset;", "p.drag.building = offset + 1;"),
    ("return", "mission_step.cpp", "high ? 0x430f8c", "high ? 0x430fe7"),
    ("redraw", "mission_step.cpp", "step.drag.building = esi;", "step.drag.building = esi + 1;"),
]
