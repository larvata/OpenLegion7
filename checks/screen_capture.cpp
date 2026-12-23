#include "files.hpp"
#include "reference.hpp"
#include "step_fixture.hpp"
#include "temp_slots.hpp"
#include <iostream>
#include <vector>

int verify_screen_capture(const char* reference, const char* app) {
    Reference trace(reference);
    auto integer = [&] {
        legion::Record<4> word;
        trace.read(word.bytes);
        return word.u32(0);
    };
    auto f = std::make_unique<check::StepFixture>(app);
    auto image = std::make_unique<legion::Frame>();
    auto& capture = f->step.capture;
    auto& input = f->start.input;
    std::array<std::uint8_t, 768> palette;
    for (unsigned i = 0; i < palette.size(); ++i) palette[i] = std::uint8_t(i*37 + 81);
    f->step.palette_66cd44 = palette;
    for (unsigned i = 0; i < 640*481; ++i) {
        auto& pixel = i < image->size() ? (*image)[i] : capture.following[i - image->size()];
        pixel = std::uint16_t(i*3331 + i/640);
    }
    f->display.back = image.get();
    const unsigned cases = integer();
    if (!cases) throw std::runtime_error("No capture cases");
    unsigned files = 0, bytes = 0;
    for (unsigned i = 0; i < cases; ++i) {
        TemporarySlots::Location folder;
        f->step.app = &folder.root;
        const auto data = legion::find_file(folder.root, "data");
        legion::Record<18> in;
        trace.read(in.bytes);
        f->settings.field_50748c = in.u32(0);
        capture.stream = in.u32(4);
        capture.number = in.u16(8);
        input.field_716632 = in.u16(10);
        input.field_803154 = in.u16(12);
        auto& g = input.keys_71b3e0[0x22];
        auto& s = input.keys_71b3e0[0x1f];
        g = in.u16(14);
        s = in.u16(16);
        // A directory with the same name makes fopen("wb") fail. Exercise
        // case-insensitive replacement of an existing output separately.
        if (!capture.stream) std::filesystem::create_directory(folder.root/"PIC101.BMP");
        if (capture.number == 8 && f->settings.field_50748c == 1)
            std::ofstream(folder.root/"pic008.bmp") << "old";
        capture.keys(f->context);
        const auto label = "capture " + std::to_string(i) + " ";
        while (auto length = integer()) {
            if (length > 32) throw std::runtime_error(label + "filename too long");
            std::vector<std::uint8_t> bytes_name(length);
            trace.read(bytes_name);
            const std::string name(bytes_name.begin(), bytes_name.end());
            const bool raw = name.starts_with("data//");
            const auto leaf = raw ? name.substr(6) : name;
            const auto output = legion::lookup_file(raw ? data : folder.root, leaf);
            if (!output) throw std::runtime_error(label + "expected " + name);
            const auto& path = *output;
            const auto size = std::filesystem::file_size(path);
            trace.check(std::uint32_t(size), 4, label + name + " length");
            std::ifstream file(path, std::ios::binary);
            std::vector<std::uint8_t> contents(size);
            if (!file.read(reinterpret_cast<char*>(contents.data()), std::streamsize(size)))
                throw std::runtime_error(label + "failed read");
            trace.bytes(contents, label + name);
            file.close();
            std::filesystem::remove(path);
            bytes += unsigned(size);
            ++files;
        }
        for (const auto& entry : std::filesystem::recursive_directory_iterator(folder.root))
            if (entry.is_regular_file()) throw std::runtime_error(label + "unexpected capture file");
        trace.check(capture.number, 2, label + "number");
        trace.check(g, 2, label + "G");
        trace.check(s, 2, label + "S");
    }
    trace.finish();
    std::cout << "Matched " << cases << " capture inputs, " << files << " files, " << bytes << " bytes\n";
    return 0;
}
