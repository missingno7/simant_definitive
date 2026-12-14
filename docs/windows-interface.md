# SimAnt for Windows layout evidence

Paths beginning with wf_ and tu_ are in D:/Prog/simantw_recon/src/recovered, using the function name or translation unit prefix to omit generated hashes. Record references are database / kind / number, followed by object index. The sources and asset files stay outside this tree.

## Ownership and placement

* wf_InitInstance and tu_simant_0000_01B6 (WM_SIZE, ribbon swap) create AntRoot with the SimAnt title, a RibbonWindow at the client top and a second AntRoot below it. The ribbon is 73 high. The same HWND alternates 0x2200 and 0x2300. There are no additional DOS strips inside Edit and Map.
* tu_simtwo_C0B2_E322 (CreateWindow, win_Open, win_Close) creates GenericWindow children with style OR 0x44000000, adds captions for types 12/18, shows, raises and hides them. tu_simtwo_B300_BC98 uses SetWindowText. This is a child hierarchy, no MDICLIENT found. tu_antedit_0000_00F4 uses horizontal and vertical system scroll ranges on Edit, 128 or 64 by 64 less visible cells. No separate SCROLLBAR-class child established.
* WINGANT/0 authored bounds (left top right bottom, before USER placement) are Edit 0 (14 22 418 347), Map 1 (118 24 634 302), Behavior Control 18 (86 285 300 477), Caste Control 19 (342 285 556 476), Yard 25 (123 18 639 295). wf_SetDefaultWindows opens Caste then Behavior then Map or Yard per MapPlane then Edit. tu_simant_D504 NewGame centres Edit. wf_SetMapTitle takes SHARED/4/1000 at MapMode or YardMode+9. Exact final offsets after USER frame adjustment and saved preferences are unknown.
* Additional WINGANT/0 records include scenario 2 (320 by 261), title 3, end game 4, Info 5 (311 128 635 348), mini 20, History Window 21 (302 258 626 459), population 23, Status 24 (318 by 186), magnifier 29 and About credits 31. Help topics General Info, Moving, Digging and Picking Up describe Edit click/double click and Map Shift equivalents. SIMANT.HLP bm17-27 depict ant information, bm28-46 ribbon pieces, bm47-62 user buttons, bm63-65 ant menus. The Win-help sheets show individual parts, not a complete desktop.
* src/resources/SIMANTW.RC OPEN and SAVEAS use STATIC labels 400/402/403 (+405), EDIT 401, LISTBOX 404 and BUTTON 1/2 Open or Save and Cancel. tu_antedit_8E56_9248 uses MessageBox for save confirmation and errors. No check-box class established. tu_gr_45FA InitMenu builds native menus. No explicit dialog font found in those templates. There is also custom game drawing, tu_gr_150E_457A requests Gaia8x8 and Gaia8x14 via CreateFont. The system face on a particular installation is unknown.
* WINGANT type 6 stores a picture, type 13 stores two bitmap IDs, type 1 is a hit region. In particular 18/19 objects 3-8 actually reference pairs 4607/4613 and 4602-4606/4608-4612 for Help, Auto, Manual and Sets 1-3. The DOS panel already includes the corresponding labelled keys. Panel bases 4600,4620, knob 1400, fields 9-11, bars 12, triangle 13, DOS-only help overlays 4601/4621 and corner toggles 15-17. History 16000 has ten series controls and Help. DOS HCEGANT/0 equivalents and tools/art_catalogue.cpp controls() establish crops and GRectInv states.

## Ribbon inventory

WINGANT/0/34 (0 17 639 90) object 1 = picture 14301. Source for meaning is ProcMapRibbonEvent, Help Patch Ribbon Bar and WINGANT object bounds. Windows ribbon button alternates use the up record plus 50. DOS equivalents are HCEGANT/0/window.object over 14000 (Map), 15000 (Edit) or 7010 (Yard).

Objects 2-5 switch planes, 6-10 are patch actions, 11-15 scent layers,
16-23 slots, 24-30 bookmarks and 31-39 message, counts, health and population.
WINGANT/0/35 (1 17 637 90), object 1 = picture 14300. ProcYardRibbonEvent
(tu_antedit_A4BC) assigns 2-5 views, 6-8 Mate, Place and Help, 9-10 dispersal,
11-18 slots, 19-25 bookmarks and 26-36 counts, health and population.
The table groups view buttons by ribbon and uses one row per shared action.

data_startup_buttons, tu_simant_0000_01B6 DoUserButton and DoBookMark, wf_UpdateUserButtons and simant_recon/evidence/semantic/windows/differences.json (view.user-buttons and view.bookmarks) give both defaults 15,0,1,3,7,6,5,10. WINGANT/0/36 uses 7200 with two columns of eight, Ctrl changes both, Ctrl+Shift one. Functions 0-15 are Behavior, Caste, History, Info, trails, Pause, cycle speed, Music, Mystery, Sound Effects, Silly, AutoTrack, Events, Messages, Save and go to my ant. Ctrl stores a shared bookmark, click recalls. No dedicated third disabled image established for two-state controls.

AntMenu and WINGANT/0/7,8,32 use 4500/4502/4504 (worker, queen, spider), with DOS-only help 4501/4503/4505. EditScentMenu 6 uses 6000. MapToolsMenu 9 uses 5000 (ant info, barriers, dig/fill, ants, food, trails, insecticide, start game). 10/11 are 5010/5011. Submenus 12-17 are 5001,5005,5006,5002,5003,5004 (barrier, scent, spray, dig, side, quantity). Active Windows tool pairs are 14500-06 and 14550-56.

## Menu evidence

The executable reads Windows SHARED/6/0 directly. tu_gr_45FA InitMenu, tu_simant_4C24 ProcMenu, wf_SetMenuEntries and SIMANTW.RC ACCELERATORS supply dispatch and state. Entries use high nibble group and one-based low nibble counting separators. In order, with divider positions:

* File - About | New, Load..., Save, Save As... | Quit (Ctrl N,L,S,A,Q)
* Window - Edit, Map, Behavior, Caste, History, Info, Status, Help (Ctrl E,M,B,C,H,I,T and F1)
* View - Yard, House, Strategic, Graphic | Surface, Black Nest, Red Nest (Ctrl Y,5,6,7,8,9,0)
* Options - AutoTrack, Music, Sound Effects, Events, Messages, Silly (Ctrl G,J,K then no chord). Individual checks.
* Speed - Pause or Unpause | Slow, Normal, Fast, Ultra (Shift 0-4). One speed checked.

For current implementation status see the [completion checklist](frontend-checklist.md).

## Differences from the Windows edition

* SDL draws all system controls. Noto Sans replaces the system and Gaia faces for live text. The caption and menu rows use measured line height and padding. Fixed picture apertures constrain some text and button sizes. Original lettering remains inside pictures. Czech covers part of the interface. Game resources and menus remain English.
* The menu bar and popups support Alt, heading shortcuts, arrows, Enter, Escape, checks, dividers and accelerators. Alt focuses the menu bar. Options adds interface sizes. There is no native system menu, accessibility bridge or separate check box template.
* Child frames raise, move by caption and hide with X. Reopen under Window. Edit, Map/Yard and Info resize at bottom right and maximize or restore by caption double-click. Hiding preserves the bounds without an icon row over the playfield. Reopening from Window restores the child. Only the entire host minimizes to the taskbar.
* Edit scroll bars have line arrows, page tracks and draggable thumbs. Drag and Ctrl+arrows pan Edit, with edge scroll after motion. Map pans when enlarged. Wheel zoom advances through integer stops around the pointer with nearest sampling.
* Automatic, Manual and the three Sets retain their DOS bitmap lettering. Their widget labels remain localisable. Hover, press, selected, disabled, Tab, Shift+Tab, Enter and Escape are implemented in SDL. Text labels, messages and tooltips are measured. No platform theme or native focus service.
* Modal dialogs and message boxes use in-client captions and push buttons. Menus and dialogs suspend the simulation clock. Picture menus stay open for a click. Hold and right-click show information. Pointer and feedback use simplified cues. Disabled pictures are dimmed where no third state was established. The locator uses the wide MAP arrow.
* The Win32 host opens common file dialogs. The in-client picker supports directories, list scrolling, double-click, UTF-8 editing and overwrite confirmation. The default folder is Saves beside the executable. Desktop bounds live in Desktop.ini. Native saves and DOS import are supported. Windows-authored saves still need a fixture.
* F1 presents decoded topic text, pictures, search and links. Info keeps live text and links over card layers. Tutorial lesson 11 keeps the surviving MWINNT lettering and uses the same yellow and green dots as the surface Map. This is a colour adaptation.
* Tool strokes begin on press. Scent and insecticide repeat once per logical tick while stationary. The original processExp loop has no fixed polling period. Trails retain ant marks between draws, clear on layer changes and hide moving Map sprites. W23 aligns below the right edge of the ribbon.
* Each picture owns its wait and dismissal, including pictures ahead of decisions. Losing focus cancels transient capture and freezes host time. Logical cue and animation order is tested with dummy audio. Physical MIDI balance, device latency and native shell behaviour require a live host.

### Departures

* Centre the intact 636 by 73 ribbon in a full-width strip so controls stay together and within reach on wide displays.
* Give Edit one full-height rectangle on the left with scroll bars along its edges. Centre the complete Map above Behavior and Caste in the right column. Stack the controls when that narrows the column and leaves room for the Map. Choose the whole Map scale closest to the controls' width that fits the height and keeps Edit largest. Spare desktop is plain grey.
* Start Behavior, Caste and History at ribbon scale. Offer whole scales that fit the ribbon, measured captions, a control row and a complete Map raster.
* Drag a panel border or lower corner, or use its system menu's Size command, to snap independently to whole art sizes from 1× to the largest that fits. Save the bounds relative to interface scale.
* Use the host's own arrow, wait and resize pointers (owner, 2026-12-14). Both editions drew their own arrow, which here hid the resize shapes at window borders. `cursor.arrow` and `cursor.wait` stay in the catalogue unused. The experimental tools and Help pointer remain the original drawings, with pixels, inverse masks and hotspots scaled with the ribbon.
* Use the actual 64 or 128 columns for Map drawing and picking to remove the nest's empty side bands while preserving the original mini-map locator.
* Fit the Yard family's 512 by 226 scene and 29-pixel message strip together at up to ribbon scale when tiled. Maximized Yard and Info use the largest whole scale that fits, capped at the player's explicit Options scale.
* Place History, Info and the modal Status over the Map side first so players can still see the centre of Edit.
* Reserve separate measured rows and colour-matched leaders for History endpoints so tied lines and held values remain readable.
* Use measured compact captions and reserve only the buttons each child has to leave space for titles and whole map scale steps.
* Retile untouched windows on resize and map shape changes, keeping player-adjusted bounds in the existing scale-relative Desktop.ini profile so temporary clamping loses no saved placement.
* Window > Arrange resets sizes, positions and visibility together to recover the default desktop. Windows SHARED/6/0 has no Arrange command and wf_SetDefaultWindows only opens the default views.
* Limit Edit zoom-out to the smallest integer that fills its viewport. Use that same rectangle for centring, panning and the Map locator.

## Artwork selection

1. Keep Windows commands, window ownership, shortcuts and placement unless a row specifies a change.
2. Keep both 73-pixel Windows layouts. Centre DOS pictures in the fixed slots.
3. Treat the eight slots as one family of sixteen interchangeable keys, including the blank Mystery key.
4. Keep bookmarks shared, with separate stored and pressed states. Do not bind the spare numerals.
5. Keep label plates, chart keys and menu rows with their parent.
6. Prefer VGA earth, wood, fur, skin and metal when they preserve shading across a scene.
7. Keep each overlay with its base. Never interchange offsets between ports.
8. Teach the actual controls and terrain. Pair lessons by subject even when numbers cross.
9. Prefer DOS card layers and complete missing illustrations from Windows. Preserve links as data.
10. Keep bitmap lettering in artwork. Use scalable type for live, translated or long text.

This is the build input for `simant_resources`. Run `python tools/art_catalogue.py` for the
three-column PNGs in `build/catalogue/compare`. The table compares colour editions. The last
sheet also checks monochrome exceptions and DOS window furniture. Windows uses system
frames, menus, scrolling, file and confirmation controls in place of DOS 100-113 and
the drawn widgets in windows 22 and 33. Keep the system interactions described above.
No game bitmap belongs on those controls. Monochrome 7003, 7500, 14000, 15000 and
28002 repeat the fence, assignment menu, old strips and splash. Only 17014 fills a gap.

### Palette evidence and choices

The old frontend mixed two paths. `ribbonArt` unpacked bottom-up type 132
DIBs into nibbles. For entries in `icons`, `Game::pic` used the Win16 bits
(1 red, 2 green, 4 blue, 8 intensity, index 8 light grey). The brown buttons
were DOS crops pasted over that bar with the raw HCEGANT palette. There was
no previous Windows-to-DOS remap.

`Artwork::source` reports the table policy. DOS uses original inks (expanded
six-bit VGA, except the EGA splash). Windows keeps native colour or monochrome.
Windows/VGA indexes HCEGANT 15/0 through one table for system indices 0 to 15,
`15 3 9 11 6 5 7 13 12 3 8 1 6 4 7 0`. Both reds stay red for stored bookmarks,
olive becomes soil, both blues use the DOS lettering ink. This is a design
choice. The ports merge shades and no single inverse recovers all DOS pictures.
Help uses the same lookup by exact system RGB in its embedded tables. Preserve
transparency, then apply any Windows RGB highlight.

