"""Observe the handoff at 0x4515e9 and the graphic table after InitGame."""
TEST = "check-boot-loop"
MUTANTS = [
    ("teams", "mission_runtime.cpp", "settings{7, 1, 3, 2, 1}", "settings{7, 1, 3, 4, 1}"),
    ("mode", "mission_runtime.cpp", "app, state, cursors, 0, settings, &display",
     "app, state, cursors, 1, settings, &display"),
    ("counter", "mission_palette.cpp", "total -= block.size;\n    if (index + 1", "if (index + 1"),
    ("layout", "mission_palette.cpp", "independent_used += size;", "independent_used += (size + 7) & ~7u;"),
    ("briefing", "briefing_flow.cpp", "    memory.release(first + 2);", ""),
]
