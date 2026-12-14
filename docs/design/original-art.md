# Original artwork | D28

From the repository root on the development machine, run `python tools/art_catalogue.py`.
Open `build/catalogue/`. Start with **B-tools-01**, **Win-buttons-WINGANT-01**,
**E-cards-01** and **F-sequences-01** for actions, learning and movement.
All names below are PNG prefixes. Numbering starts at 01. Keep the output local and out of git.

The command uses Windows, Python 3.10+ with Pillow, Segoe UI and Consolas, CMake,
MinGW Makefiles and g++. It builds the product libraries in `build/product` and runs
a headless C++ exporter. Pillow arranges the resulting images at 2x or 3x nearest neighbour.
The three local inputs are required for this edition survey.

* `SIMANT_ASSETS` defaults to `D:/Prog/simant_recon/assets`. The BIOS captures live next to
  the assets in `../portable/runtime/bios-reference`.
* `SIMANT_RECON` defaults to the assets' parent. It supplies `evidence/semantic/content/catalogue.json`,
  the edge masks in `src/graphics/balloons.c` and the extracted Macintosh PICTs under
  `build/workers/enhanced-style/assets/mac`.
* `SIMANT_WINDOWS_ASSETS` defaults to `D:/Prog/simantw_recon/assets`. The Windows resource script
  and payloads are in the adjacent `../src/resources`. Both reconstruction trees are read only.

## Reading the sheets

The local set gives 67 sheets and 8,517 native PNGs in `items/`. The 8,520 rows of
`index.json` give database, kind, ID, variant, width and height in pixels, role, file,
section and sheet. Three opaque records have null size and file. Paths are relative to the catalogue.
For composites the key identifies the parent record. Variants distinguish poses, controls,
text choices and tiles. Tile numbers run left to right, 16 per row, starting at zero.
Transparent pixels preserve the destination. Grey behind them belongs to the sheet.

DOS supplies 212 HCEGANT and 40 SHARED pictures of kind 2. They are counted once across
A, B-tools, D, E-illustrations, E-tutorial, F-actors and K. The remaining specimens include
compositions and views of the same art, so specimen counts exceed source counts.

| DOS sheets | What to look for |
| --- | --- |
| A-interface (2) | 42 pictures. Frame controls around 15x15, scenario picker 320x256, credits, ant commands, scent and experiment menus, behaviour and caste triangles 210x170, edit panel 48x252, yard and map strips 512x46, history, score and help. |
| A-menus | Five SHARED 6/0 menus. The columns compare normal, selected and disabled text colours on the same labels. |
| B-tools | Eight 16x16 experiment tools 5100-5107, from magnify through return to ant, and the 14x14 triangle knob 1400. |
| B-controls (3) | 145 pairs. 131 panel regions show the underlying art and its inverted click or selection state. Fourteen text button pairs include Load and Save. In total 119 press and 26 selection pairs. |
| C-cursors | Default arrow 16x16 and wait 24x32. HCEGANT 8/0 and 8/1 use AND masks SHARED 7/0 and HCEGANT 7/1 respectively. |
| D-pictures (2) | 33 images. Startup 263x204 and 257x195, two title panels 512x172 and 512x200, birth, death, 32x32 cause badges, predator scenes, Game Over 321x201 and payoff 254x199. |
| D-pictures (landscape) | Also in those 33 are yard and cutaway house 7000/7001 at 281x226, right extension 7003 at 233x226 and strategic strips 7020-7022 at 513x51 and twice 512x55. |
| E-cards (5) | All 53 SHARED 17/127-179 records in the 324x222 information window. The 320x201 content area clips pictures and text frames. The title uses BIOS lettering and the text uses slots 2 and 5. Pages 127 and 129 show navigation only. |
| E-illustrations (2), E-tutorial | 35 card pictures including 320x20 navigation bars and 14 tutorial illustrations 17000-17013 showing tools, terrain and indicators. |
| F-actors (2), F-strides | 104 source pictures including spider parts, foot, bird, 19 cat, 34 human and 16 dog images. WorldArt assembles 64 spider poses at 80x80, eight phases in each heading, presentation tick zero. |
| F-sequences (2) | Ant headings, brood, combat, rain, sowbug, caterpillar parts, antlion, spider, foot, mower, bird, cat, outdoor walks and indoor routes. Captions distinguish headings, choices and ordered cycles. |
| F-dialogs | Four strips with ten additional composed frames. Eating uses a delay of 45, antlion changes every 30 Mac ticks, spider every eight and the six payoff eyes every eight after 30. |
| F-speech (2) | 95 balloons from SHARED 4/1200-1260, assembled with 8x8 edge masks. S(n) denotes a random draw. Tick thresholds gate a chance to show a line. The sheet order is catalogue order. |
| G-banks (2) | 14 banks, 2,048 tiles of 16x16. House and yard each have 256 slots. Surface and nest each have 128 slots per black, red and player bank. Both the six full banks 15-20 and six colour treatments of compact 13/14 are shown. |
| H-fonts | FONT1-4 have 257, 257, 218 and 257 glyph slots at heights 9, 9, 14 and 10. Includes accents and missing glyphs. Two reference BIOS sets are 8x14 and 8x8. Read 32 slots per row, followed by a sample line. |
| I-palettes | Two indexed 16-colour palettes with RGB labels. Mode 0 uses EGA registers 15/1. Mode 8 uses DAC triplets 15/0 reduced to six bits per channel and expanded to 0-255. Index 0 is white and 15 is black. |
| J-dithers | 25 high-resolution map colour pairs shown as 8x8 checks. MAP is a table index from the reconstruction. |
| K-unassigned (2) | All 28 entries. Fifteen pictures, seven string lists, one text, two font specimens and three opaque records. Picture 8905 really is solid black. The long 1030 list wraps into four sheet columns. |