A green line marks the chosen column in each row. The third column previews
the lookup even for Windows alternatives we did not select.
The per-state report `build/catalogue/compare/pixels.tsv` compares
native dimensions and every RGBA pixel before magnification. A bank is one
specimen. A size change precludes an exact remap, even for a similar motif.

* **Exact** (143 pairs) includes W5001-5006, W5010-5011, their normal and highlighted rows,
  W5000/9.9, all six plates in both states, W7005-7007, W8905, W21004-21005,
  all paired A illustrations, the four FONT specimens and the 39 complete
  card layers. The survey independently checks both editions' FONT glyph data.
* **Local LUT** (65) means a different per-record mapping could recover DOS,
  as with W4502 and W1100-1107. **Merged inks** (96) means the reverse works
  but Windows lost distinctions, as in W4500 and W5000. Use the DOS originals.
* **Different** (84) means neither direction works, or opacity changed.
  Examples include W4600, W16000, the shoe, spider bodies, the tile banks
  and 14 incomplete cards. **Size** (159) includes bevel pairs and ribbons.
  **Unpaired** (205) includes extra states. The report names each record.

### Ribbon and panel choices

* The DOS lawn, brown tunnels and coloured grids distinguish the eight views.
  In the walk the Windows bevel alone was hard to see on Surface and Strategic.
  Full DOS inversion changes the whole selected picture, even on a small ribbon.
* Both colonies keep yellow nest marks and orange trails with the original
  black and red surrounds on the ribbon base. Invert all five scent keys,
  including the alarm, so a selected layer stands out from either surround.
* Keep the blue MAP arrow, spider, green question marks, blue percent and
  crossed tools. Clear the preprinted keys and their shadows to the ribbon
  grey before centring the drawings. MAP and the alarm also need larger hit
  areas. The 41-pixel MAP label stops short of the spider. The 40-pixel
  alarm fits between the horizontal rules. The experiment stamps and the
  well invert together so even the small lens gives a visible press.
* Keep the sky and wings in Mate and Place. Dim unavailable pictures towards
  the ribbon grey by about a third so the wings remain legible. Inversion
  highlights placement in green and the selected dispersal mode in red.
  The Windows inset was difficult to distinguish between two adjacent labels.
* All sixteen assignable actions keep their Windows bevels and assignment
  menu in VGA colours. Mixing fixed DOS shortcuts with Windows-only keys
  made the first four slots look like a different kind of control. The
  bookmarks keep all four states and the readouts keep their Windows wells.
  Lesson pictures follow the visible buttons and gauges.
* Behavior and Caste use their matching DOS plates, knob, Help and labelled
  controls. White on red distinguishes the active mode and preset. History
  retains its DOS keys with RGB inversion for selected series. Index inversion
  made SFood, Eaten, Expired and Killed hard to read in blue on red.

FONT1-4 and the ordinary cursors come from DOS.
The two fixed Windows faces avoid a BIOS dump. Only the experimental and Help
pointers need NE hotspots and the inspect lens inverts destination pixels.

### Mapping

Read the Windows and DOS columns as ordered states. A dash means no corresponding
picture for that role. The dimensions are native pixels per state. `*N` expands a bank
to N frames. `@x,y` is the chosen draw offset in pixels. Other offsets are zero.
D and W are HCEGANT and WINGANT kind 2, M is MWINNT kind 2, S and A are DOS and
Windows SHARED kind 2. A suffix such as `/2.6` crops object 6 of window 2 relative
to its picture. `+D5107` centres a DOS tool stamp in that crop before inversion.
`!` is a derived press (DOS index XOR 15, Windows RGB inversion, per
win_DrawObjectI and GRectInv). `~` selects RGB inversion of the DOS crop in
both the survey and the game.
This keeps menus and history labels legible against dark grey. No extra bitmap is stored.
For two-state rows read up then pressed or selected. Bookmark order is empty up/down,
stored up/down. Focus, availability, values and warning ticks remain live. Presses
on DOS controls can turn grey red and soil pink. Windows type 13 uses actual relief
pairs. In both editions the same named action applies unless the difference is stated.

V and J are the expanded VGA palette (HCEGANT 15/0) and the Windows packed DIB table.
T and L are full DOS and Windows kind 9 banks, 16 tiles across on the sheets.
The state index is the tile or pose, including unused slots. Life rows of eight are
brood, worker with egg, worker, worker with food, male, worker with soil, soldier,
soldier with food, new queen, soldier with soil, replete, reserved, queen head,
queen tail, fight and reserved. Preserve explicit anonymous slots. Use heading
order from north clockwise. House and Yard include terrain, edges, rain and
stamped creatures. Compact DOS 13/14 are storage alternatives. WINGANT 9/13-14
remain undecoded, outside the six complete banks. SHARED 9/1001 and 11/0-1
remain opaque. Neither is needed for these pictures.

K and P denote SHARED 17 card picture layers on the common 320x201 content canvas.
Blank space excludes live text. Compare the DOS article walk (including its early
stop at 160) with Windows picture chunks. The missing DOS SHARED pictures are
151, 161-169, 171, 211, 430, 570, 860, 875 and 877 (164 occurs twice), plus
212 on Mouth after the early stop. Each affected card below names its additions.
The game composites all picture chunks, taking every available piece from DOS
even on those 14 pages. The comparison excludes live text. H denotes SIMANT.HLP bm streams. These
are teaching images, separate from the controls they depict. R and I use the
SIMANTW.RC payload numbers for cursor and icon, NE resource ID one higher.
C and U compare DOS and unassigned Windows cursor mask pairs 7/8. The latter
use the catalogue's assumed palette. F is FONT1-4, B the reference BIOS, G the
FONTRES.FON NE font. Font dimensions here are glyph cells. Sheets show specimen
dimensions. The monochrome MWINNT 9/20-21 faces match the BIOS style.

