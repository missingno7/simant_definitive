# Native play screen, text decision

Recommend the installed FreeType 2 library, subject to supervisor agreement.
No library source or binaries are added to the tree. The game uses a small
measure and raster interface in `game/text.hpp`. A replacement needs to give
the same bounds to layout and painting. Use grey coverage with light hinting
at the final physical size, never scale an interface bitmap with the world.

## Offline trial on this workstation

`tools/font_trial.cpp` uses identical lines at 100%, 150% and 200%. The first
line is 14 px IBM Plex Sans with numerals, the second is 28 px with a ratio,
the third is 16 px Fraunces Italic. The probe uses each file's default axes
for portability. The UI needs explicit axes, especially Fraunces which
defaults to a very heavy 900.

| Candidate | Observed build cost | Small text and deployment |
|---|---|---|
| FreeType | GCC -O2 -s took 0.60 s, 18,944 byte executable. MSVC 19.50 /O2 took 1.79 s, 268,800 bytes with the default static CRT. Single wall-clock samples including link, excluding environment setup. | 775,666 byte MSYS2 DLL plus dependencies. At 14 px the bowls of e and 8 stay open and vertical alignment of the numerals is even. At 150% and 200% stems are smoother. Fraunces needs a lighter weight at 100%. |
| stb_truetype 1.26 | GCC 1.56 s, 74,752 bytes. MSVC 2.14 s, 323,584 bytes. | Single header implementation, no extra DLL. At 14 px unhinted text has a shorter x-height and softer horizontal strokes. At 200% the difference is small. Would need static instances to select weights. |
| SDL3_ttf 3.3.0 | GCC 1.04 s, 44,544 bytes. MSVC 2.14 s, 272,896 bytes. | Additional 3,468,952 byte DLL. Default blended rendering gave a shorter, lighter small line than FreeType light hinting, readable at 100%, particularly clear at 150% and 200%. Convenient surface API, but the installed runtime lacks a development package. |

Inspected all three images. Per backend both compilers produced identical
PGMs (SHA-256 prefixes FreeType 5c81ad50, stb b938813d, SDL3_ttf 101dacff).
Timings include other builds running on the PC.
No downloads or vendoring for this trial. The MSVC x64 linker accepted the
MSYS2 x64 DLL import archive directly. This relies on the C ABI, with the
library allocating and releasing its own objects. Prefer a native package
for distribution. The local DLL imports zlib, bzip2, Brotli, PNG and HarfBuzz
in addition to Windows libraries. Include their dependencies and notices
when packaging. FreeType offers FTL or GPLv2, use FTL with attribution
(see `share/licenses/freetype/FTL.TXT`). Expected alternatives are MIT or
public domain for stb and zlib for SDL_ttf, verify the specific release and
transitive notices before adopting either.

## Reproduction

From the repository root with MSYS2 mingw64/bin on PATH, in PowerShell

```powershell
$base = 'C:/tools/fonts/google-fonts-ofl'
$sans = "$base/ibmplexsans/IBMPlexSans[wdth,wght].ttf"
$voice = "$base/fraunces/Fraunces-Italic[SOFT,WONK,opsz,wght].ttf"
g++ -O2 -s -std=c++20 tools/font_trial.cpp -IC:/msys64/mingw64/include/freetype2 -lfreetype -o build/probe.exe
build/probe.exe $sans $voice build/ft.pgm
# From the x64 VS developer shell
cl /O2 /EHsc /std:c++20 tools/font_trial.cpp /IC:/msys64/mingw64/include/freetype2 /Fobuild/probe.obj /Febuild/probe-vc.exe /link C:/msys64/mingw64/lib/libfreetype.dll.a
build/probe-vc.exe $sans $voice build/ftvc.pgm
```

Set CMake's `SIMANT_FONT_DIR` to the Google Fonts OFL directory above.
Both families have OFL.txt and METADATA.pb there. No fonts are bundled
pending the shipping decision. The prototype's final CSS uses Plex Sans
for numbers too. Inter and Plex Mono aren't required.

For stb add `-DSTB` and the include directory
`D:/Prog/dukemp_recomp/.deps/recomp-kit/third_party/stb` in place of
FreeType flags. For SDL add `-DTTF` and use the project's SDL3 x64 SDK
includes and libSDL3.dll.a. The probe declares the seven C functions it
uses. GCC links directly to the installed Steam SDL3_ttf.dll, MSVC uses
`lib /machine:x64 /def:build/ttf.def /out:build/ttf.lib` with LIBRARY
SDL3_ttf.dll and EXPORTS listing the seven names from the probe. Put the
DLL directory on PATH for the trial only. Use dummy SDL video and audio.
Neither trial dependency is part of the application.

## Running and reviewing the native interface

