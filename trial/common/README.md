# Shared frontend trial

Build from the repository root in PowerShell. Use this same Release configuration for all
four candidates. The trial is a separate project. The product never adds this directory.

```powershell
$env:PATH="C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;C:\tools\sdl3-3.4.16-mingw\SDL3-3.4.16\x86_64-w64-mingw32\bin;C:\Qt\6.8.3\mingw_64\bin;C:\msys64\mingw64\bin;$env:PATH"
$env:SDL_VIDEODRIVER=$env:SDL_VIDEO_DRIVER='dummy'
$env:SDL_RENDER_DRIVER=$env:QT_QUICK_BACKEND='software'
$env:QT_QPA_PLATFORM='offscreen'
$env:SIMANT_ASSETS='D:/Prog/simant_recon/assets'
cmake -S trial -B build/trial -G "MinGW Makefiles"
cmake --build build/trial -j 8
ctest --test-dir build/trial --output-on-failure
build/trial/sample/trial_sample.exe
```

Outside the worker sandbox the intended configure command is
`cmake -S trial -B build/trial -G Ninja`. Use a fresh build directory when changing
generator. Here even a single Ninja command stalls while waiting for a child process,
including during CMake compiler detection. Use the verified Makefiles command above
inside the sandbox. It runs Qt's mingw32-make with the same GCC 13.1.0, CMake 3.30.5
and Release flags (`-O3 -DNDEBUG`). The PATH above includes VS 18 Ninja 1.12.1.
Prepend the Qt compiler before MSYS2 or a different compiler and runtime can win.

No install or download is required. Set both SDL driver spellings before initialization.
Keep software rendering and offscreen Qt even for tests and failures. Never open a visible
window, fall back to another video driver, or capture the desktop. Capture the application's
own buffer. Do not copy fonts, original assets or decoded data into the repository.
The sample and tests require `SIMANT_ASSETS` for the SHARED sine table and
HCEGANT artwork. After building, run all candidates offscreen with

```powershell
foreach ($name in 'painter','clay','rmlui','qtquick') {
    & "build/trial/$name/shots.exe"
    & "build/trial/$name/bench.exe"
}
```

## Candidate build

Add `trial/<name>/CMakeLists.txt` and reconfigure. The parent discovers painter, clay,
rmlui and qtquick when present. Give every target a unique name, e.g.

```cmake
add_executable(painter_shots shots.cpp)
set_target_properties(painter_shots PROPERTIES OUTPUT_NAME shots)
target_link_libraries(painter_shots PRIVATE trial_common)
target_compile_definitions(painter_shots PRIVATE SHOT_DIR="${CMAKE_CURRENT_BINARY_DIR}")
```

Use the same directory for bench.json. Link your toolkit privately. `trial_common`
exports its headers and links simant_engine, simant_resources and simant_render. Never include
core headers or use private engine state, fixtures or archive headers.

* Use `find_package(SDL3 3.4.16 EXACT CONFIG REQUIRED)` and `SDL3::SDL3`,
  or `find_package(Qt6 6.8.3 EXACT REQUIRED COMPONENTS Core Gui Qml Quick)`.
  The parent prepends the x86_64-w64-mingw32 and Qt prefixes from
  `TRIAL_SDL` and `TRIAL_QT` to CMAKE_PREFIX_PATH.
* `find_package(Freetype REQUIRED)` supplies `Freetype::Freetype`. The two
  FREETYPE_INCLUDE_DIR_* entries point to C:/msys64/mingw64/include/freetype2 and
  FREETYPE_LIBRARY_RELEASE to C:/msys64/mingw64/lib/libfreetype.dll.a.
  GCC 13.1 linked 2.13.0 and loaded both fonts. Leave MSYS2 bin on PATH for DLLs.
* Cache paths `TRIAL_RMLUI` and `TRIAL_CLAY` point to
  C:/tools/rmlui-6.3/RmlUi-6.3 and C:/tools/clay-0.14/clay-0.14/clay.h.
  Add external sources with a separate binary directory.
* `TRIAL_FONT_DIR` defaults to C:/Windows/Fonts. Public C++ string macros
  `TRIAL_FONT_REGULAR` and `TRIAL_FONT_BOLD` give the full paths to
  segoeui.ttf and segoeuib.ttf. Use these files in all four candidates.

## Reading a moment

```cpp
#include "world.hpp"
#include "output.hpp"

void preview() {
    using namespace trial;
    Session s = at(Moment::pinned);
    const auto& ant = s.pinned()->last;
    const auto reason = s.engine().can(simant::Attack{ant.id});
    auto text = Strings{}(reason);
    auto v = camera(s, 800, 450, 125);
    std::vector<std::uint8_t> pixels(v.width * v.height * 4);
    render(s, v, shot_fraction, pixels);
    auto hit = pick(s, v, shot_fraction, {400, 225});
}
```

`Session{}` starts Quick with seeds 2, 12345, 305419896. `advance()` runs one
step with the shared walking policy. `run_to(n)` advances to an absolute step.
`engine()` is read-only. Query `state()` for both colony tables, `can(command)`
for each button and use `s.apply(command)` for actual interactive activation.
Read `transitions()` and `history()` before the next mutation. The latter is
the engine's chronological series, sampled by the game. Use `series` and
`value(point, key)` with the last 16, last 32 or all available samples.

