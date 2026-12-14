# Architecture

The six engine and content libraries build with the C++20 standard library alone.
The root [CMake file](../CMakeLists.txt) also selects the [desktop frontend](frontend.md)
when SDL3 and SDL3_ttf are available, and tests with `BUILD_TESTING`.
The desktop prototypes and DOS comparison
tools live in [archive](../archive/README.md) outside the target graph.

| Library | Responsibility | Direct library dependencies |
|---|---|---|
| `simant_core` | Simulation state, rules, commands, observations, identity and step operations | None |
| `simant_engine` | Owns one game, validates commands, admits steps, reports state and resolves decisions | core |
| `simant_import` | Converts DOS saves through the private validated construction interface | engine, core |
| `simant_resources` | Reads databases, selects artwork and decodes graphics, sound data, text, sine words and Windows Help | None |
| `simant_render` | Drawing primitives, local world artwork, scaling, text and palette operations | resources, engine public headers |
| `simant_audio` | Sample bank, voices, sequencing and mixing | core, resources |
| `simant_frontend` | Windows-edition desktop, ribbons, views, dialogs, commands, sound and shared UI | engine, render, resources, audio, SDL3, SDL3_ttf, Clay |
| `simant` | Desktop window, input, clock and offscreen script runner | frontend |

[WorldPictures](../resources/include/simant/world_pictures.hpp) is a header-only
consumer of the public engine observations and [Artwork](../resources/include/simant/artwork.hpp).
A renderer can borrow the same terrain, life, spider and Yard frames without
linking the drawing library. See [artwork selection](windows-interface.md#artwork-selection).

The [desktop](../app/game.hpp) uses one SDL host. Child frames, the
interchangeable ribbons and modal surfaces live in the client. The
[shared UI](../app/ui/ui.hpp) measures text, lays out controls and tracks
focus and pointer input. The [script runner](../app/script.cpp) drives
the same frontend on a software surface. See the [Windows inventory](frontend-checklist.md).

## Ownership

[Engine](../engine/include/simant/engine.hpp) owns its
[Simulation](../core/include/simant/simulation.hpp) privately. Copying an
engine copies the entire game and unspent time. Clients send commands
and consume snapshots and ordered outputs through
[public headers](../engine/include/simant). The core uses the same
domain types. Linking the engine exposes only its own include directory.
A game has no global state, device callbacks, wall clock or filesystem
dependency. Separate games can advance independently.
The [test build](../tests/CMakeLists.txt) compiles a separate engine
with a mutable fixture accessor. The public engine and client tests use
the production header.

Core operations take the game by reference. Mutation and observations
are separate. The step computes deadlines from its admitted iteration
and accepts lesson input explicitly. Operations report typed
[events and decisions](../engine/include/simant/events.hpp) at the point
where they occur. An interrupted operation records the phase and the
locals required to continue. [Engine behaviour](engine.md) specifies
the clocks, checkpoint semantics and answers to pending decisions.

Ant lists own ordered records. Occupancy grids, carried brood, heads and
tails can represent different aspects of the same individual. The
[identity table](../core/include/simant/identity.hpp) moves alongside
these records, tracks custody and emits transitions. Target searches
still follow the simulation's list order and occupancy rules.

## Arithmetic and ordering

* [num.hpp](../core/include/simant/num.hpp) implements the original
  integer widths, signedness, promotions, wrap, shifts and truncating
  division. Use these types for simulation calculations. Use
  [array.hpp](../core/include/simant/array.hpp) for indexed tables.
  Preserve sentinels, inactive slots, traversal direction, ties and
  the order of writes. A failed bound or unsupported input raises a
  named fault.
* [rng.hpp](../core/include/simant/rng.hpp) keeps the 16-bit simulation
  stream and the independent runtime generator in each game. A masked
  draw and a remainder draw are distinct operations. A sound roll or
  deadline that affects a stream belongs to the calling operation,
  including when playback is muted.
* Keep source links on simulation functions as `// recon:` tags.
  Consult the reconstructed source and semantic evidence for behavior
  that depends on shared counters, aliasing or integer conversions.
  The [decisions](decisions.md) govern intentional differences.

## Execution map

[Commands](../engine/src/commands.cpp) enter through `Engine::apply`.
It calls `can` before dispatch. Cell orders store a goal for
[ant movement](../core/src/yellow_ant.cpp). Colony controls, experiment
strokes and patch transfers run during the command. Queries read the
same game through [state.cpp](../engine/src/state.cpp).

[Engine::advance](../engine/src/engine.cpp) spends an interval before
calling `step`. Direct steps use the same admission check. An admitted
step increments the iteration, then `finish_step` supplies the clock and
lesson input to the scheduler. A decision answer re-enters the scheduler
at the saved phase unless the result is final.

[do_ant_sim](../core/src/step.cpp) advances the cycle and game
time once. Feeding and scent work run at their scheduled intervals.
Yard, water, pits, spider and the alternating caterpillar update precede
strategy and the population reset. Surface, black and red lists run in
order. Player health, population tally, movement, feedback and outcome
finish the step. The shared list cursor and order of compaction matter
when a handler moves a body to a different list.
