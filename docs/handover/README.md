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

**A replacement frontend can use the engine unchanged.** The fixed rows
record the [D28](../decisions.md#d28-the-engine-stands-without-our-frontend-simant-itself-is-the-design-reference-owner-2026-12-14)
boundary changes. Other rows describe choices left to clients.

### Dependencies and public vocabulary

Checked includes, names and [CMake links](../architecture.md) under `core/`
and `engine/`, the [public headers](../../engine/include/simant), and
[observation producers](../../engine/src/state.cpp). [Dependency tests](../../tests/core/dependencies.cmake)
check the link graph. The SDL-free [build](build.md) exercises the public path.

| Boundary | Verdict and evidence | Implementation or next step |
| --- | --- | --- |
| Core and engine | **Pass.** No includes, links or symbols from `app/`, `render/`, `audio/`, `resources/` or SDL. Core links nothing. Engine links only core privately. `simant/audio.hpp` belongs to engine. `src/ui` and `src/resources` in provenance comments refer to the reconstruction. | None. Keep the public include and link checks. |
| Screen and input | **Pass.** No screen pixels, windows, widget IDs, fonts, camera or display scale. `Selection` temporarily changes pause and admission. Lesson focus is an exercise, with no window handles. | Keep these logical actions. Keep inspection selection local. |
| `terrain_art` | **Fixed.** `CellInfo::terrain_variant` carries the stored stamp. Map reads it directly. | [WorldPictures](../../resources/include/simant/world_pictures.hpp) applies the underground bias. [Pixel tests](../../tests/world_art.cpp) cover every byte and all three planes. |
| `unnamed_art` | **Fixed.** `AntMark` distinguishes the two unnamed forms. Part and heading preserve residual tails. | The resources library computes Life rows and slots. |
| `PictureKey`, `TextKey`, `PromptKey`, `SpeechKey` and `AudioRequest::id` | **Fixed.** Named event keys and `AudioRequest::cue` replace encoded records. | [Resource lookups](../../resources/include/simant/event_content.hpp), [audio mapping](../../audio/include/simant/cues.hpp) and [content references](observations.md#content-references). |
| `SpiderState::motion_phase` | **Domain pose.** The [spider cycle](../../core/src/spider.cpp) can reverse or advance twice and supplies the dying pose. A display clock cannot reconstruct it. | Keep the phase. Select images outside the engine. |
| `Environment::motion` | **Fixed.** `YardPose` reports family, phase, facing and origin. Task, route and progress are unchanged. | The resources library selects the frame and offsets. [Property captures](../../app/tests/property.py) check three resolutions. |
| `DoorMovement` and `LaserHit` | **Domain events.** Door opening or closing and the firing origin can be lost across a batch. Laser coordinates are surface-cell sixteenths at firing. `Event::place` is the target cell. | Keep both. Convert world units at draw time. |
| `retained_history` | **Domain data.** All 64 chronological samples include initial padding. `history` is the shorter scoring interval. | Keep both. Graph scaling stays local. |
| `practice_colonies` | **Domain scenario.** A populated Full Game exercise has distinct generation and reseeding rules. | Keep the factory. The special filename belongs to the desktop. |
| Stroke continuations | **Domain input.** The preceding cell and repeated samples affect tool applications and random draws. No pointer or capture state crosses the boundary. | Keep ordered samples and the continuation flag. |

### Which pieces can be replaced separately?

| Boundary | Verdict and evidence | Implementation or next step |
| --- | --- | --- |
| `render/` inside the desktop | **Conditional.** A compatible implementation can replace it without changing game flow. [`game.hpp`](../../app/game.hpp) stores concrete `WorldArt`, `WorldView` and `Renderer`. `Camera::draw`, `Game::mapRaster` and Yard drawing assume packed RGBA, native sizes and SDL uploads. A different drawing API requires editing those callers. | Keep the existing drawing signatures or adapt just those paint paths. No plugin interface. |
| Artwork without render | **Pass.** [Artwork](../../resources/include/simant/artwork.hpp) is in standalone `simant_resources`. [WorldPictures](../../resources/include/simant/world_pictures.hpp) adds public engine headers only. | None. Use the [tile example](presentation.md#use-original-frames-in-another-renderer). |
| Desktop access to internals | **Fixed.** [Sound](../../audio/include/simant/mixer.hpp) owns its random stream and hides playback internals. [Windows content](../../resources/include/simant/windows_content.hpp) includes public ribbon and registration readers. | [CMake test](../../app/tests/public_headers.cmake) checks include paths and relative includes. |

### Game flow a second frontend would have to choose

All functions below are `Game` members. The engine already validates the
resulting commands. These choices matter when matching desktop behaviour.

| File and function | Verdict and evidence | Implementation or next step |
| --- | --- | --- |
| [orders.cpp](../../app/orders.cpp) `go`, `orders` | **Fixed.** `Engine::default_action` uses the same dispatch as admission. `player_at` covers the controlled spider and ant marks. | The client chooses gestures, menu entries and focus. |
| [property.cpp](../../app/property.cpp) `yardAction`, `transfer`, `yardFocusLost` | **Fixed.** Both editions disable automatic dispersal before preview if stock is available. Cancellation keeps it manual. | Send `BeginPlacement` on entry. Only `PlaceQueen` spends stock. [Directed tests](../../tests/engine/test_commands.cpp). |
| [tutorial.cpp](../../app/tutorial.cpp) `teach`, `pollLesson`, `scrollPosition` | **Shared policy.** Desktop repeats which goals latch and which need samples. Scroll is measured by a camera coordinate sum. | Expose the input kind with each objective. Keep detection of equivalent actions local. |
| [game.cpp](../../app/game.cpp) `start`, `advance` and [files.cpp](../../app/files.cpp) `commitFile` | **Session policy.** Start reapplies notification choices. Load asks for pause. Menus stop elapsed input. | Document these choices for parity. Keep clock conversion, files and preferences in clients. |
| [dialogs.cpp](../../app/dialogs.cpp) `queueDialog`, `nextDialog`, `dismissDialog`, `finishResult` | **Client sequencing.** Notices precede relocation, payoff or result. A loaded decision can have no event left. | Use `pending()` as authority. Keep dismissal and timing local. |
| [experiment.cpp](../../app/experiment.cpp) `paintStroke`, `extendStroke` | **Input policy.** Held samples and modifiers determine the command stream. | Preserve sample order for replay. The engine already applies the tool rules. |
| [sound.cpp](../../app/sound.cpp) `audioRequests` | **Ordering gap.** Desktop reconstructs same-step human versus animal ordering from scheduler knowledge. Audio counts alone give no total order between events and transitions. | If exact cross-stream order matters, stamp both streams with a common sequence number. Keep sound choices local. |
