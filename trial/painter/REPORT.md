# Painter trial

SDL 3.4.16 gives us event types, UTF-8 decoding, RGBA surfaces, fills and blits.
FreeType 2.13.0 supplies glyph metrics and coverage. Everything above that is ours.
Both executables consume the same SDL events, layout and software paint path.
No window or GPU. No changes or missing bindings in trial_common.

## Size and change cost

1,316 physical lines including comments and blanks, counted by Get-Content per file.
Each file is assigned once by primary purpose. Layout includes widget styling.

| Purpose | Files | Lines |
|---|---|---:|
| Layout and widgets | layout.cpp | 374 |
| Drawing and presentation | paint.hpp, paint.cpp, screen.cpp | 273 |
| Text and glyph cache | text.cpp | 73 |
| Input and focus | input.cpp | 187 |
| Engine binding | binding.cpp | 68 |
| Shared declarations and UI state | screen.hpp | 120 |
| Script, tests and executables | script_driver.cpp, shots.cpp, bench.cpp | 207 |
| Build | CMakeLists.txt | 14 |

Last exercise measured with git diff --no-index --numstat against a pre-change copy.
Heading added 1 line, deleted 0 in binding.cpp, `{Label::heading,optional(a.direction)},`.
The field count drives height. At 720p the list gives up one visible row.

## Behaviour and limitations

Rows and columns consume fixed edges and leave flexible space. The 4 px grid scales
in physical pixels. Segoe UI regular and bold are rasterized and cached by pixel size.
Measured widths determine the legend and whether command reasons stack under buttons.
The narrowest statistics drawer stacks its sections and cycles ranges on one button.
Wheel, draggable thumbs and keys scroll. Tab order follows control registration.
Disabled actions remain focusable for inspection. Enter or Space activates on release.
Pointer capture lasts through release. Hovering a command for 450 ms reveals its tip.
The session retains the last individual by ID. Death takes priority over removal cause.
Buttons use can and apply. The graph labels samples by ordinal since history lacks times.

Limitations include no OS accessibility tree, shaping, kerning or font fallback.
This fits the supplied Latin strings. Additional locales would need text and reflow work.
Series share one axis. Large values can flatten small ones and coincident lines overlap.
At minimum width with long text at 720p only two of eight transitions fit at once.
Manual pan can leave the map. Reset resumes the shared camera.

## Offscreen software measurements

Release GCC 13.1, MinGW Makefiles. Each case has 600 frames after scripted warm-up.
Times in ms are median / p95. Bytes are mean RGBA bytes blitted to the front surface.
Total includes rebinding, layout, paint and presentation. Simulation advance is outside.
Layout builds controls and drawing commands. Paint includes comparison, rasterization,
world rendering and SDL transfer. Skipped stages count as zero. Idle is near clock resolution.

| Display | Motion | Layout | Paint | Total | Bytes | Repaint |
|---|---|---|---|---|---:|---|
| 1080p 100% | advancing | 0 / .0261 | .5809 / 1.5848 | .5838 / 1.6234 | 3862200.32 | yes |
| 1080p 100% | idle | 0 / 0 | 0 / 0 | .0001 / .0001 | 0 | no |
| 4K 200% | advancing | 0 / .0276 | 1.25135 / 3.1086 | 1.25135 / 3.1416 | 15448801.28 | yes |
| 4K 200% | idle | 0 / 0 | 0 / 0 | .0001 / .0001 | 0 | no |

The 84-line Screen::frame includes invalidation, diffing, overlay restoration, transfers
and timing. It retains two full RGBA surfaces plus world pixels and per-section commands.
Interpolation alone redraws only the world. A step rebuilds layout and compares sections.
One changed value repaints its section, including labels. Invalidation is a maintenance risk.

## Windows deployment

Recursive objdump -p imports resolved on the trial PATH, excluding Windows DLLs and exe.
16 DLLs total 13,677,814 bytes before packaging, excluding documentation and source.
SDL3.dll, libfreetype-6.dll, libpng16-16.dll, zlib1.dll, libbz2-1.dll,
libbrotlidec.dll, libbrotlicommon.dll, libharfbuzz-0.dll, libgraphite2.dll,
libglib-2.0-0.dll, libpcre2-8-0.dll, libiconv-2.dll, libintl-8.dll,
libgcc_s_seh-1.dll, libstdc++-6.dll, libwinpthread-1.dll. Segoe UI stays on Windows.

Retain notices and disclaimers for SDL/zlib, libpng, bzip2, MIT Brotli and HarfBuzz,
BSD PCRE2 and MinGW pthreads. Credit the FreeType Project in documentation under FTL.
GCC runtimes use GPL with the runtime exception. For GLib, iconv, intl and Graphite2
(using its LGPL option), provide licenses and corresponding library source, keep DLLs
replaceable and allow debugging of modifications. Audit exact packages before shipping.
