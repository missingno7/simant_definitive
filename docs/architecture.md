# Architecture

The six C++20 libraries build with the standard library alone. The root
[CMake file](../CMakeLists.txt) selects the libraries and, with
`BUILD_TESTING`, their tests. The desktop prototypes and DOS comparison
tools live in [archive](../archive/README.md) outside the target graph.

| Library | Responsibility | Direct library dependencies |
|---|---|---|
| `simant_core` | Simulation state, rules, commands, observations, identity and step operations | None |
| `simant_engine` | Owns one game, validates commands, admits steps, reports state and resolves decisions | core |
| `simant_import` | Converts DOS saves through the private validated construction interface | engine, core |
| `simant_resources` | Reads databases, decodes graphics, sound data, text, sine words and Windows Help | core |
| `simant_render` | Drawing primitives, scaling, text and palette operations | resources |
| `simant_audio` | Sample bank, voices, sequencing and mixing | core, resources |

## Ownership

[Engine](../engine/include/simant/engine.hpp) owns its
[Simulation](../core/include/simant/simulation.hpp) privately. Copying an
engine copies the entire game and unspent time. Clients send commands
and consume snapshots and ordered outputs through
[public headers](../engine/include/simant). The core uses the same
domain types. Linking the engine exposes only its own include directory.
A game has no global state, device callbacks, wall clock or filesystem
dependency. Separate games can advance independently.
Only the [test accessor](../tests/engine/access.hpp) gives fixtures
mutable access to the game inside an engine.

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

## Checks

Run `python tools/check.py` with a separate build directory per compiler.
The script checks conditional integer expressions, configures CMake,
builds with warnings as errors and runs CTest. Set `SIMANT_ASSETS` to
the original DOS files and `SIMANT_WINDOWS_ASSETS` to the directory
containing SIMANT.HLP. Resource files remain outside version control.

The tests exercise numeric semantics, generation, orders, clock and
random-stream contracts, identity, interruption, replay, resource
decoding, drawing and playback. A dependency check guards core isolation
and the engine's single link. The paired soak compares visits and
continuation hashes with tracking enabled and disabled. Regression
constants come from causally verified product runs. See the
[engine checks](engine.md#verification) for the distinction between the
directed contracts and the regression suite.
