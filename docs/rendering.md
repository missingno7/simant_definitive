# Rendering and decoded art

**Keep the software renderer for comparison and capture. Prove the engine contract first, then prototype GPU-resident tiles and sprites alongside a separate UI trial.** At 4K and 8× the dummy software backend took 49.30 ms per frame. Drawing the landscape alone took 0.27 ms in a separate run. Smooth motion, fractional zoom and shared art across views justify the GPU experiment. The timings give no basis for choosing a GPU API or UI toolkit.

Under [D11–D19](decisions.md#d11-the-product-engine-has-no-desktop-the-dos-schedule-is-a-development-only-reference-owner-2026-12-13), the client combines **step observations** with **decoded art**. It owns their mapping, history, cameras, animation, visibility and compositing. Each input is independent of the other’s storage and of the graphics device. The [DOS session](architecture.md) remains a development client.

## What the current client pays for

`game/world.cpp` uses `scene::untinted_world` for the visible cells. It strips
messages and splits out terrain to paint scent beneath Life. Yard instead
filters `yard_overview` and resamples a 513×226 image on the CPU. Previews
already show other planes, but `game/cards.cpp` paints them into the UI.
`game/draw.cpp` keeps world and full-resolution overlay separate.
`game/shots.cpp` flattens them headlessly. `game/main.cpp` reads drawable
pixels and display scale, reuses two streaming textures while sizes match
and updates both in full each frame.

SimAnt `0853541`, Windows, Ryzen 9 7950X3D, MinGW GCC 12.2 Release
(`-O3 -DNDEBUG`, `-Wno-error=restrict` for GCC string diagnostics), SDL 3.4.16.
A temporary in-process timing harness used the unchanged play sources, hidden
windows and both `SDL_VIDEODRIVER=dummy` and `SDL_VIDEO_DRIVER=dummy`.
SDL reported **dummy / software** at the requested pixel sizes.

Quick seed 12345, `play::script(session,1580)`, then select surface. Repaint
that fixed step with default previews and overview, scent off, UI scales
100/125/200% respectively. Per case, discard 12 warm-ups and time 100 frames
with `steady_clock`. Values in ms are medians except the final column.

| Output | Zoom | World buffer | Landscape alone | Layout + draw | SDL | Full frame | p95 |
|---|---:|---|---:|---:|---:|---:|---:|
| 1280×720 | 2× | 656×336 | 0.54 | 5.39 | 1.10 | 6.66 | 7.01 |
| | 4× | 336×176 | 0.12 | 5.02 | 1.11 | 6.27 | 6.55 |
| | 8× | 176×80 | 0.03 | 4.94 | 1.14 | 6.19 | 6.53 |
| 1920×1080 | 2× | 976×496 | 1.19 | 10.24 | 2.63 | 13.20 | 13.55 |
| | 4× | 496×240 | 0.24 | 9.21 | 2.54 | 12.01 | 12.41 |
| | 8× | 240×144 | 0.07 | 9.06 | 2.76 | 12.11 | 12.92 |
| 3840×2160 | 2× | 1936×976 | 4.74 | 41.86 | 11.53 | 54.61 | 56.62 |
| | 4× | 976×496 | 1.20 | 38.28 | 11.33 | 50.54 | 51.97 |
| | 8× | 496×272 | 0.27 | 36.64 | 11.76 | 49.30 | 50.40 |

Full frame spans `layout`, `draw`, the `game/main.cpp` clear, clip, two
`Texture::paint` calls and present, through frame/layout destruction. SDL
includes software scaling and blending. Landscape is a separate repeat of
`game/world.cpp::landscape` with layout and HUD storage ready, already part of
draw. Columns do not add. Excluded startup, input, simulation, audio and the
8 ms sleep. Warm caches and a stationary view omit invalidations. No GPU,
bus transfer, display latency, vsync, moving workload or multi-view throughput
was measured.

* **CPU raster and upload.** Simple clipping, palette operations, exact masks
  and reproducible headless pixels. Integer zoom cheaply magnifies a small
  16-pixel-per-cell raster. Each extra view costs another composition. Smooth
  fractional motion and zoom would need resampling or finer rasterisation.
  At 4K/8× the world is only 0.51 MiB, yet the full straight-alpha overlay
  still supplies 31.64 MiB per frame to `SDL_UpdateTexture`. These are buffer
  sizes. The timings do not isolate UI painting from allocation and layout.
* **Resident textures.** Share art across views, batch visible quads in
  compositing order, reuse static terrain and update small scent textures
  independently. Fractional transforms and native-density artwork become
  practical. Costs include per-view visibility and submission, fill and
  overdraw, texture lifetime, filtering seams and blend/palette parity.
  A full CPU overlay would retain its costs. Neither backend solves identity
  or supplies missing observations.

## Our experience with pre2_definitive

Pre2 at `ea85cdd` is one local example of presenting discrete updates. Paths are relative to its `src/`. These mechanisms and the six games below are **architectural inspiration only**. No game code, shaders, data or runtime are proposed for import. Original assets remain subject to their own terms.

| Experience | Where it applies here |
|---|---|
| `assets/store.hpp` separates GameAssets and LevelAssets. `assets/sprites.hpp` SpriteFrame retains signed hot spots. `render/assets.hpp` RenderAssets borrows immutable data. | Keep offsets through trimming and rebuild client caches independently of decoding. SimAnt needs format-specific coverage. |
| `game/scene.hpp` GameplayScene records painted cells, ordered sprites and camera. `game/follow_camera.*` affects activation and culling. | A single camera plus wider margins loses offscreen and obscured subjects. Expose all planes independently of what was painted. |
| `game/present_state.hpp` and `game/present_sprites.cpp` track slot generations across allocation and reuse. | Track lifetime at the source, including unseen births. An ant can change slots during compaction in `core/src/ant_lists.cpp` without changing identity. |
| `runtime/game.cpp` collects timed publications. `render/presenter.*` keeps 32 pictures and samples one frame behind. `render/motion.cpp` Pose moves attachments and camera together and suppresses large jumps. | Keep bounded history and common sampling. Use declared discontinuities, since distance cannot identify a body change. Measure the input cost of a step of delay, about 165 ms at Normal. |
| `render/faithful.*` produces an IndexedFrame. `platform/platform_present.cpp` uploads UI on version changes. | Retain endpoint checks and measure avoided panel uploads. The GPU atlas experiment needs separate evidence. |

## What mature games do

Read-only source snapshots from `C:/tools/reference-src/PROVENANCE.md`. Paths start at each clone root. OpenRA `b70cab2b`, OpenTTD `50b841db`, OpenRCT2 `8c2557f4`, Widelands `d9c6034b`, CorsixTH `1a338e6e` and Mindustry `19a0f40d` were inspected without running them.

### Assets and caching

- CorsixTH `CorsixTH/Lua/graphics.lua` Graphics:loadSpriteTable keys original TAB/DAT sheets by name and palette. Graphics:updateTarget rebuilds device resources.
- OpenRA `OpenRA.Game/Graphics/SpriteCache.cs` LoadReservations groups file reads, validates requested frames and deduplicates equivalent conversions.
- Widelands `src/graphic/image_cache.cc` ImageCache::fill_with_texture_atlases retains replaced images because widgets still borrow them.

**Adopt** immutable decoded frames and stable keys including variants. Resolve once per art set and rebuild device handles centrally so old pages can retire without invalidating inspectors.

### Atlases and batching

- OpenRA `OpenRA.Game/Graphics/SheetBuilder.cs` Allocate packs rows with margins. `OpenRA.Game/Graphics/SpriteRenderer.cs` Flush uploads quads once and draws successive blend spans across up to eight sheets.
- Widelands `src/graphic/render_queue.cc` make_key_opaque favours state grouping while make_key_blended prioritises depth.
- Mindustry `core/src/mindustry/graphics/FloorRenderer.java` cacheChunk and recacheTile maintain 30×30 terrain chunks per layer.

**Simplify** to padded tile grids and packed sprite pages. Batch adjacent quads with compatible page, blend and clip in painter order to preserve overlaps. Start with visible rows on these small maps and add terrain caches only if submission time warrants them.

### Indexed art, palettes and recolouring

- CorsixTH `CorsixTH/Src/th_gfx_sdl.cpp` render_target::create_palettized_texture expands pixels before upload. sprite_sheet::_makeAltBitmap remaps an alternate variant.
- OpenRA `OpenRA.Mods.Common/Traits/Palettes/PlayerColorPalette.cs` LoadPlayerPalettes derives player palettes. `glsl/combined.frag` SamplePalettedBilinear looks up four colours before blending.
- OpenRCT2 `data/shaders/drawrect.frag` main tests masks, discards index zero and applies range remaps. `data/shaders/applypalette.frag` main resolves final colours.

**Simplify** the first prototype by expanding verified variants to RGBA once. SimAnt can display opaque zero, so preserve independent coverage. Test indexed lookup if measurements show excessive memory use or frequent palette uploads. Filter colours only after lookup.

### Independent views

- OpenTTD `src/viewport_gui.cpp` ExtraViewportWindow owns a separate viewport. `src/viewport.cpp` UpdateViewportPosition handles pan or follow, and TranslateXYToTileCoord inverts the transform.
- Widelands `src/ui/game/watchwindow.cc` WatchWindow::draw shares the parent renderer. WatchWindow::think follows the unit’s drawn position.
- Mindustry `core/src/mindustry/graphics/MinimapRenderer.java` getRegion samples a camera-centred image and drawEntities projects markers separately.

**Adopt** independent cameras over one published step, including an inspector inset. Route input to the clicked view directly. The yard needs a patch projection because it represents facts absent from a scaled surface.

### Interpolation and lifecycle

- Widelands `src/logic/map_objects/bob.cc` Bob::calc_drawpos clamps progress between walk times. `src/logic/map_objects/map_object.cc` ObjectPointer::get resolves serials and detects removal.
- OpenRCT2 `src/openrct2/entity/EntityTweener.cpp` preTick and postTick pair visible subjects. removeEntity invalidates entries, while tween and restore temporarily move live objects.
- Mindustry `annotations/src/main/java/mindustry/annotations/entity/EntityIO.java` writeInterpolate permits a network fraction up to 2. `core/src/mindustry/core/NetClient.java` readSyncEntity snaps new subjects.

**Avoid** extrapolation, visibility-based pairing and live writes. Keep two client endpoints per individual and preserve intervening changes through catch-up. Clamp to those endpoints so an ant cannot appear past a wall, and cut on replacement so a hidden death cannot look like a walk.

### Layers and overlays

- OpenRA `OpenRA.Game/Graphics/WorldRenderer.cs` GenerateRenderables breaks depth ties by input order. Draw and DrawAnnotations separate terrain, actors, shroud and labels.
- Mindustry `core/src/mindustry/graphics/FogRenderer.java` drawFog combines persistent and per-frame fields.
- Widelands `src/ui/wui/interactive_player.cc` InteractivePlayer::draw_map_view filters statistics and hints by visibility.

**Simplify** to ground, scent, objects, actors, environment and annotations with stable ties. Update each changed field once per step and share it across views. Local styling keeps an alarm overlay in one view from hiding actors in another.

### Simulation, rendering and UI separation

- OpenRA `OpenRA.Game/Game.cs` InnerLogicTick wraps UI and render ticks in `OpenRA.Game/Sync.cs` RunUnsynced, which can compare hashes before and after.
- Widelands `src/graphic/animation/animation.cc` Animation::blit calls trigger_sound, tying an audible effect to drawing.
- CorsixTH `CorsixTH/Lua/app.lua` App:init seeds a cosmetic random stream for effects such as camera shake.

**Adopt** read-only observations and debug hash checks. Consume audio intentions once outside views and isolate cosmetic randomness from both simulation streams. A hash alone cannot detect duplicated output.

### Commands and validation

- OpenTTD `src/command_func.h` CommandHelper::Execute tests and executes the same procedure with different flags. `src/command.cpp` InternalExecuteProcessResult normally checks agreement.
- OpenRCT2 `src/openrct2/actions/GameActionRunner.cpp` ExecuteInternal calls QueryInternal before dispatch. Enqueue records tick and sequence. `src/openrct2/actions/GameActionResult.h` Result carries status and message arguments.
- CorsixTH `CorsixTH/Lua/dialogs/patient.lua` UIPatient:updateInformation and goHome separately decide whether to offer and perform the action.

**Adopt** one pure rule query, repeat it at execution and return typed refusals. Record step and input order. Duplicated widget checks can disagree with shortcuts or a headless client.

### Inspection and picking

- CorsixTH `CorsixTH/Src/th_map.cpp` level_map::hit_test reverses paint order. `CorsixTH/Src/th_gfx_sdl.cpp` sprite_sheet::hit_test_sprite undoes flips and checks alpha.
- OpenRA `OpenRA.Mods.Common/Orders/UnitOrderGenerator.cs` GetCursor and OrderInner share OrderForUnit for target selection.
- Mindustry `core/src/mindustry/ui/fragments/PlacementFragment.java` hovered respects UI capture. build avoids rebuilding controls while the displayed subject and context are unchanged.

**Adopt** front-to-back picking when the UI has not captured the pointer. The studies disagree on traversal direction. Reverse the painter’s back-to-front order as CorsixTH does, so the topmost covered pixel wins. Let holes fall through to lower sprites or the cell, then validate the chosen ID against current state.

### UI composition and high-DPI

- OpenTTD `src/widget.cpp` NWidgetHorizontal::SetupSmallestSize measures children before AssignSizePosition allocates space. `src/gfx.cpp` AdjustGUIZoom refreshes metrics and caches.
- OpenRA `OpenRA.Game/Graphics/SpriteFont.cs` SetScale invalidates glyph caches. `OpenRA.Platforms.Default/FreeTypeFont.cs` CreateGlyph rasterises at device density.
- Mindustry `core/src/mindustry/core/UI.java` loadSync and update use Arc Scene for input and drawing. `core/src/mindustry/ui/Fonts.java` mergeFontAtlas combines fonts and UI regions.

**Adopt** content measurement, reflow and final-density glyphs. Separate device density, user scale and world zoom to keep text sharp and pointer coordinates aligned on fractional displays.

### Profiling and verification

- Mindustry `core/src/mindustry/core/PerfCounter.java` begin and end collect CPU timings for separate work including UI and rendering. `core/src/mindustry/core/Renderer.java` takeMapScreenshot excludes UI and weather.
- OpenTTD `src/framerate_gui.cpp` PerformanceData::Add keeps rolling timings by subsystem. `src/screenshot.cpp` LargeWorldCallback draws an independent viewport in blocks.
- Widelands `src/commands/cmd_replay_sync_read.cc` CmdReplaySyncRead::execute checks replay hashes. `src/graphic/graphic.cc` Graphic::refresh can capture the backbuffer before swap.

**Adopt** separate state, pixel and timing checks. The studies found capture paths but no automated image comparison or matched multi-view benchmark. A map-only capture misses UI regressions, and CPU timers cannot establish GPU cost.

## Requirements on each input

Status follows the product revision of [engine.md](engine.md) (“Driving a game” and “Frontend work still open”) and D18/D19. **Present** includes capabilities available through current decoders or low-level queries. **Planned** means explicit follow-up in the engine notes. **Missing** identifies gaps beyond those plans. A low-level query alone does not close the public API requirement.

### Decoded art

| Status | Requirement and evidence |
|---|---|
| Present | `resources/include/simant/resources.hpp` and `resources/src/{database,graphics}.cpp` provide source keys, dimensions, indexed pixels, palettes, pictures and 16×16 tiles. HCEGANT banks 9/10 are opaque house/yard terrain. Pictures encode masked-out pixels as 0xff. Zero can be opaque. |
| Present | Life banks 15–17 (surface) and 18–20 (nests) have replacement masks. Banks 13/14 preserve a separate prefix for planar recolouring. Applying it at the same sprite index does not reproduce the expanded banks (`simant_recon/docs/formats.md`, HEXA). Use the expanded banks for verified VGA variants. |
| Missing | Stable art keys independent of database IDs, frame order and atlas placement. Map terrain variants, species, caste, direction, load, activity and body part to art. Keep colony, controlled-body highlight and palette choice distinct. Include picture and illustration lookup. |
| Missing | Per-frame logical size, anchor, signed offset, attachment points, palette/variant and coverage semantics. Supply clip membership, order, timing or semantic phase selection and loop/end behaviour. The shipped data has bitmap frames, no kind-12 animation set. Recover original bindings from verified selectors and placement tables. Keep cosmetic pacing client-side. |

After trimming, retain page, inner rectangle and original anchor. Extrude edges for filtering and keep indices discrete. Replacement art supplies the same keys and logical placement at its own resolution. Report missing bindings by name and rebuild client caches without changing simulation tables or saves.

### Public engine observations at each step

Evidence comes from `core/include/simant/{observations,world}.hpp` and `core/src/{observations,world}.cpp`. Public product values must use domain terms without exposing historical integers, sprite selectors or list slots.

| Status | Requirement |
|---|---|
| Present | `progress` reports elapsed steps, pause, speed and outcome. `cell_state` reads any valid surface (128×64) or black/red nest (64×64 each) cell, ground predicates, passage, dig/lift facts, occupant and terrain creature. `overview` gives the separate 12×16 yard, patch features, strengths, current and selected patches. |
| Present | Independent raw surface intensities for black/red home and trail plus alarm. Each sample in a 64×32 field covers 2×2 cells. Thresholds, contours and colours belong to the client. |
| Present | `scene::Actor` carries species, facing, colony, caste, load, segment, optional activity and species phase. `player_status` adds control, movement and goal. `interaction_at`, colony, allocation, history, standing and lesson queries support information overlays. |
| Present | One simulation clock. `Engine::step` admits a complete step, including pause-walking. `advance` can admit several with carried credit. `state_hash` includes both generators and that credit. Tracking belongs to the client. |
| Planned | Command values and shared availability for queries and execution, including semantic lesson actions. Ordered notices, animation facts and suspension for decisions replace redraw hooks. Full relocation still needs a choice. |
| Planned | Stable identities through deletion, transfer and compaction, plus versioned checkpoints for continuation, clocks, generators and pending work. Preserve iteration and targeting. |
| Missing | Complete independent layers at a common step and simulation time, with defined read lifetime. Include terrain and tunnel topology, obstacles, entrances, objects (food, stones, eggs), entities, fields, environment and information. Ground flags alone cannot distinguish every terrain variant or separate a creature encoded in terrain. |
| Missing | Enumerate all individuals, including offscreen ants, brood, spider and yard actors, with actual location and precision, linked body parts, semantic activity/phase and controlled subject. Include weather, water and yard hazards independent of redraws. Expose orders and enumerate available actions by subject. |
| Missing | Define identity continuity for birth, death, exchange, replacement and patch changes. Separate control from body identity and test continuity across checkpoints. Occupancy, coordinates and life bytes cannot establish continuity. |
| Missing | Specify the full set of ordered, step-associated changes with subjects, places, endpoints and relevant causes. Distinguish ordinary movement, turns, activity changes, combat, creation, removal, death, relocation, plane crossing, control change, regeneration and patch transfer. Preserve transient events separately from lasting state and pending choices. |

Each view owns its plane or yard projection, bounds, pan, follow target, zoom, clip and layer selection. Interpolate ordinary moves, attached loads and following cameras at the same fraction between steps. Use semantic activity to select a clip, leaving cosmetic frames to the client. Transform once at output density and invert for picking. Cull after sampling with sprite extents. Hold on idle pause. Cut across transfers, relocation and body changes and reset history on load or regeneration. No camera advances time or either generator.

## UI technology remains open

Five custom UIs and one library client all retain substantial screen code.
These are physical lines including comments and blanks in selected slices.
Different scopes and histories preclude ranking cost or inferring engineering hours.

| Game | What the UI owns | Maintenance evidence |
|---|---|---|
| OpenRA | Custom MiniYaml tree, expression layout and glyph caching. 36,336 C# lines in the Game and Mods.Common Widgets trees plus 9,628 YAML lines in `mods/common/chrome/`. | Four widget migrations in `OpenRA.Mods.Common/UpdateRules/Rules/{20230225,20231010}/` include renaming layout substitutions. |
| OpenTTD | Custom nested widgets. 7,240 lines in `src/{widget,window}.cpp` plus 62,739 in top-level `src/*_gui.cpp`. | 27/200 changelog entries matched UI terms, including widget sizing after a font change (#16040). |
| OpenRCT2 | Custom widget arrays and manual resizing. 65,561 C++ lines in `src/openrct2-ui/windows/`. | 36/200 matched, including enlarged UI font mismatch (#24520). |
| Widelands | Custom panels, boxes and style handling. 83,075 C++ lines in `src/ui/` include editor and menus but exclude text rendering. | [23 of 329 paths changed](https://github.com/widelands/widelands/compare/19671c11f4a36e9f020de5c5098f699512dc0271...d9c6034b23033e94d27bd7a11ae799d8cf13baf3). |
| CorsixTH | Custom Lua windows and explicit placement. 27,627 lines in `CorsixTH/Lua/dialogs/` plus sibling window, ui and game_ui scripts combined. Native fonts and graphics are extra. | [66 of 66 paths changed](https://github.com/CorsixTH/CorsixTH/compare/33322b181298175454eee2aa318fa46c619defa2...1a338e6e99ee3a3da6148bad624eedd5ace98418), including formatting. |
| Mindustry | Arc supplies layout and input. Dialogs, fragments and font integration still total 20,354 Java lines in `core/src/mindustry/ui/` plus `core/src/mindustry/core/UI.java`, excluding Arc and gameplay input. | [2 of 85 paths changed](https://github.com/Anuken/Mindustry/compare/84a03a3057b9030b83bc584b13f8cab21b63d3b9...19a0f40d44514f4802a8b79770456e7e32e34da0). |

Depth-one clones limit churn analysis. The changelog sample counts whole words window, widget, tooltip, dialog, button, GUI, UI and font (including plurals except windows) in the first 200 bullets of `changelog.md` and `distribution/changelog.txt`. Linked path counts compare each tip with its twentieth first-parent ancestor, including merges and formatting. Neither measure gives time spent.

After the engine review, prototype **the same entity inspector and statistics panel over a live world view** in each candidate. Pin a moving ant, show commands and refusals, switch graph series and time range, and handle loss of the subject. Use identical input, art, fonts, history and viewport bounds.

Keep the sample cadence in the engine and the series selection, time range and display sampling in the panel. Widelands `src/ui/game/general_statistics_menu.cc` GeneralStatisticsMenu::save_state_to_registry persists plot choices. CorsixTH `CorsixTH/Lua/dialogs/fullscreen/graphs.lua` UIGraphs:getHospitalStatistics varies the stride with graph scale.

| Candidate | What the trial would add and test |
|---|---|
| Existing painter | Baseline from `game/CMakeLists.txt`. [SDL3](https://www.libsdl.org/license.php) (zlib) supplies window, events and presentation. [FreeType](https://freetype.org/license.html) (FTL with credit or GPLv2) rasterises the OFL 1.1 fonts. Compare full repaint with retained panels. See [local DLL dependencies](design/frontend-technology.md). |
| Painter plus [Clay](https://github.com/nicbarker/clay) | Test the [layout-only proposal](reassessment.md) with one [zlib/libpng](https://github.com/nicbarker/clay/blob/main/LICENSE.md) C header and no new runtime. Supply text measurement, draw-command translation, controls and focus. This isolates the cost of hand layout. |
| [RmlUi](https://github.com/mikke89/RmlUi) | [MIT](https://github.com/mikke89/RmlUi/blob/master/LICENSE.txt). Add C++ layout and event handling, RML/RCSS documents, SDL input translation and a [render interface](https://mikke89.github.io/RmlUiDoc/pages/cpp_manual/interfaces.html). Use the existing FreeType dependency and measure custom graph integration. |
| [Qt Quick](https://doc.qt.io/qt-6/qtquick-index.html) | Commercial, LGPLv3 or GPLv2 for the base modules. Add Qt Core, Gui, Qml and Quick, a scene graph, [platform plugins and QML imports](https://doc.qt.io/qt-6/windows-deployment.html). Test [offscreen composition](https://doc.qt.io/qt-6/qquickrendercontrol.html), event routing and packaging. Check licences of any additional modules separately. |

Compare reflow with long translations, text quality, keyboard navigation, accessibility, pointer capture and monitor changes at 100/125/150/200%. Record glue code, the effort to add one field, deployment size, layout and paint time, transfers and full-frame p95. D16 leaves the choice open.

## From prototype to product

Keep the current client working while proving a product-only build. Leave `render.hpp`’s `scene::DrawList`, the VGA and yard rules in `render/render.cpp` and redraw history with the reference. Both `simant_render` and `play_screen` currently link it directly.

In the product client separate `game/play.hpp`’s Assets from Renderer. Replace the cached plane lists, focus admission and pass driver in `game/play.cpp` with public steps and commands. Replace logical origins and filtered draw lists in `layout.cpp` and `world.cpp`, resolve icons and pictures by key in `cards.cpp` and `guide.cpp`, and keep `scent.cpp` styling independent of its pixel loop.

## Ranked recommendations

1. **Engine API · missing (D19.1–4).** Publish all layers and individuals at a common step with defined read lifetime, including offscreen subjects. Prove this through the public inspector and tracker without a renderer.
2. **Engine API · planned (D18.4,6).** Carry IDs through compaction, transfers and checkpoints. Verify slot order and targeting separately, including replacement and exchange.
3. **Engine API · missing (D19.3,5).** Specify movement endpoints and every discontinuity beyond the planned animation facts. Preserve intervening births and deaths even when `advance` completes multiple steps.
4. **Engine API · planned (D18.5, D19.6).** Share query and command admission. Test stale references, unchanged state on refusal, explicit lesson actions and suspension for relocation.
5. **Engine API · present (D18.8, D19.8).** Use the clock and continuation hash to test identical schedules with zero, one and several consumers at different frame rates. Diagnose the first differing field or RNG draw at equal logical boundaries.
6. **Asset layer.** Separate reusable decoding and sine extraction from `resources/src/session_resources.cpp` Game preparation. Remove the public `simant_reference` dependency from product resources and verify a product-only build.
7. **Asset layer.** Recover keys, anchors, attachments and clip bindings from verified selectors in `reference/src/{scene,scene_spider,scene_yard}.cpp`. Check opaque black, mask holes, colony variants and controlled highlights over contrasting terrain in software.
8. **Future frontend.** Build one reusable view from observations and art. Show surface, both nests and yard together. Test picking at clip edges, attached loads, follow, pause-walking and reload.
9. **Future frontend.** Run the common UI trial. Separate static panels from changing values and graph overlays. Measure full repaint against versioned uploads independently of the world renderer.
10. **Future frontend.** Replay the same busy scenario in software and with resident GPU batches on real hardware. Test one and four views with about 2,000 ants, moving cameras, scent and fractional zoom at 720p, 1080p and 4K. Record median and p95 frame time, draws, bytes uploaded, GPU time and input delay.
11. **Future frontend.** Preserve `tests/render.cpp`, `tests/oracle/scene_compare.py` and headless shots. Compare integer-zoom unfiltered GPU pixels to verified software endpoints. Have independent reviewers inspect complete screens at multiple resolutions and scales.

## Trial result (2026-12-14) and decision

The trial of `trial/SPEC.md` built one screen (live world view, entity inspector,
statistics) four ways on the public engine API. All four were built together and run by
the supervisor; screenshots were scored blind by two reviewers who built none.

| | Painter | Painter + Clay | RmlUi 6.3 | Qt Quick 6.8 |
|---|---|---|---|---|
| Lines of code | 1,316 | 1,194 | 989 | 1,155 |
| Animated frame, 1080p, software (median) | 0.61 ms | 0.73 ms | 12.4 ms | 1.05 ms |
| Animated frame, 4K at 200 percent | 1.20 ms | 2.35 ms | 48.4 ms | 4.22 ms |
| Unchanged frame | no repaint | no repaint | no repaint | no repaint |
| Review: states and conformance (40) | 30 | 31 | 28 | 28 |
| Review: layout and text (40) | 32 | 35 | 29 | 35 |
| Added runtime | SDL3, text library | the same | the same and RmlUi | 139 files, 48 MB, LGPLv3 |

Scaling, text sharpness and accented characters were correct in all four. The
hand-written layout failed the long-string case, which Clay and Qt handled. RmlUi needed
the most adaptation and was the least finished. Qt Quick alone offers an accessibility
tree and input methods, at the cost of deployment size, licence obligations and a second
framework around the game. Most differences the reviewers found were decisions of the
individual prototype, not limits of a toolkit.

Decision D26: SDL3 with Clay, SDL3_ttf for text, and a small widget set. The losing
prototypes were deleted; the Clay prototype stays under `trial/` only until the product
frontend supersedes it.