| Identity | Windows records and states | DOS records and states | Visual and interaction differences | Source and palette | Reason and coherence |
|---|---|---|---|---|---|
| `ribbon.patch` | W14301:636x73 | D14000:512x46 | Brown local strip vs olive global bar with message, slots and bookmarks | Windows/VGA | All patch actions stay together |
| `ribbon.yard` | W14300:636x73 | D7010:512x46 | DOS local toolbar vs cyan controls and shared readouts | Windows/VGA | Same slot row on both views |
| `ribbon.gauges` | W14301/34.39:120x71 | D14000/1.24:115x44 | White Map wells vs grey stack including player, click for caste mix | Windows/VGA | Shared horizontal gauges |
| `ribbon.edit` | - | D15000:48x252 | Vertical map, queen shortcuts, scent and gauges, omitted in Windows | DOS | Reference only, no second toolbar |
| `ribbon.assign` | W7200:187x166 | - | Blue labels, two columns of eight, Ctrl changes both or add Shift for one | Windows/VGA | Matches configurable slots |
| `button.view.patch` | W14400:36x29 W14450:36x29 | D7010/25.7:33x26 D7010/25.7!:33x26 | Brown vs olive dots, back to patch | DOS | Bright landscape, full inversion marks the active view |
| `button.view.house` | W14401:36x29 W14451:36x29 | D7010/25.8:33x26 D7010/25.8!:33x26 | Bright vs dark lawn, toggle cutaway or leave charts | DOS | Bright landscape, full inversion marks the active view |
| `button.view.strategic` | W14402:36x29 W14452:36x29 | D7010/25.9:33x26 D7010/25.9!:33x26 | Lighter vs dark ownership grid | DOS | Bright landscape, full inversion marks the active view |
| `button.view.graphic` | W14403:36x29 W14453:36x29 | D7010/25.10:33x26 D7010/25.10!:33x26 | Fine vs bold colony bars | DOS | Bright landscape, full inversion marks the active view |
| `button.yard.mate` | W14404:38x30 W14454:38x30 | D7010/25.11:34x27 D7010/25.11!:34x27 | Sky blue vs cyan flying pair, Full Game | DOS | Sky and wings stay distinct, full inversion on press |
| `button.yard.place` | W14405:38x30 W14455:38x30 | D7010/25.16:33x27 D7010/25.16!:33x27 | Sky blue vs cyan queen, enter manual placement | DOS | Sky and wings stay distinct, full inversion on press |
| `button.yard.help` | W14406:26x21 W14456:26x21 | D7010/25.17:23x18 D7010/25.17!:23x18 | Green vs black question mark, WinHelp | DOS | Green question mark matches the other Help keys |
| `button.yard.auto` | W14407:62x14 W14457:62x14 | D7010/25.13:60x11 D7010/25.13!:60x11 | Inverted red vs inset type, automatic dispersal | DOS | White on red marks the active mode |
| `button.yard.manual` | W14408:62x14 W14458:62x14 | D7010/25.14:60x11 D7010/25.14!:60x11 | Inverted red vs inset type, manual placement | DOS | White on red marks the active mode |
| `button.scent.blackNest` | W14409:38x18 W14459:38x18 | D14000/1.9:34x18 D14000/1.9!:34x18 | Brown/orange vs olive/red, toggle surface overlay | DOS | Match the scent menu, invert the entire active layer key |
| `button.scent.blackTrail` | W14410:38x18 W14460:38x18 | D14000/1.10:34x18 D14000/1.10!:34x18 | Brown/orange vs olive/red, toggle surface overlay | DOS | Match the scent menu, invert the entire active layer key |
| `button.scent.alarm` | W14411:21x37 W14461:21x37 | D14000/1.11:18x40 D14000/1.11!:18x40 | Red lamp on grey vs red lamp with blue centre | DOS | Match the scent menu, invert the entire active layer key |
| `button.scent.redNest` | W14412:39x19 W14462:39x19 | D14000/1.12:34x18 D14000/1.12!:34x18 | Brown/orange vs olive/red, toggle surface overlay | DOS | Match the scent menu, invert the entire active layer key |
| `button.scent.redTrail` | W14413:39x18 W14463:39x18 | D14000/1.13:34x18 D14000/1.13!:34x18 | Brown/orange vs olive/red, toggle surface overlay | DOS | Match the scent menu, invert the entire active layer key |
| `button.view.yard` | W14414:40x29 W14464:40x29 | D14000/1.5:37x26 D14000/1.5!:37x26 | Plain lawn vs gridded lawn, leave patch | DOS | Bright landscape, full inversion marks the active view |
| `button.view.blackNest` | W14415:28x29 W14465:28x29 | D14000/1.7:25x26 D14000/1.7!:25x26 | Brown vs black tunnels with cyan roof | DOS | Bright landscape, full inversion marks the active view |
| `button.view.redNest` | W14416:28x29 W14466:28x29 | D14000/1.8:25x26 D14000/1.8!:25x26 | Brown vs black tunnels with red edge | DOS | Bright landscape, full inversion marks the active view |
| `button.view.surface` | W14417:40x29 W14467:40x29 | D14000/1.6:37x26 D14000/1.6!:37x26 | Brown vs olive ant field | DOS | Bright landscape, full inversion marks the active view |
| `button.patch.mini` | W14418:26x19 W14468:26x19 | D15000/0.5:41x11 D15000/0.5!:41x11 | Wide MAP text vs cropped locator, toggle mini view | DOS | Keep the full MAP arrow and widen its hit area |
| `button.patch.spider` | W14419:26x19 W14469:26x19 | D15000/0.12:19x14 D15000/0.12!:19x14 | Bare brown vs framed olive, centre spider | DOS | Keep the larger spider against soil |
| `button.patch.help` | W14420:26x19 W14470:26x19 | D14000/1.22:23x18 D14000/1.22!:23x18 | Green vs black question mark, WinHelp | DOS | Green question mark matches the other Help keys |
| `button.patch.status` | W14421:26x19 W14471:26x18 | D14000/1.20:23x19 D14000/1.20!:23x19 | Blue vs black percent, open score | DOS | Blue percent remains distinct from Help |
| `button.patch.tools` | W14422:26x19 W14472:26x19 | D14000/1.23+D5107:22x17 D14000/1.23+D5107!:22x17 | Crossed tools, open mode menu | DOS | Invert stamp and well together |
| `button.user.behavior` | W14423:26x21 W14473:26x21 | D14000/1.15:23x18 D14000/1.15!:23x18 | Fixed DOS shortcut vs assignable bevel, B triangle | Windows/VGA | Keep all 16 interchangeable |
| `button.user.caste` | W14424:26x21 W14474:26x21 | D14000/1.17:23x18 D14000/1.17!:23x18 | Fixed DOS shortcut vs assignable bevel, C triangle | Windows/VGA | Keep all 16 interchangeable |
| `button.user.history` | W14425:26x21 W14475:26x21 | D14000/1.19:23x18 D14000/1.19!:23x18 | Fixed DOS shortcut vs assignable bevel, graph | Windows/VGA | Keep all 16 interchangeable |
| `button.user.info` | W14426:26x21 W14476:26x21 | D14000/1.21:23x18 D14000/1.21!:23x18 | Fixed DOS shortcut vs assignable bevel, ant page | Windows/VGA | Keep all 16 interchangeable |
| `button.user.trails` | W14427:26x21 W14477:26x21 | D14000/1.14:23x18 D14000/1.14!:23x18 | Fixed DOS cached background toggle vs assignable trail dots | Windows/VGA | Keep all 16 interchangeable |
| `button.user.pause` | W14428:26x21 W14478:26x21 | D15000/0.15:41x11 D15000/0.15!:41x11 | Fixed DOS shortcut vs assignable bevel, text vs footprints | Windows/VGA | Keep all 16 interchangeable |
| `button.user.speed` | W14429:26x21 W14479:26x21 | - | DOS has no matching user tile, running figure | Windows/VGA | Keep all 16 interchangeable |
| `button.user.music` | W14430:26x21 W14480:26x21 | - | DOS has no matching user tile, note | Windows/VGA | Keep all 16 interchangeable |
| `button.user.mystery` | W14431:26x21 W14481:26x21 | D14000/1.18:23x18 D14000/1.18!:23x18 | Fixed DOS shortcut vs assignable bevel, blank by design | Windows/VGA | Keep all 16 interchangeable |
| `button.user.sound` | W14432:26x21 W14482:26x21 | - | DOS has no matching user tile, SFX lettering | Windows/VGA | Keep all 16 interchangeable |
| `button.user.silly` | W14433:26x21 W14483:26x21 | - | DOS has no matching user tile, clown | Windows/VGA | Keep all 16 interchangeable |
| `button.user.track` | W14434:26x21 W14484:26x21 | - | DOS has no matching user tile, crosshair | Windows/VGA | Keep all 16 interchangeable |
| `button.user.events` | W14435:26x21 W14485:26x21 | - | DOS has no matching user tile, E badge | Windows/VGA | Keep all 16 interchangeable |
| `button.user.messages` | W14436:26x21 W14486:26x21 | - | DOS has no matching user tile, speech | Windows/VGA | Keep all 16 interchangeable |
| `button.user.save` | W14437:26x21 W14487:26x21 | - | DOS has no matching user tile, disk | Windows/VGA | Keep all 16 interchangeable |
| `button.user.center` | W14438:26x21 W14488:26x21 | D14000/1.16:23x19 D14000/1.16!:23x19 | Fixed DOS shortcut vs assignable bevel, arrow vs yellow halo | Windows/VGA | Keep all 16 interchangeable |
| `button.bookmark.1` | W14439:23x21 W14489:23x21 W14507:23x21 W14557:23x21 | - | Black empty, red stored, Ctrl store and click recall | Windows/VGA | Four states shared across ribbons |
| `button.bookmark.2` | W14440:23x21 W14490:23x21 W14508:23x21 W14558:23x21 | - | Black empty, red stored, Ctrl store and click recall | Windows/VGA | Four states shared across ribbons |
| `button.bookmark.3` | W14441:23x21 W14491:23x21 W14509:23x21 W14559:23x21 | - | Black empty, red stored, Ctrl store and click recall | Windows/VGA | Four states shared across ribbons |
| `button.bookmark.4` | W14442:23x21 W14492:23x21 W14510:23x21 W14560:23x21 | - | Black empty, red stored, Ctrl store and click recall | Windows/VGA | Four states shared across ribbons |
| `button.bookmark.5` | W14443:23x21 W14493:23x21 W14511:23x21 W14561:23x21 | - | Black empty, red stored, Ctrl store and click recall | Windows/VGA | Four states shared across ribbons |
| `button.bookmark.6` | W14444:23x21 W14494:23x21 W14512:23x21 W14562:23x21 | - | Black empty, red stored, Ctrl store and click recall | Windows/VGA | Four states shared across ribbons |
| `button.bookmark.7` | W14445:23x21 W14495:23x21 W14513:23x21 W14563:23x21 | - | Black empty, red stored, Ctrl store and click recall | Windows/VGA | Four states shared across ribbons |
| `spare.bookmark.2` | W14446:23x21 W14496:23x21 | - | Extra red numeral pair, no live slot established | Windows/VGA | Reference only, use the four-state row |
| `spare.bookmark.3` | W14447:23x21 W14497:23x21 | - | Extra red numeral pair, no live slot established | Windows/VGA | Reference only, use the four-state row |
| `spare.bookmark.4` | W14448:23x21 W14498:23x21 | - | Extra red numeral pair, no live slot established | Windows/VGA | Reference only, use the four-state row |
| `spare.bookmark.5` | W14449:23x21 W14499:23x21 | - | Extra red numeral pair, no live slot established | Windows/VGA | Reference only, use the four-state row |
| `tool.inspect` | W5100:16x16 | D5100:16x16 | Loose stamp, brown vs green handle | DOS | Material colours for loose previews |
| `button.tool.inspect` | W14500:26x19 W14550:26x19 | D14000/1.23+D5100:22x17 D14000/1.23+D5100!:22x17 | DOS stamp in the tool well vs framed pair, select via picture menu | DOS | Invert stamp and well together |
| `tool.wall` | W5101:16x16 | D5101:16x16 | Loose stamp, brown vs green stone | DOS | Material colours for loose previews |
| `button.tool.wall` | W14501:26x18 W14551:26x19 | D14000/1.23+D5101:22x17 D14000/1.23+D5101!:22x17 | DOS stamp in the tool well vs framed pair, select via picture menu | DOS | Invert stamp and well together |
| `tool.dig` | W5102:16x16 | D5102:16x16 | Loose stamp, grey vs blue blade | DOS | Material colours for loose previews |
| `button.tool.dig` | W14502:26x19 W14552:26x19 | D14000/1.23+D5102:22x17 D14000/1.23+D5102!:22x17 | DOS stamp in the tool well vs framed pair, select via picture menu | DOS | Invert stamp and well together |
| `tool.ant` | W5103:16x16 | D5103:16x16 | Loose stamp, brown vs green tips | DOS | Material colours for loose previews |
| `button.tool.ant` | W14503:26x19 W14553:26x19 | D14000/1.23+D5103:22x17 D14000/1.23+D5103!:22x17 | DOS stamp in the tool well vs framed pair, select via picture menu | DOS | Invert stamp and well together |
| `tool.food` | W5104:16x16 | D5104:16x16 | Loose stamp, dark vs neon pellets | DOS | Material colours for loose previews |
| `button.tool.food` | W14504:26x19 W14554:26x19 | D14000/1.23+D5104:22x17 D14000/1.23+D5104!:22x17 | DOS stamp in the tool well vs framed pair, select via picture menu | DOS | Invert stamp and well together |
| `tool.scent` | W5105:16x16 | D5105:16x16 | Loose stamp, grey vs blue dropper | DOS | Material colours for loose previews |
| `button.tool.scent` | W14505:26x19 W14555:26x19 | D14000/1.23+D5105:22x17 D14000/1.23+D5105!:22x17 | DOS stamp in the tool well vs framed pair, select via picture menu | DOS | Invert stamp and well together |
| `tool.spray` | W5106:16x16 | D5106:16x16 | Loose stamp, orange vs red can | DOS | Material colours for loose previews |
| `button.tool.spray` | W14506:26x18 W14556:26x19 | D14000/1.23+D5106:22x17 D14000/1.23+D5106!:22x17 | DOS stamp in the tool well vs framed pair, select via picture menu | DOS | Invert stamp and well together |
| `tool.return` | W5107:16x16 | D5107:16x16 | Loose stamp, grey vs blue tools | DOS | Material colours for loose previews |
| `menu.worker` | W4500:82x102 | D4500:82x102 | Recruit, release, exchange, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.worker.five` | W4500/7.2:75x16 W4500/7.2!:75x16 | D4500/7.2:75x16 D4500/7.2~:75x16 | Recruit, release, exchange, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.worker.ten` | W4500/7.3:75x16 W4500/7.3!:75x16 | D4500/7.3:75x16 D4500/7.3~:75x16 | Recruit, release, exchange, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.worker.release` | W4500/7.4:75x16 W4500/7.4!:75x16 | D4500/7.4:75x16 D4500/7.4~:75x16 | Recruit, release, exchange, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.worker.all` | W4500/7.5:75x16 W4500/7.5!:75x16 | D4500/7.5:75x16 D4500/7.5~:75x16 | Recruit, release, exchange, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.worker.exchange` | W4500/7.6:75x16 W4500/7.6!:75x16 | D4500/7.6:75x16 D4500/7.6~:75x16 | Recruit, release, exchange, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.worker.help` | W4500/7.7:75x15 W4500/7.7!:75x15 | D4500/7.7:75x15 D4500/7.7~:75x15 | Recruit, release, exchange, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.queen` | W4502:82x54 | D4502:82x54 | Dig hole or start brood, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.queen.digHole` | W4502/8.2:75x15 W4502/8.2!:75x15 | D4502/8.2:75x15 D4502/8.2~:75x15 | Dig hole or start brood, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.queen.startBrood` | W4502/8.3:75x16 W4502/8.3!:75x16 | D4502/8.3:75x16 D4502/8.3~:75x16 | Dig hole or start brood, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.queen.help` | W4502/8.4:75x15 W4502/8.4!:75x15 | D4502/8.4:75x15 D4502/8.4~:75x15 | Dig hole or start brood, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.spider` | W4504:82x70 | D4504:82x70 | Chase, hunt, exchange, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.spider.target` | W4504/32.2:76x16 W4504/32.2!:76x16 | D4504/32.2:76x16 D4504/32.2~:76x16 | Chase, hunt, exchange, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.spider.hunt` | W4504/32.3:76x16 W4504/32.3!:76x16 | D4504/32.3:76x16 D4504/32.3~:76x16 | Chase, hunt, exchange, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.spider.exchange` | W4504/32.4:76x16 W4504/32.4!:76x16 | D4504/32.4:76x16 D4504/32.4~:76x16 | Chase, hunt, exchange, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.spider.help` | W4504/32.5:76x16 W4504/32.5!:76x16 | D4504/32.5:76x16 D4504/32.5~:76x16 | Chase, hunt, exchange, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.scent` | W6000:85x109 | D6000:85x109 | Six scent choices, brown vs olive | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.scent.none` | W6000/6.2:78x17 W6000/6.2!:78x17 | D6000/6.2:78x17 D6000/6.2~:78x17 | Six scent choices, brown vs olive | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.scent.alarm` | W6000/6.3:78x17 W6000/6.3!:78x17 | D6000/6.3:78x17 D6000/6.3~:78x17 | Six scent choices, brown vs olive | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.scent.blackNest` | W6000/6.4:78x17 W6000/6.4!:78x17 | D6000/6.4:78x17 D6000/6.4~:78x17 | Six scent choices, brown vs olive | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.scent.blackTrail` | W6000/6.5:78x17 W6000/6.5!:78x17 | D6000/6.5:78x17 D6000/6.5~:78x17 | Six scent choices, brown vs olive | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.scent.redNest` | W6000/6.6:78x17 W6000/6.6!:78x17 | D6000/6.6:78x17 D6000/6.6~:78x17 | Six scent choices, brown vs olive | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.scent.redTrail` | W6000/6.7:78x17 W6000/6.7!:78x17 | D6000/6.7:78x17 D6000/6.7~:78x17 | Six scent choices, brown vs olive | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.tools` | W5000:97x143 | D5000:97x143 | Eight tool or return actions, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.tools.inspect` | W5000/9.2:90x17 W5000/9.2!:90x17 | D5000/9.2:90x17 D5000/9.2~:90x17 | Eight tool or return actions, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.tools.wall` | W5000/9.3:90x17 W5000/9.3!:90x17 | D5000/9.3:90x17 D5000/9.3~:90x17 | Eight tool or return actions, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.tools.dig` | W5000/9.4:90x17 W5000/9.4!:90x17 | D5000/9.4:90x17 D5000/9.4~:90x17 | Eight tool or return actions, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.tools.ant` | W5000/9.5:90x17 W5000/9.5!:90x17 | D5000/9.5:90x17 D5000/9.5~:90x17 | Eight tool or return actions, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.tools.food` | W5000/9.6:90x17 W5000/9.6!:90x17 | D5000/9.6:90x17 D5000/9.6~:90x17 | Eight tool or return actions, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.tools.scent` | W5000/9.7:90x17 W5000/9.7!:90x17 | D5000/9.7:90x17 D5000/9.7~:90x17 | Eight tool or return actions, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.tools.spray` | W5000/9.8:90x17 W5000/9.8!:90x17 | D5000/9.8:90x17 D5000/9.8~:90x17 | Eight tool or return actions, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.tools.return` | W5000/9.9:90x17 W5000/9.9!:90x17 | D5000/9.9:90x17 D5000/9.9~:90x17 | Eight tool or return actions, blue vs navy | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.wall` | W5001:49x29 | D5001:49x29 | Wall or rocks, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.wall.connected` | W5001/12.2:48x14 W5001/12.2!:48x14 | D5001/12.2:48x14 D5001/12.2~:48x14 | Wall or rocks, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.wall.pebbles` | W5001/12.3:48x14 W5001/12.3!:48x14 | D5001/12.3:48x14 D5001/12.3~:48x14 | Wall or rocks, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.dig` | W5002:49x29 | D5002:49x29 | Dig or fill, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.dig.open` | W5002/15.2:48x14 W5002/15.2!:48x14 | D5002/15.2:48x14 D5002/15.2~:48x14 | Dig or fill, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.dig.fill` | W5002/15.3:48x14 W5002/15.3!:48x14 | D5002/15.3:48x14 D5002/15.3~:48x14 | Dig or fill, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.ant` | W5003:49x29 | D5003:49x29 | Choose colony, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.ant.black` | W5003/16.2:48x14 W5003/16.2!:48x14 | D5003/16.2:48x14 D5003/16.2~:48x14 | Choose colony, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.ant.red` | W5003/16.3:48x14 W5003/16.3!:48x14 | D5003/16.3:48x14 D5003/16.3~:48x14 | Choose colony, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.food` | W5004:49x29 | D5004:49x29 | One or twenty pieces, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.food.single` | W5004/17.2:48x14 W5004/17.2!:48x14 | D5004/17.2:48x14 D5004/17.2~:48x14 | One or twenty pieces, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.food.scatter` | W5004/17.3:48x14 W5004/17.3!:48x14 | D5004/17.3:48x14 D5004/17.3~:48x14 | One or twenty pieces, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.trail` | W5005:64x71 | D5005:64x71 | Five scent brushes, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.trail.blackNest` | W5005/13.2:63x14 W5005/13.2!:63x14 | D5005/13.2:63x14 D5005/13.2~:63x14 | Five scent brushes, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.trail.blackTrail` | W5005/13.3:63x14 W5005/13.3!:63x14 | D5005/13.3:63x14 D5005/13.3~:63x14 | Five scent brushes, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.trail.redNest` | W5005/13.4:63x14 W5005/13.4!:63x14 | D5005/13.4:63x14 D5005/13.4~:63x14 | Five scent brushes, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.trail.redTrail` | W5005/13.5:63x14 W5005/13.5!:63x14 | D5005/13.5:63x14 D5005/13.5~:63x14 | Five scent brushes, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.trail.alarm` | W5005/13.6:63x14 W5005/13.6!:63x14 | D5005/13.6:63x14 D5005/13.6~:63x14 | Five scent brushes, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.spray` | W5006:43x29 | D5006:43x29 | Spray or stream, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.spray.scatter` | W5006/14.2:42x14 W5006/14.2!:42x14 | D5006/14.2:42x14 D5006/14.2~:42x14 | Spray or stream, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.spray.single` | W5006/14.3:42x14 W5006/14.3!:42x14 | D5006/14.3:42x14 D5006/14.3~:42x14 | Spray or stream, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.quick` | W5010:129x24 | D5010:129x24 | Enter experiment, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.quick.switch` | W5010/10.2:122x17 W5010/10.2!:122x17 | D5010/10.2:122x17 D5010/10.2~:122x17 | Enter experiment, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `menu.full` | W5011:110x53 | D5011:110x53 | Refusal, dismiss only, grey field in both | DOS | VGA symbols, Windows RGB highlight for legibility |
| `panel.inspect` | W4510:90x85 | D4510:81x85 | Wider well for caste, task and load | DOS | Fits the three measured readings |
| `panel.behavior` | W4600:210x170 | D4600:210x170 | Brown vs olive bevel and coloured roles | DOS | Match VGA plate inks and panel geometry |
| `plate.behavior.forage` | W4600/18.15:35x20 W4600/18.15!:35x20 | D4600/18.15:35x20 D4600/18.15!:35x20 | Black on white in both, toggle counts and shares | DOS | Match VGA plate inks and panel geometry |
| `plate.behavior.dig` | W4600/18.16:35x20 W4600/18.16!:35x20 | D4600/18.16:35x20 D4600/18.16!:35x20 | Black on white in both, toggle counts and shares | DOS | Match VGA plate inks and panel geometry |
| `plate.behavior.nurse` | W4600/18.17:35x20 W4600/18.17!:35x20 | D4600/18.17:35x20 D4600/18.17!:35x20 | Black on white in both, toggle counts and shares | DOS | Match VGA plate inks and panel geometry |
| `panel.caste` | W4620:210x169 | D4620:210x170 | Pink, blue and orange vs purple, blue and red | DOS | Match VGA plate inks and panel geometry |
| `plate.caste.breeders` | W4620/19.15:47x20 W4620/19.15!:47x20 | D4620/19.15:47x20 D4620/19.15!:47x20 | Black on white in both, toggle counts and shares | DOS | Match VGA plate inks and panel geometry |
| `plate.caste.workers` | W4620/19.16:47x20 W4620/19.16!:47x20 | D4620/19.16:47x20 D4620/19.16!:47x20 | Black on white in both, toggle counts and shares | DOS | Match VGA plate inks and panel geometry |
| `plate.caste.soldiers` | W4620/19.17:47x20 W4620/19.17!:47x20 | D4620/19.17:47x20 D4620/19.17!:47x20 | Black on white in both, toggle counts and shares | DOS | Match VGA plate inks and panel geometry |
| `button.allocation.help` | W4607:28x16 W4613:28x16 | D4600/18.3:25x12 D4600/18.3!:25x12 | Panel crop vs standalone relief pair, WinHelp replaces diagram | DOS | Green question mark matches the other Help keys |
| `button.allocation.auto` | W4602:44x15 W4608:44x15 | D4600/18.4:41x11 D4600/18.4!:41x11 | Panel crop vs standalone relief pair, allocation mode or preset | DOS | Original panel lettering, white on red for selected keys |
| `button.allocation.manual` | W4603:44x15 W4609:44x15 | D4600/18.5:42x12 D4600/18.5!:42x12 | Panel crop vs standalone relief pair, allocation mode or preset | DOS | Original panel lettering, white on red for selected keys |
| `button.allocation.set1` | W4604:44x15 W4610:44x15 | D4600/18.6:42x12 D4600/18.6!:42x12 | Panel crop vs standalone relief pair, allocation mode or preset | DOS | Original panel lettering, white on red for selected keys |
| `button.allocation.set2` | W4605:44x15 W4611:44x15 | D4600/18.7:42x12 D4600/18.7!:42x12 | Panel crop vs standalone relief pair, allocation mode or preset | DOS | Original panel lettering, white on red for selected keys |
| `button.allocation.set3` | W4606:44x15 W4612:44x15 | D4600/18.8:43x12 D4600/18.8!:43x12 | Panel crop vs standalone relief pair, allocation mode or preset | DOS | Original panel lettering, white on red for selected keys |
| `allocation.knob` | W1400:14x14 | D1400:14x14 | Pink rim vs blue, drag shares | DOS | Match VGA plate inks and panel geometry |
| `panel.status` | W13000:312x180 | D13000:312x180 | Grey vs navy shadow, eight scores | DOS | Neutral grey panel |
| `panel.population` | W14002:181x142 | D14002:181x142 | Black vs blue shaded caste icons | DOS | Neutral grey panel |
| `panel.history` | W16000:320x179 | D16000:320x179 | Colour-coded text vs paired pressed keys | DOS | Keep series and press crops with the DOS plot |
| `button.history.blackPopulation` | W16002:44x16 W16013:44x16 | D16000/21.3:41x15 D16000/21.3~:41x15 | DOS colour inversion vs inset label, toggle series | DOS | DOS legend with dark RGB highlight for contrast |
| `button.history.redPopulation` | W16008:44x16 W16019:44x16 | D16000/21.4:41x15 D16000/21.4~:41x15 | DOS colour inversion vs inset label, toggle series | DOS | DOS legend with dark RGB highlight for contrast |
| `button.history.blackFood` | W16003:44x16 W16014:44x16 | D16000/21.5:41x15 D16000/21.5~:41x15 | DOS colour inversion vs inset label, toggle series | DOS | DOS legend with dark RGB highlight for contrast |
| `button.history.redFood` | W16009:44x16 W16020:44x16 | D16000/21.6:41x15 D16000/21.6~:41x15 | DOS colour inversion vs inset label, toggle series | DOS | DOS legend with dark RGB highlight for contrast |
| `button.history.blackHealth` | W16004:44x16 W16015:44x16 | D16000/21.7:42x14 D16000/21.7~:42x14 | DOS colour inversion vs inset label, toggle series | DOS | DOS legend with dark RGB highlight for contrast |
| `button.history.redHealth` | W16010:44x16 W16021:44x16 | D16000/21.8:42x14 D16000/21.8~:42x14 | DOS colour inversion vs inset label, toggle series | DOS | DOS legend with dark RGB highlight for contrast |
| `button.history.surfaceFood` | W16005:44x16 W16016:44x16 | D16000/21.9:42x14 D16000/21.9~:42x14 | DOS colour inversion vs inset label, toggle series | DOS | DOS legend with dark RGB highlight for contrast |
| `button.history.eaten` | W16011:44x16 W16022:44x16 | D16000/21.10:42x14 D16000/21.10~:42x14 | DOS colour inversion vs inset label, toggle series | DOS | DOS legend with dark RGB highlight for contrast |
| `button.history.expired` | W16006:44x16 W16017:44x16 | D16000/21.11:42x14 D16000/21.11~:42x14 | DOS colour inversion vs inset label, toggle series | DOS | DOS legend with dark RGB highlight for contrast |
| `button.history.killed` | W16012:44x16 W16023:44x16 | D16000/21.12:42x14 D16000/21.12~:42x14 | DOS colour inversion vs inset label, toggle series | DOS | DOS legend with dark RGB highlight for contrast |
| `button.history.help` | W16007:26x19 W16018:26x19 | D16000/21.13:26x12 D16000/21.13!:26x12 | Green vs black question mark, open Help | DOS | Green question mark matches the other Help keys |
| `guide.worker` | - | D4501:185x235 | Fixed English instructions vs linked WinHelp topics | DOS | Reference only, never overlay changed layout |
| `guide.queen` | - | D4503:185x235 | Fixed English instructions vs linked WinHelp topics | DOS | Reference only, never overlay changed layout |
| `guide.spider` | - | D4505:184x235 | Fixed English instructions vs linked WinHelp topics | DOS | Reference only, never overlay changed layout |
| `guide.behavior` | - | D4601:168x168 | Fixed callout diagram vs linked WinHelp topics | DOS | Reference only, never overlay changed layout |
| `guide.caste` | - | D4621:175x175 | Fixed callout diagram vs linked WinHelp topics | DOS | Reference only, never overlay changed layout |
| `guide.yard` | - | D7011:512x47 | Fixed callout diagram vs linked WinHelp topics | DOS | Reference only, never overlay changed layout |
| `guide.map` | - | D14001:512x133 | Fixed callout diagram vs linked WinHelp topics | DOS | Reference only, never overlay changed layout |
| `guide.edit` | - | D15001:174x238 | Fixed callout diagram vs linked WinHelp topics | DOS | Reference only, never overlay changed layout |
| `guide.history` | - | D16001:247x144 | Fixed callout diagram vs linked WinHelp topics | DOS | Reference only, never overlay changed layout |
| `property.yard` | W7000:279x225 | D7000:281x226 | Slate vs blue roof, select patch | DOS | Matches DOS lawn and actor coordinates |
| `property.house` | W7001:279x225 | D7001:281x226 | Wood vs olive interior, same patch grid | DOS | Matches DOS lawn and actor coordinates |
| `property.legend` | W7010:512x29 | - | Recessed message well below Yard, DOS uses toolbar area differently | Windows/VGA | Keep prompts separate |
| `property.right` | W7002:233x225 | D7003:233x226@280,0 | White vs blue fence shadow, different seam | DOS | Matches DOS lawn and actor coordinates |
| `property.grid` | W7020:514x161 | D7020:513x51@0,65 D7021:512x55@0,116 D7022:512x55@0,171 | Three green strips vs one darker field, ownership or bars | DOS | Matches DOS lawn and actor coordinates |
| `actor.yard.rain` | W7005:7x37 | D7005:7x37 | Blue vs cyan streak | DOS | Quieter on lawn |
| `actor.yard.swarm.black` | W7006:8x1 | D7006:8x1 | One-pixel colony mark, both tiny | DOS | Match property palette |
| `actor.yard.swarm.red` | W7007:8x1 | D7007:8x1 | One-pixel colony mark, both tiny | DOS | Match property palette |
| `actor.yard.sale` | W1260:54x37 | D1260:54x37 | Grey vs navy sign shadow | DOS | Same scene shading |
| `actor.spider.body` | W1000:14x36 W1001:28x28 W1002:36x14 W1003:28x28 W1004:14x36 W1005:28x28 W1006:36x14 W1007:28x28 | D1000:14x36@-6,-10 D1001:28x28@-20,-8 D1002:36x14@-25,-6 D1003:28x28@-20,-20 D1004:14x36@-6,-26 D1005:28x28@-8,-20 D1006:36x14@-10,-6 D1007:28x28@-9,-9 | Brown or grey vs blue-black, same poses | DOS | Matches portrait and terrain |
| `actor.spider.dying` | W1050:67x67 W1051:62x53 W1052:41x37 W1053:41x36 | D1050:67x67@-27,-25 D1051:62x53@-21,-15 D1052:41x37@-14,-10 D1053:41x36@-14,-10 | Brown or grey vs blue-black, same poses | DOS | Matches portrait and terrain |
| `actor.map.spider` | W1100:12x12 W1101:12x12 W1102:12x12 W1103:12x12 W1104:12x12 W1105:12x12 W1106:12x12 W1107:12x12 | D1100:12x12@-6,-6 D1101:12x12@-6,-6 D1102:12x12@-6,-6 D1103:12x12@-6,-6 D1104:12x12@-6,-6 D1105:12x12@-6,-6 D1106:12x12@-6,-6 D1107:12x12@-6,-6 | Brown or grey vs blue-black, same poses | DOS | Matches portrait and terrain |
| `actor.map.foot` | W1200:23x68 W1201:68x23 W1202:23x68 W1203:68x23 | D1200:23x68 D1201:68x23 D1202:23x68 D1203:68x23 | Blue laces vs cyan shoe, four headings | DOS | Clear lace silhouette |
| `actor.map.mower` | W1211:98x103 W1210:102x98 | D1210:98x103 D1211:103x98 | Plain box vs visible motor, orientations reversed | DOS | Keep the two footprints and VGA contrast with the foot |
| `actor.yard.bird` | W1250:11x6 W1251:10x7 | D1250:11x6@-10,-3 D1251:10x7@-9,-1 | Two blue poses, cyan highlights differ | DOS | Sky blue matches yard |
| `actor.yard.cat.east` | W1300:18x11 W1301:16x13 W1302:16x12 | D1300:18x11 D1301:16x13 D1302:16x12 | Grey vs blue fur, same poses | DOS | Keep face and tongue legible |
| `actor.yard.cat.west` | W1303:18x11 W1304:16x13 W1305:16x12 | D1303:18x11 D1304:16x13 D1305:16x12 | Grey vs blue fur, same poses | DOS | Keep face and tongue legible |
| `actor.yard.cat.sit` | W1310:39x34 W1311:37x32 W1312:39x31 | D1310:39x34@-10,-21 D1311:37x32@-9,-19 D1312:39x31@-10,-18 | Grey vs blue fur, same poses | DOS | Keep face and tongue legible |
| `actor.yard.cat.jump` | W1320:23x16 W1321:26x26 W1322:34x33 W1323:33x34 W1324:34x33 W1325:26x26 W1326:23x16 W1327:16x23 W1328:23x16 W1329:16x23 | D1320:23x16 D1321:26x26@2,-16 D1322:34x33@4,-23 D1323:33x34@6,-24 D1324:34x33@8,-22 D1325:26x26@10,-18 D1326:23x16@12,-10 D1327:16x23@14,-10 D1328:23x16@16,-4 D1329:16x23@18,-2 | Grey vs blue fur, same poses | DOS | Keep face and tongue legible |
| `actor.yard.human.stand` | W8020:13x30 W8021:7x29 W8022:13x31 W8023:7x29 | D8020:13x30@4,0 D8021:7x29@5,2 D8022:13x31@4,0 D8023:7x29@6,2 | Same poses, warm brown vs olive and blue | DOS | Match lawn and character shading |
| `actor.house.human` | W8200:17x30 W8201:19x30 | D8200:17x30 D8201:19x30 | Same poses, warm brown vs olive and blue | DOS | Match lawn and character shading |
| `actor.yard.mower` | W8800:14x15 W8801:15x14 W8802:15x14 | D8800:14x15 D8801:15x14@19,15 D8802:15x14@-15,15 | Same poses, warm brown vs olive and blue | DOS | Match lawn and character shading |
| `actor.house.door` | W8900:26x42 W8901:26x42 W8902:24x43 W8903:26x42 | D8900:26x42 D8901:26x42 D8902:24x43 D8903:26x42 | Brown vs olive door, four poses | DOS | Match lawn and character shading |
| `spare.black` | W8905:19x35 | D8905:19x35 | Solid black in both, no action established | DOS | Reference only |
| `actor.yard.human.walk.north` | W8000:12x30 W8001:15x30 W8002:17x30 W8001:15x30 | D8000:12x30@3,2 D8001:15x30@3,0 D8002:17x30@1,2 D8001:15x30@3,0 | Same poses, warm brown vs olive and blue | DOS | Match lawn and character shading |
| `actor.yard.human.walk.east` | W8003:18x29 W8004:10x30 W8005:17x28 W8004:10x30 | D8003:18x29@0,3 D8004:10x30@3,2 D8005:17x28@0,3 D8004:10x30@3,2 | Same poses, warm brown vs olive and blue | DOS | Match lawn and character shading |
| `actor.yard.human.walk.south` | W8006:19x30 W8007:14x30 W8008:14x29 W8007:14x30 | D8006:19x30@1,2 D8007:14x30@4,0 D8008:14x29@4,2 D8007:14x30@4,0 | Same poses, warm brown vs olive and blue | DOS | Match lawn and character shading |
| `actor.yard.human.walk.west` | W8009:17x28 W8010:10x30 W8011:18x29 W8010:10x30 | D8009:17x28@3,3 D8010:10x30@7,2 D8011:18x29@2,3 D8010:10x30@7,2 | Same poses, warm brown vs olive and blue | DOS | Match lawn and character shading |
| `actor.yard.human.mow.north` | W8100:19x29 W8101:16x28 W8102:17x29 W8101:16x28 | D8100:19x29@0,1 D8101:16x28@3,0 D8102:17x29@2,1 D8101:16x28@3,0 | Same poses, warm brown vs olive and blue | DOS | Match lawn and character shading |
| `actor.yard.human.mow.east` | W8103:18x28 W8104:14x28 W8105:19x28 W8104:14x28 | D8103:18x28@1,1 D8104:14x28@5,0 D8105:19x28@0,1 D8104:14x28@5,0 | Same poses, warm brown vs olive and blue | DOS | Match lawn and character shading |
| `actor.yard.human.mow.south` | W8106:22x32 W8107:19x33 W8108:21x32 W8107:19x33 | D8106:22x32@0,1 D8107:19x33 D8108:21x32@0,1 D8107:19x33 | Same poses, warm brown vs olive and blue | DOS | Match lawn and character shading |
| `actor.yard.human.mow.west` | W8109:19x28 W8110:14x28 W8111:18x28 W8110:14x28 | D8109:19x28@0,1 D8110:14x28 D8111:18x28@0,1 D8110:14x28 | Same poses, warm brown vs olive and blue | DOS | Match lawn and character shading |
| `actor.yard.dog.run.north` | W8500:17x18 W8501:16x17 W8502:15x16 W8501:16x17 | D8500:17x18@1,0 D8501:16x17@0,1 D8502:15x16@1,0 D8501:16x17@0,1 | Brown vs olive coat, same gait | DOS | Separate from green lawn |
| `actor.yard.dog.run.east` | W8503:18x16 W8504:21x16 W8505:19x15 W8504:21x16 | D8503:18x16@2,1 D8504:21x16@0,2 D8505:19x15@1,1 D8504:21x16@0,2 | Brown vs olive coat, same gait | DOS | Separate from green lawn |
| `actor.yard.dog.run.south` | W8506:16x16 W8507:14x19 W8508:12x17 W8507:14x19 | D8506:16x16@2,2 D8507:14x19@2,0 D8508:12x17@2,0 D8507:14x19@2,0 | Brown vs olive coat, same gait | DOS | Separate from green lawn |
| `actor.yard.dog.run.west` | W8509:19x15 W8510:20x16 W8511:18x16 W8510:20x16 | D8509:19x15@1,1 D8510:20x16@0,2 D8511:18x16@1,1 D8510:20x16@0,2 | Brown vs olive coat, same gait | DOS | Separate from green lawn |
| `actor.yard.dog.wag` | W8600:17x16 W8601:19x16 | D8600:17x16@2,1 D8601:19x16@0,1 | Brown vs olive coat, same gait | DOS | Separate from green lawn |
| `actor.yard.dog.stretch` | W8602:18x15 W8603:20x15 | D8602:18x15@2,3 D8603:20x15@0,3 | Brown vs olive coat, same gait | DOS | Separate from green lawn |
| `spare.house` | W8120:17x30 W8121:19x30 | - | Extra copies of indoor poses | Windows/VGA | Reference only |
| `startup.ega` | W28000:236x197 | D28000:263x204 | Orange globe vs white arc | DOS | Original multicolour lettering |
| `startup.vga` | W28003:236x197 | D28003:257x195 | Orange globe vs white arc | DOS | Original multicolour lettering |
| `title.upper` | W2000:512x168 | D2000:512x172 | Silver vs blue ant, taller DOS composition | DOS | Join both halves intact |
| `title.lower` | W2001:512x174 | D2001:512x200 | Silver vs blue ant, taller DOS composition | DOS | Join both halves intact |
| `about.base` | W3000:320x200 | D3000:320x200 | Brown vs yellow ant and different port credits | DOS | Preserve IBM panel as historical credit |
| `about.credits` | W3001:254x111 | D3001:254x109 | Brown vs yellow ant and different port credits | DOS | Preserve IBM panel as historical credit |
| `chooser` | W2500:318x259 | D2500:320x256 | Warm brown vs olive, Cancel below vs top right | DOS | Keep five scenes and their hit regions together |
| `chooser.quick` | W2500/2.2:63x63 W2500/2.2!:63x63 | D2500/2.2:63x63 D2500/2.2!:63x63 | Warm brown vs olive, Cancel below vs top right | DOS | Keep five scenes and their hit regions together |
| `chooser.full` | W2500/2.3:63x63 W2500/2.3!:63x63 | D2500/2.3:63x63 D2500/2.3!:63x63 | Warm brown vs olive, Cancel below vs top right | DOS | Keep five scenes and their hit regions together |
| `chooser.experiment` | W2500/2.4:64x63 W2500/2.4!:64x63 | D2500/2.4:64x63 D2500/2.4!:64x63 | Warm brown vs olive, Cancel below vs top right | DOS | Keep five scenes and their hit regions together |
| `chooser.cancel` | W2500/2.5:66x17 W2500/2.5!:66x17 | D2500/2.5:66x17 D2500/2.5!:66x17 | Warm brown vs olive, Cancel below vs top right | DOS | Keep five scenes and their hit regions together |
| `chooser.tutorial` | W2500/2.6:63x63 W2500/2.6!:63x63 | D2500/2.6:63x63 D2500/2.6!:63x63 | Warm brown vs olive, Cancel below vs top right | DOS | Keep five scenes and their hit regions together |
| `chooser.load` | W2500/2.7:63x63 W2500/2.7!:63x63 | D2500/2.7:63x63 D2500/2.7!:63x63 | Warm brown vs olive, Cancel below vs top right | DOS | Keep five scenes and their hit regions together |
| `lesson.player` | W17000:20x16 | D17000:22x16 | Natural earth and sky vs olive dither | DOS | Teach actual terrain |
| `lesson.outside` | W17001:53x16 | D17001:53x16 | Natural earth and sky vs olive dither | DOS | Teach actual terrain |
| `lesson.food` | W17002:19x18 | D17002:19x18 | Natural earth and sky vs olive dither | DOS | Teach actual terrain |
| `lesson.nest` | W17003:48x48 | D17003:53x48 | Natural earth and sky vs olive dither | DOS | Teach actual terrain |
| `lesson.rock` | W17004:18x17 | D17004:20x18 | Natural earth and sky vs olive dither | DOS | Teach actual terrain |
| `lesson.yard` | W17006:39x28 | D17005:41x30 | Plain vs gridded lawn, Windows number swapped | DOS | Teach the visible control |
| `lesson.house` | W17005:35x28 | D17006:37x29 | Bright vs dark cutaway, Windows number swapped | DOS | Teach the visible control |
| `lesson.patch` | W17007:39x28 | D17007:41x30 | DOS crop vs framed ribbon icon | DOS | Teach the visible control |
| `lesson.behavior` | W17008:25x20 | D17008:25x20 | DOS crop vs framed ribbon icon | Windows/VGA | Teach the visible control |
| `lesson.help` | W17009:25x18 | D17009:25x20 | DOS crop vs framed ribbon icon | DOS | Teach the visible control |
| `lesson.population` | W17010:75x22 | D17010:75x21 | White vs grey bar wells | Windows/VGA | Teach the visible control |
| `lesson.caste` | W17011:25x20 | D17011:25x20 | DOS crop vs framed ribbon icon | Windows/VGA | Teach the visible control |
| `lesson.center` | W17012:25x18 | D17012:21x16 | DOS crop vs framed ribbon icon | Windows/VGA | Teach the visible control |
| `lesson.warning` | W17013:117x30 | D17013:84x65 | Vertical setpoint vs horizontal health example | Windows/VGA | Teach the visible control |
| `scene.death` | W9100:200x161 | D9100:200x161 | Brown soil vs olive with baked English line | DOS | Clear space for live text |
| `scene.birth` | W9101:200x161 | D9101:200x161 | Grey vs blue shell on soil | DOS | Keep base and animation palette together |
| `scene.eat` | W9110:199x161 | D9110:200x161 | Grey and green vs blue and yellow feeding | DOS | Keep base and animation palette together |
| `scene.antlion` | W9200:200x161 | D9200:200x160 | Brown pit, partial changes vs olive full frames | DOS | Keep base and animation palette together |
| `scene.spider` | W12000:189x171 | D12000:189x171 | Brown on blue vs yellow on red | DOS | Keep base and animation palette together |
| `scene.score` | W16100:321x200 | D16100:321x201 | Grey vs navy score frame | DOS | Clear space for live text |
| `scene.payoff` | W16200:254x199 | D16200:254x199 | Warm skin and fur vs red and olive | DOS | Keep base and animation palette together |
| `overlay.eat` | W9111:80x89 | D9111:80x89@72,62 | Grey and green vs blue and yellow feeding | DOS | Keep base and animation palette together |
| `overlay.antlion` | W9201:200x161 W9202:200x161 W9203:200x161 | D9201:136x121@38,39 D9202:136x108@38,52 D9203:136x108@38,52 | Brown pit, partial changes vs olive full frames | DOS | Keep base and animation palette together |
| `overlay.spider` | W12002:98x80 W12003:96x78 W12002:98x80 W12001:98x80 | D12002:98x80@46,77 D12003:98x80@46,77 D12002:98x80@46,77 D12001:98x80@46,77 | Brown on blue vs yellow on red | DOS | Keep base and animation palette together |
| `overlay.eyes` | W16211:13x13 W16212:13x13 W16210:13x13 | D16211:13x13 D16212:13x13 D16210:13x13 | Round masked vs pink corners | DOS | Keep base and animation palette together |
| `death.water` | W9150:30x30 | D9150:32x32 | Framed badge vs tighter saturated crop | DOS | Keep common cause border |
| `death.spray` | W9151:30x30 | D9151:32x32 | Framed badge vs tighter saturated crop | DOS | Keep common cause border |
| `death.mower` | W9152:30x30 | D9152:32x32 | Framed badge vs tighter saturated crop | DOS | Keep common cause border |
| `death.spare` | W9153:30x30 | D9153:32x32 | Framed badge vs tighter saturated crop | DOS | Keep common cause border |
| `death.hunger` | W9154:30x30 | D9154:32x32 | Framed badge vs tighter saturated crop | DOS | Keep common cause border |
| `death.foot` | W9155:30x30 | D9155:32x32 | Framed badge vs tighter saturated crop | DOS | Keep common cause border |
| `death.fight` | W9156:30x30 | D9156:32x32 | Framed badge vs tighter saturated crop | DOS | Keep common cause border |
| `info.winged` | A128:223x86 | S128:223x86 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.copyright` | A129:73x8 | S129:73x8 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.topics` | A150:102x116 | S150:102x116 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.ant` | A151:63x109 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.back` | A160:37x15 | S160:37x15 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.foodStrategy` | A161:109x13 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.trophallaxis` | A162:85x13 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.broodCare` | A163:85x13 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.trails` | A164:85x13 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.lifecycle` | A165:53x13 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.end` | A166:35x15 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.foraging` | A167:53x13 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.fighting` | A168:53x13 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.warfare` | A169:53x13 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.more` | A170:39x15 | S170:39x15 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.construction` | A171:92x13 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.anatomy` | A200:184x89 | S200:184x89 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.head` | A210:153x137 | S210:153x137 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.eyes` | A211:79x34 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.mouth` | A212:37x34 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.antennae` | A213:235x45 | S213:235x45 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.thorax` | A220:258x93 | S220:258x93 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.abdomen` | A230:252x103 | S230:252x103 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.societies` | A300:137x165 | S300:137x165 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.termite` | A320:69x22 | S320:69x22 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.bee` | A330:108x70 | S330:108x70 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.wasp` | A340:94x66 | S340:94x66 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.castes` | A400:76x90 | S400:76x90 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.worker` | A410:92x48 | S410:92x48 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.soldier` | A420:141x54 | S420:141x54 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.replete` | A430:65x73 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.male` | A440:128x51 | S440:128x51 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.queen` | A460:155x56 | S460:155x56 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.behavior` | A500:109x120 | S500:109x120 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.tunnels` | A510:222x101 | S510:222x101 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.signaling` | A520:167x149 | S520:167x149 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.trail` | A530:218x69 | S530:218x69 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.combat` | A540:111x105 | S540:111x105 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.aphids` | A550:194x103 | S550:194x103 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.brood` | A560:135x87 | S560:135x87 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.feeding` | A570:124x67 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.species` | A600:93x90 | S600:93x90 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.weaver` | A610:141x117 | S610:141x117 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.harvester` | A620:139x64 | S620:139x64 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.army` | A630:112x65 | S630:112x65 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.leafcutter` | A640:122x110 | S640:122x110 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.cycles` | A700:101x30 | S700:101x30 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.broodCycle` | A710:299x68 | S710:299x68 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.colonyCycle` | A720:302x53 | S720:302x53 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.strategy` | A850:128x113 | S850:128x113 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.food` | A860:34x17 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.grid` | A875:104x29 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.tools` | A877:18x120 | - | Black line art or link missing in DOS | Windows | Absent from DOS SHARED |
| `info.flow` | A880:290x141 | S880:290x141 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.marker0` | A21000:7x7 | S21000:7x7 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.marker1` | A21001:7x7 | S21001:7x7 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.marker2` | A21002:7x7 | S21002:7x7 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.marker3` | A21003:7x7 | S21003:7x7 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.navigation` | W21004:320x20 | D21004:320x20 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `info.start` | W21005:320x20 | D21005:320x20 | Same monochrome art and dimensions | DOS | Use the original ink and navigation |
| `help.hill` | H0:75x75 | - | Colour terrain example | Windows/VGA | Match game inks in Help |
| `help.food` | H1:75x75 | - | Colour terrain example | Windows/VGA | Match game inks in Help |
| `help.sowbug` | H2:50x50 | - | Colour terrain example | Windows/VGA | Match game inks in Help |
| `help.caterpillar` | H3:125x50 | - | Colour terrain example | Windows/VGA | Match game inks in Help |
| `help.spider` | H4:120x120 | - | Colour terrain example | Windows/VGA | Match game inks in Help |
| `help.worker` | H5:50x50 | - | Isolated life pose | Windows/VGA | Match game inks in Help |
| `help.soldier` | H6:50x50 | - | Isolated life pose | Windows/VGA | Match game inks in Help |
| `help.queen` | H7:50x50 | - | Isolated life pose | Windows/VGA | Match game inks in Help |
| `help.newQueen` | H8:50x50 | - | Isolated life pose | Windows/VGA | Match game inks in Help |
| `help.male` | H9:50x50 | - | Isolated life pose | Windows/VGA | Match game inks in Help |
| `help.newEgg` | H10:50x50 | - | Isolated life pose | Windows/VGA | Match game inks in Help |
| `help.egg` | H11:50x50 | - | Isolated life pose | Windows/VGA | Match game inks in Help |
| `help.instar1` | H12:50x50 | - | Isolated life pose | Windows/VGA | Match game inks in Help |
| `help.instar2` | H13:50x50 | - | Isolated life pose | Windows/VGA | Match game inks in Help |
| `help.instar3` | H14:50x50 | - | Isolated life pose | Windows/VGA | Match game inks in Help |
| `help.pupa` | H15:50x50 | - | Isolated life pose | Windows/VGA | Match game inks in Help |
| `help.spareBrood` | H16:50x50 | - | Isolated life pose | Windows/VGA | Match game inks in Help |
| `help.inspect.queen` | H17:95x99 | - | Inspector example with live values baked in | Windows/VGA | Match game inks in Help |
| `help.inspect.male` | H18:100x100 | - | Inspector example with live values baked in | Windows/VGA | Match game inks in Help |
| `help.inspect.newQueen` | H19:100x100 | - | Inspector example with live values baked in | Windows/VGA | Match game inks in Help |
| `help.inspect.soldier` | H20:100x100 | - | Inspector example with live values baked in | Windows/VGA | Match game inks in Help |
| `help.inspect.worker` | H21:100x100 | - | Inspector example with live values baked in | Windows/VGA | Match game inks in Help |
| `help.inspect.newEgg` | H22:100x100 | - | Inspector example with live values baked in | Windows/VGA | Match game inks in Help |
| `help.inspect.egg` | H23:100x100 | - | Inspector example with live values baked in | Windows/VGA | Match game inks in Help |
| `help.inspect.instar1` | H24:100x100 | - | Inspector example with live values baked in | Windows/VGA | Match game inks in Help |
| `help.inspect.instar2` | H25:100x100 | - | Inspector example with live values baked in | Windows/VGA | Match game inks in Help |
| `help.inspect.instar3` | H26:100x100 | - | Inspector example with live values baked in | Windows/VGA | Match game inks in Help |
| `help.inspect.pupa` | H27:100x100 | - | Inspector example with live values baked in | Windows/VGA | Match game inks in Help |
| `help.yard` | H28:50x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.surface` | H29:50x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.blackNest` | H30:50x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.redNest` | H31:50x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.scents` | H32:125x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.mini` | H33:50x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.findSpider` | H34:50x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.help` | H35:50x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.status` | H36:50x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.tools` | H37:50x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.bookmarks` | H38:300x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.patch` | H39:50x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.house` | H40:50x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.strategic` | H41:50x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.graphic` | H42:50x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.dispersal` | H43:225x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.yardHelp` | H44:50x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.colonies` | H45:125x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.yardBookmarks` | H46:300x50 | - | Ribbon detail | Windows/VGA | Match game inks in Help |
| `help.user.behavior` | H47:30x25 | - | User button illustration | Windows/VGA | Match game inks in Help |
| `help.user.caste` | H48:30x25 | - | User button illustration | Windows/VGA | Match game inks in Help |
| `help.user.history` | H49:30x25 | - | User button illustration | Windows/VGA | Match game inks in Help |
| `help.user.info` | H50:30x25 | - | User button illustration | Windows/VGA | Match game inks in Help |
| `help.user.save` | H51:30x25 | - | User button illustration | Windows/VGA | Match game inks in Help |
| `help.user.pause` | H52:30x25 | - | User button illustration | Windows/VGA | Match game inks in Help |
| `help.user.speed` | H53:30x25 | - | User button illustration | Windows/VGA | Match game inks in Help |
| `help.user.mystery` | H54:30x25 | - | User button illustration | Windows/VGA | Match game inks in Help |
| `help.user.trails` | H55:30x25 | - | User button illustration | Windows/VGA | Match game inks in Help |
| `help.user.center` | H56:30x25 | - | User button illustration | Windows/VGA | Match game inks in Help |
| `help.user.track` | H57:30x25 | - | User button illustration | Windows/VGA | Match game inks in Help |
| `help.user.music` | H58:30x25 | - | User button illustration | Windows/VGA | Match game inks in Help |
| `help.user.sound` | H59:30x25 | - | User button illustration | Windows/VGA | Match game inks in Help |
| `help.user.events` | H60:30x25 | - | User button illustration | Windows/VGA | Match game inks in Help |
| `help.user.messages` | H61:30x25 | - | User button illustration | Windows/VGA | Match game inks in Help |
| `help.user.silly` | H62:30x25 | - | User button illustration | Windows/VGA | Match game inks in Help |
| `help.menu.worker` | H63:100x125 | - | Command menu example | Windows/VGA | Match game inks in Help |
| `help.menu.spider` | H64:100x100 | - | Command menu example | Windows/VGA | Match game inks in Help |
| `help.menu.queen` | H65:100x75 | - | Command menu example | Windows/VGA | Match game inks in Help |
| `cursor.arrow` | U0:16x16 | C0:16x16 | Yellow vs unassigned cyan mask pair | DOS | Game palette for default pointers |
| `cursor.wait` | U1:24x32 | C1:24x32 | Yellow vs unassigned cyan mask pair | DOS | Game palette for default pointers |
| `cursor.help` | R0:32x32 | - | Monochrome pointer with hotspot | Windows | Precise Windows targeting |
| `cursor.inspect` | R1:32x32 | - | Monochrome pointer with hotspot and XOR lens | Windows | Precise Windows targeting |
| `cursor.wall` | R2:32x32 | - | Monochrome pointer with hotspot | Windows | Precise Windows targeting |
| `cursor.dig` | R3:32x32 | - | Monochrome pointer with hotspot | Windows | Precise Windows targeting |
| `cursor.ant` | R4:32x32 | - | Monochrome pointer with hotspot | Windows | Precise Windows targeting |
| `cursor.food` | R5:32x32 | - | Monochrome pointer with hotspot | Windows | Precise Windows targeting |
| `cursor.scent` | R6:32x32 | - | Monochrome pointer with hotspot | Windows | Precise Windows targeting |
| `cursor.spray` | R7:32x32 | - | Monochrome pointer with hotspot | Windows | Precise Windows targeting |
| `icon.game` | I8:32x32 | - | Colour shell icon | Windows | Windows window identity |
| `icon.running` | I9:32x32 I10:32x32 I11:32x32 I12:32x32 I13:32x32 I14:32x32 I15:32x32 I16:32x32 | - | Colour shell timer alternatives | Windows | Windows window identity |
| `icon.red` | I17:32x32 | - | Colour shell icon | Windows | Windows window identity |
| `icon.black` | I18:32x32 | - | Colour shell icon | Windows | Windows window identity |
| `font.game.1` | F1:8x9*257 | F1:8x9*257 | Matching glyph data, DOS adds trailer | DOS | Original lettering only |
| `font.game.2` | F2:8x9*257 | F2:8x9*257 | Matching glyph data, DOS adds trailer | DOS | Original lettering only |
| `font.game.3` | F3:12x14*218 | F3:12x14*218 | Matching glyph data, DOS adds trailer | DOS | Original lettering only |
| `font.game.4` | F4:11x10*257 | F4:11x10*257 | Matching glyph data, DOS adds trailer | DOS | Original lettering only |
| `font.small` | G1:8x8*224 | B1:8x8*256 | BIOS symbols vs Gaia from code 32 | Windows | No external ROM required |
| `font.large` | G2:8x14*224 | B0:8x14*256 | BIOS symbols vs Gaia from code 32 | Windows | No external ROM required |
| `world.house` | L9:16x16*256 | T9:16x16*256 | Grey plumbing vs blue shadows | DOS | One VGA palette across terrain and life |
| `world.yard` | L10:16x16*256 | T10:16x16*256 | Brown soil vs olive, blue cast on rocks | DOS | One VGA palette across terrain and life |
| `world.surface.black` | L15:16x16*128 | T15:16x16*128 | Neutral vs blue-black bodies | DOS | One VGA palette across terrain and life |
| `world.surface.red` | L16:16x16*128 | T16:16x16*128 | Red bodies with grey vs blue highlights | DOS | One VGA palette across terrain and life |
| `world.surface.player` | L17:16x16*128 | T17:16x16*128 | Gold vs acid yellow, debug cells differ | DOS | One VGA palette across terrain and life |
| `world.nest.black` | L18:16x16*128 | T18:16x16*128 | Neutral vs blue-black bodies | DOS | One VGA palette across terrain and life |
| `world.nest.red` | L19:16x16*128 | T19:16x16*128 | Red bodies with grey vs blue highlights | DOS | One VGA palette across terrain and life |
| `world.nest.player` | L20:16x16*128 | T20:16x16*128 | Gold vs acid yellow, debug cells differ | DOS | One VGA palette across terrain and life |
| `lesson.foodKey` | M17014:129x15 | - | Ant and food key, lesson 11 | Windows/VGA | Surviving MWINNT lettering with surface Map inks |
| `gauge.patch.black` | W14301/34.35:64x5 | D14000/1.27:64x5 | White vs grey live well, set threshold | Windows/VGA | Use ribbon geometry |
| `population.patch.black` | W14301/34.37:64x8 | D14000/1.29:64x8 | White vs grey live well, open caste mix | Windows/VGA | Use ribbon geometry |
| `gauge.yard.black` | W14300/35.32:64x5 | D14000/1.27:64x5 | White vs grey live well, set threshold | Windows/VGA | Use ribbon geometry |
| `population.yard.black` | W14300/35.34:64x8 | D14000/1.29:64x8 | White vs grey live well, open caste mix | Windows/VGA | Use ribbon geometry |
| `gauge.patch.red` | W14301/34.36:64x5 | D14000/1.28:64x5 | White vs grey live well, open caste mix | Windows/VGA | Use ribbon geometry |
| `population.patch.red` | W14301/34.38:64x8 | D14000/1.30:64x8 | White vs grey live well, open caste mix | Windows/VGA | Use ribbon geometry |
| `gauge.yard.red` | W14300/35.33:64x5 | D14000/1.28:64x5 | White vs grey live well, open caste mix | Windows/VGA | Use ribbon geometry |
| `population.yard.red` | W14300/35.35:64x8 | D14000/1.30:64x8 | White vs grey live well, open caste mix | Windows/VGA | Use ribbon geometry |
| `gauge.patch.player` | W14301/34.34:64x5 | D15000/0.17:5x63 | White vs grey live well, set threshold, vertical vs horizontal | Windows/VGA | Use ribbon geometry |
| `gauge.yard.player` | W14300/35.31:64x5 | D15000/0.17:5x63 | White vs grey live well, set threshold, vertical vs horizontal | Windows/VGA | Use ribbon geometry |
| `count.yard.queens` | W14300/35.26:35x13 | D7010/25.12:34x10 | White vs grey live well, counts | Windows/VGA | Use ribbon geometry |
| `count.yard.blackColonies` | W14300/35.29:36x14 | D7010/25.18:34x10 | White vs grey live well, counts | Windows/VGA | Use ribbon geometry |
| `count.yard.redColonies` | W14300/35.30:36x14 | D7010/25.19:34x10 | White vs grey live well, counts | Windows/VGA | Use ribbon geometry |
| `card.cover` | P127:320x201 | K127:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.TopCard` | P128:320x201 | K128:320x201 | Adds 151 | Windows | Windows layout with DOS pieces wherever present |
| `card.Index` | P129:320x201 | K129:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.AntAnatomy` | P130:320x201 | K130:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Head` | P131:320x201 | K131:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Thorax` | P132:320x201 | K132:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Abdomen` | P133:320x201 | K133:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.SocialInsects` | P134:320x201 | K134:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Ants` | P135:320x201 | K135:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Termites` | P136:320x201 | K136:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Bees` | P137:320x201 | K137:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Wasps` | P138:320x201 | K138:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Castes` | P139:320x201 | K139:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Worker` | P140:320x201 | K140:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Soldier` | P141:320x201 | K141:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Replete` | P142:320x201 | K142:320x201 | Adds 430, 162 | Windows | Windows layout with DOS pieces wherever present |
| `card.Male` | P143:320x201 | K143:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.NewQueen` | P144:320x201 | K144:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Queen` | P145:320x201 | K145:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Behavior` | P146:320x201 | K146:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.NestConstruction` | P147:320x201 | K147:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Communication` | P148:320x201 | K148:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.ScentTrails` | P149:320x201 | K149:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Fighting` | P150:320x201 | K150:320x201 | Adds 169 | Windows | Windows layout with DOS pieces wherever present |
| `card.AphidHerding` | P151:320x201 | K151:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.CommonSpecies` | P152:320x201 | K152:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.WeaverAnts` | P153:320x201 | K153:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.HarvesterAnts` | P154:320x201 | K154:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.ArmyAnts` | P155:320x201 | K155:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.LeafcutterAnts` | P156:320x201 | K156:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Lifecycle` | P157:320x201 | K157:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Eyes` | P158:320x201 | K158:320x201 | Adds 211 | Windows | Windows layout with DOS pieces wherever present |
| `card.Antennae` | P159:320x201 | K159:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Mouth` | P160:320x201 | K160:320x201 | Adds 212 | Windows | Windows layout with DOS pieces wherever present |
| `card.AntLifecycle` | P161:320x201 | K161:320x201 | Adds 163 | Windows | Windows layout with DOS pieces wherever present |
| `card.ColonyLifecycle` | P162:320x201 | K162:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Trophallaxis` | P163:320x201 | K163:320x201 | Adds 570 | Windows | Windows layout with DOS pieces wherever present |
| `card.BroodCare` | P164:320x201 | K164:320x201 | Adds 165, 171 | Windows | Windows layout with DOS pieces wherever present |
| `card.CarpenterAnts` | P165:320x201 | K165:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.FireAnts` | P166:320x201 | K166:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.AntFacts1` | P167:320x201 | K167:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.AntFacts2` | P168:320x201 | K168:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.AntFacts3` | P169:320x201 | K169:320x201 | Adds 166 | Windows | Windows layout with DOS pieces wherever present |
| `card.Foraging` | P170:320x201 | K170:320x201 | Adds 161, 164 | Windows | Windows layout with DOS pieces wherever present |
| `card.SimAntStrategy` | P171:320x201 | K171:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.OverallGoals` | P172:320x201 | K172:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.FoodGathering` | P173:320x201 | K173:320x201 | Adds 860, 167, 164 | Windows | Windows layout with DOS pieces wherever present |
| `card.KeyboardShortcuts` | P174:320x201 | K174:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.Warfare` | P175:320x201 | K175:320x201 | Adds 168 | Windows | Windows layout with DOS pieces wherever present |
| `card.FullGame` | P176:320x201 | K176:320x201 | Adds 875 | Windows | Windows layout with DOS pieces wherever present |
| `card.SimAntFlowchart` | P177:320x201 | K177:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `card.ExperimentalGame` | P178:320x201 | K178:320x201 | Adds 877 | Windows | Windows layout with DOS pieces wherever present |
| `card.Bees2` | P179:320x201 | K179:320x201 | Same visible monochrome layers | DOS | Complete DOS layer |
| `palette.world` | J0:16x1 | V0:16x1 | White first vs black first, VGA earth tones vs olive and cyan | DOS | Match world and map inks |
| `assign.behavior` | W7200/36.2:90x20 W7200/36.2!:90x20 | - | Blue on grey, choose a slot action | Windows/VGA | Keep both columns intact |
| `assign.caste` | W7200/36.3:90x20 W7200/36.3!:90x20 | - | Blue on grey, choose a slot action | Windows/VGA | Keep both columns intact |
| `assign.history` | W7200/36.4:90x20 W7200/36.4!:90x20 | - | Blue on grey, choose a slot action | Windows/VGA | Keep both columns intact |
| `assign.info` | W7200/36.5:90x20 W7200/36.5!:90x20 | - | Blue on grey, choose a slot action | Windows/VGA | Keep both columns intact |
| `assign.trails` | W7200/36.6:90x20 W7200/36.6!:90x20 | - | Blue on grey, choose a slot action | Windows/VGA | Keep both columns intact |
| `assign.pause` | W7200/36.7:90x20 W7200/36.7!:90x20 | - | Blue on grey, choose a slot action | Windows/VGA | Keep both columns intact |
| `assign.speed` | W7200/36.8:90x20 W7200/36.8!:90x20 | - | Blue on grey, choose a slot action | Windows/VGA | Keep both columns intact |
| `assign.music` | W7200/36.9:90x20 W7200/36.9!:90x20 | - | Blue on grey, choose a slot action | Windows/VGA | Keep both columns intact |
| `assign.mystery` | W7200/36.10:90x20 W7200/36.10!:90x20 | - | Blue on grey, choose a slot action | Windows/VGA | Keep both columns intact |
| `assign.sound` | W7200/36.11:90x20 W7200/36.11!:90x20 | - | Blue on grey, choose a slot action | Windows/VGA | Keep both columns intact |
| `assign.silly` | W7200/36.12:90x20 W7200/36.12!:90x20 | - | Blue on grey, choose a slot action | Windows/VGA | Keep both columns intact |
| `assign.track` | W7200/36.13:90x20 W7200/36.13!:90x20 | - | Blue on grey, choose a slot action | Windows/VGA | Keep both columns intact |
| `assign.events` | W7200/36.14:90x20 W7200/36.14!:90x20 | - | Blue on grey, choose a slot action | Windows/VGA | Keep both columns intact |
| `assign.messages` | W7200/36.15:90x20 W7200/36.15!:90x20 | - | Blue on grey, choose a slot action | Windows/VGA | Keep both columns intact |
| `assign.save` | W7200/36.16:90x20 W7200/36.16!:90x20 | - | Blue on grey, choose a slot action | Windows/VGA | Keep both columns intact |
| `assign.center` | W7200/36.17:90x20 W7200/36.17!:90x20 | - | Blue on grey, choose a slot action | Windows/VGA | Keep both columns intact |
| `count.patch.blackAdults` | W14301/34.32:37x12 | D14000/1.25:34x8 | White vs grey live adult field | Windows/VGA | Align with ribbon bars |
| `count.patch.redAdults` | W14301/34.33:37x12 | D14000/1.26:34x8 | White vs grey live adult field | Windows/VGA | Align with ribbon bars |
| `count.yard.blackAdults` | W14300/35.27:37x12 | D14000/1.25:34x8 | White vs grey live adult field | Windows/VGA | Align with ribbon bars |
| `count.yard.redAdults` | W14300/35.28:36x12 | D14000/1.26:34x8 | White vs grey live adult field | Windows/VGA | Align with ribbon bars |
| `ribbon.message` | W14301/34.31:194x14 | - | Inset scrolling text well, DOS Edit messages live elsewhere | Windows/VGA | Keep Patch geometry |

