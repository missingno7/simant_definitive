#pragma once

#include <optional>
#include <string_view>
#include <variant>
#include <vector>

#include "simant/content.hpp"
#include "simant/digging.hpp"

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

enum class MapSource { ground, life, black_home, black_trail, red_home, red_trail, alarm };
enum class Scenery { none, yard, house, side_panel, strategic_top, strategic_middle, strategic_bottom, rain };
struct Resource {
    std::string_view database;
    u8 kind;
    i16 id;
    i16 index{}; // tile / zero-based string index. A picture's frame is in its id.
    Scenery scenery{Scenery::none};
    std::optional<ContentRef> message{}; // resolve(game, ref) for ribbons and speech
};
struct Colour {
    u8 index;
    MapSource source{MapSource::ground};
    u8 intensity{}; // full scent strength before palette conversion
};
enum class Part { leg, palp };
struct Line { i16 dx, dy, colour; Part part{Part::leg}; }; // end relative to the same cell, ConvColor input
struct Outline { i16 columns, rows; }; // inverted Edit bounds on Map
enum class Marker { presence, current_patch, queen_target };
struct Patch { i16 first, second; Marker marker{Marker::presence}; u8 black{}, red{}; }; // TrapFill colours, -1/-1 to invert
struct Bar { i16 width, height, colour; Side side{Side::black}; u8 strength{}; }; // black then red at each populated patch

// Independent of the selected art bank and renderer. Facing uses clockwise
// compass headings from north for ants and spiders. Phase is local to the
// species. Activity uses the MagnifyMenu mode when available.
enum class Species { ant, spider, cat, dog, human, bird, mower, foot, sale_sign, swarm, antlion, sowbug, caterpillar };
enum class Caste { none, brood, worker, soldier, male, new_queen, queen, replete, fight, unknown };
enum class Load { none, egg, food, dirt, pebble };
enum class Activity { random, nesting, foraging, returning_food, digging_in, digging_out,
                      recruited, attacking, egg, queen, fighting, alarm, defending, resting,
                      preparing_flight, leaving, flying, drowning, unnamed, red_initiator };
enum class Segment { whole, head, body, tail };
struct Actor {
    Species species;
    i16 facing{-1}, phase{};
    std::optional<Side> colony{};
    Caste caste{Caste::none};
    Load load{Load::none};
    std::optional<Activity> activity{};
    bool player{}, tail{};
    i16 state{}; // species-specific behaviour, e.g. spider mode
    Segment segment{Segment::whole};
};
Actor ant(const Game&, i16 life, std::optional<i16> mode);

// Underlying cell before scent or actor art is selected. Features use
// simulation predicates, including the house-specific hole and food tests.
struct Ground {
    bool house, entrance, food, pebble, dirt, grass, water, wall;
    MapSource overlay{MapSource::ground};
    u8 intensity{};
};
struct Entry {
    Layer layer;
    Position at;
    std::variant<Resource, Colour, Line, Outline, Patch, Bar> content;
    i16 priority{}; // Yard animation set only. Equal priorities retain insertion order.
    std::optional<Actor> actor{};
    std::optional<Ground> ground{}; // local terrain, including under scents
};
using DrawList = std::vector<Entry>;

// Full redraws in composition order. Layers identify roles, not sort keys. VGA colour
// profile, expanded Life banks. Call after the logical presentation operation
// for the frame. These reads never consume a tick, advance an animation or
// choose a random result. Ribbons are centred on the anchor, font 2,
// window colour 3 for ui_draw_centered_clipped_text. Balloons are anchored
// at the speaker (Yard uses the bottom left of the speech bitmap).
// Plane 0 aliases surface tiles, 1 surface, 2 black nest, 3 red nest.
// include_scent controls only the composited art for this read.
DrawList edit(const Game&, i16 plane, Rect cells, bool include_scent = true);
// Arbitrary physical view, including before a logical redraw. Emits the
// spider as a single actor at its actual position without art-specific
// leg/palp strokes. No random variant is required or synthesized.
DrawList world(const Game&, i16 plane, Rect cells);
// Same actor observations with original ground tiles for custom scent rendering.
DrawList untinted_world(const Game&, i16 plane, Rect cells);
// The Edit message can remain visible when Yard occupies the play area.
std::optional<Entry> edit_ribbon(const Game&, Rect cells);
// Modes 1..3 as above, 4..8 black home/trail, red home/trail, alarm.
// The viewport describes the Edit cursor. MapPlane gates the actor icons.
DrawList map(const Game&, i16 mode, Rect viewport);
// Modes 0..3 yard, house, presence and population. Only PlaceQueenInYard
// highlights a second patch. Supply the hovered patch during that operation.
DrawList yard(const Game&, i16 mode, std::optional<Point> queen_hover = {});

// Passive at any point in the schedule. Unpositioned rain is reported as
// weather without inventing drops before the next logical yard refresh.
struct YardScene { DrawList entries; bool raining; };
YardScene yard_overview(const Game&, i16 mode, std::optional<Point> queen_hover = {});

}  // namespace simant::scene