The DOS button crops preserve empty wells where game state supplies a value or icon.
No separate disabled tool bitmap was identified. The printed menus show the disabled treatment.
World art and standalone pictures use expanded VGA values except EGA startup 28000.
The product UI renderer uses the stored RGB bytes directly for composed panels and text.
The selectors come from the reconstruction's content catalogue and drawing routines.
The strips give source timing and choice rules where known. They do not predict a particular playthrough.

## Other editions

Roles inferred from matching DOS picture IDs are comparison labels. Verify the consumer in
the relevant edition before assigning gameplay meaning. PICT kinds 1 and 2 denote format versions.
The Windows icon numbers are RC payload numbers. Help IDs are the numbers in bmN stream names.

* **Win-WINGANT**, **Win-MWINNT**, **Win-WIN-SHARED** and **Win-buttons-*** cover 753 pictures.
  Of the 352 colour and 343 monochrome pictures, 77 pairs in each set are shown together.
  The Windows drawing routine reads the normal bitmap at object offset 42 and selected at 40.
  The remaining 58 pictures are in Windows SHARED. Compare the toolbars and the illustrated buttons.
* **Win-icons** shows eight 32x32 cursors, eleven 32x32 icons including the ANT0-7 timer choices
  and REDWIN and BLACKWIN, plus the separate destination-invert plane for MAGCURSOR R01.
  The two unassigned SHARED cursor previews use the packed DIB palette as a display assumption.
* **Win-banks** shows 17 banks and exports 4,480 tiles, including 512 fully masked slots
  flagged in the index. **Win-patterns** has 76 monochrome 8x8 patterns from 22/10000 and 10010.
  **Win-palettes** compares the packed DIB table with two stored PC palettes.
* **Win-fonts** has four fixed specimens at 8x8 and 8x14 from FONTRES.FON and MWINNT.
  FONTRES starts at code 32. The external FONT1-4 glyphs are already in H.
  **Win-help** shows all 66 SIMANT.HLP bitmaps using their embedded palettes.
* **Mac-bitmaps** shows 189 indexed PICT v2 images including region masks.
  **Mac-embedded** shows 31 PICT v1 raster extracts. QuickDraw text and vector commands
  are outside this raster survey. See the run log for each affected ID.

## Gaps and evidence

`build/workers/catalogue/records.log` lists card references, Macintosh coverage and Windows
exceptions by record. The DOS catalogue supplies the reasons in the K entries of the JSON.

* SHARED 9/1001 and 11/0-1 have no established decoder. WINGANT 9/13-14 each have
  19,584 bytes with no confirmed tile layout. The tool leaves them unresolved.
* Eighteen DOS card references point to 17 absent kind 2 IDs, namely 151, 161-169, 171,
  211, 430, 570, 860, 875 and 877. Their positions remain unfilled.
* No raster was extracted from PICT v1 IDs 128, 150, 161-169, 171, 211, 400, 500, 600,
  700, 720, 850, 875, 880, 4501, 4503 and 4505.

## First design reading (opinion)

* **Reuse at integer scale** the life banks, spider strides and speech borders.
  Silhouette, gait and the little balloon tail communicate character even at map scale.
* **Adapt** the tool icons and Windows cursor set together. The same shovel or rock can
  identify both a toolbar action and the pointer over its target. Keep the hotspot obvious.
* **Redraw larger** the triangle and knob, card line drawings and yard cutaway. Their
  spatial relationships carry meaning. Separate labels from the images for scaling and translation.
* **Borrow** the card frame's strong title band, the cause badges and the compact display lettering
  for hierarchy and tone. Use scalable type for extended reading.
* A modern set still needs consistent focus, hover, disabled and persistent selection cues,
  non-colour colony markers, scalable type and controls, shortcut hints and accessible chart labels.