The `simant_game` target takes an assets directory, an optional game type
(`quick`, `full`, `tutorial`, `experimental`), a seed and an optional frame
limit. With just the assets directory, it opens the game chooser. Passing a
game type starts that game directly. It requires SDL3 and the same
FreeType and fonts as the screenshot target. Playback uses the SOUND bank
when SDL opens an audio device. With no device the host reports the error
and drains the same requests without rendering PCM. Use `python tools/game_shots.py` for review.
This only runs `game_shots`, which has no SDL dependency. It writes five
PNGs per view in `build/game-shots`. Select a different build with
`--build-dir`, a script with `--mode`, one named capture with `--view`,
and inputs with `--seed` and `--passes`. The seed initializes both random streams after game creation.
The startup clock samples are 2, 3 and 4 as in the reference frontend.

The default Quick script grows the colony, orders a walk onto the surface,
calls ten recruits, looks for the nearest available food and orders a
return walk. All positions, followers, loads and warnings are live. Other
seeds can produce different results or reach a decision before capture.
With the default inputs, a second trip recruits the rest of the colony
and heads into red territory. Captures wait for a live red soldier, hunger,
a fight and brood. The ending scripts run separate Quick Games at Ultra
speed until the core requests a result. They use seed 1 for victory and
12345 for defeat. The chooser and Pause captures share a real save in
the temporary capture directory. The Experimental script examines the
first available surface ant.

The minimum play area is 1280 by 720 pixels. The two bars use 40 and 56
interface pixels on compact screens, 44 and 64 otherwise. A physical
camera covers whole or partial tiles at integer zoom. Both presenters
use the same scene rendered at source resolution and a transparent HUD
at device resolution. SDL's renderer scales the world texture with nearest
filtering and composites the HUD. The headless path uses `render::scale`
and straight-alpha compositing. No layout or draw function can submit
commands. The host drains the session's audio queue separately.

Left click uses the highlighted verb. Right click pins the menu so another
row can be clicked. Keyboard hints work while pointing. F1 through F4
select views, arrows scroll, Home finds the player, P pauses, M toggles
sound and F11 toggles fullscreen. The wheel scrolls over a panel and zooms
over the world. Tab opens Colony, R Records, L Messages, G the Guide and
0 the caste article. Dragging a triangle previews a split and sends one
direct command on release. S cycles the five scent layers and Off.
Experimental tools use 1 to 8. Choose a variant above the strip. Hold
Shift when starting a stroke to remove walls or food, reverse digging or
reduce scent. Inspect an ant to see its behavior and load.

Saves use SDL's per-user preference directory for `SimAnt Definitive`
and `Saves`. On Windows this is `%APPDATA%/SimAnt Definitive/Saves`.
The original-format `.ANT` file can be used on its own. A companion
`.ANT.meta` file stores a fingerprint, the name and summary, and a
96 by 64 RGBA thumbnail. Copy original saves into the same directory
and open the Pause panel to refresh the list. Continue uses the most
recently modified file. File times are displayed in UTC.

Auto takes the largest supported scale up to the greater of the display
scale and the resolution preference. The resolution steps are 100%, 125%
from 1000 pixels high, 150% from 1350 and 200% from 2000. All scales must
leave 1280 by 720 interface pixels. Text runs share a font baseline aligned
by the face's cap height. IBM Plex Sans replaces the italic display face
below 16 physical pixels. Opening a side panel folds the preview and map
cards until the panel closes.

In play, choose **What is this?** in the Guide or press Shift+F1, as in
the Windows edition. Right-click does the same wherever there is no
pointer menu to pin or dismiss. The next left click looks up the control,
readout or object and ends help mode. Esc cancels it. To ask about one
verb, pin the menu before pressing Shift+F1. Subjects use the shipped
information cards, including the caste of the controlled ant. A banner
identifies a selection with no entry. The reviewed gaps are checked
against the command catalogue and panel list in `test_game`.

F4 opens Property in a Full Game and from lesson 33 of the tutorial.
Choose Yard, House or one of the two maps. Click a patch or roster row
to select it, then use the panel to move, release a queen or start a
mating flight when allowed. In a forced relocation only the destinations
offered by the session are active. The gold patches and their buttons
send the same choice. The default Full Game review includes the queen
stock command from the full-relocation scenario, placement, death,
relocation and a save decision.

The tutorial dock follows all 56 lessons. The list can be opened at
any time to review instructions and pictures. Lesson 11 uses a map
of the live patch because picture 17014 is absent from the game files.
The lesson actions submit logical view and inspection commands where
the core observes them. Only the core marks a step complete. The welcome
and farewell interrupt play. Other lesson instructions remain in the
dock, with reading time for automatic steps.

Picture notices appear in the world and message log. Death, rebirth,
the final payoff and decisions interrupt play. Save before load or quit
offers Save, Discard and Cancel. Saving before loading preserves the
requested filename across the list refresh. The result screen offers
replay and game selection.
