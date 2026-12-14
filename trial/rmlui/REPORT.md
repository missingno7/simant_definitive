# RmlUi 6.3 on SDL 3.4.16

Release, Qt MinGW GCC 13.1, MinGW Makefiles, -O3 -DNDEBUG, -j 8.
Clean core target 22.17 s, static librmlui.a 6,032,868 bytes. Separate clean
whole trial build 26.18 s excluding configuration, tests and runs. FreeType
enabled, no samples, Lua, debugger or upstream tests built.

* screen.rml uses one RmlUi data model. C++ maps the public snapshot and
  Session pin into rows. data-for repeats them, data-if controls visibility.
  No trial_common changes. Death keeps the last snapshot and prefers the death
  event to the removal cause. Every command uses can and activation uses apply.
* RCSS flex wrapping, media queries and overflow handle both string sets,
  tables, inspector and eight newest-first changes. Narrow views scroll down
  to further statistics columns. Segoe UI regular and bold load from Windows.
  The context ratio scales dp and FreeType rasterises at the target size.
* RmlUi handles hit testing, hover, pressed states, colour transitions,
  scrollbars, Tab in both directions, :focus-visible and Enter/Space clicks.
  I wrote SDL event translation, drag capture, the keyboard splitter, world
  navigation and the timed title popup. Disabled commands skip focus but
  retain hover. The range button cycles all, 32 and 16.
* Custom canvas elements draw a world texture and cached graph via SDL.
  Sample ordinals label the x axis because HistoryPoint has no timestamp.
  Software adaptation of Backends/RmlUi_Renderer_SDL.cpp uses straight alpha
  and no SDL_image. The system and input interfaces are local, no SDL window.
* Both trial CTests passed. shots --check covers 3 sizes × 4 densities,
  including reverse Tab, activation and the scripted drag. Also checked wheel,
  pan, keyboard resize, Exchange, Unpin and collapse. Reviewed all 24 PNGs.
  tools/check.py passed 37/37 with both asset directories and MinGW Makefiles
  (-O1 -g1 -Wa,-mbig-obj for product Debug due to client_replay COFF overflow).

## Offscreen software measurements

600 frames per row. Times are median / nearest-rank p95 in ms. Bytes are means.

| Case | Layout | Paint | Total | Upload B | Repaint |
|---|---:|---:|---:|---:|---|
| 1080p 100% advancing | 0.02555 / 0.5529 | 13.19295 / 14.0123 | 13.3828 / 14.435 | 3770717.44 | yes |
| 1080p idle | 0 / 0.0001 | 0 / 0.0001 | 0.0001 / 0.0001 | 0 | no |
| 4K 200% advancing | 0.04885 / 0.5997 | 52.37955 / 54.9377 | 52.64935 / 55.5034 | 15082869.76 | yes |
| 4K idle | 0 / 0.0001 | 0 / 0.0001 | 0.0001 / 0.0001 | 0 | no |

Layout includes invalidation, bindings and Context::Update. Paint includes
Context::Render, world rasterisation, graph updates and SDL_RenderPresent.
Counts cover RGBA texture uploads, including generated atlases. World alone
costs 3,764,992 B or 15,059,968 B per redraw. Presentation targets the surface
directly. The host skips both phases using input, simulation, interpolation
and GetNextUpdateDelay. Idle times approach clock resolution. Calling Render
replays the whole scene. The software path is expensive at 4K. No GPU measured.

989 nonblank physical lines excluding comments, report and external code.
Grouped by file or function, with braces and includes counted once. Layout
195 (70 RML + 125 RCSS), drawing 178 (renderer, canvases, graph), text 13
(font loads and atlas), input/focus 130 (view through tooltip), binding 166
(model and graph data), host 114, script/tests/bench 173, CMake 20.
Last change, git diff --no-index --numstat against the pre-heading copy,
was +1 / -0 in model.hpp, adding field(Label::heading, optional(ant.direction)).

Limitations include nested scrolling at small logical heights, hover-only tips
that can obscure adjacent content and a shared y scale that flattens small
series. Rounded RCSS boxes showed seams on SDL software, so corners are square.
The renderer supports the screen's geometry, atlases and scissoring only.
Bindings require explicit registration and dirtying. This trial refreshes
the whole model on a step. No desktop event loop or native accessibility test.

## Windows runtime beyond the executable

13,687,643 bytes from recursive objdump -p imports on the trial PATH plus
screen.rml and screen.rcss. Excludes OS files, system fonts and legal docs.
SDL3.dll, libgcc_s_seh-1.dll, libstdc++-6.dll, libwinpthread-1.dll,
libfreetype-6.dll, libharfbuzz-0.dll, libgraphite2.dll, libglib-2.0-0.dll,
libintl-8.dll, libiconv-2.dll, libpcre2-8-0.dll, libpng16-16.dll, zlib1.dll,
libbz2-1.dll, libbrotlidec.dll and libbrotlicommon.dll.

Keep MIT notices for RmlUi and its containers, credit FreeType under FTL,
retain SDL zlib and other dependency notices. Audit the MSYS2 chain before
shipping. GLib, intl, iconv and Graphite2 under LGPL need licence texts,
corresponding source provision and replaceable DLLs. Include MinGW runtime
notices and GCC Runtime Library Exception. Do not redistribute Segoe UI.
