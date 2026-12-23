TEST = "check-player-list"
MUTANTS = [
    ("players", "mission_step.cpp", "roster = std::int16_t(s.field_803c40) > 1", "roster = std::int16_t(s.field_803c40) > 2"),
    ("contract", "mission_step.cpp", "!s.reset.counters_40f5f6[10].at(s.field_668ccc)", "s.reset.counters_40f5f6[10].at(s.field_668ccc)"),
    ("kills", "mission_step.cpp", "CrtArg(s.reset.counters_40f5c0[6].at(i))", "CrtArg(s.reset.counters_40f5c0[6].at(i)+1)"),
    ("name", "mission_step.cpp", "if (roster) crt_sprintf(scratch, \"%s %s\"", "if (roster) crt_sprintf(scratch, \"%s-%s\""),
    ("frame", "mission_step.cpp", "c.step.bank_83a340, frames.at(i), 4", "c.step.bank_83a340, frames.at(i), 5"),
    ("spacing", "mission_step.cpp", "y += c.settings.field_5474a4 == 1 ? 12 : 9", "y += c.settings.field_5474a4 ? 12 : 9"),
    ("height", "mission_step.cpp", "s.field_71693e + 5), 5, 3);", "s.field_71693e + 5), 5, 2);"),
]
