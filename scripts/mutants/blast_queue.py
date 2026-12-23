TEST = "check-blast-queue"
MUTANTS = [
    ("unit-submit", "objects.cpp", "damage(frame, -1, i, *amount)", "damage(nullptr, -1, i, *amount)"),
    ("building-submit", "objects.cpp", "damage(frame, i, -1, *amount)", "damage(nullptr, i, -1, *amount)"),
    ("unit-limit", "objects.cpp", "i <= last_unit", "i < last_unit"),
    ("building-limit", "objects.cpp", "i <= last_building", "i < last_building"),
    ("unit-attacker", "objects.cpp", "u.set16(0xa4, -1);", "u.set16(0xa4, 0);"),
    ("reduced", "objects.cpp", "scaled(building ? 160 : 58)", "scaled(building ? 160 : 59)"),
    ("computed", "damage.cpp", "order.set32(8, left)", "order.set32(8, left+1)"),
    ("receiver", "damage.cpp", "c.world.units[unit].set32(0x10, remaining)", "c.world.units[unit].set32(0x10, amount)"),
    ("held", "mission_commands.cpp", "((head + 2) & 0x3f)", "((head + 1) & 0x3f)"),
]
