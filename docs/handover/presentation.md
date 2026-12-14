# Replace the renderer, artwork or audio

[Handover](README.md) · [Load original assets](assets.md)

Choose the libraries your client needs. All presentation consumes a
snapshot or an output batch. Drawing and playback can run at different
rates and never determine when a simulation step finishes.

## Use original frames in another renderer

Link `simant_resources` for the pictures and `simant_engine` for the game.
[WorldPictures](../../resources/include/simant/world_pictures.hpp) is a
header-only selector. Keep one `resources::Artwork` alive and construct
`resources::WorldPictures pictures(art);`. No `simant_render` is needed.

```cpp
#include <simant/world_pictures.hpp>
using namespace simant;

template<class Blit>
void tiles(const resources::WorldPictures& pictures, const PlaneSnapshot& map, Blit blit) {
    for (const auto& cell : map.cells)
        blit(cell.at, pictures.terrain(map.house, cell));
    for (const auto& cell : map.cells)
        if (cell.occupant)
            blit(cell.at, pictures.life(cell.at.plane, *cell.occupant));
}
```

Pass a function taking `Location` and `const resources::ArtFrame&`. The
terrain already includes objects and stamped creatures. Draw the spider
separately on the surface. Its origin is in sixteenths of a cell. Get its
heading from `individual(spider.id)`. `pictures.spider` selects a body by
heading or a death pose by phase. [Legs and palps](../../render/spider.cpp)
are procedural. For the Yard use `resources::yard_pose(art, species, pose)`
for each present cat, dog, human or bird. Skip `YardPose::Family::absent`.
Draw at `pose.x, pose.y` plus the frame offsets. The phase belongs to
the current family and facing, independent of the next route direction.

## Keep the supplied drawing code

Link `simant_render` and `simant_engine`. The drawer borrows the artwork.
Rebuild `WorldView` after a command or step. A 320 × 160 buffer shows the
first 20 × 10 cells at native scale.

```cpp
#include <simant/world_art.hpp>
using namespace simant;

std::vector<render::Pixel> crop(const Engine& game, const render::WorldArt& drawer) {
    render::WorldView view(game, Plane::surface);
    std::vector<render::Pixel> pixels(320 * 160);
    drawer.draw({320, 160, pixels}, view, 0, 0, game.state().step);
    return pixels;
}
```

Construct `render::WorldArt drawer(art);` once. Pass a presentation tick
for independent palp motion and optional `render::Offset` values for
interpolation. The caller handles texture upload, scaling and overlays.
See [world drawing](../content.md#local-world-artwork).

## Use new artwork

Build your own mapping from `terrain`, food, entrances, scent, occupant
caste, load, heading and brood phase. Use `individuals()` for bodies that
share cells. The [example's `symbol`](../../tests/example/main.cpp)
shows how to choose a single character. For fine detail, use the stored
`terrain_variant`, ant `mark` and `part`. If retaining the existing desktop,
keep its named frames, state order, anchors and hit areas in sync with the [artwork table](../windows-interface.md#artwork-selection).

## Audio

A silent client still drains `take_audio()`. A custom backend maps
`AudioRequest::kind` and `cue` to effects, music or a music stop. Preserve
queue order, including ties on `tick`. For the supplied backend link
`simant_audio`, construct `audio::Bank bank(resources::read_database(dos, "SOUND"));`
and keep it alive longer than `audio::Mixer mixer(bank);`.

```cpp
#include <simant/mixer.hpp>

void dispatch_tick(simant::audio::Mixer& mixer,
                   std::span<const simant::AudioRequest> due) {
    for (const auto& request : due) mixer.dispatch(request);
}
```

Group requests due at the same audio tick. Copy or consume the unsigned
8-bit mono span from `mixer.render_tick()` before the next tick.
`finish_pass()` services the sequencer even on a pass with no ticks.

When synchronising sound with events and transitions, drain all three
queues together. Each request records how many entries in each other queue
preceded it (`events_before` and `transitions_before`). These counts
don't order events against transitions. Keep presentation delays and
random choices local. `audio::SoundRandom` offers a separate stream. See [audio](../audio.md) and [playback tests](../../tests/playback.cpp).
