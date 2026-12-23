#include "step_world.hpp"
#include "reference.hpp"
#include <iostream>

namespace {
struct DrawEvents final : legion::StepEvents {
    std::uint32_t ticks() override { throw std::logic_error("Unexpected draw tick"); }
    void poll() override { throw std::logic_error("Unexpected draw poll"); }
    void sleep(std::uint32_t) override { throw std::logic_error("Unexpected draw sleep"); }
};
}

int verify_unit_draw(const char* reference, const char* app) {
    Reference trace(reference);
    auto world = std::make_unique<check::World>(app);
    auto start = std::make_unique<legion::MissionStart>();
    auto graphics = std::make_unique<legion::MissionGraphics>();
    auto text = std::make_unique<legion::GameText>();
    legion::MissionLoop loop{};
    legion::LoadingDisplay display;
    legion::MissionStep step{};
    DrawEvents events;
    legion::SetupOptions options{};
    legion::DrawQueue queue;
    legion::MissionSettings settings{};
    legion::DrawList list;
    legion::VolumeRamp music{};
    auto& panel = graphics->panels;
    auto& screen = graphics->screen;
    legion::StepContext context{*start, world->objects, world->cursors, loop, display, step, graphics->sound_list,
                                events, options, *text, screen, queue, graphics->tiles, graphics->palette,
                                settings, list, graphics->sample_handles, panel, music};
    world->objects.calls = &loop;
    start->field_668ccc = start->field_75ba10 = 1;
    start->field_7168ce = 5;
    start->field_71693e = 6;
    screen.field_80315c = 17;
    screen.field_7166a4 = 13;
    screen.field_85e76a = 12;
    screen.field_85e768 = 19;
    step.bank_804064 = 0x804064;
    step.bank_8046e0 = 0x8046e0;
    step.bank_66d900 = 0x66d900;
    step.bank_762f58 = 0x762f58;
    step.bank_66cdb4 = 0x66cdb4;
    step.bank_75ed44 = 0x75ed44;
    step.bank_66cda8 = 0x66cda8;
    graphics->tiles.troops = {0x85304c, 0x83a4b8, 0x8574f0};
    panel.lbtank = 0x75ed44;
    panel.lttank = 0x66cda8;
    panel.gltank = 0x762f58;
    panel.jcltop = 0x66cdb4;
    panel.ghtank = 0x6dd2e8;
    panel.htop = 0x70db70;
    panel.mech1leg = 0x6dd2e0;
    panel.mech1top = 0x716d60;
    panel.mech1ct = 0x70da48;
    panel.rockmech = 0x6e5c20;
    panel.blegs = 0x803110;
    panel.bhead = 0x672d44;
    panel.bchead = 0x8056c4;
    panel.spidtop = 0x8042f8;
    panel.mmhead = 0x71a164;
    panel.spider = 0x6ccad4;
    panel.banner1 = 0x6dd178;
    panel.mobbase = 0x804308;
    panel.mobbaseb = 0x70d850;
    panel.mbtank = 0x67fd90;
    panel.attank = 0x77b4d0;
    panel.bart = 0x803434;
    panel.mbtank_804330 = 0x804330;
    panel.mttank = 0x7568c4;
    panel.hbtank = 0x66cdb0;
    panel.httank = 0x71b3b4;
    panel.gmtank = 0x66d900;
    panel.mtop = 0x672d70;
    panel.ntank = 0x83a3f8;
    panel.ntanktop = 0x7166b0;
    panel.ltroop = 0x6dd2d4;
    panel.ctroop = 0x6e5c40;
    panel.slaven2 = 0x6683bc;
    panel.comrun = 0x6724a0;
    panel.slaven1 = 0x70db1c;
    panel.badcom = 0x6ccf00;
    panel.priest1 = 0x804300;
    panel.priest2 = 0x75ed4c;
    panel.mortar1 = 0x6df0f4;
    panel.mortar2 = 0x66cd2c;
    panel.truck = 0x6dd2e4;
    panel.carrier = 0x70d824;
    panel.powa = 0x71b320;
    panel.overlays.banks[0] = 0x70e360;
    legion::Record<4> header;
    trace.read(header.bytes);
    const auto count = header.u32(0);
    if (!count) throw std::runtime_error("Empty unit draw comparison");
    for (int at = 0; at < 80 * 32; ++at) {
        start->offsets.tox.set16(at * 2, std::uint16_t(at % 89 - 44));
        start->offsets.toy.set16(at * 2, std::uint16_t(at % 59 - 29));
    }
    auto& unit = world->units[3];
    for (unsigned i = 0; i < count; ++i) {
        trace.read(header.bytes);
        trace.read(unit.bytes);
        settings.field_5474a0 = header.u16(0);
        step.field_4af900 = header.u16(2);
        unit.set32(0xcc, world->tables.units.at(unit.u16(2)).u32(0x40));
        start->team_rows.field_6df140[1] = unit.u16(4);
        queue.count = 0;
        legion::draw_unit(context, 3);
        const auto name = "type " + std::to_string(unit.u16(2)) + " draw " + std::to_string(i);
        trace.bytes(unit.bytes, name + " record");
        trace.check(step.field_4af900, 4, name + " marker");
        trace.check(step.field_4dea60[3], 4, name + " mortar");
        trace.check(queue.count, 4, name + " count");
        for (unsigned j = 0; j < queue.count; ++j)
            trace.bytes(queue.commands[j].bytes, name + " command " + std::to_string(j));
    }
    trace.bytes(world->mission->grids.grid_668cf0, "redraw");
    trace.bytes(world->mission->grids.grid_70e620, "redraw countdown");
    trace.finish();
    std::cout << "Matched " << count << " unit draw calls, records, command bytes and redraw grids\n";
    return 0;
}
