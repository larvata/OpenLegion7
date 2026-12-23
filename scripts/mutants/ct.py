MUTANTS = [
('t-hi','mission_step.cpp','if (std::int32_t(std::int16_t(s.field_834f88)) >= current && std::int32_t','if (std::int32_t(std::int16_t(s.field_834f88)) > current && std::int32_t'),
('t-lo','mission_step.cpp','std::int32_t(std::int16_t(s.field_803c40)) < current) {','std::int32_t(std::int16_t(s.field_803c40)) <= current) {'),
('t-inc','mission_step.cpp','    s.field_879cb0 = std::uint16_t(s.field_879cb0 + 1);\n    if (std::int16_t','    if (std::int16_t'),
('t-wrap','mission_step.cpp','if (std::int16_t(s.field_879cb0) >= 7) s.field_879cb0 = 1;','if (std::int16_t(s.field_879cb0) >= 7) s.field_879cb0 = 0;'),
('t-7','mission_step.cpp','if (std::int16_t(s.field_879cb0) >= 7) s.field_879cb0 = 1;','if (std::int16_t(s.field_879cb0) >= 6) s.field_879cb0 = 1;'),
('t-call','mission_step.cpp','    rate_team(s, world, std::int16_t(team)); // 0x468740\n','    if (team < 0) rate_team(s, world, std::int16_t(team));\n'),
]
