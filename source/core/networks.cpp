#include "networks.hpp"
#include "files.hpp"
#include <fstream>
#include <locale>
#include <stdexcept>
#include <string>

namespace legion {
namespace {
std::ifstream text_file(const std::filesystem::path& file) {
    std::ifstream stream(file);
    stream.imbue(std::locale::classic());
    stream.exceptions(std::ios::badbit | std::ios::failbit);
    return stream;
}

// FLD m32, FMUL 65536.0, then 0x49cae0 truncates toward zero.
std::int32_t fixed(float value) {
    const double scaled = double(value) * 65536;
    if (!(scaled >= -2147483648.0 && scaled < 2147483648.0))
        throw std::runtime_error("Unsupported conversion at 0x49cae0");
    return static_cast<std::int32_t>(scaled);
}

void read_config(Network& net, const std::filesystem::path& file) {
    auto input = text_file(file);
    float first, second;
    input >> net.field_550c90 >> net.field_550dc0 >> net.field_550e40
          >> first >> second >> net.hidden >> net.field_5921b0;
    net.field_550d90 = fixed(first);
    net.field_550d60 = fixed(second);
    // Both installed networks use three layers and a trailing zero.
    if (net.hidden != 1) throw std::runtime_error("Unsupported layer count at 0x478008");
    for (int i = 0; i < net.hidden + 2; ++i) {
        input >> net.sizes[i];
        if (net.sizes[i] < 0) throw std::runtime_error("Invalid layer size at 0x478028");
    }
}

void allocate(Network& net) {
    // 0x477dd0. The final layer contributes nodes but no outgoing weights.
    std::uint64_t weights = 0, nodes = 0;
    for (int i = 0; i < net.hidden + 2; ++i) {
        net.node_start[i] = static_cast<unsigned>(nodes);
        if (i <= net.hidden) net.weight_start[i] = static_cast<unsigned>(weights);
        const auto width = std::uint64_t(net.sizes[i]) + 1;
        weights += width * net.sizes[i + 1];
        nodes += width;
        if (weights >= 0x40000000 || nodes >= 0x40000000)
            throw std::runtime_error("Unsupported allocation at 0x477e21");
    }
    net.weights.resize(weights + 1);
    net.nodes.resize(nodes + 1);
    for (int i = 0; i <= net.hidden; ++i)
        net.nodes[net.node_start[i] + net.sizes[i]] = 0x10000;
}
}

NetworkTables::NetworkTables(const std::filesystem::path& app) {
    const auto data = find_file(app, "DATA");
    // 0x45106d..0x451095. Each 0x477c00 call rereads exptab.bin.
    const std::array<std::string, 2> stems{"nuc", "num"};
    for (unsigned index = 0; index < stems.size(); ++index) {
        current = index;
        const auto& stem = stems[index];
        auto& net = networks[current];
        read_config(net, find_file(data, stem + "v.dat"));
        allocate(net);
        if (auto file = lookup_file(data, stem + "w.dat")) {
            auto input = text_file(*file);
            for (std::size_t i = 0; i + 1 < net.weights.size(); ++i) {
                float value;
                input >> value;
                net.weights[i] = fixed(value);
            }
        }
        std::ifstream table(find_file(data, "exptab.bin"), std::ios::binary);
        if (!table.read(reinterpret_cast<char*>(exptab.bytes.data()), exptab.bytes.size()))
            throw std::runtime_error("Short exptab.bin at 0x477d6f");
    }
}
}