### Windows dependencies

Regenerate with `python tools/art_mapping.py --dependencies`.

<!-- art_mapping:begin -->
**185 identities require Windows data.** Files are FONTRES.FON, MWINNT.NDX + MWINNT.DAT, SHARED.NDX + SHARED.DAT, SIMANT.HLP, SIMANTW.EXE, WINGANT.NDX + WINGANT.DAT.
The two ribbon bases and configurable keys are essential. Dropping Windows would
also remove menu and layout data, Help and linked card content. Both editions stay required.
Each bullet gives a prefix, purpose, impact of removal and suffixes by size in pixels.
A slash separates different sizes within one sequence. Counts include unused variants.

**Windows-only control art (62)**
* `ribbon.` Ribbon bases, readouts and assignment menu. Required for this layout. 636x73 `patch, yard` / 120x71 `gauges` / 187x166 `assign` / 194x14 `message`
* `button.` Assignable keys and bookmark states. Required for these controls. 26x21 `user.behavior, user.caste, user.history, user.info, user.trails, user.pause, user.speed, user.music, user.mystery, user.sound, user.silly, user.track, user.events, user.messages, user.save, user.center` / 23x21 `bookmark.1, bookmark.2, bookmark.3, bookmark.4, bookmark.5, bookmark.6, bookmark.7`
* `assign.` Slot action rows. Without them, no reassignment. 90x20 `behavior, caste, history, info, trails, pause, speed, music, mystery, sound, silly, track, events, messages, save, center`
* `count.` Count fields. Simple inset wells would do. 35x13 `yard.queens` / 36x14 `yard.blackColonies, yard.redColonies` / 37x12 `patch.blackAdults, patch.redAdults, yard.blackAdults` / 36x12 `yard.redAdults`
* `gauge.` Health and warning bars. Simple wells would do. 64x5 `patch.black, yard.black, patch.red, yard.red, patch.player, yard.player`
* `population.` Population bars. Simple wells would do. 64x8 `patch.black, yard.black, patch.red, yard.red`
* `property.` Yard message surround. A plain well would do. 512x29 `legend`

