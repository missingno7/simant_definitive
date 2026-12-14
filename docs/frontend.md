# Desktop frontend

The root build adds `simant` when CMake finds SDL3 3.4 and SDL3_ttf 3.2
with HarfBuzz. Set `CMAKE_PREFIX_PATH` to both SDK prefixes or set
`SDL3_DIR` and `SDL3_ttf_DIR` to the directories with their package configs.
Clay 0.14 and its licence are in [third_party/clay](../third_party/clay).
Set `SIMANT_ASSETS` to the original SHARED and HCEGANT directory.

## Adding a screen

Add a source to [app/CMakeLists.txt](../app/CMakeLists.txt) and declare an
`App` member in [app.hpp](../app/app.hpp). Compose it inside `frame()` or
the play area in [play.cpp](../app/play.cpp). See [screens.cpp](../app/screens.cpp)
for a dock, a modal and a start screen. Declare a modal after the content
it blocks and call `ui.modal()` before declaring its controls. Use the same
command for `game.can` and `apply`. The latter refreshes observations and
drains events, audio and transitions in one place. Camera and language
changes only invalidate presentation.

Use the [widget set](../app/ui/ui.hpp) or compose a new family with
`ui.control`, `ui.row`, `ui.column` and `ui.text`. Give each control a unique
ID, translated label, role and state. Declaration order is Tab order.
Bind the returned ID in [input.cpp](../app/input.cpp). Widgets and paint
commands live for one layout. Capture values in deferred `ui.canvas` draws.
The text layer measures complete UTF-8 runs before declaring their Clay boxes.
Use `paragraph` for word wrapping within a pixel budget.

Add each key to both UTF-8 `key=value` tables in [app/strings](../app/strings).
CMake places them beside the executable under `strings/`. Czech awaits native
review. [text.cpp](../app/ui/text.cpp) opens the bundled Noto Sans
from `fonts/` beside the executable, or from `SIMANT_FONT_DIR`. Optional
`SIMANT_FALLBACK_FONTS` lists extra filenames in that directory separated by
semicolons. Original messages and ratings retain their game wording.

## Playing

The menu changes language and UI scale in memory. Automatic scale combines
display scale and drawable resolution. Layout uses physical pixels, with
`ui.px` for logical lengths. [World](../app/world.cpp) magnifies native
16-pixel cells independently by 1–10×. Drag, Ctrl+arrows or the view edges
pan. Scroll or +/− zoom. F1–F3 switch local planes. Home follows the player.

Click to walk, including through an entrance. Right-click for orders.
Arrows aim a cell and Enter opens its menu. Tab and Shift+Tab move focus,
arrows navigate, Enter or Space activates, Esc cancels. W walks, E picks up
or eats as the game decides, G digs, D drops, T attacks and R asks for food.
Q digs the founding entrance and F founds the colony when deep enough.
1, 2 and Shift+2 recruit, 3 and 4 release, A toggles alarm, X selects a
body, 0 stops and P pauses. The game admits pause-walking. The settings
dock suspends time. Slow, Normal, Fast and Ultra spend 21, 9, 4 and 1
logical ticks per step at 54.63 ticks per second.

## Headless review

`simant --script FILE` forces dummy video and uses a software surface.
See [play.txt](../app/tests/play.txt). Start with `display 1280 720 100 en`
(pixel width, height, scale percent in steps of 25, en or cs).
Script seeds are 3, 12345 and 305419896. Use one operation per line.

| Operation | Effect |
|---|---|
| `next previous up down left right activate cancel` | One focus or world action |
| `key P`, `click quick` | Shortcut or press and release on a widget ID |
| `hover X Y`, `press X Y`, `release X Y`, `scroll X Y N` | Pointer in drawable pixels |
| `aim X Y`, `cell X Y`, `context X Y` | Hover, click or open the menu at a local cell, centering the camera when detached or offscreen |
| `step N`, `advance MS`, `wait MS` | Direct steps until blocked, simulation elapsed time, or presentation time only |
| `report`, `expect 41 surface 55 54 food 0` | Report a hash and player state, or assert step, plane, cell, load and follower count |
| `shot PATH` | Save the current frame to PNG in an existing directory |
