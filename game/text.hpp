#pragma once

#include <memory>
#include <string_view>
#include <vector>

namespace play {
enum class Face { regular, medium, bold, voice };
struct Font {
    int pixels;
    Face face = Face::medium;
};
struct Mask {
    int width{}, height{}, ascent{}, cap_height{};
    int baseline(int center) const { return center+cap_height/2; }
    int top(int center) const { return baseline(center)-ascent; }
    std::vector<unsigned char> alpha;
};

class Type {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    Type();
    ~Type();
    int width(Font, std::string_view);
    Mask raster(Font, std::string_view);
};
} // namespace play