**Help illustrations (66)**
* `help.` Topic figures and linked plates. Text alone loses the illustrated targets. 75x75 `hill, food` / 50x50 `sowbug, worker, soldier, queen, newQueen, male, newEgg, egg, instar1, instar2, instar3, pupa, spareBrood, yard, surface, blackNest, redNest, mini, findSpider, help, status, tools, patch, house, strategic, graphic, yardHelp` / 125x50 `caterpillar, scents, colonies` / 120x120 `spider` / 95x99 `inspect.queen` / 100x100 `inspect.male, inspect.newQueen, inspect.soldier, inspect.worker, inspect.newEgg, inspect.egg, inspect.instar1, inspect.instar2, inspect.instar3, inspect.pupa, menu.spider` / 300x50 `bookmarks, yardBookmarks` / 225x50 `dispersal` / 30x25 `user.behavior, user.caste, user.history, user.info, user.save, user.pause, user.speed, user.mystery, user.trails, user.center, user.track, user.music, user.sound, user.events, user.messages, user.silly` / 100x125 `menu.worker` / 100x75 `menu.queen`

**Cards (32)**
* `info.` Missing drawings and link labels. Omitting them leaves invisible targets. 63x109 `ant` / 109x13 `foodStrategy` / 85x13 `trophallaxis, broodCare, trails` / 53x13 `lifecycle, foraging, fighting, warfare` / 35x15 `end` / 92x13 `construction` / 79x34 `eyes` / 37x34 `mouth` / 65x73 `replete` / 124x67 `feeding` / 34x17 `food` / 104x29 `grid` / 18x120 `tools`
* `card.` Completed pages. Without them these articles would be incomplete. 320x201 `TopCard, Replete, Fighting, Eyes, Mouth, AntLifecycle, Trophallaxis, BroodCare, AntFacts3, Foraging, FoodGathering, Warfare, FullGame, ExperimentalGame`

