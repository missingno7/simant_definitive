# Frontend technology trial

Decision D16 leaves the interface technology open and asks for practical prototypes of
one representative screen instead of a comparison of feature lists. This directory holds
that trial. Nothing here is product code; the chosen approach is rebuilt properly
afterwards and the rest is deleted.

## Candidates

| Directory | Candidate | Added dependencies |
|---|---|---|
| `painter/` | Hand-written immediate painter on SDL3, FreeType text | none beyond SDL3 and FreeType |
| `clay/` | The same painter with Clay 0.14 for layout | one zlib-licensed C header |
| `rmlui/` | RmlUi 6.3 documents and style sheets on SDL3 | RmlUi (MIT), FreeType |
| `qtquick/` | Qt Quick 6.8 (QML) | Qt Core, Gui, Qml, Quick (LGPLv3 or commercial) |

Every candidate links `simant_engine`, `simant_resources` and `trial_common` only, and
uses the engine through `engine/include/simant/` alone.

## The screen

One window with three regions. All text comes from the string table in `common/`, which
has a normal set and a long set (about 40 percent longer, with accented characters) to
test reflow.

1. **World view.** The surface or a nest, drawn by `trial_common` into an RGBA image for
   a requested rectangle and integer zoom; the candidate only shows it, pans, zooms and
   maps a pointer position back to a cell. Individuals are drawn at positions
   interpolated from transitions. A pinned individual is marked.
2. **Inspector** (side panel, resizable by dragging its edge). For the pinned
   individual: identity, kind, colony, caste, activity, load, cell, plane, whether it is
   the controlled body, its last eight transitions as a scrolling list, and a list of
   commands that apply to it (attack, request food, exchange, target as prey), each
   enabled or disabled from `Engine::can` with the refusal reason shown as text. When the
   individual ceases to exist the panel keeps its last state and shows that it is gone
   and why. A button unpins.
3. **Statistics** (bottom panel, collapsible). A line graph of the history with a
   selector for which of the ten series are shown and a range selector (all, last 32,
   last 16 points); both colonies' numbers (adults by caste, brood, food, health) in a
   table that must stay aligned in the long string set.

Also required: a visible keyboard focus that moves through every control in a sensible
order with Tab and Shift+Tab, activation with Enter or Space, a tooltip on the command
buttons, and correct layout at 100, 125, 150 and 200 percent scale and at 1280 by 720,
1920 by 1080 and 3840 by 2160.

## The scenario

`common/` drives one fixed game (seeds and command script in `common/scenario.cpp`) so
every candidate shows the same thing at the same step. Named moments:

| Name | What is on screen |
|---|---|
| `start` | step 0, nothing pinned, statistics collapsed |
| `pinned` | a worker pinned and walking, inspector open, three series shown |
| `refused` | the pinned ant is of the player's colony, so attack is disabled with its reason |
| `gone` | the pinned ant has died; inspector shows the last state and the cause |
| `long` | the `pinned` moment with the long string set and the inspector at minimum width |
| `focus` | keyboard focus on the range selector after a scripted Tab sequence |

## What each candidate delivers

* `trial/<name>/` with its sources and a `CMakeLists.txt`, built by
  `cmake -S trial -B build/trial -G Ninja` with the toolchain described in
  `common/README.md`. No window may appear on the desktop: everything runs offscreen.
* `shots` program: writes `build/trial/<name>/<moment>-<width>x<height>-<scale>.png` for
  all six moments at 1280x720 at 100 percent, 1920x1080 at 100 and 150, and 3840x2160 at
  200 percent, driving the candidate through the same scripted input events a user
  would produce (pointer and keys), not by setting internal state.
* `bench` program: 600 frames of the `pinned` moment with the game advancing, and 600
  frames with nothing changing, at 1920x1080 and 3840x2160. It writes
  `build/trial/<name>/bench.json` with, per case, median and 95th percentile of layout
  time, paint or scene-update time and total frame time, the bytes of pixel data sent to
  the presentation layer per frame, and whether an unchanged frame does any repainting.
  Timings are from the offscreen software path and say so; they compare interface
  overhead between candidates, not final GPU performance.
* `REPORT.md` (at most 80 lines): lines of code by purpose (layout, drawing, text,
  input and focus, binding to engine data, build), what the toolkit gave for free and
  what had to be written, how reflow, scaling, focus, scrolling, tooltips and the lost
  subject were handled, defects left, deployment files and total size, licences and
  obligations, and the exact diff size of adding one more field to the inspector
  (do it as the last step: add the individual's heading, and report lines changed).

## How it is judged

The supervisor collects the measurements. Reviewers who built none of the candidates
judge the screenshots for layout quality, text quality, consistency across scales and
behaviour with long strings, without being told which toolkit produced which image.
The comparison and the recommendation are written into `docs/rendering.md`.
