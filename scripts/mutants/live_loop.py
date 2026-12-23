TEST = "check-live-loop"
MUTANTS = [
    ("briefing", "briefing_flow.cpp", "host.sleep(16);", "host.sleep(15);"),
    ("allocator", "mission_palette.cpp", "total -= block.size;\n    if (index", "total -= 0;\n    if (index"),
    ("stack", "mission_loop.cpp", "loop.step_stack = 0x41d1e5;", "loop.step_stack = 0x41d1e4;"),
    ("turn", "unit_update.cpp", "130 + 4 * (id & 15)", "129 + 4 * (id & 15)"),
    ("clip", "battlefield.cpp", "y >= r.height || y >= 480", "y >= 300 || y >= 480"),
    ("fog", "battlefield.cpp", "(i ^ y) & 1", "(i ^ y ^ 1) & 1"),
    ("cursor", "battlefield.cpp", "cursor_x = std::int32_t(display.cursor[0]);", "cursor_x = std::int32_t(display.cursor[0]) + 1;"),
    ("particles", "battlefield.cpp", "r.clock += 2;", "r.clock += 1;"),
    ("x87", "battlefield.cpp", "((Extended(noise) * Extended(0.00009765625) + Extended(r.velocity)) * Extended(0.95)).single()", "float((noise * 0.00009765625 + double(r.velocity)) * 0.95)"),
    ("queue", "mission_runtime.cpp", "auto& queue = queues[loop.display];", "auto& queue = queues[loop.current];"),
]
