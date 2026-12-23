#include "game_text.hpp"
#include "reference.hpp"
#include <iostream>

int verify_language(const char* reference, const char* app) {
    Reference trace(reference);
    std::uint32_t ticks = 17, language = 0;
    auto text = legion::load_game_text(app);
    legion::MenuControls menu;
    for (auto& row : menu.rows) row.bytes.fill(0xa5);
    menu.reset(ticks);
    trace.rows(menu.rows, "reset");
    for (auto v : menu.field_5926d0) trace.check(v, 4, "slot");
    for (auto v : {menu.field_59e734, menu.field_5926b0, menu.field_4c5894, ticks}) trace.check(v, 4, "menu");
    trace.check(menu.field_4c4e78, 2, "control");
    trace.check(menu.field_59ef44, 2, "flag");
    for (unsigned i = 0; i < 3; ++i) {
        menu.rows[i].set16(0, i == 2 ? 2 : 3);
        menu.rows[i].set16(2, i == 2 ? 45 : 10);
    }
    auto table = [&] {
        for (const auto& row : text.rows)
            trace.bytes({reinterpret_cast<const std::uint8_t*>(row.data()), row.size()}, "text");
    };
    table();
    std::array<std::uint16_t, 256> keys{};
    unsigned opens = 1;
    for (int i = 0; i < 18; ++i) {
        const int mask = i == 16 ? 15 : i & 15;
        int bit = 1;
        for (int scan : {0x24, 0x17, 0x2f, 0x12}) {
            keys[scan] = (mask & bit) != 0;
            bit <<= 1;
        }
        if (menu.change_language(app, keys, language, text)) ++opens;
        trace.check(language, 4, "language");
        trace.check(opens, 4, "text open count");
        trace.check(language ? 0x4b9658 : 0x4b966c, 4, "last filename");
        trace.rows(menu.rows, "menu rows");
        for (unsigned j = 0; j < 64; ++j) trace.check(keys[j], 2, "scan code");
        if (i >= 15) table();
    }
    for (unsigned i = 0; i < 5; ++i) {
        for (unsigned j = 0; j < 4; ++j) {
            const auto path = legion::mission_path("C:\\", j == 3 ? 0 : i);
            legion::Record<32> row;
            trace.read(row.bytes);
            if (path.size() >= row.bytes.size() || row.bytes[path.size()] ||
                path != std::string_view(reinterpret_cast<const char*>(row.bytes.data()), path.size()))
                throw std::runtime_error("Mission filename mismatch");
        }
    }
    trace.finish();
    std::cout << "Matched 18 menu polls, text reloads and 20 mission paths\n";
    return 0;
}
