TEST = "check-xm-heap"
MUTANTS = [
    ("adjacent", "xm.cpp", "238 - 208 - 16", "237 - 208 - 16"),
    ("tail", "xm.cpp", "238 - 208 - 16] : 0", "238 - 208 - 16] : 1"),
    ("reload", "tracker.cpp", "c.level = *ins.empty_volume", "c.level = 0"),
]
