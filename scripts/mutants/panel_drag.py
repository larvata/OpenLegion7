TEST = "check-panel-drag"
MUTANTS = [
    ("sort", "draw_list.cpp", "ebx = std::uint32_t(y[b]);", "ebx = std::uint32_t(y[a]);"),
    ("empty", "mission_step.cpp", "step.visible_ebx = std::uint32_t(*step.ebp_14);",
     "step.visible_ebx = 0;"),
    ("slot", "building_controls.cpp", "headquarters(c, p.drag.pinned);", "headquarters(c, p.drag.player);"),
    ("height", "mission_step.cpp", "step.drag.unit = std::uint16_t(h + 0x18);",
     "step.drag.unit = std::uint16_t(h);"),
]
