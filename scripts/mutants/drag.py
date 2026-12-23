TEST = "check-orders-loop"
MUTANTS = [
    ("tie", "draw_list.cpp", "std::uint16_t(x[a]) : std::uint32_t(a)", "std::uint16_t(y[a]) : std::uint32_t(a)"),
    ("primary", "mission_step.cpp", "step.drag.player = step.visible_edi;", "step.drag.player = step.visible_edi | 0xffff;"),
    ("size", "mission_step.cpp", "step.drag.player = step.visible_edi;", "step.drag.player = std::uint16_t(step.visible_edi);"),
    ("alias", "objects.cpp", "if (i < 290) return field_6df1b0.u16", "if (i < 40) return field_6df1b0.u16"),
]