**Cursors (8)**
* `cursor.` Help and experiment pointers. Own pointers could replace them. 32x32 `help, inspect, wall, dig, ant, food, scent, spray`

**Other (17)**
* `icon.` Application and minimized states. Generic window icon would do. 32x32 `game, running, red, black`
* `font.` Fixed faces. Live text can run without them. 8x8 `small` / 8x14 `large`
* `lesson.` Ribbon examples and food key. Lessons would lose these figures. 25x20 `behavior, caste` / 75x22 `population` / 25x18 `center` / 117x30 `warning` / 129x15 `foodKey`
* `spare.` Unused variants. No effect on play. 23x21 `bookmark.2, bookmark.3, bookmark.4, bookmark.5` / 17x30/19x30 `house`

<!-- art_mapping:end -->

### Reading and scaling limits

Both editions have fine one-pixel anatomy labels, baked English menu text,
tiny H/P legends, minute swarm marks and closely spaced triangle labels. Keep
them at integer scale, retain the original ink, offer zoom for diagrams and
use measured live text for readings and topic descriptions. Keep the Mystery
well blank and expose its name to keyboard users. Neither set of 8-pixel
faces handles modern reading or translation well. Keep Noto Sans for that.
Neither edition supplies a complete hover, disabled and focus set. Keep
interaction feedback separate. Preserve the monochrome lesson key even though
its dots need magnification. No redrawing is proposed here.

