TEST = "check-next-loop"
MUTANTS = [
    ("old-queue", "mission_runtime.cpp", "    loop.initialize_frames();", "    for (auto& q : queues) q.commands.fill({});\n    loop.initialize_frames();"),
    ("movie", "mission_flow.cpp", "movie_index = unsigned(", "movie_index = 1 + unsigned("),
    ("cycle", "mission.cpp", "state.cycle + (state.random.draw()", "0 + (state.random.draw()"),
    ("number", "mission_flow.cpp", "game.options.number = std::int16_t(step.globals.mission_8574f8)", "game.options.number = 11"),
]
