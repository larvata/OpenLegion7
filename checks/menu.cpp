#include "menu_fixture.hpp"

namespace {
struct DialogTest : MenuFixture {
    using MenuFixture::MenuFixture;
    void run();
};

void DialogTest::run() {
    const auto save = header.u32(0) != 0;
    legion::SlotDialog dialog(menu, files, save, 0);
    for (unsigned i = 0; i < actions.size(); ++i) {
        sample_input(i);
        const auto result = menu.update();
        auto tag = "menu update " + std::to_string(i) + " ";
        auto word = [&](std::uint16_t v, const char* name) { trace.check(v, 2, tag + name); };
        auto dword = [&](std::uint32_t v, const char* name) { trace.check(v, 4, tag + name); };
        dword(std::uint16_t(result), "result");
        dword(rng.state(), "random");
        dword(menu.movies->next_index(), "next clip");
        dword(menu.field_59e734, "control phase");
        dword(menu.field_5926b0, "counter");
        dword(menu.field_4c5894, "screen");
        dword(menu.blink, "blink");
        dword(menu.logo_frame, "logo");
        dword(display.field_8564ec, "ticks");
        dword(display.field_7533c8, "cursor");
        dword(clicks, "sounds");
        dword(files.count, "files");
        dword(polls, "polls");
        dword(menu.pen, "last pen");
        word(menu.elapsed, "elapsed");
        word(menu.field_4c4e78, "focus");
        word(menu.under, "hover");
        word(menu.selected, "selection");
        word(menu.previous, "previous button");
        word(menu.left, "button");
        word(menu.position, "position");
        word(log->history_index, "log");
        word(log->calls_index, "call");
        trace.check(menu.key, 1, tag + "scan");
        for (auto index : menu.movies->selection()) dword(index, "movie");
        for (auto phase : menu.field_5926d0) dword(phase, "phase");
        for (unsigned j = 0; j < menu.rows.size(); ++j) {
            auto row = menu.rows[j];
            // The guest's save labels use the caller's stack, EBP = 0x3feff8.
            for (auto off : {12, 40}) if (row.i32(off) < 0) row.set32(off, 0x3feff8 + row.u32(off));
            trace.bytes(row.bytes, tag + "control " + std::to_string(j));
        }
        trace.bytes(menu.original.bytes, tag + "old label");
        if (dialog.consume(result) != (i + 1 < actions.size())) throw std::runtime_error(tag + "return mismatch");
    }
    std::uint16_t slot = 0xffff, writes = 0, saved = 0;
    dialog.accept(slot, [&](std::int16_t id, std::string_view label) {
        ++writes;
        saved = id;
        trace.bytes({reinterpret_cast<const std::uint8_t*>(label.data()), label.size() + 1}, "writer label");
    });
    menu.close();
    trace.check(count, 4, "actions");
    trace.check(clicks, 4, "sounds");
    trace.check(files.count, 4, "file opens");
    trace.check(writes, 2, "writer calls");
    trace.check(saved, 2, "saved");
    trace.check(slept, 4, "sleeps");
    trace.check(slot, 2, "loaded");
    for (const auto& title : menu.load_labels)
        trace.bytes({reinterpret_cast<const std::uint8_t*>(title.data()), title.size()}, "label");
    trace.check(rng.state(), 4, "final random");
    trace.check(flips, 4, "unlocks");
    check_allocations(trace, menu_memory);
    trace.finish();
    std::cout << "Matched " << count << " menu updates and " << flips << " RGB565 surfaces\n";
}
}

int verify_menu(const char* reference, const char* app) {
    DialogTest(reference, app, false).run();
    return 0;
}
