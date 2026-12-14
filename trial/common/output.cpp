#include "output.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <numeric>
#include <string>

namespace trial {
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

void metric(std::ostream& out, const std::vector<Frame>& frames, double Frame::*field) {
    std::array<double,frame_count> samples;
    for (int i = 0; i < frame_count; ++i) {
        const double ms = frames[i].*field;
        if (!std::isfinite(ms) || ms < 0) throw std::invalid_argument("Invalid frame duration");
        samples[i] = ms;
    }
    std::sort(samples.begin(), samples.end());
    out << "{\"median\":" << std::midpoint(samples[frame_count/2-1], samples[frame_count/2])
        << ",\"p95\":" << samples[frame_count*95/100-1] << "}";
}
} // namespace

fs::path shot_path(const fs::path& dir, Moment moment, Display d) {
    return dir / (std::string(name(moment)) + "-" + std::to_string(d.width) + "x" +
                  std::to_string(d.height) + "-" + std::to_string(d.scale) + ".png");
}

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

void write_bench(const fs::path& dir, const Measurements& results) {
    auto out = open(dir / "bench.json");
    out << std::boolalpha << std::setprecision(12)
        << "{\n  \"renderer\":\"offscreen software\", \"cases\":[\n";
    for (std::size_t i = 0; i < results.size(); ++i) {
        const auto& frames = results[i];
        if (frames.size() != frame_count) throw std::invalid_argument("Expected 600 frames per case");
        const auto [display, advancing] = cases[i];
        double bytes = 0;
        bool repaint = false;
        for (const auto& frame : frames) {
            bytes += double(frame.pixel_bytes);
            repaint |= frame.repainted;
        }
        if (i) out << ",\n";
        out << "    {\"width\":" << display.width << ",\"height\":" << display.height
            << ",\"scale\":" << display.scale << ",\"advancing\":" << advancing
            << ",\"frames\":" << frames.size() << ",\"layout_ms\":";
        metric(out, frames, &Frame::layout_ms);
        out << ",\"paint_ms\":";
        metric(out, frames, &Frame::paint_ms);
        out << ",\"total_ms\":";
        metric(out, frames, &Frame::total_ms);
        out << ",\"pixel_bytes_per_frame\":" << bytes/frame_count
            << ",\"any_repaint\":" << repaint << "}";
    }
    out << "\n  ]\n}\n";
    out.close();
}
} // namespace trial
