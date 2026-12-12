#pragma once

#include <optional>
#include <string_view>
#include <variant>
#include <vector>

#include "simant/game.hpp"

namespace simant::scene {

// Edit and Map use absolute cells, with offsets and line endpoints in
// signed sixteenths of the anchor cell. Yard pictures use the projected
// yard's own units (BoyX, BoyY etc.). Patches and bars use grid cells
// (x,y) projected to (169 + 28*x - 10*y, 67 + 10*y), plus dx,dy in yard
// units. Patch corners relative to this origin are (0,0), (24,0),
// (17,7), (-7,7). A bar extends right and up from its bottom left.
struct Position {
    i16 x, y, dx{}, dy{};
};
struct Rect {
    i16 x, y, columns, rows;
};
enum class Layer { terrain, life, actor, line, cursor, balloon, ribbon, patch, bar, rain, swarm };

struct Resource {
    std::string_view database;
    u8 kind;
    i16 id;
    i16 index{}; // tile / zero-based string index. A picture's frame is in its id.
};
struct Colour { u8 index; };
struct Line { i16 dx, dy, colour; }; // end relative to the same cell, ConvColor input
struct Outline { i16 columns, rows; }; // inverted Edit bounds on Map
struct Patch { i16 first, second; }; // TrapFill colours, -1/-1 to invert
struct Bar { i16 width, height, colour; }; // black then red at each populated patch

struct Entry {
    Layer layer;
    Position at;
    std::variant<Resource, Colour, Line, Outline, Patch, Bar> content;
    i16 priority{}; // Yard animation set only. Equal priorities retain insertion order.
};
using DrawList = std::vector<Entry>;

// Full redraws in composition order. Layers identify roles, not sort keys. VGA colour
// profile, expanded Life banks. Call after the logical presentation operation
// for the frame. These reads never consume a tick, advance an animation or
// choose a random result. Ribbons are centred on the anchor, font 2,
// window colour 3 for ui_draw_centered_clipped_text. Balloons are anchored
// at the speaker (Yard uses the bottom left of the speech bitmap).
// Plane 0 aliases surface tiles, 1 surface, 2 black nest, 3 red nest.
DrawList edit(const Game&, i16 plane, Rect cells);
// The Edit message can remain visible when Yard occupies the play area.
std::optional<Entry> edit_ribbon(const Game&, Rect cells);
// Modes 1..3 as above, 4..8 black home/trail, red home/trail, alarm.
// The viewport describes the Edit cursor. MapPlane gates the actor icons.
DrawList map(const Game&, i16 mode, Rect viewport);
// Modes 0..3 yard, house, presence and population. Only PlaceQueenInYard
// highlights a second patch. Supply the hovered patch during that operation.
DrawList yard(const Game&, i16 mode, std::optional<Point> queen_hover = {});

}  // namespace simant::scene
