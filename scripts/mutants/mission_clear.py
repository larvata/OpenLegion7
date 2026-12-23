TEST = "check-mission-clear"
MUTANTS = [
    ("grid", "mission_runtime.cpp", "range.address == 0x672d80", "range.address == 0x6d3920"),
    ("end", "mission_runtime.cpp", "i <= 185", "i < 185"),
    ("active", "mission_runtime.cpp", "step.active_87ac90.fill(0)", "step.active_87ac90.fill(1)"),
    ("reservations", "mission_runtime.cpp", "step.field_9014a0.fill(0xffff)", "step.field_9014a0.fill(0)"),
]
