#include "files.hpp"
#include "startup_settings.hpp"
#include "menu_fixture.hpp"
#include "front_startup.hpp"
#include "opening_audio.hpp"
#include "temp_slots.hpp"

namespace {
void disk_test(const std::filesystem::path& app, const legion::SiegeSettings& settings) {
    TemporarySlots::Location folder;
    const auto path = folder.root / "SieGE.ini";
    auto contents = [&](const legion::SiegeSettings& config) {
        std::string result;
        config.write_options([&](auto key, auto value) { result += std::string(key) + "=" + std::string(value) + "\n"; });
        return result;
    };
    std::filesystem::copy_file(legion::find_file(app, "Siege.ini"), path);
    legion::write_settings(folder.root, settings);
    if (contents(legion::read_settings(folder.root)) != contents(settings))
        throw std::runtime_error("Settings round trip mismatch");
    std::ofstream(path, std::ios::binary) << "[debug]\nUseSound=0\n[Options]\nOther=keep\nMiXType=3 ;test\n[other]\nx=y\n";
    legion::write_settings(folder.root, settings);
    const auto read = legion::read_settings(folder.root);
    std::ifstream file(path);
    const std::string data{std::istreambuf_iterator<char>(file), {}};
    if (read.audio.use_sound || contents(read) != contents(settings) ||
        data.find("Other=keep\nMiXType=") == data.npos || !data.ends_with("[other]\nx=y\n"))
        throw std::runtime_error("Settings preservation mismatch");
}

struct FrontTest : MenuFixture {
    using MenuFixture::MenuFixture;
    void run(bool startup, bool mixed = false);
};

void FrontTest::run(bool startup, bool mixed) {
    legion::SiegeSettings settings{{64, 64, 44000, 3, 0}, 1, 3, 68, 1, 0};
    settings.audio.rate = params.u32(8);
    settings.audio.type = params.u32(12);
    legion::CampaignState campaign;
    unsigned cancel = 600;
    if (mixed) {
        legion::Record<4> limit;
        trace.read(limit.bytes);
        cancel = limit.u32(0);
    }
    if (startup) {
        settings = legion::FrontStartup::initialize(menu.app, campaign, header.u32(8), menu.sleep);
        rng = campaign.random;
        trace.check(slept, 4, "initial sleep before audio 0x451096");
        trace.check(rng.state(), 4, "startup seed");
        check_startup_settings(trace, settings, mixed);
    }
    unsigned media = 0, writes = 0, language = 0;
    legion::MenuActions events;
    events.cpu = params.u32(0);
    events.music = events.sound = 64;
    events.media = [&] { ++media; return params.u32(4) != 0; };
    events.centered_click = [&] {
        for (auto arg : {0x2468, 0, 64, 22000, 0}) trace.check(arg, 4, "centered click");
        ++clicks;
    };
    events.volume = [&](unsigned channel, unsigned level) {
        if (level != (channel ? settings.audio.sound : settings.audio.music))
            throw std::runtime_error("Volume update order mismatch");
    };
    events.reopen = [&](const legion::AudioOptions& audio) {
        trace.check(audio.rate, 4, "new rate");
        trace.check(audio.type, 4, "new format");
    };
    events.persist = [&](const legion::SiegeSettings& config) {
        auto field = [&](std::string_view value) {
            trace.bytes({reinterpret_cast<const std::uint8_t*>(value.data()), value.size()}, "profile");
            trace.check(0, 1, "terminator");
        };
        config.write_options([&](auto key, auto value) {
            field("options");
            field(key);
            field(value);
            field("C:\\siege.ini");
            ++writes;
        });
        disk_test(menu.app, config);
    };
    std::optional<OpeningAudio> sound;
    std::uint32_t clock_ms = 0;
    legion::FrontStartup boot{menu, events, settings, [&] {
        if (sound && clock_ms) sound->advance(100);
        clock_ms += 100;
        if (cancel && clock_ms >= cancel) input.keys_71b3e0[1] = 1;
        return clock_ms;
    }, {}};
    std::uint32_t offset = 0;
    if (startup) {
        menu.click = {};
        events.centered_click = {};
        if (mixed) {
            sound.emplace(trace, slept);
            boot.audio = [&](auto stage) { sound->play(stage, menu.app, settings.audio); };
            sound->bind(menu, events);
        }
        offset = boot.enter().offset;
        if (sound) {
            const auto& levels = sound->audio.output().tracker->volumes.ramps;
            events.music = levels[0].current;
            events.sound = levels[1].current;
        }
    }
    legion::FrontMenu front(menu, events, settings, files, language, startup ? 1 : 0);
    for (unsigned i = 0; i < actions.size(); ++i) {
        if (sound && i) sound->advance(50);
        sample_input(i);
        if (front.advance() != (i + 1 < actions.size()))
            throw std::runtime_error("Front menu return mismatch on update " + std::to_string(i));
    }
    auto d = [&](unsigned value, const char* name) { trace.check(value, 4, name); };
    auto w = [&](std::uint16_t value, const char* name) { trace.check(value, 2, name); };
    if (startup) boot.leave(front.quit != 0);
    d(offset, "menu return or music offset");
    d(count, "updates");
    d(clicks, "clicks");
    d(files.count + startup, "data opens including opening BMP");
    d(media + (startup ? 4 : 0), "media and intro opens");
    d(slept, "sleeps");
    d(flips, "unlocks");
    d(polls, "polls");
    d(rng.state(), "seed");
    d(language, "language");
    d(menu.field_4c5894, "screen");
    d(menu.blink, "blink");
    d(menu.logo_frame, "logo");
    d(display.field_8564ec, "ticks");
    d(display.field_7533c8, "cursor");
    d(settings.audio.rate, "rate");
    d(settings.audio.type, "format");
    d(settings.resolution, "resolution");
    d(settings.depth, "depth");
    d(0, "editing");
    d(writes, "writes");
    w(front.side, "side");
    w(front.mission, "mission");
    w(front.slot, "slot");
    w(front.quit, "quit");
    w(front.result, "result");
    w(settings.audio.music, "music");
    w(settings.audio.sound, "sound");
    w(settings.speed, "speed");
    w(settings.detail, "detail");
    w(settings.brightness, "brightness");
    w(menu.field_4c4e78, "focus");
    w(menu.under, "hover");
    w(menu.selected, "choice");
    w(menu.previous, "previous");
    w(menu.left, "left");
    w(log->history_index, "history");
    w(log->calls_index, "calls");
    trace.rows(menu.rows, "controls");
    for (auto& row : text.rows) trace.bytes({reinterpret_cast<std::uint8_t*>(row.data()), row.size()}, "GameText");
    for (auto& row : log->history) trace.bytes(row, "history");
    for (auto& row : menu.load_labels) trace.bytes({reinterpret_cast<std::uint8_t*>(row.data()), row.size()}, "slots");
    for (auto pixel : front.allegiance) w(pixel, "allegiance");
    w(menu.fonts.word(0x4d9a30), "apostrophe width");
    if (startup)
        for (auto pixel : menu.terrain_palette) w(pixel, "menu terrain palette");
    if (sound) sound->finish(front.quit != 0);
    trace.finish();
    std::cout << "Matched " << count << " front menu updates and " << flips << " RGB565 surfaces\n";
}
}

int verify_front_menu(const char* reference, const char* app) {
    FrontTest(reference, app, true).run(false);
    return 0;
}

int verify_front_startup(const char* reference, const char* app) {
    FrontTest(reference, app, true).run(true);
    return 0;
}

int verify_opening_audio(const char* reference, const char* app) {
    FrontTest(reference, app, true).run(true, true);
    return 0;
}