### Loading the artwork

Link only `simant_resources` and include `<simant/artwork.hpp>`. CMake uses
Python 3 to compile this table via `tools/art_mapping.py`. No game files or
Pillow are needed to compile. The artwork constructor requires both editions.

* Set `SIMANT_ASSETS` to the DOS directory containing HCEGANT.NDX, HCEGANT.DAT,
  SHARED.NDX, SHARED.DAT and FONT1 through FONT4.
* Set `SIMANT_WINDOWS_ASSETS` to the Windows directory containing WINGANT.NDX,
  WINGANT.DAT, MWINNT.NDX, MWINNT.DAT, SHARED.NDX, SHARED.DAT, FONTRES.FON,
  SIMANT.HLP and SIMANTW.EXE. The default is the sibling
  `../../simantw_recon/assets` from the DOS directory. The loader reads the
  executable's NE resource table as data. MWINNT supplies lesson 11.
* Alternatively pass both directory paths explicitly. The survey alone also
  uses the reconstruction inputs in [Original artwork](design/original-art.md).
  There is no edition fallback. A missing file raises `resources::Error` with
  the path. An unknown identity is an error too.

```cpp
simant::resources::Artwork art;
const auto policy = art.source("button.view.surface"); // ArtSource::dos
const auto& down = art.at("button.view.surface").at(1);
const auto& dog = art.at("actor.yard.dog.run.east").at(2);
const auto& lesson = art.illustration(17005).front();
```

