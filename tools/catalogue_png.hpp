#pragma once
#include <array>
#include <filesystem>
#include <fstream>
#include <span>
#include <vector>

namespace catalogue {
namespace fs = std::filesystem;
namespace {
using Bytes = std::vector<std::uint8_t>;

std::ofstream open(const fs::path& path) {
    if (path.has_parent_path()) fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    if (!out) throw std::runtime_error("Cannot write " + path.string());
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out.imbue(std::locale::classic());
    return out;
}

void word(Bytes& data, std::uint32_t n) {
    for (int shift : {24,16,8,0}) data.push_back(std::uint8_t(n >> shift));
}

void chunk(std::ofstream& out, std::string_view type, const Bytes& data) {
    static constexpr auto table = [] {
        std::array<std::uint32_t,256> entries{};
        for (unsigned i = 0; i < entries.size(); ++i) {
            unsigned crc = i;
            for (int j = 0; j < 8; ++j) crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320u : 0u);
            entries[i] = crc;
        }
        return entries;
    }();
    std::uint32_t crc = 0xffffffffu;
    auto update = [&](std::uint8_t b) { crc = table[(crc ^ b) & 255] ^ (crc >> 8); };
    for (auto c : type) update(c);
    for (auto b : data) update(b);
    Bytes ends;
    word(ends, std::uint32_t(data.size()));
    word(ends, ~crc);
    out.write(reinterpret_cast<const char*>(ends.data()), 4);
    out.write(type.data(), 4);
    if (!data.empty()) out.write(reinterpret_cast<const char*>(data.data()), data.size());
    out.write(reinterpret_cast<const char*>(ends.data()+4), 4);
}

} // namespace

void write_png(const fs::path& path, int w, int h, std::span<const std::uint8_t> rgba) {
    if (w <= 0 || h <= 0 || rgba.size() != std::size_t(w)*h*4 || rgba.size() > 1'000'000'000)
        throw std::invalid_argument("Invalid PNG size or RGBA buffer");
    auto out = open(path);
    out.write("\x89PNG\r\n\x1a\n", 8);
    Bytes header;
    word(header, w);
    word(header, h);
    header.insert(header.end(), {8,6,0,0,0});
    chunk(out, "IHDR", header);

    // Zlib with stored DEFLATE blocks and PNG filter 0 on each row.
    Bytes data{0x78, 0x01};
    data.reserve(rgba.size()+h+5*(rgba.size()/65535+h)+6);
    unsigned a = 1, b = 0;
    for (int y = 0; y < h; ++y) {
        int left = w*4+1;
        while (left) {
            const int n = std::min(left, 65535);
            data.push_back(y == h-1 && n == left);
            for (int count : {n, 65535-n}) {
                data.push_back(std::uint8_t(count));
                data.push_back(std::uint8_t(count >> 8));
            }
            const int filter = left == w*4+1;
            if (filter) data.push_back(0);
            data.insert(data.end(), rgba.begin(), rgba.begin()+n-filter);
            rgba = rgba.subspan(n-filter);
            for (auto i = data.size()-n; i < data.size(); ++i) {
                a = (a + data[i]) % 65521;
                b = (b + a) % 65521;
            }
            left -= n;
        }
    }
    word(data, b*65536+a);
    chunk(out, "IDAT", data);
    chunk(out, "IEND", {});
    out.close();
}
} // namespace catalogue