At step 3930 `worker(s)` chooses the highest-ID uncontrolled black worker on the
surface, observed as #165. After `pin(id)`, `pinned()` gives its latest individual
and up to eight transitions since selection, oldest first. On removal the last
state stays, `gone` becomes true and `cause` gives the removal reason. Prefer
`death` when a subject-specific Death event is available. Never rebind by cell.
Use `unpin()` to clear. The sample and test use `at(moment)` for a fresh replay.

| Moment | Step | Expected result |
|---|---:|---|
| start | 0 | No selection, statistics collapsed |
| pinned | 3950 | Returning with food, inspector and three series |
| refused | 3960 | Attack unavailable, pointer over Attack |
| gone | 4119 | Removed in combat, last state visible |
| long | 3950 | Extended strings, minimum inspector width |
| focus | 3950 | Keyboard focus on range |

The table in strings.cpp supplies UTF-8 views for labels, tooltips, all ten series,
headings, enum values and every admission. `Strings{true}` uses accented English
about 45% longer by character count. Pass enum keys directly to the lookup.
Use `Label::none` for absent values. Show refusal text even without a tooltip.
For Attack on this live worker `ineligible_individual` may be explained with
`Label::ally` when the target and controlled ant share a colony. Always derive
availability from `can`.

## World and input

The [product drawer](../../docs/content.md#local-world-artwork) paints the DOS
world in native pixels. The trial supplies the step as presentation tick,
interpolates movement and adds the pin ring after nearest-neighbour scaling.
`View{plane,left,top,width,height,zoom}` uses physical pixels, with an integer
multiple of 16 pixels per cell and the top-left offset measured from plane origin.
`render` overwrites exactly width × height × 4 bytes, tightly packed top-down RGBA8.
`project` returns the cell centre in the buffer. `pick` takes buffer-local pixels
and returns the optional cell and individual in a cell-centred hit circle.
The pin ring has priority. Motions share the step equally,
cutting on plane changes and relocations. Fractions 0 and 1 are the endpoints.
Use `camera` for scripted views, with the actual world region dimensions and scale
percent. It follows the pin at 32 pixels per cell at 100%, clamped at map edges.
Pan by changing the offsets and use `zoom_by` for 1× to 8× zoom. Use `centered`
for either nest or the surface.

For shots iterate `shots` and `moments`. Use a fresh Session and fresh controls
per `script(moment, display)`. Apply its display size in physical pixels,
scale percent and string set before dispatch. Include 125% in layout checks.
Start with statistics closed, both population series selected, all history and
the inspector on the right. Do not set session or control state directly to
reach a shot, including pinning, focus, panel size and series selection.

1. For `RunTo`, call `run_to(step)` and update bindings and layout. At selection
   use fraction **1**. The worker region is the cell of `worker(s)` projected
   into the current world, centred on `project(view, worker(s).cell)`. Resolve
   the click before the inspector changes layout. The regular pointer handler
   must use `pick` and pin the hit ID. For final shots use `shot_fraction` (0.5).
2. Translate each Mouse to toolkit motion or left-button down/up at the named
   region's fractional position, including world-to-window offset and any
   toolkit density conversion. Resolve against live geometry. Flush layout
   between clicks. The statistics toggle opens the panel. The black food
   control adds the third series and receives pointer focus. The inspector
   edge is its left resize handle. Maintain capture to the window-relative
   drag endpoint. Let the refusal hover settle for its tooltip.
3. Translate each Key to a toolkit press and release. Keep series in `series`
   order followed by the range selector. Eight Tabs from the clicked third
   series reach range. Preserve the focus indicator. Support reverse navigation
   and Enter/Space activation during interactive use.
4. Save the composed image using `write_png(shot_path(dir,m,d), d.width,
   d.height, rgba)`. Files use stored DEFLATE blocks and can be large.
   The toolkit-free sample writes only the six 1280×720 world images under
   build/trial/sample. Long and focus have the same world as pinned.

## Benchmark protocol

Iterate `cases` in order with a new pinned screen for each case. Use the same
script as shots. Draw and present once before measuring. Measure 600 frames
at 1920×1080/100% and 3840×2160/200% for advancing and unchanged cases.
In advancing cases call `advance()` before every fourth frame starting at
zero. Use fractions `(i % frames_per_step + 1.0) / frames_per_step`.
This covers 150 steps including the nest crossing. In unchanged cases keep
step, fraction and inputs fixed. Allow normal caching and idle suppression.

Use a steady clock in milliseconds. Exclude simulation advance, setup, disk
I/O and sleep. Include bindings, layout, world rendering, paint or scene
update and software presentation in total. Record layout and paint/update
separately. Count actual pixel bytes transferred to presentation, zero for
no transfer. Mark repaint for any redraw, independently of transfer size.
Append one `Frame{layout_ms, paint_ms, total_ms, pixel_bytes, repainted}` to
`Measurements results` at `results[case_index]` per frame. Call
`write_bench(dir, results)` once. The writer emits bench.json with the
offscreen software path, median, nearest-rank p95, mean pixel bytes per
frame and any_repaint for each case. Explain toolkit-specific boundaries
and any inability to isolate a measurement in REPORT.md.
