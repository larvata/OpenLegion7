#include "siege.hpp"
#include "files.hpp"
#include <charconv>
#include <fstream>
#include <stdexcept>

namespace legion {
namespace {
std::string lowercase(std::string line) {
    for (char& ch : line)
        if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
    return line;
}
}
// 0x450e66..0x450f8c and 0x494dc8, decimal options in Siege.ini.
SiegeSettings read_settings(const std::filesystem::path& app) {
    std::ifstream input(find_file(app, "siege.ini"));
    if (!input) throw std::runtime_error("Cannot open Siege.ini");
    SiegeSettings result;
    std::string line;
    bool options = false, debug = false;
    while (std::getline(input, line)) {
        const std::string original = line;
        line = lowercase(line);
        if (line.starts_with('[')) {
            options = line.starts_with("[options]");
            debug = line.starts_with("[debug]");
        }
        auto parse = [&](std::string_view key, auto& field) {
            if (!line.starts_with(key)) return;
            std::int32_t value{};
            auto end = line.data() + line.size();
            auto [ptr, error] = std::from_chars(line.data() + key.size(), end, value);
            if (error != std::errc{} || (ptr != end && *ptr != ';' && *ptr != ' ' &&
                                         *ptr != '\t' && *ptr != '\r'))
                throw std::runtime_error("Unsupported Siege.ini option " + line);
            field = value;
        };
        if (debug) parse("usesound=", result.audio.use_sound); // 0x494dc8
        if (!options) continue;
        if (line.starts_with("name=")) {
            result.name = original.substr(5, 255);
            if (result.name.ends_with('\r')) result.name.pop_back();
        }
        parse("gamespeed=", result.speed);
        parse("detail=", result.detail);
        parse("brightness=", result.brightness);
        parse("depth=", result.depth);
        parse("res=", result.resolution);
        parse("musicvol=", result.audio.music);
        parse("soundvol=", result.audio.sound);
        parse("mixrate=", result.audio.rate);
        parse("mixtype=", result.audio.type);
    }
    return result;
}

// 0x451790. The name retains its original case. The speed write is
// skipped for a multiplayer game.
void SiegeSettings::write_options(const Write& write, std::int16_t players) const {
    write("musicvol", std::to_string(std::int16_t(audio.music)));
    write("soundvol", std::to_string(std::int16_t(audio.sound)));
    write("mixrate", std::to_string(std::int32_t(audio.rate)));
    write("mixtype", std::to_string(std::int32_t(audio.type)));
    write("detail", std::to_string(std::int16_t(detail)));
    write("brightness", std::to_string(std::int16_t(brightness)));
    write("depth", std::to_string(std::int32_t(depth)));
    write("res", std::to_string(std::int32_t(resolution)));
    write("name", name);
    if (players <= 1) write("gamespeed", std::to_string(std::int16_t(speed)));
}

// Installed profile implementation of the WritePrivateProfileStringA
// boundary. Retain unrelated lines, key spelling and the file's endings.
void write_settings(const std::filesystem::path& app, const SiegeSettings& settings) {
    const auto path = find_file(app, "siege.ini");
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open Siege.ini");
    std::string contents;
    std::vector<std::pair<std::string, std::string>> values;
    settings.write_options([&](auto name, auto value) { values.emplace_back(name, value); });
    bool options = false, found = false;
    std::string ending = "\r\n";
    auto append = [&] {
        if (!contents.empty() && !contents.ends_with('\n') && !values.empty()) contents += ending;
        for (const auto& [key, value] : values) contents += key + "=" + value + ending;
        values.clear();
    };
    std::string line;
    while (std::getline(input, line)) {
        const bool terminated = !input.eof();
        if (terminated) ending = line.ends_with('\r') ? "\r\n" : "\n";
        if (line.ends_with('\r')) line.pop_back();
        const auto lower = lowercase(line);
        if (lower.starts_with('[')) {
            if (options) append();
            options = lower.starts_with("[options]");
            found |= options;
        }
        if (options) {
            for (auto it = values.begin(); it != values.end(); ++it) {
                if (!lower.starts_with(it->first + "=")) continue;
                const auto start = it->first.size() + 1;
                auto end = line.find(';', start);
                if (end == line.npos || it->first == "name") end = line.size();
                while (end > start && (line[end - 1] == ' ' || line[end - 1] == '\t')) --end;
                line.replace(start, end - start, it->second);
                values.erase(it);
                break;
            }
        }
        contents += line;
        if (terminated) contents += ending;
    }
    if (input.bad()) throw std::runtime_error("Cannot read Siege.ini");
    input.close();
    if (!found) {
        if (!contents.empty() && !contents.ends_with('\n')) contents += ending;
        contents += "[options]" + ending;
    }
    append();
    std::ofstream output(path, std::ios::binary);
    output.write(contents.data(), contents.size());
    output.close();
    if (!output) throw std::runtime_error("Cannot write Siege.ini");
}
}
