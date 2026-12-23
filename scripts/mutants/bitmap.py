TEST = "check-assets"
MUTANTS = [
    ("top-row", "bitmap.cpp", "row = 307200; row > 0", "row = 306560; row >= 0"),
    ("green", "bitmap.cpp", "green >> 2", "green >> 3"),
    ("blue", "bitmap.cpp", "blue >> 3", "blue >> 4"),
    ("retry", "bitmap.cpp", "file = open(path);", "file = {};"),
    ("offset", "bitmap.cpp", "std::min(header.size(),", "std::min(header.size() - 1,"),
]
