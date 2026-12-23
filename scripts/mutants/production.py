TEST = "check-production"
MUTANTS = [
    ("countdown", "mission_step.cpp", "!(c.world.field_6df3b0 & 7)", "!(c.world.field_6df3b0 & 3)"),
    ("cash", "mission_step.cpp", "pay(std::uint32_t(cost) << level)", "pay(cost)"),
    ("silo", "mission_step.cpp", "== team && !candidate.u32(0xa0)", "== team && !silo && !candidate.u32(0xa0)"),
    ("queue", "mission_step.cpp", "if (b.i32(0xa8) <= 0)", "if (b.i32(0xa8) <= 1)"),
    ("exit", "mission_step.cpp", "x0 * 32 + 8", "x0 * 32 + 9"),
    ("empty", "mission_step.cpp", "post_status(s, text_row(c.text, 55), 120)", "post_status(s, text_row(c.text, 55), 121)"),
    ("unit-cap", "vehicles.cpp", "r.field_804700.at(team)) >= limit", "r.field_804700.at(team)) > limit"),
    ("reserve", "vehicles.cpp", "o.set16(0x16, std::uint16_t(slot))", "o.set16(0x16, std::uint16_t(s.field_4b5650))"),
    ("rally", "vehicles.cpp", "o.set16(0x12, std::uint16_t(s.field_4b5bb4))", "o.set16(0x12, std::uint16_t(s.field_4b5bb0))"),
]
