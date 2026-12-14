#pragma once

#include "script.hpp"
#include <filesystem>

namespace trial {
std::filesystem::path shot_path(const std::filesystem::path& directory, Moment, Display);
void write_png(const std::filesystem::path&, int width, int height,
               std::span<const std::uint8_t> rgba);

inline constexpr int frame_count = 600;
inline constexpr int frames_per_step = 4;
struct BenchCase {
    Display display;
    bool advancing;
};
inline constexpr BenchCase cases[]{
    {{1920,1080,100}, true}, {{1920,1080,100}, false},
    {{3840,2160,200}, true}, {{3840,2160,200}, false}
};
struct Frame {
    double layout_ms, paint_ms, total_ms;
    std::uint64_t pixel_bytes;
    bool repainted;
};
using Measurements = std::array<std::vector<Frame>, std::size(cases)>;
void write_bench(const std::filesystem::path& directory, const Measurements&);
} // namespace trial
