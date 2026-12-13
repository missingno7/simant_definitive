#pragma once

#include <array>
#include "draw.hpp"
#include "simant/observe.hpp"

namespace play {
// Four intensities plus zero. Exterior is flood-filled across the whole
// surface, so moving a camera cannot turn an interior gap into a contour.
class Field {
    std::array<Byte,128*64> levels{};
    std::array<bool,128*64> outside{};
    Pixel color;
public:
    Field(const simant::Game&,int scent);
    bool exterior(int x,int y) const;
    int level(int x,int y) const;
    Pixel tint(Pixel,int x,int y) const;
    void paint(Image&,int left,int top) const;
};
} // namespace play
