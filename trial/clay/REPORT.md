# Clay 0.14 on SDL 3.4.16 and FreeType 2.13

Qt MinGW GCC 13.1 Release, MinGW Makefiles, offscreen CPU surfaces only.
Both programs replay the shared script through SDL events and the same Screen.
Inspected all 24 PNGs, including full-resolution details at 150% and 200%.
CTest exercises focus and long scripts at all 12 size/scale pairs, reverse Tab,
range and series, exchange, refusal, resize, unpin, wheel, pan and idle suppression.
It also compares the partial world update to a complete repaint byte for byte.

600 frames per row. Times in ms, median / p95. Bytes are means per frame.

| Display | State | Layout | Paint | Total | Bytes | Repaint |
|---|---|---:|---:|---:|---:|---|
| 1080p 100% | advancing | 0 / .0929 | .713 / 2.9332 | .71305 / 3.0293 | 4,784,208 | yes |
| 1080p 100% | idle | 0 / 0 | 0 / 0 | 0 / .0001 | 0 | no |
| 4K 200% | advancing | 0 / .1112 | 3.61705 / 9.8877 | 3.6171 / 10.0061 | 19,136,832 | yes |
| 4K 200% | idle | 0 / 0 | 0 / 0 | 0 / .0001 | 0 | no |

Steady clock around frame work after advance. Layout includes binding, scroll
update, Clay and camera. Paint includes common world rendering, composition
and SDL_BlitSurface to the front surface. Bytes count that last RGBA copy.
Each step invalidates everything. Three intervening fractions reuse the layout
and update only the world rectangle, hence zero median layout. An overlapping
tooltip forces full composition. Idle checks often fall below clock resolution.
These results measure CPU memory traffic and UI work only.

## What Clay bought

Fit/grow, gaps, padding, alignment and nested rows replaced positioning each
widget and propagating size changes. Clay supplies word wrapping, measured
text caching, clip commands, scroll offsets and limits, pointer queries and
floating layers. Scroll geometry also drives our painted position indicators.
Width breakpoints stack statistics and short windows scroll the whole inspector.
We choose column widths, min/max drag bounds and which regions scroll.
The legend doubles as the series selector. X labels are one-based history
sample numbers because HistoryPoint has no timestamp. Range cycles on activation.
The shared Pin retains the last individual and eight changes, newest shown first.
Gone prefers the Death event to the removal cause. Commands use can and apply.

We wrote drawing, widgets, pointer capture, delayed tooltips, Tab order, focus
reveal, activation and invalidation. The splitter accepts arrows and a width
toggle. Scroll by wheel or arrows. The thumb itself cannot be dragged.
Every dimension and font size is scaled to physical pixels by our code.
FreeType glyph masks and advances serve both measurement and paint. Clay's
space wrapping worked for these accented strings. No kerning, shaping, bidi,
font fallback, hyphenation or accessibility tree. Larger translations could
overflow single-line cells. Coincident series can obscure each other.

Clay implementation compiled once as C. C++20 designators need declaration
order and explicit narrowing casts. Partial configurations needed a warning
exception. Helpers return typed declarations to keep macros small. CLAY uses
a for loop, so an early return could bypass closing the element. Dynamic text
needs storage through paint. Read scroll offsets before rebuilding the tree.

## Size and change cost

Physical lines including blanks/comments, counted per file with Get-Content,
excluding common and third-party code. Total 1,194 after adding Heading.
Layout 354 (layout.cpp and clay.c), drawing 164 (paint), text 106 (text pair),
input/focus 211 (input), engine binding 110 (data pair), build 15 (CMakeLists),
shared declarations 105 (screen.hpp), harness and tests 129 (shots and bench).
Heading added one field call in data.cpp, +1 / -0 by git diff --no-index --numstat.

## Windows runtime

Recursive objdump -p imports resolved on the trial PATH. 16 unmodified DLLs,
13,677,814 bytes excluding game, OS, system Segoe UI and licence documents.
SDL3.dll, libfreetype-6.dll, libgcc_s_seh-1.dll, libstdc++-6.dll, libwinpthread-1.dll,
libbz2-1.dll, libbrotlidec.dll, libbrotlicommon.dll, libpng16-16.dll, zlib1.dll,
libharfbuzz-0.dll, libglib-2.0-0.dll, libgraphite2.dll, libintl-8.dll,
libiconv-2.dll and libpcre2-8-0.dll. Clay adds no DLL. No common changes.

Clay and SDL use zlib terms. Preserve source notices and mark alterations.
Use FTL with FreeType Team credit and disclaimer. Include permissive dependency
notices and MinGW runtime terms including the GCC Runtime Library Exception.
This FreeType build pulls in LGPL libraries via HarfBuzz, including GLib,
libintl and libiconv. Keep them replaceable, allow debugging of modifications
and provide licence texts and matching source. Use Graphite2's LGPL option.
