TEST = "check-gameplay-audio"
MUTANTS = [
    ("default", "battle_cards.cpp", "sound(59, 160)", "sound(59, 32)"),
    ("kind2", "battle_cards.cpp", "sound(75)", "sound(74)"),
    ("kind3", "battle_cards.cpp", "sound(73)", "sound(72)"),
    ("kind4", "battle_cards.cpp", "sound(72)", "sound(71)"),
    ("kind14", "battle_cards.cpp", "case 46: sound(71)", "case 46: sound(70)"),
    ("kind16", "battle_cards.cpp", "sound(76)", "sound(75)"),
    ("resist", "battle_cards.cpp", "                    sound(71);", "                    sound(70);"),
    ("order", "battle_cards.cpp", "w.audio.request_order(27);\n        const int level", "w.audio.request_order(26);\n        const int level"),
    ("six", "battle_cards.cpp", "            w.audio.request_order(27);", "            w.audio.request_order(26);"),
    ("source", "battle_cards.cpp", "channel(3)) = slot", "channel(3)) = slot+1"),
    ("cash", "mission_step.cpp", "play_sample(context, 49); //", "play_sample(context, 48); //"),
    ("remote", "mission_step.cpp", "if (local) play_sample(context, 49);", "play_sample(context, 49);"),
    ("alarm", "mission_step.cpp", "a.field_773400 > 150", "a.field_773400 > 149"),
    ("level", "mission_step.cpp", "a.sample_85964c, a.field_71a08c, 64", "a.sample_85964c, a.field_71a08c, 63"),
]