Keep one bank alive. Each frame has top-down straight RGBA pixels, native
width and height, and dx/dy to add once before scaling. Crops inherit their
top left relative to the parent picture. Cursor offsets negate the stored
hotspot. Apply the separate inspect lens invert mask to the destination.
`font(name)` retains native metrics and glyph indices. Frame zero of a fixed
face is character 32. The game clock and the caller select the state. Frames
are alternatives unless ordered as a cycle. The tray ant icons are choices,
not a new simulation timer.

## Adoption

The frontend uses these bindings. Braces list suffixes in dispatch order.
Artwork owns all record selection, offsets, masks and palette choices.
The frontend owns layout, input and live overlays.

* **app/assets.cpp** (`Assets`, `Game::ribbonArt`), **app/game.cpp** (constructor)
  and **app/game.hpp**. Assets owns one Artwork. **app/main.cpp** uses its
  shell icon states and the host pointers. Help and experiment cursors use
  the stored hotspots and the inspect mask.
  Keep WINGANT 0/34,35 for ribbon layout, Windows SHARED 6/0 for menu text,
  read_winhelp for topics, and the DOS databases for content and sine.
  Pass the artwork to WorldArt and use `font.game.4` for the current FONT4.
* **app/paint.cpp** (`image`, `pic`, `crop`, `hotPicture`). Cache textures by
  identity and state. Upload the returned pixels directly. Replace negative
  picture IDs and object payload reads with state 1. For a table crop, use
  its dx/dy and dimensions for both painting and hit testing. Keep input,
  clipping, selection and focus in the frontend.
* **app/ribbons.cpp** (`header`). 14301/14300 become `ribbon.patch` and
  `ribbon.yard`. Replace the 14000, 15000 and 7010 crops and the object pair
  reads. Patch objects 2-5 use `button.view.{yard,blackNest,redNest,surface}`,
  6-10 `button.patch.{mini,spider,help,status,tools}`, 11-15
  `button.scent.{blackNest,blackTrail,alarm,redNest,redTrail}`.
  Centre fixed pictures by size, ignoring the strip crop offsets. For active tools use
  `button.tool.{inspect,wall,dig,ant,food,scent,spray}`. The former 5107
  in this well uses `button.patch.tools`.
  Yard 2-5 use `button.view.{patch,house,strategic,graphic}`, 6-10
  `button.yard.{mate,place,help,auto,manual}`.
  Replace 14423+f and fixed DOS shortcuts with `button.user.` plus the current
  names array. For 14439/14507+n request `button.bookmark.1` through
  `button.bookmark.7` at 2*stored+pressed. `assignButton` uses `ribbon.assign`
  and `assign.` plus the same names. Use `ribbon.message`, `count.`,
  `gauge.` and `population.` crops for live wells. Keep the graph click area
  on the full gauge stack and the two adjustable thresholds.
* **app/controls.cpp** (`triangle`). 4600/4620 become `panel.behavior` and
  `panel.caste`, 1400 becomes `allocation.knob`. Object 3 uses
  `button.allocation.help`. Objects 4-8 use
  `button.allocation.{auto,manual,set1,set2,set3}`. Objects 15-17
  use `plate.behavior.{forage,dig,nurse}` or
  `plate.caste.{breeders,workers,soldiers}`. The printed colour frames stay
  on the base. Keep fields 9-11, bar well 12 and drag region 13 as geometry.
* **app/statistics.cpp** (`history`, `statistics`). 16000 becomes
  `panel.history`. Objects 3-13 use `button.history.{blackPopulation,redPopulation,blackFood,redFood,blackHealth,redHealth,surfaceFood,eaten,expired,killed,help}`.
  Keep the graph live and window 24 objects 2-12 for score placement.
* **app/orders.cpp** (`menu`). 4500/4502/4504 become
  `menu.{worker,queen,spider}`, 4510 becomes `panel.inspect` (81x85).
  Append the action suffix of each numbered row from the table, including
  Help. Window 6 uses `menu.scent` if displayed.
* **app/experiment.cpp** (`palette`). 5000-5006 map to
  `menu.{tools,wall,dig,ant,food,trail,spray}`. 5010/5011 use
  `menu.quick` with `menu.quick.switch`, and `menu.full` with dismissal only.
  Use child keys in table order for row hits and presses.
* **app/dialogs.cpp** (`title`, `sheet` and event painting). Use `chooser`
  and `chooser.{quick,full,experiment,cancel,tutorial,load}` for 2500.
  The live Cancel button covers its printed position. Use `about.base` and `about.credits` for 3000/3001,
  `panel.status` for 13000, `panel.population` for 14002, `scene.score` and
  `scene.payoff` for 16100/16200. Use `illustration(resources::illustration_id(key))`
  for nonempty `PictureKey` values passed through **app/game.cpp**. The six payoff eyes use
  the same `overlay.eyes` sequence at (72,74), (87,66), (175,64), (191,66),
  (159,122), (179,124). For eating, antlion and spider use the matching
  `scene.` base then `overlay.` frames. Repeat only the last two antlion
  layers. See the catalogue's F-dialogs for timing.
* **app/dialogs.cpp** (`queueDialog`). Resolve each nonzero lesson key with
  `illustration`, including 17014. Resource keys 17005
  and 17006 mean Yard and House even though Windows pictures are reversed.
  17010 now always means `lesson.population`.
* **app/info.cpp** (`book`). Replace the bitmap filter and drawing loop with
  `card(cardNumber)` once at the content origin, then keep text and links
  live. Individual CardPicture keys use `illustration(bitmap)` if drawn
  separately. Do not apply the DOS early stop to the picture layer.
  **app/help.cpp** uses `help(run.value)` for picture runs.
* **app/map.cpp**. 1200/1201 become `actor.map.foot` states 0/1, or 0-3
  when full heading is available. Replace 1210 with `actor.map.mower` state
  0 for portrait, 1 for landscape. Use complemented direction parity for the mower. Use returned sizes.
  5100-5107 loose previews use `tool.{inspect,wall,dig,ant,food,scent,spray,return}`.
  Actual tool pointers use the corresponding `cursor.` keys.
  The map uses `actor.map.spider` by heading 0-7 and `palette.world` for indexed map colours.
* **app/property.cpp**. 7000/7001/7003 become
  `property.{yard,house,right}`. `colonies` uses `property.grid` in table
  order for both Strategic fills and Graphic bars. Use the supplied offsets
  and clip to 512x226. The message strip in sizing and painting is
  `property.legend`. `boyBalloon` uses `font.game.1`. Its words stay in
  SHARED 4/1200. In `actors`, replace ID addition and the three offset
  functions with the following sequences. Preserve depth sorting after
  applying each offset once.
  * Cat phases 0-2, 3-5, 10-12, 20-29 use `actor.yard.cat.{east,west,sit,jump}`
    indexed from each range start. East and west repeat the last two.
  * Dog and human phases 0-11 use `actor.yard.dog.run.` and
    `actor.yard.human.walk.` with north, east, south, west by phase/3.
    Index phase modulo 3 for a snapshot, or use all four entries for a cycle.
    Dog 100-101 and 102-103 use `actor.yard.dog.wag` and
    `actor.yard.dog.stretch`. Human 20-23 use `actor.yard.human.stand`,
    100-111 use `actor.yard.human.mow.` with the same grouping after subtracting
    100, 200-201 use `actor.house.human` and 900-903 use `actor.house.door`.
  * 8800-8802 use `actor.yard.mower` at the parking position or human anchor.
    1250-1251, 1260, 7005-7007 use
    `actor.yard.{bird,sale,rain,swarm.black,swarm.red}`.
* **render/render.cpp** (`Renderer`, `ui`, `picture`, `invert`) and
  **render/world.cpp** (`WorldArt`). Replace HCEGANT 15/0 with
  `palette.world`, kind 2 lookup and palette conversion with RGBA frames,
  and button inversion with explicit states. The survey alone still renders raw DOS records. In **render/include/simant/world_art.hpp**, accept Artwork
  and retain frames instead of a database. The header-only
  `resources/include/simant/world_pictures.hpp` selects Life, terrain,
  spider and Yard poses using engine observations without linking a renderer. Banks 9/10 become
  `world.house` and `world.yard`. Banks 15-20 become
  `world.{surface,nest}.{black,red,player}`. Preserve life_slot and terrain
  indices. In **render/spider.cpp** use `actor.spider.body` by heading for
  1000-1007 and `actor.spider.dying` by phase for 1050-1053. Remove the local
  origin table, keep procedural legs, palps and tick-driven movement.
