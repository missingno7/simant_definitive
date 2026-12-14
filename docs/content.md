# Original content

## Local world artwork

Construct [WorldArt](../render/include/simant/world_art.hpp) once from
`resources::read_database(directory, "HCEGANT")`. It owns the decoded
art and uses the mode 8 VGA palette, expanded from six bits per channel.
Refresh the view after each step or command. The canvas dimensions select
the rectangle in native pixels. Cells are 16 pixels square.

```cpp
simant::render::WorldView view(game, simant::Plane::surface);
art.draw(canvas, view, left, top, presentation_tick);
```

The read-only observations refer to the reconstruction's content catalogue.

* `PlaneSnapshot::house` selects `terrain.house` or `terrain.yard` for all
  three local planes. `CellInfo::terrain_art` is the index in that family
  after the nest bias. It includes objects, rain, water, remains, entrances,
  antlions, sowbugs and caterpillar segments. The simulation has already
  applied the neighbour masks in `SmoothEdgesB/R` and selected random floors.
* Ant occupancy selects the full-colour `life.surface` or `life.nest` banks.
  The player has a separate bank. Load, direction, brood phase and queen
  part select the pose. `Occupant::unnamed_art` preserves the local slot
  only for the two unnamed rows and a residual player tail without a queen.
* `SpiderState::motion_phase` gives the stride phase or dying pose.
  The individual gives heading, activity and control. The spider appears
  when its anchor lies in the viewport, including the right and bottom
  boundaries. In active modes the palps use the original S(4) recurrence
  on a separate presentation sequence starting at seed one, indexed by
  the supplied tick (D12). Drawing consumes no simulation randomness.

Optional offsets translate occupied ants and the spider in native pixels.
Terrain stamps remain in their cells. The drawer leaves pixels outside
the plane untouched for the caller's background. DOS window controls,
messages, scent display and event overlays are outside this layer.

With `SIMANT_ASSETS`, `test_world_art` repacks decoded rows and masks for
comparison with the catalogue's payload hashes. It checks rendered poses
against the reconstruction's `render.py` compositor. With `SIMANT_DOS_SAVES`
it also checks all three planes of each recognised save at tick zero.

## Windows Help for the Guide

Call `resources::read_winhelp(windows_directory)` from `simant/winhelp.hpp` to
load `SIMANT.HLP` independently of a DOS session. The caller supplies the
directory. The asset test uses `SIMANT_WINDOWS_ASSETS` or, by default,
`assets/windows/`. Only the test skips a missing file. The loader raises
`resources::Error` with the file path on missing or malformed input.

The returned vector follows the authored order. A topic keeps the hexadecimal
ID from its title separately from its display title, numeric Windows contexts
and search keywords. Two of the 339 titles have no numeric context. Browse
neighbours and links are indices into the same vector. For example, the links
in context `0x317` give the glossary order, also recorded in the browse chain
from `0x103` through `0x13c`. Paragraphs preserve blank lines. Runs carry text,
a tab or a picture stream name, with bold and an optional jump or popup.
Picture links matter because all 11 popups are attached to pictures.

### Reading this edition

The container and phrase reader follow `simant_recon/evidence/semantic/content/winhelp.py`.
The [WinHelp format notes](https://bitplane.net/dev/python/winhlp/helpfile)
describe the HC30 record and formatting conventions.

- The directory, title and keyword indexes use linked B-tree leaves. Title
  offsets in `|TTLBTREE` join the records to `|CTXOMAP` and the references in
  `|KWDATA`. Browse and jump numbers go through `|TOMAP` first. The five
  untitled headers have no body and produce no entries.
- `|TOPIC` uses uncompressed 2 KiB blocks. Relative record links count
  padding and 12-byte block headers. Record lengths exclude both. For shorter
  stored text, lead bytes 1 through 15 start two-byte phrase codes based at
  256. The low bit adds a space after the phrase.
- Each NUL in expanded body text consumes one formatting command. Font changes
  select bold from `|FONT`. Paragraph ends, tabs, picture references and
  link boundaries become structure. Text, titles and keywords use Windows-1252
  converted to UTF-8, including the Windows mapping at 0x80 through 0x9f.
  Undefined bytes, text controls and unsupported commands are errors.

Picture references resolve to named `bmN` streams. The loader leaves picture
data and macros undecoded and never runs macros. It omits alignment, font
metrics and other viewer layout details.
