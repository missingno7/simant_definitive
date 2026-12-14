# Desktop frontend

The root build adds `simant` when CMake finds SDL3 3.4 and SDL3_ttf 3.2
with HarfBuzz. Set `CMAKE_PREFIX_PATH` to both SDK prefixes or set
`SDL3_DIR` and `SDL3_ttf_DIR` to the directories with their package configs.
Clay 0.14 and its licence are in [third_party/clay](../third_party/clay).
Set `SIMANT_ASSETS` to the DOS data directory including SHARED, HCEGANT,
SOUND and the fonts. Set `SIMANT_WINDOWS_ASSETS` to the Windows directory
with the [required Windows files](windows-interface.md#windows-dependencies). By default the game looks for
`simantw_recon/assets` beside the DOS checkout. Set both variables for tests.

From PowerShell run `.\play.cmd` to build and launch, or `.\play.cmd build`
for a build without a window. The executable is `build/play/app/simant.exe`.
The [Windows layout](windows-interface.md) records D29's design evidence.
The [checklist](frontend-checklist.md) tracks implementation and open questions.

## Working on a view

[Game](../app/game.hpp) owns presentation state. [game.cpp](../app/game.cpp)
dispatches each frame, applies commands and refreshes observations. Use the
same command for `game.can` and `apply`. Drain events, audio requests and
transitions only in the refresh path. Camera, layout and focus are local.
[assets.cpp](../app/assets.cpp) loads text and layout alongside one shared
[Artwork](../resources/include/simant/artwork.hpp) for all pictures and bitmap fonts. [sound.cpp](../app/sound.cpp) dispatches
audio and paints speech.

[desktop.cpp](../app/desktop.cpp) arranges the child frames. Each view
draws into its client. [paint.cpp](../app/paint.cpp) provides pictures,
text, system buttons and hit regions. Use `control` with a unique ID, label,
callback and state. Capture callback arguments by value. Clay computes
the widget rectangles, SDL paints the desktop directly. Declaration order
sets Tab order. Declare a modal after the content it blocks and call
`ui.modal()` before declaring its controls. [input.cpp](../app/input.cpp)
routes pointer and keyboard actions. See [app/CMakeLists.txt](../app/CMakeLists.txt)
for the source list and [app/ui](../app/ui) for the shared layer.

Add each key to both UTF-8 `key=value` tables in [app/strings](../app/strings).
CMake places them beside the executable under `strings/`. Czech awaits native
review. [text.cpp](../app/ui/text.cpp) opens the bundled Noto Sans
from `fonts/` beside the executable, or from `SIMANT_FONT_DIR`. Optional
`SIMANT_FALLBACK_FONTS` lists extra filenames in that directory separated by
semicolons. Original messages and ratings retain their game wording.

## Playing

Choose a game with the pointer. Enter starts Full by default.
Ctrl+8/9/0 show Surface, Black Nest and Red Nest. Ctrl+Y and Ctrl+5/6/7
open Yard, House, Strategic and Graphic. Drag a caption to move a child,
close it with X and reopen it under Window. Options sets integer artwork
scale. The camera uses a separate zoom. Drag, Ctrl+arrows or Edit edges
pan. The wheel or + and - keys zoom. Map centres Edit and Shift-click sends an order.

Click to walk, double-click to act and hold for information. C opens the
controlled body's orders. Home follows it. Arrows aim, W walks, E picks up,
D drops, G digs, T attacks and R requests food. Use 1/2 to recruit,
3/4 to release, X to exchange, 0 to toggle alarm and S to stop. Q and F
control the founding queen. Tab and Shift+Tab move focus. Enter or Space
activates and Esc cancels. F1 opens Help. The game reads native saves from
`Saves` beside the executable. Import is separate.

Shift+0 pauses or resumes. Shift+1 through Shift+4 choose Slow, Normal,
Fast and Ultra (21, 9, 4 and 1 ticks per step at 54.63 ticks per second).
Menus and modal layers suspend elapsed-time advancement.

## Headless review

`simant --script FILE` forces dummy video and uses a software surface.
Set `SDL_AUDIO_DRIVER=dummy` for silent runs. See [play.txt](../app/tests/play.txt). Start with `display 1280 720 100 en`
(pixel width, height, scale percent in steps of 25, en or cs).
Script seeds are 3, 12345 and 305419896. Use one operation per line.
See [continuous games](../app/tests/continuous.py) for command sequences through
a Quick ending, founding and dispersal, experiment tools and the entire tutorial.

| Operation | Effect |
|---|---|
| `next previous up down left right activate cancel` | One focus or world action |
| `key P`, `click quick` | Shortcut or press and release on a widget ID |
| `hover X Y`, `press X Y`, `release X Y`, `scroll X Y N` | Pointer in drawable pixels |
| `aim X Y`, `cell X Y`, `context X Y` | Hover, click or open the menu at a local cell, centering the camera when detached or offscreen |
| `step N`, `advance MS`, `wait MS` | Direct steps until blocked, simulation elapsed time, or presentation time only |
| `report`, `expect 41 surface 55 54 food 0` | Report a hash and player state, or assert step, plane, cell, load and follower count |
| `ctrl 1`, `shift 0` | Set modifier state for pointer actions |
| `double X Y` | Double-click a local cell |
| `decision`, `watch fight N`, `watch foot N` | Require a pending decision, or step up to N times and frame a subject |
| `hold X Y` | Press at a world cell and leave the pointer down |
| `focus 0`, `focus 1` | Lose or restore host focus |
| `lesson N` | Step to the next tutorial stop and check its number and text list |
| `battle N`, `ending N` | Find a player fight in N steps, or advance through notices to a result by step N |
| `remember`, `identical`, `changed` | Remember the engine hash or compare with it |
| `colony` | Require a black colony at the selected property location |
| `shot PATH` | Save the current frame to PNG in an existing directory |
