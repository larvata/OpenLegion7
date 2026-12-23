TEST = "check-tiles"
MUTANTS = [
    ("arena", "tiles.cpp", "bim::reduce(memory.mapped(bank)", "bim::reduce(data"),
    ("parity", "tiles.cpp", "if (!(rows & 1))", "if (rows & 1)"),
    ("last-row", "tiles.cpp", "rows = height; rows;", "rows = height; rows > (height > 8000 ? 1u : 0u);"),
]
