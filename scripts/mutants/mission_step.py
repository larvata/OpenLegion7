TEST = "check-mission-step"
MUTANTS = [
    ("base", "computer_base.cpp", "int x = 7 * rng.mask(15)", "int x = 6 * rng.mask(15)"),
    ("editor", "mission_step.cpp", "if (palette.field_7ffe50) step.editor.update(context);", "if (palette.field_7ffe50 == 2) step.editor.update(context);"),
]
