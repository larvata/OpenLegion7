#include "player_controls.hpp"
#include "reference.hpp"
#include "step_fixture.hpp"
#include <bit>
#include <iostream>
#include <type_traits>
#include <vector>

namespace {
// Guest records already contain little-endian bytes. Only native integers
// and their arrays need conversion when reading on big-endian hosts.
template<class T> void exchange(Reference& trace, bool load, T& data, unsigned bytes, const std::string& name) {
    if (bytes > sizeof data) throw std::logic_error("Short field " + name);
    if constexpr (std::endian::native == std::endian::big && std::is_integral_v<T>) {
        if (!load) return trace.check(data, bytes, name);
        legion::Record<4> slot;
        trace.read(std::span(slot.bytes).first(bytes));
        data = T(slot.u32(0));
    } else if constexpr (std::endian::native == std::endian::big && requires { data.begin(); }) {
        for (auto& value : data) {
            if (!bytes) break;
            exchange(trace, load, value, sizeof value, name);
            bytes -= sizeof value;
        }
    } else {
        static_assert(std::is_trivially_copyable_v<T> && std::has_unique_object_representations_v<T>);
        const std::span range(reinterpret_cast<std::uint8_t*>(&data), bytes);
        if (load) trace.read(range);
        else trace.bytes(range, name);
    }
}
}

enum class Scenario { controls, chat, blocked, indoor };

static int verify_inputs(const char* reference, const char* app, Scenario scenario) {
    auto fixture = std::make_unique<check::StepFixture>(app);
    auto& f = *fixture;
    auto& s = f.start;
    auto& w = f.world.objects;
    auto& p = f.step;
    auto& r = s.team_rows;
    auto& g = w.mission.grids;
    auto& m = s.input;
    auto& view = f.graphics.screen;
    auto& q = s.commands;
    std::vector<legion::DrawQueue> queues;
    if (scenario == Scenario::indoor) {
        queues.resize(3);
        p.display_queues = queues;
    }
    p.fonts = f.world.fonts;
    std::uint32_t effects = 0;
    for (unsigned i = 0; i < w.mission.forward.size(); ++i) w.mission.forward[i] = (i >> 7 << 16) | (i & 127);
    Reference trace(reference);
    legion::Record<4> size;
    trace.read(size.bytes);
    if (!size.u32(0)) throw std::runtime_error("Empty controls reference");
    unsigned selected = 0, redraws = 0, orders = 0;
    for (unsigned i = 0; i < size.u32(0); ++i) {
        const auto tag = "control " + std::to_string(i) + " ";
        auto fields = [&](bool load) {
#define FIELD(addr, size, target) exchange(trace, load, target, size, tag + #addr);
#include "player_fields.inc"
            if (scenario == Scenario::chat) {
#include "chat_fields.inc"
            } else if (scenario == Scenario::blocked) {
#include "group_fields.inc"
                auto position = std::span(q.field_79fdf0.bytes).subspan(0x7d4158 - 0x79fdf0, 8);
                if (load) trace.read(position);
                else trace.bytes(position, tag + "message bytes at 0x7d4158");
            } else if (scenario == Scenario::indoor) {
                auto slice = [&](unsigned address, unsigned base, auto& data, unsigned length = 0x98) {
                    using Element = typename std::remove_reference_t<decltype(data)>::value_type;
                    const auto name = tag + "indoor word at " + std::to_string(address);
                    const auto at = address - base;
                    if (at + length > sizeof data) throw std::logic_error("Short field " + name);
                    if constexpr (std::is_integral_v<Element> && sizeof(Element) > 1) {
                        for (unsigned i = 0; i < length; i += sizeof(Element))
                            exchange(trace, load, data[(at + i) / sizeof(Element)], sizeof(Element), name);
                    } else {
                        static_assert(std::has_unique_object_representations_v<Element>);
                        std::span bytes(reinterpret_cast<std::uint8_t*>(data.data()) + at, length);
                        if (load) trace.read(bytes);
                        else trace.bytes(bytes, name);
                    }
                };
#define SLICE(...) slice(__VA_ARGS__);
#include "indoor_fields.inc"
#undef SLICE
            }
#undef FIELD
        };
        fields(true);
        f.world.cursors.effects.set_state(effects);
        p.drag = {};
        legion::update_local_player(f.context);
        effects = f.world.cursors.effects.state();
        fields(false);
        selected += s.field_834f90 != 0;
        redraws += f.queue.count;
        orders += q.field_66ccf0;
    }
    trace.finish();
    std::cout << "Matched " << size.u32(0) << " player inputs with " << selected << " selections, "
              << redraws << " draws and " << orders << " outgoing order" << (orders == 1 ? "" : "s") << "\n";
    return 0;
}

int verify_player_controls(const char* reference, const char* app) {
    return verify_inputs(reference, app, Scenario::controls);
}

int verify_player_chat(const char* reference, const char* app) {
    return verify_inputs(reference, app, Scenario::chat);
}

int verify_group_orders(const char* reference, const char* app) {
    return verify_inputs(reference, app, Scenario::blocked);
}

int verify_indoor_orders(const char* reference, const char* app) {
    return verify_inputs(reference, app, Scenario::indoor);
}
