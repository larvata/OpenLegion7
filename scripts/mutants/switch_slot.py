TEST = "check-switch-slot"
MUTANTS = [
    ("briefing", "save_state.cpp", "bank >= memory.blocks.size()", "memory.blocks.empty()"),
]
