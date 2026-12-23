#pragma once

namespace legion {
struct StepContext;
void play_computer_cards(StepContext&); // 0x44da70

// 0x4158de, 0x417645, 0x442163 and 0x444177. The repeated comparison
// against 15 after the other single-player substitutions is redundant.
constexpr int substitute_card(int card, int players) {
    if (players == 1) {
        if (card == 15) return 4;
        if (card == 17) return 32;
        if (card == 18) return 3;
    } else {
        if (card == 42) return 4;
        if (card == 45) return 32;
    }
    return card;
}
}
