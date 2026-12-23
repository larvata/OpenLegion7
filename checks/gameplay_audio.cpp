#include "soundtrack_trace.hpp"
#include "step_fixture.hpp"
#include "player_controls.hpp"
#include <algorithm>
#include <iostream>

int verify_gameplay_audio(const char* reference, const char* app) {
    std::ifstream input(reference, std::ios::binary);
    auto f = std::make_unique<check::StepFixture>(app);
    auto& c = f->context;
    auto& s = c.s;
    auto& w = c.world;
    auto& audio = w.audio;
    auto& a = c.step.alerts;
    const auto filename = "sfx\\" + f->world.music.filename(app, f->world.map);
    std::string name;
    if (!std::getline(input, name, '\0') || name != filename)
        throw std::runtime_error("Gameplay expected " + filename + ", reference contains " + name);
    Trace trace{input, name, audio, false};
    const auto count = trace.read(4);
    if (count < 35) throw std::runtime_error("Short gameplay audio reference");
    for (unsigned i = 0; i < audio.mission_effects().slots.size(); ++i) {
        const auto& slot = audio.mission_effects().slots[i];
        f->graphics.sample_handles[i] = audio.sample_bank().at(slot.handle) ? slot.handle : 0;
        f->graphics.sound_list.channels[i] = slot.channel;
    }
    c.step.sound_4d85a0 = c.step.sound_4c4620 = 1;
    a.sample_85964c = c.samples[47];
    a.field_71a08c = c.sounds.channels[47];
    s.field_7168ce = w.camera_x = 40;
    s.field_71693e = w.camera_y = 30;
    s.field_668ccc = s.field_75ba10 = s.field_803c40 = 1;
    s.field_834f88 = s.field_6e5b38 = 0;
    s.field_6cc850 = 1;
    s.team_rows.field_835260[1] = s.team_rows.field_835260[2] = 1;
    s.team_rows.names[1].set32(0, 0x646552);
    s.team_rows.names[2].set32(0, 0x6e7553);
    audio.start_mission(app);
    trace.run(1);
    const auto& wave = audio.output();
    const auto& tracker = *wave.tracker;
    std::vector<std::uint8_t> ring(wave.ring.size());
    for (unsigned i = 0; i < count; ++i) {
        const auto kind = trace.read(4), x = trace.read(4), y = trace.read(4);
        const auto flags = trace.read(4), type = trace.read(4);
        trace.stem = name + " event " + std::to_string(i) + " kind " + std::to_string(kind);
        if (kind == 101) {
            s.field_4adb30 = 0;
            s.team_rows.field_7533e0.at(x) = y;
            s.team_rows.field_834a00.at(x) = 0xffffffff;
            if (legion::order_building(c, 0, std::int16_t(x), 40, 44) != -1)
                throw std::runtime_error("Unaffordable building accepted");
        } else if (kind == 100) {
            a.field_773400 = std::int32_t(x);
            a.field_7ffee0 = std::int32_t(y);
            legion::alert_pass(c);
        } else {
            w.last = -1;
            std::fill_n(w.slots.begin(), 8, legion::Object{});
            auto& u = w.units[0];
            u.set16(0, 2);
            u.set16(2, type);
            u.set16(12, 1);
            u.set32(16, 500 << 16);
            u.set32(0x688, flags);
            u.set32(24, x << 21);
            u.set32(28, y << 21);
            w.buildings[0].set32(0, 2);
            w.buildings[0].set32(24, x);
            w.buildings[0].set32(28, y);
            legion::apply_card(c, 0, int(kind), 1);
        }
        trace.check(a.field_773400, 4, "alarm");
        trace.check(a.field_7ffee0, 4, "alarm cooldown");
        trace.check(audio.requested_order, 4, "requested order");
        trace.check(tracker.order, 1, "order");
        trace.check(tracker.row_mask, 1, "row mask");
        trace.check(tracker.field_4c7c19, 1, "order reset byte");
        trace.levels();
        for (auto source : audio.channel_sources) trace.check(source, 4, "source");
        for (const auto& voice : wave.effects.voices) {
            trace.check(voice.channel.pan, 1, "effect pan");
            trace.check(voice.channel.level, 1, "effect level");
            trace.check(voice.channel.group, 4, "effect start tick");
        }
        trace.run(2);
        if (!input.read(reinterpret_cast<char*>(ring.data()), std::streamsize(ring.size())))
            throw std::runtime_error("Truncated waveOut ring");
        const auto diff = std::mismatch(ring.begin(), ring.end(), wave.ring.begin());
        if (diff.first != ring.end())
            throw std::runtime_error(trace.stem + " PCM differs at byte " + std::to_string(diff.first-ring.begin()));
    }
    if (input.peek() != EOF || input.bad()) throw std::runtime_error("Unexpected reference ending");
    std::cout << "Matched " << count << " gameplay sound events, " << trace.timer
              << " callbacks and " << count * ring.size() << " ring bytes\n";
    return 0;
}
