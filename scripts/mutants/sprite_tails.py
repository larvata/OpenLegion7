TEST = "check-panels"
MUTANTS = [
    ("arena", "panels.cpp", "reduce_sprites(memory.mapped(block)", "reduce_sprites(data"),
    ("run-limit", "panels.cpp", "pixels + k >= data.size()", "pixels + k + 2 >= data.size()"),
    ("last-height", "panels.cpp", "height == 1 ? 1 : height / 2", "height == 1 ? 1 : height / 2 + (height > 30000)"),
]
