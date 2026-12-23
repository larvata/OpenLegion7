TEST = "check-site-search"
MUTANTS = [
    ("occupancy", "mission_step.cpp", "heights[address - 0x6d7920u]", "heights[address - 0x6d7920u + 1]"),
    ("hud", "unit_update.cpp", "c.screen.field_8392f0[(address - 0x8392f0u) / 2] >> (8 * (address & 1))", "c.screen.field_8392f0[(address - 0x8392f0u) / 2] >> (8 * ((address+1) & 1))"),
    ("clamp", "mission_step.cpp", "s.site_cand_x_4e09c0[c] = W(0x7e - I(s.site_h_4e08c8[c]))", "s.site_cand_y_4e09f0[c] = W(0x7e - I(s.site_h_4e08c8[c]))"),
    ("owner", "mission_step.cpp", "owner(cell) == team", "owner(cell) != team"),
    ("bounds", "mission_step.cpp", "0x448d5e\") != 2", "0x448d5e\") == 2"),
    ("steps", "mission_step.cpp", "if (iteration >= 13) break;", "if (iteration >= 12) break;"),
]
