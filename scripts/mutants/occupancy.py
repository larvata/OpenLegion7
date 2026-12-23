"""Occupancy writes from 0x451b00, including the two spill columns."""
TEST = "check-occupancy"
MUTANTS = [
    ("left", "mission_step.cpp", "claim(occupancy_cell(context, cell - 128,", "if (cell >= 128) claim(occupancy_cell(context, cell - 128,"),
    ("right", "mission_step.cpp", "claim(occupancy_cell(context, cell + 128,", "if (cell < 16256) claim(occupancy_cell(context, cell + 128,"),
    ("occupied", "mission_step.cpp", "if (!cell) cell = mark;", "cell = mark;"),
    ("air", "mission_step.cpp", "claim(s.grid_83a4d0[std::size_t(cell)]);", "claim(grids.coordinate_types[std::size_t(cell)]);"),
]
