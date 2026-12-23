"""Observe state inherited from the menu and the lost mission."""
TEST = "check-launch-loop"
window = "../sdl3/mission_window.cpp"
MUTANTS = [
    ("weights", "front_startup.cpp", "campaign.networks = std::make_unique<NetworkTables>(app);",
     "campaign.networks = std::make_unique<NetworkTables>(app);\n    ++campaign.networks->networks[1].weights[0];"),
    ("terrain", "mission_runtime.cpp", "prepared.terrain = 1;", "prepared.terrain = 0;"),
    ("retry", "mission_runtime.cpp", "for (auto& queue : queues) queue.count = 0;",
     "queues[1].count = queues[2].count = 0;"),
    ("seed", window, "game.options.side = front.side;",
     "game.campaign.random.seed(42);\n    game.options.side = front.side;"),
    ("palette", window, "set16(2 * i, front.allegiance[i]);", "set16(2 * i, 0);"),
]
