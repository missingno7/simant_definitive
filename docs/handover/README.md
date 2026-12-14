# Build a client for SimAnt Definitive

Start with the [text client](../../tests/example/main.cpp). It runs a Quick Game,
exchanges bodies, saves and reloads, then draws a patch of the nest around the
ant you left behind. Its only project include is `<simant/engine.hpp>`.

| If you want to… | Read |
| --- | --- |
| Run the example or link a C++20 program | [Build and test without SDL](build.md) |
| Trace one order through the world | [How the simulation runs](simulation.md) |
| Drive time and handle player decisions | [Start a frontend](frontend.md) |
| Track bodies, read a map or save a game | [Commands, outputs and identity](observations.md) |
| Supply sine samples, pictures and text | [Load original assets](assets.md) |
| Change drawing, art direction or sound | [Replace presentation](presentation.md) |

## Independence audit

**A replacement frontend can use the engine unchanged.** The remaining
[D28](../decisions.md#d28-the-engine-stands-without-our-frontend-simant-itself-is-the-design-reference-owner-2026-12-14)
concerns involve content encodings and desktop policies. The fixes below
are proposals for the supervisor. No gameplay or presentation code changed.

### Dependencies and public vocabulary

Checked includes, names and [CMake links](../architecture.md) under `core/`
and `engine/`, the [public headers](../../engine/include/simant), and
[observation producers](../../engine/src/state.cpp). [Dependency tests](../../tests/core/dependencies.cmake)
check the link graph. The SDL-free [build](build.md) exercises the public path.

| Boundary | Verdict and evidence | Smallest fix |
| --- | --- | --- |
| Core and engine | **Pass.** No includes, links or symbols from `app/`, `render/`, `audio/`, `resources/` or SDL. Core links nothing. Engine links only core privately. `simant/audio.hpp` belongs to engine. `src/ui` and `src/resources` in provenance comments refer to the reconstruction. | None. Keep the public include and link checks. |
| Screen and input | **Pass.** No screen pixels, windows, widget IDs, fonts, camera or display scale. `Selection` temporarily changes pause and admission. Lesson focus is an exercise, with no window handles. | Keep these logical actions. Keep inspection selection local. |
| `terrain_art` | **Leak.** `read_cell` converts stored terrain to a bank index, subtracting `0x70` underground. [Map drawing](../../app/map.cpp) reverses that conversion. Random floors and shaped edges carry information. | Preserve the stored variant and move the bank conversion to `WorldPictures`. Verify all stamped variants before retiring the index. |
| `unnamed_art` | **Leak.** A Life slot distinguishes two unnamed rows and a residual player tail. `Caste::unknown` alone loses that distinction. | Expose distinct mark variants and orientation. Compute slots only in resources. |
| `PictureKey`, `TextKey`, `PromptKey`, `SpeechKey` and `AudioRequest::id` | **Content coupling.** [Events](../../engine/include/simant/events.hpp) include original illustration and text numbers, list offsets and dialog names. Audio uses stable cue numbers. These are replaceable but require a mapping. | Prefer named meanings. Move numeric record lookup to resources and document cue IDs. Preserve unknown and lesson variants. |
| `SpiderState::motion_phase` | **Domain pose.** The [spider cycle](../../core/src/spider.cpp) can reverse or advance twice and supplies the dying pose. A display clock cannot reconstruct it. | Keep the phase. Select images outside the engine. |
| `Environment::motion` | **Mixed.** [Yard](../../core/src/yard.cpp) origins, task, route and progress describe movement. Raw frame codes also encode poses such as human `900..903` for a door. | Keep the positions and timing. Name the pose families and expose a phase within each, leaving artwork offsets to resources. |
| `DoorMovement` and `LaserHit` | **Domain events.** Door opening or closing and the firing origin can be lost across a batch. Laser coordinates are surface-cell sixteenths at firing. `Event::place` is the target cell. | Keep both. Convert world units at draw time. |
| `retained_history` | **Domain data.** All 64 chronological samples include initial padding. `history` is the shorter scoring interval. | Keep both. Graph scaling stays local. |
| `practice_colonies` | **Domain scenario.** A populated Full Game exercise has distinct generation and reseeding rules. | Keep the factory. The special filename belongs to the desktop. |
| Stroke continuations | **Domain input.** The preceding cell and repeated samples affect tool applications and random draws. No pointer or capture state crosses the boundary. | Keep ordered samples and the continuation flag. |

### Which pieces can be replaced separately?

| Boundary | Verdict and evidence | Smallest fix |
| --- | --- | --- |
| `render/` inside the desktop | **Conditional.** A compatible implementation can replace it without changing game flow. [`game.hpp`](../../app/game.hpp) stores concrete `WorldArt`, `WorldView` and `Renderer`. `Camera::draw`, `Game::mapRaster` and Yard drawing assume packed RGBA, native sizes and SDL uploads. A different drawing API requires editing those callers. | Keep the existing drawing signatures or adapt just those paint paths. No plugin interface. |
| Artwork without render | **Pass.** [Artwork](../../resources/include/simant/artwork.hpp) is in standalone `simant_resources`. [WorldPictures](../../resources/include/simant/world_pictures.hpp) adds public engine headers only. | None. Use the [tile example](presentation.md#use-original-frames-in-another-renderer). |
| Desktop access to internals | **Private headers.** [Sound](../../app/sound.cpp) uses its own `SimRng` via core headers exported by `simant_audio`. [`Game::ribbonArt`](../../app/assets.cpp) and [`registration`](../../app/dialogs.cpp) use private resource readers. | If reusing these features, isolate the random stream in audio and expose the needed data readers in resources. |

### Game flow a second frontend would have to choose

All functions below are `Game` members. The engine already validates the
resulting commands. These choices matter when matching desktop behaviour.

| File and function | Verdict and evidence | Smallest fix |
| --- | --- | --- |
| [orders.cpp](../../app/orders.cpp) `go`, `orders`, `playerAt` | **Rule duplication.** Context actions choose food request, attack, dig, drop or pickup. Spider picking repeats the engine's distance test. | Expose the default interaction for a location using existing admission logic. Keep gesture and menu policy local. |
| [property.cpp](../../app/property.cpp) `yardAction`, `transfer`, `yardFocusLost` | **Gameplay difference on cancel.** The desktop sends `SetDispersal{false}` on entry, even if placement is later cancelled. `PlaceQueen` alone disables automatic dispersal only on success. | Decide whether entry must have that effect. If so, expose [`begin_placement`](../../core/src/yard.cpp). Keep preview and repeat gestures local. |
| [tutorial.cpp](../../app/tutorial.cpp) `teach`, `pollLesson`, `scrollPosition` | **Shared policy.** Desktop repeats which goals latch and which need samples. Scroll is measured by a camera coordinate sum. | Expose the input kind with each objective. Keep detection of equivalent actions local. |
| [game.cpp](../../app/game.cpp) `start`, `advance` and [files.cpp](../../app/files.cpp) `commitFile` | **Session policy.** Start reapplies notification choices. Load asks for pause. Menus stop elapsed input. | Document these choices for parity. Keep clock conversion, files and preferences in clients. |
| [dialogs.cpp](../../app/dialogs.cpp) `queueDialog`, `nextDialog`, `dismissDialog`, `finishResult` | **Client sequencing.** Notices precede relocation, payoff or result. A loaded decision can have no event left. | Use `pending()` as authority. Keep dismissal and timing local. |
| [experiment.cpp](../../app/experiment.cpp) `paintStroke`, `extendStroke` | **Input policy.** Held samples and modifiers determine the command stream. | Preserve sample order for replay. The engine already applies the tool rules. |
| [sound.cpp](../../app/sound.cpp) `audioRequests` | **Ordering gap.** Desktop reconstructs same-step human versus animal ordering from scheduler knowledge. Audio counts alone give no total order between events and transitions. | If exact cross-stream order matters, stamp both streams with a common sequence number. Keep sound choices local. |
