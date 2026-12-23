#include "compare_networks.hpp"
#include "game_tables.hpp"
#include "random.hpp"
#include "reference.hpp"
#include <iostream>
#include <string>

int verify_tables(const char* reference, const char* app) {
    Reference trace(reference);
    const legion::GameTables tables(app);
    trace.rows(tables.buildings, "building");
    trace.rows(tables.units, "unit");
    trace.rows(tables.effects, "effect");
    trace.bytes(tables.field_4b5ee8.bytes, "stuff tail");
    trace.rows(tables.editor, "editor");
    trace.check(tables.last_editor, 4, "last editor");
    trace.bytes(tables.depend.bytes, "depend");
    trace.bytes(tables.vdepend.bytes, "vdepend");
    trace.bytes(tables.build.bytes, "build");
    trace.bytes(tables.random_table.bytes, "random entries");
    trace.bytes(tables.sine.bytes, "sine");
    trace.bytes(tables.cosine.bytes, "cosine");
    legion::TableRandom random(tables.random_table);
    legion::Random crt;
    unsigned count = 0;
    auto states = [&] {
        auto step = " after " + std::to_string(count) + " draws";
        trace.check(random.main.state(), 4, "main cursor" + step);
        trace.check(random.effects.state(), 4, "effect cursor" + step);
        trace.check(crt.state(), 4, "CRT state" + step);
    };
    auto draw = [&](unsigned value) {
        trace.check(value, 4, "table draw " + std::to_string(++count));
        states();
    };
    for (unsigned seed : {0x1234ffffu, 0u}) {
        random.seed(seed);
        states();
        for (unsigned i = 0; i < 512; ++i) {
            draw(random.main.mask(0x3555));
            draw(random.effects.remainder(97));
            draw(random.effects.mask(0x7fff));
            draw(random.main.remainder(61));
        }
    }
    trace.finish();
    std::cout << "Matched game tables, editor bindings, three 80x80 dependency matrices and "
              << count << " table draws\n";
    return 0;
}

int verify_offsets(const char* reference, const char* app) {
    Reference trace(reference);
    legion::MissionOffsets offsets;
    offsets.lookup_9d5ef0.bytes.fill(0xa5);
    offsets.tox.bytes.fill(0xa5);
    offsets.toy.bytes.fill(0xa5);
    offsets.w1ox.bytes.fill(0xa5);
    offsets.w1oy.bytes.fill(0xa5);
    offsets.w2ox.bytes.fill(0xa5);
    offsets.w2oy.bytes.fill(0xa5);
    offsets.load(app);
    trace.bytes(offsets.lookup_9d5ef0.bytes, "0x9d5ef0");
    trace.bytes(offsets.tox.bytes, "tox");
    trace.bytes(offsets.toy.bytes, "toy");
    trace.bytes(offsets.w1ox.bytes, "w1ox");
    trace.bytes(offsets.w1oy.bytes, "w1oy");
    trace.bytes(offsets.w2ox.bytes, "w2ox");
    trace.bytes(offsets.w2oy.bytes, "w2oy");
    trace.check(offsets.last_file_size, 4, "0xa133c0");
    trace.finish();
    std::cout << "Matched mission lookup and six offset tables\n";
    return 0;
}

int verify_networks(const char* reference, const char* app) {
    Reference trace(reference);
    const legion::NetworkTables tables(app);
    check_networks(trace, tables, 0x200000);
    trace.finish();
    std::cout << "Matched both networks and exptab.bin\n";
    return 0;
}
