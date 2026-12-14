# Windows frontend completion checklist

This is a source audit of the first product frontend under [D29](decisions.md#d29-the-interface-follows-the-windows-edition-with-original-graphics-and-dos-colours-owner-2026-12-14).
See [layout and differences](windows-interface.md) for coordinates and DOS substitutions.
The reference is the colour Windows game with its ribbon enabled. Historical host diagnostics,
debug keys, alternate layouts and D13 exclusions are identified so they do not become implicit requirements.

**379 checks** across the Windows interface. 371 done, 1 partial, 0 missing, 0 not established and 7 retired. The five resolved engine gaps are detailed below.

Count one row per independently reviewable check, including families explicitly enumerated in a row.
**done** means the named operation was traced in product code or exercised in the script.
A working opener gives no credit for the contents of its window. **partial** specifies remaining work.
**missing** means no equivalent was found. **not established** means evidence does not settle a path or match.
**retired** identifies D13 exclusions, unused records and obsolete platform mechanisms.
These rows stay in the denominator and receive no completion credit.

### Bounded audit

Before the changes, number the 331 done rows in document order at 4849321.
Check 1, each tenth from 10 through 330, and 331. The 35 checks cover all twelve
sections. Compared frontend code and the referenced original procedures with the
15 passing frontend tests. **Two of 35 failed**. Row 50 claimed authored placement
for Info and History. Row 110 claimed black side bands on the full nest Map.
Both descriptions now reflect the fitted desktop and the D29 departures.
Also corrected related placement descriptions outside the sample.

[Continuous runs](../app/tests/continuous.py) use the dummy drivers and write
1920 by 1080 captures to build/frontend/remaining. The host-only paths below
are code traces. No physical Win32 focus, common dialog or taskbar was exercised.
No original program or physical audio device was run.

## Reading the evidence

* Bare procedure names refer to D:/Prog/simantw_recon/src/recovered, using src/recovery.json targets to pick the compared body, including functions inside combined translation units. RC means src/resources/SIMANTW.RC. Wn is WINGANT kind 0, decimal window n. A dot adds a decimal object number. Picture numbers are kind 2 unless specified. H followed by a number or title is a decoded SIMANT.HLP topic.
* D refers to D:/Prog/simant_recon/src. S is its sibling evidence/semantic. Δ names records in S/windows/differences.json. X is S/content/cross-edition.json. C is S/content/catalogue.json and the generated build/catalogue/index.json and sheets from `python tools/art_catalogue.py`. F-sequences and F-dialogs show animation phases, Win-buttons-WINGANT shows pairs, B-controls shows DOS crops and Win-help shows illustrations. These are local review material.
* The final column names a source under [app/](../app), with .cpp implied. Calls and fields refer to the [public API](../engine/include/simant). “Local” needs no engine change. [game.cpp](../app/game.cpp) handles common refresh and [input.cpp](../app/input.cpp) common routing. [frontend_play](../app/tests/play.txt) covers selected routes. ENGINE GAP labels identify missing semantic observations or actions. Keep artwork IDs, redraws and device timing out of simulation.
* A “pair” means normal and pressed/selected, returning to normal on release for momentary actions. D29 uses shared DOS crops and inversion, Windows pictures for missing equivalents and ordinary drawn controls for system buttons. A grey overlay in the product is not evidence of a third original bitmap.

## Menu bar and accelerators

InitMenu reads Windows SHARED/6/0. MAINWNDPROC sends FDxx to DoMenuEntry and ProcMenu.
Codes below are the low byte in hex, counting dividers. RC ACCELERATORTABLE supplies Ctrl chords
unless marked Shift. The product parses the text suffix in systemMenu. The states below include
the command path, with individual contents checked separately.

| Entry and binding | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| Five headings File, Window, View, Options, Speed and keyboard navigation | InitMenu, H Menus | done — Alt focuses the menu bar, arrows select headings and entries, Esc dismisses, held mouse tracks, F1 routes selected commands to Help. Desktop script checks Window and H64817 | Local | menu |
| File dividers 02,07, View 25, Speed 42 | SHARED/6/0, InitMenu | done — resource rows and separators | Local | menu |
| 01 About | ProcMenu → AboutDialog | done — File opens W31 with the credits roll. Captured both stages | Local | dialogs |
| 03 New · N | ProcMenu, NewGame | done — Ctrl+N requests song 10001 if music is enabled and opens the chooser directly. Checked in layout and play | NewGame | menu |
| 04 Load · L | DoMenuEntry, LoadGame | done — tested dirty and clean Load, failure recovery and paused import | Engine::load | files |
| 05 Save · S | DoMenuEntry, SaveGame(1) | done — repeated Ctrl+S writes the current path without asking again | save | files |
| 06 Save As · A | DoMenuEntry, SaveGame(0) | done — tested new path, UTF-8 input and replacement refusal | save | files |
| 08 Quit · Q | MenuQuit, MAINWNDPROC | done — Quit asks during play and the host close event shares its route. Tested Cancel | save | files |
| 11 Edit · E | OpenEditWindow | done — raise or reopen child 0 | Local | desktop |
| 12 Map · M | OpenMapYard | done — raise or reopen shared slot 1 | Local | desktop |
| 13 Behavior · B | OpenModeWindow | done — raise or reopen 2 | Local | desktop |
| 14 Caste · C | OpenCasteWindow | done — raise or reopen 3 | Local | desktop |
| 15 History · H | OpenHistoryWindow | done — raise or reopen 4 | Local | desktop |
| 16 Info · I | OpenInfoWindow | done — raise or reopen 5 | Local | desktop |
| 17 Status · T | ProcMenu → ScoreDialog | done — T opens ScoreDialog, captured in all four modes | statistics | statistics |
| 18 Help · F1 | ProcMenu, HelpKeyDown | done — F1 and menu open H256, Shift+F1 arms context Help | Local | help |
| 21 Yard · Y | ProcMenu, SetYardMode(0) | done — selects exterior and raises property | yard | menu |
| 22 House · 5 | ProcMenu, SetYardMode(1) | done — selects cutaway | yard | menu |
| 23 Strategic · 6 | ProcMenu, SetYardMode(2) | done — selects occupation | yard | menu |
| 24 Graphic · 7 | ProcMenu, SetYardMode(3) | done — selects strengths | yard | menu |
| 26 Surface · 8 | SetMapPlane, MakeEditOpen | done — AMapPnt centre restored on re-entry. edit-map-experimental-views.py compares panned and restored PNGs at three resolutions | plane(surface) | edit |
| 27 Black Nest · 9 | SetMapPlane, MakeEditOpen | done — BMapPnt centre retained and clamped to the nest. Byte-identical returns at three resolutions | plane(black_nest) | edit |
| 28 Red Nest · 0 | SetMapPlane, MakeEditOpen | done — RMapPnt stored independently. Byte-identical returns at three resolutions | plane(red_nest) | edit |
| 31 AutoTrack · G | SetMenuEntries, H64817 | done — Ctrl+G toggles the preference independently of pan, focus and body change. H64817 movement and thumb tracking traced | player.body, individual | camera |
| 32 Music · J | ProcMenu, StopSong | done — frontend_sound checks Ctrl+J, stop and disabled preference across focus changes | SetNotification music, take_audio | sound |
| 33 Sound Effects · K | ProcMenu, SetMenuEntries | done — checked effects toggle | SetNotification effects | menu |
| 34 Events | ProcMenu, YellowDialog, PictureDialog | done — traced Events filtering for W26 and W30, keeping mandatory notices ahead of decisions | SetNotification pictures, Picture.mandatory | dialogs |
| 35 Messages | ProcMenu, Feedback | done — turning advice off clears the active advice on both displays, other prompts survive | SetNotification advice, Advice | ribbons |
| 36 Silly | SetMenuEntries, DrawCurBalloons | done — frontend_sound toggles independent voices and spider meal chatter, sound.py compares on/off captures | SetNotification chatter | sound |
| 41 Pause / Unpause · Shift+0 | SetPause, Δ pause-and-speed | done — changes caption and pause state, walking exception delegated | Pause, paused | menu |
| 43 Slow · Shift+1 | ProcMenu, MYTIMERFUNC | done — checked speed 0, D14 interval 21 | advance | game |
| 44 Normal · Shift+2 | ProcMenu, MYTIMERFUNC | done — checked speed 1, interval 9 | advance | game |
| 45 Fast · Shift+3 | ProcMenu, MYTIMERFUNC | done — checked speed 2, interval 4 | advance | game |
| 46 Ultra · Shift+4 | ProcMenu, MYTIMERFUNC | done — checked speed 3, interval 1 | advance | game |
| Shift+numpad 0,1,2,3,4 aliases | RC FD41,43–46 | done — explicit keypad conversion | Pause, advance | main |
| Preference defaults and restoration | data_08a_controls OptionStates, WINMAIN, CleanUp | done — Desktop.ini records 0/1/1/1/1/0 options, scale, two independent button banks and normal child rectangles. Desktop script checks persistence and New | settings + Local | menu |

## Desktop, selection and child windows

| Surface | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| AntRoot, RibbonWindow and client, active child and clipping | InitInstance, MAINWNDPROC, win_Open, win_Close | done — single host with separate bar and client, front child painted last. Hit tests reject occluded child controls. Checked child system menu, closing and cycling | Local | desktop |
| Default placement, resize and raise | SetDefaultWindows, W0/1/18/19/25, NewGame | done — Fit Edit, Map, Behavior and Caste to client. Retain player-adjusted normal rectangles. Window > Arrange restores layout. Child hiding and reopening replace iconization, see windows-interface.md. | Local | desktop |
| Final USER frame margins and restored offsets | win_offsets, CreateWindow | done — Measured captions and DPI borders. tu_simtwo_C0B2 lines 481-500 derive outer size from GetSystemMetrics(4), 32/33 and 2/3 for sizing or 5/6 and 7/8 for fixed frames. No constant USER offset. | Local | desktop |
| Minimized game and winner icons | MYTIMERFUNC, RC SIMANT, ANT0–7, BLACKWIN, REDWIN | done — Traced Win32 R08, R09-16 while running and R17/18 for winners. Physical taskbar untested. | paused, winner | main |
| Existing game activation | WINMAIN → FindWindow(AntRoot) | done — Traced Win32 host property search, restore and foreground request. Focus grant belongs to the OS and was not exercised. | Local | main |
| W3 title and intro, 2001/2000 | WINMAIN, ShowIntro, W3 | done — captured joined 2000 and 2001. Traced song 10001, 40-unit DialogWait and early exit | Local | dialogs |
| Customer identification after intro | WINMAIN → CustomerIDDialog | done — decoded six lines from installation data and Windows labels. Tested dismissal after W3 | Local | dialogs |
| W2 Select a Game 2500 | DoScenario, H Select A Game Window | done — captured W2. Tested default Full, pictured choices and return from Load | Local | dialogs |
| 202 Quick | NewGame, H Quick Game | done — frontend_play starts Quick and checks the controlled ant | NewGame quick | dialogs |
| 203 Full | NewGame, H Full Game | done — frontend_flow starts Full on Enter and checks the founding queen | NewGame full | dialogs |
| 204 Experimental | NewGame, RibbonToolsMenu | done — exercised tools after replay into Experimental | NewGame experimental | dialogs |
| 205 Cancel | DoScenario, WINMAIN, EndGameDialog | done — tested return to running game. Traced quit on initial or post-result Cancel | Local | dialogs |
| 206 Tutorial | NewGame, RunTutor | done — maximized Edit and captured the first three forced lessons. See G5 and lesson 11 | NewGame tutorial | tutorial |
| 207 Load | NewGame, LoadGame | done — cancel at startup and nested Load return to W2. Failure follows the same return path | Engine::load | files |
| W0 Edit, W1 Map, W25 Yard switch | SetMapPlane, MapToYard, YardToMap | done — W1/W25 swap while W0 stays visible. MapPlane2EditTab and BoundEditPosition use surface geometry for Yard. Checked nest to Yard, returning to surface, line arrows, page and thumb with AutoTrack off/on | plane, yard | desktop |
| W18 Behavior and W19 Caste child chrome | win_Open, W18/19 | done — Fitted frames beside or below Map, saved positions, clipping and raise before input checked in play. | settings | desktop |
| W5 Info, W21 History child chrome | OpenInfoWindow, OpenHistoryWindow | done — WINGANT/9/8 is validated. Desktop tile fits fixed History and resizable Info over Map, with separate clips and profile bounds. | Local | desktop |
| W22 file, W27 continue, W28 debug, W33 save confirmation | WINGANT/0, D scenario_dialogs and save_load, FileSelect | retired — No direct win_Open call found for these four records. M87 FileSelect uses common or RC dialogs, save confirmation uses MessageBox and Continue belongs to W4/W24. M0 DoDebugWin writes W28.3 without opening W28. | Local | dialogs |

## Ribbon drawings and hit states

P = ProcMapRibbonEvent with W34/14301. Y = ProcYardRibbonEvent with W35/14300.
R = DoUserButton, SetUserButton and DoUserButtonUpdate. All fixed numbers below give the up
picture, alternate = up + 50. See the [crop table](windows-interface.md#ribbon-inventory).
Both strips are 73 units high and swap in one space. W34 and W35 use decimal object numbers below. P2–5 act momentarily. P11–15 select one scent or none. Y3–5 form one selection group. R updates selected state only for functions 5, 7 and 9–13.

| Button or field | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| Swap and backgrounds | WINMAIN, win_Swap, W34.1/35.1 | done — header selects 14301/14300 and reads authored geometry | Local | ribbons |
| P2 Yard 14414 | P, MapToYard | done — reopens slot 1 in retained Yard mode, including Strategic after Patch in desktop script | yard | ribbons |
| P3 Black 14415 | P, ClearMapScentButtons | done — clears scent and restores black camera independently | plane | ribbons |
| P4 Red 14416 | P, ClearMapScentButtons | done — clears scent and restores red camera independently | plane | ribbons |
| P5 Surface 14417 | P, SetMapPlane | done — clears scent and restores surface camera independently | plane | ribbons |
| P6 Mini-map 14418 | P, OpenMiniMapWin | done — press and slide to open Map or track in W20, wider shared DOS crop per D29 | plane | map |
| P7 Spider 14419 | P, GotoSpider | done — live spider position or rejection effect 1 if absent, never dimmed for absence | spider, individual | ribbons |
| P8 Help 14420 | P, DoWinHelp | done — direct P8 teaches map_help and opens context 2208 hex (ProcMapRibbonEvent) | LessonAction map_help | help |
| P9 Status 14421 | P, ScoreDialog | done — momentary opens Status | statistics | ribbons |
| P10 Experimental 14422 | P, RibbonToolsMenu | done — captured W34.10 press, slide to variants and release. Tool and subchoices persist | type, EnterExperiment | experiment |
| P11 Black nest marker 14409 | P, SetMapModeAnt 4 | done — exclusive toggle, surface, second press clears | scent.black_home | ribbons |
| P12 Black trail 14410 | P, mode 5 | done — same toggle | scent.black_trail | ribbons |
| P13 Alarm 14411 | P, mode 8 | done — same toggle, separate from depositing | scent.alarm | ribbons |
| P14 Red nest marker 14412 | P, mode 6 | done — same toggle | scent.red_home | ribbons |
| P15 Red trail 14413 | P, mode 7 | done — same toggle | scent.red_trail | ribbons |
| Y2 Patch 14400 | Y, YardToMap | done — wf_YardToMap calls SetMapPlane(1) before swapping W25 and W1. Restores surface centre | plane | ribbons |
| Y3 House 14401 | Y, H8963 | done — 2303 selected in both exterior and cutaway, toggles 0/1 and returns to 0 from 2/3. Checked in desktop script | yard | ribbons |
| Y4 Strategic 14402 | Y, SetYardMode | done — switches and latches 2 | yard | ribbons |
| Y5 Graphic 14403 | Y, SetYardMode | done — switches and latches 3 | yard | ribbons |
| Y6 Mate 14404 | Y, H543 | done — can(MatingFlight) selects 6 on success, rejection cue 1 and 15 or 5 on refusal for 180 ticks. Checked Quick refusal expiry | can(MatingFlight), flight_remaining | ribbons |
| Y7 Place 14405 | Y, PlaceQueenInYard | done — captured placement with selected button, suspended advance and manual dispersal when stocked. Empty stock gives cue 1 and prompt 7 or 16. Yard placement itself tracked separately | PlaceQueen | ribbons |
| Y8 Help 14406 | Y, DoWinHelp | done — Y8 opens 2308 hex (ProcYardRibbonEvent), checked by frontend_desktop | Local | help |
| Y9 Auto 14407 | Y, UpdateLayQueenModeDisplay | done — selected iff automatic dispersal, D13 default | SetDispersal true | ribbons |
| Y10 Manual 14408 | Y, UpdateLayQueenModeDisplay | done — direct selection and placed-stock path both set manual mode | SetDispersal false | ribbons |
| Y26 Queen reservoir | DrawYardData, H543 | done — numeric stored queens beside mating controls | black.stored_queens | ribbons |
| Y29–30 colony totals | DrawYardData | done — both totals | black/red.colonies | ribbons |
| P31 prompt area | DrawRibbonMessage, EditMessage, X 1010 | done — Windows SHARED/4/1010 including empty 26. DrawRibbonMessage prints in the authored rectangle. EditMessage priority and scaled expiry shared with Yard | Prompt, Advice, Notice | ribbons |
| P32–33 / Y27–28 adults | DrawMapData, DrawYardData | done — both sides | black/red.adults | ribbons |
| P34–36 / Y31–33 health | DrawEditGraphs, DrawYardData, DoHealthSetY, DoWarnSetB | done — G3 resolved. Inverted warning marks, empty red health suppressed, both ribbon hit routes tested | player.health, colony.health, SetWarning | ribbons |
| P37–38 / Y34–35 population | DrawMapData, DrawYardData | done — win_DrawHBar 16.16 ratio then whole artwork pixels, max(1,B,R), cleared grey remainder | adults | ribbons |
| P39 / Y36 graph hit region | P, Y, DrawCastePopUp | done — full graph hit rectangle under both warning targets. Desktop script checks population outside the bars | black/red census | ribbons |

### User buttons and bookmarks

| Slot or function | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| P16–23 / Y11–18 slots 1–8 | data_startup_buttons, WINMAIN | done — defaults 15,0,1,3,7,6,5,10 on both banks | Local | ribbons |
| W36 7200 assignment, 2402–2411 hex | R, H User Definable Buttons | done — authored choice rectangles, highlighted current item, captured slide and release, outside cancellation and Ctrl vs Ctrl+Shift tested | Local | ribbons |
| 0 Behavior 14423 | R | done — momentary raise | Local | ribbons |
| 1 Caste 14424 | R | done — momentary raise | Local | ribbons |
| 2 History 14425 | R | done — momentary raise | Local | ribbons |
| 3 Info 14426 | R | done — momentary raise | Local | ribbons |
| 4 Trails 14427 | R, H567 | done — M0 user button 4 shows selected state. M89 retains ant inks across advances in surface and nest views, suppresses spider, foot and mower while active and starts a fresh buffer on layer change. Captured Trails and Alarm. | take_transitions | ribbons |
| 5 Pause 14428 | R | done — mirrors pause | Pause | ribbons |
| 6 Speed 14429 | R | done — wraps 0-3 and displays the full Game speed now message for 180 ticks | advance | ribbons |
| 7 Music 14430 | R | done — mirrors option | SetNotification music | ribbons |
| 8 Mystery 14431 | R, MysteryButton | done — calls the randomized action, no frontend RNG draws | Special mystery | ribbons |
| 9 Effects 14432 | R | done — mirrors option | SetNotification effects | ribbons |
| 10 Silly 14433 | R | done — mirrors option | SetNotification chatter | ribbons |
| 11 AutoTrack 14434 | R | done — mirrors the saved option independently of transient centering. Checked disabled start, toggle and restoration | player.body | ribbons |
| 12 Events 14435 | R | done — mirrors option | SetNotification pictures | ribbons |
| 13 Messages 14436 | R | done — mirrors option | SetNotification advice | ribbons |
| 14 Save 14437 | R, SaveGame(1) | done — traced user action 14 to command 5, sharing the tested current-path Save | save | files |
| 15 Go to my ant 14438 | R, GotoMyAnt | done — returns from Yard, reopens and raises Edit, centres player or issues Experimental rejection cue 1 | individual, LessonAction | ribbons |
| P24–30 / Y19–25 shared bookmarks 1–7 | DoBookMark, ClearBookmarks, H64840 | done — stores integer MapPnt, plane and view, recalls with Edit raised even from Yard, rejects empty with effect 1 and prompt. Script exercises both banks | Local, Transferred | ribbons |
| Unset 14439–45 / 14489–95 and set 14507–13 / 14557–63 | W34/35, DoBookMark, C Win-buttons | done — both strips use indexed up/down pairs | Local | ribbons |

## Edit, Map and picture commands

| View or gesture | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| Edit surface outdoors and indoors | win_DrawEditWindow, DoCalcTile, D ui/edit_view.c, C G-banks | done — WorldArt uses original ground, Life and load banks. Surface captured at 2x, 3x and 7x, house bank traced | plane, terrain_variant, occupant | edit |
| Edit black and red nests | DoCalcTile, H Black Nest / Red Nest | done — both nest banks and origins captured. Founding script shows queen, brood and first worker | plane, occupant.brood_phase | edit |
| Walking, turning, load and plane changes | DoAntMoveY, D ui/edit_view.c | done — Queue by step, with heading and load. A later advance appends. Plane changes and transfers cut. Directed consecutive-pose test and exchange and birth cue paths. | take_transitions, player | camera |
| Spider | PreDrawSpider, DrawSpider, DrawLegs, DrawPalps, C F-strides | done — Stride, palps, chase, hunt and laser origin at SpiderScan. M73 DrawSpider checks Silly outside ELayerMode. Balloon follows mode and deadline on the sound clock. No recorded speech. | spider.motion_phase, prey, LaserHit | edit |
| Sowbug, caterpillar and pit | DoSow, DoPillar, SetAntLion, C F-sequences | done — DoSow and DoPillar terrain stamps, antlion death ground 59,60,61,60 alternating in Edit | CellInfo.creature, terrain_variant, Predator | edit |
| Rain, footprints and mower | DoWater, DrawMapFoot, D simulation/yard.c | done — DoWater terrain only in Edit. Removed synthetic rain and enlarged Map threats, checked footfall at step 2411 | environment, plane | edit |
| Birth, combat and madness in place | YellowBirth, AnimYellowFight, AnimYellowInsane, D12 | done — Birth waits, brood poses, fight rolls, predation cutoff and madness share the sound stages. GetBestDir reads the neighbourhood at cargo release. Captured a lost attack in the red nest before returning to the replacement. | BirthSong, BroodDevelopment, Fight, Death, Picture | edit |
| Scrolling and focus | DoEditScroll, SetMapPlane, H Moving | done — line arrows, page, thumb preview and AutoTrack commit. Wheel takes integral stops anchored at pointer. Checked uniform grids at 20 and 45 ms | Local | camera |
| Normal and double click | processEdit, Δ processEdit, H Moving / Digging / Picking Up And Putting Down | done — walk, player focus, held inspection and contextual double actions. Shift+Map walk followed by double pickup at step 41 | Walk, Dig, PickUp, Drop, Attack, RequestFood | orders |
| Target modes | StartLifeTransfer, EndLifeTransferMode, processEdit, processSpider | done — exchange, chase, fast run, Escape and unpause traced. Directed test reaches spider beside an occupied centre | SelectTarget, Exchange, TargetPrey, SpiderWalk.fast | orders |
| W6 Edit scent menu 6000 | ProcEditEvent, EditScentMenu | done — inactive with ribbon. WINGANT W0.16 flags 0x800 fail win_FindObject bit 2. ProcMapRibbonEvent sets the five Edit layers instead | CellInfo.scent | edit |
| Map surface | GenOverMap in asmmod_ColorMap, D ui/map_window.c, C map.cells | done — CTab and HTab runs, LTab precedence, trails and threat masks at 512 by 256 even at 1280 by 720 | plane(surface), terrain_variant, occupant | map |
| Map black and red nests | GenNestMap, MapAreaEvent | done — Fitted 64-column client on grey with CTabR and player and colony inks. Only the mini-map keeps side bands. Both nests captured. | plane, occupant | map |
| Five chemical views in both windows | SetMapModeAnt, ELayerMode, PherColorTab, H549 | done — all five tools and ribbon modes exercised. MapPattern0 to 3 packed rows and Edit threshold above 16 under Life | Scents | map |
| Spider on Map | DrawMapSpider, C 1100–07 | done — 1100 plus observed direction at the top-left cell anchor. Surface and moving spider captured | individual(spider.id).direction | map |
| Foot and mower on Map | DrawMapFoot, C 1200–03,1210–11 | done — DrawMapFoot anchors, 1200 plus cardinal direction and 1210 plus inverted low bit traced. Shoe captured at step 2411 | environment.foot/mower, human.direction | map |
| Map lens and movement | DrawMapCursor, EraseMapCursor, ToggleMapCursor, MapAreaEvent | done — two-pixel inverted lens, captured preview, double to Edit, Shift orders and nest margin rejection | Local, same orders as Edit | map |
| W20 mini-map | OpenMiniMapWin, Mini_DrawMapI, DrawMiniMapCursor, H8710 | done — 128 by 64 raster and single-pixel inversion. Script checks suspension, drag, outside dismissal and release to Map | plane | map |
| W7 worker 4500 | AntMenu, YellowCommand, H449 | done — six-tick hold, slide highlight, release, Shift+10 and Help 65792. H449 conflicts with processEdit which suppresses menus while Shift stays down | Recruit, Release, SelectTarget | orders |
| W8 founding queen 4502 | AntMenu, H196867–68 | done — held Dig Hole, depth check and Start Brood exercised in queen script, Help 196864 | QueenDropOrLift, FoundNest | orders |
| W32 spider 4504 | AntMenu, H131331–32 | done — held Chase, Hunt toggle, Exchange and Help 131328 routed by spider body | SelectTarget, ToggleSpider, Exchange | orders |
| Command menu help pictures 4501/3/5 | YellowHelp, Δ DoWinHelp, C | done — Windows dispatches numeric Help topics with bm63–65 illustrations. DOS overlays are edition-specific | Local | help |
| W29 magnifier 4510 | MagnifyMenu, win_DrawExamineWindow, H396 and bm17–27 | done — occupied cells only, held placement and edge flip. Caste, egg, activity and load from lists 1100 to 1103. Worker captured | inspect, occupant | orders |
| Alarm feedback | SetAlarmDropState, H451 | done — Alarm event selects or clears Edit alarm independently of Map and updates selected feedback | SetAlarm, Alarm | edit |

## Property and the moving figures

**Why the figures float.** [Game::property](../app/property.cpp) draws each yard individual
at its motion coordinate in a 24-unit-wide box ending at its Y coordinate. Game::pic centres
the actual bitmap inside that box. The man has a second image when mowing. Each animal keeps one image while its coordinates change.
The motion point is not a universal foot position. In both originals the phase selects a new
bitmap and, for many poses, a new offset before compositing. Replaying only positions cannot
recover which foot, turn, indoor action or hidden interval was active.

In the table, **Yard draw** means the named procedures in both D ui/yard_window.c and Windows
tu_antedit_A4BC_CheckRainArray_25. **Yard step** means both D simulation/yard.c and Windows
tu_simtwo_1378_3E6C_InitSimYard_24. SetYardMode is in D ui/view_commands.c and Windows
tu_simant_9D04_AddSomeAnts_18. The two hanim_RenderAnimSet implementations are in D graphics/anim.c
and Windows recovered graphics code. See also Δ Draw_SimYard, DrawSimKid, DrawSwarm and DrawRain,
C yard records and the F-sequences sheets. Core already advances the actors. See
[yard.cpp](../core/src/yard.cpp), [identity.cpp](../core/src/identity.cpp) and
[state.cpp](../engine/src/state.cpp) for which phases survive the public boundary.

| Content or control | Windows and DOS source | State | Engine or observation | Area |
|---|---|---|---|---|
| W25 exterior, mode 0 | SetYardMode, Yard draw win_DrawYardWindow, DrawYard, UpdateYard | done — 512×226, 7000 and 7003 joined at width−1. Checked the seam, clipping and four modes before and after reload at 720p, 1080p and 2160p in [property.py](../app/tests/property.py) | environment.motion | property |
| House, mode 1 | SetYardMode, win_DrawYardWindow, H540 | done — 7001 cutaway, House ribbon toggle and indoor visibility. Compared seated 8200 at (45,166) with speech at Quick step 61 | environment.motion, speech | property |
| Composition and clipping | Yard draw Draw_SimYard, hanim_AddAnimObject, hanim_SetObjectPos, hanim_RemoveAnimObject, hanim_RenderAnimSet | done — masked sprites ordered by bottom edge. Equal depths keep insertion order until depth or size changes. Balloon 999 and rain 1000 draw last. Checked removal through jump, departure and dry frames | environment.motion | property |
| Man walking, standing and mowing | Yard step DoSimYard, SimKidOutside → Yard draw DrawSimKid | done — 8000 + phase with walk, stand and mow offsets. Directed gait, foot hold and standing checks, pixel comparisons at steps 202–205, 374 and 401 | motion.human, motion.task | property |
| Man inside and at exits | Yard step SimKidInside → DrawSimKid | done — indoor routes and outF use the observed phase and origin, negative poses hide. Checked 20/21 crossings and four door events, hidden 30, and pixels for 8900–02 at steps 196–198 | motion.route/progress, DoorMovement | property |
| Dog | Yard step SimDog → Yard draw DrawDog | done — 8500 + phase, walk and run offsets. Directed gait and both run directions, matched 8600 and 8601 pixels, checked suppression after sale | motion.dog, dog_direction, evicted | property |
| Cat | Yard step SimCat → Yard draw DrawSimCat | done — walk 0–5, sit 10–12 and jump offsets from 20. Matched all ten jump frames at steps 196–205 and verified removal | motion.cat | property |
| Bird | Yard step SimBird → Yard draw DrawSimBird | done — 1250/1 at (−10,−3)/(−9,−1). Directed alternating phase and departure check, captured flight | motion.bird | property |
| Parked and moving mower | Yard draw DrawMower | done — compared parked 8800 at (98,181), 8801 at (+19,+15) and 8802 at (−15,+15) against catalogue pixels. Traced removal on turns | motion.task, motion.human | property |
| For sale | Yard draw DrawForSale, SimColonies | done — captured 1260 at (170,186) and dog removal after SimColonies triggered sale | evicted, Payoff | property |
| Rain | Yard draw DrawRain, Draw_SimYard | done — 14 drops of 7005 per Yard draw, local random stream, x=50–449 and y=0–149. Captured rain and the first dry interval | environment.raining | property |
| Flying queens | Yard draw DrawSwarm, TooFar | done — traced capped 7006/7 counts, centre and separate TooFar resets. Captured both sides with 22 black and 12 red queens in storage | patch, swarm, stored_queens | property |
| Boy balloon and Yard message | SendBoyMsg, DrawSimKid, MakeBalloon, DrawAnimYardMessage | done — MakeBalloon masks, original font and speech timing. WINGANT 7010 surrounds W25.22, checked prompt replacement and traced TickCount expiry | HumanMessage, speech, Prompt | property |
| Current patch and selected target | Yard draw InvertPatch, DrawYardCursor, EraseYardCursor, YardArea | done — Signed row-first hit test, InvertPatch and captured preview. M88 DrawYardCursor and EraseYardCursor guard paired draws at 349/398, 747/811/821 and 1074/1081. No timed cursorShown toggle found for the H539 flash. | patch, yard.current | property |
| Strategic, mode 2 | SetYardMode, DrawSimColonies, TrapFill, H541 | done — stacked 7022/21/20, patchRgn2 across 12×16. Captured all four states including the colour TrapFill grey for mixed colonies | yard.black/red | property |
| Graphic, mode 3 | SetYardMode, DrawColonyBars, H542 | done — checked paired bars on varied populations. Baseline 71+10y, x=168+28x−10y and +12, inclusive right x+9. Colour GBoxFill uses the low nibble of 0x23 | yard.black/red | property |
| Visit or abandon a patch | YardArea, XferPatch | done — both double-click paths, silent same site, three refusals and destination dialogs traced. Exercised Quick refusal and transfers to house and yard, retaining the selected view | can(Transfer), Transferred | property |
| Forced site choice | YellowDeath, SpecialXfer | done — forced Strategic to front, captured bounds and empty-site retries, then relocated to (8,6) at the same simulation step | PatchLost, Decision.relocation, Relocate | property |
| Fertilize, store and disperse | ProcYardEvent, ProcYardRibbonEvent, SimColonies, MaintainSwarm, H543 | done — verified Quick refusal and Full mating prompt, swarm display, stock and automatic/manual controls. Flight duration and storage remain engine-driven | MatingFlight, SetDispersal, flight_remaining, swarm | property |
| Place one or repeat with Shift | PlaceQueenInYard | done — captured manual switch, clipped preview and delayed Shift retry. Spent 22 queens while held at step 0, checked automatic exit and traced focus loss | can(PlaceQueen), PlaceQueen, SetDispersal | property |

## Experimental and alternate picture menus

| Menu or tool | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| W10 Quick 5010 | RibbonToolsMenu, EditToolsMenu, MapToolsMenu | done — conversion retains the selected tool and waits for another press before reopening the palette | EnterExperiment | experiment |
| W11 Full 5011 | RibbonToolsMenu | done — Full refusal dismisses without conversion | can(EnterExperiment) | experiment |
| Tutorial ribbon tool | RibbonToolsMenu switch | done — RibbonToolsMenu has no Tutorial branch. Tool press leaves the lesson unchanged | type | experiment |
| W9 5000 selection, seven tools and Start Game | DoExpMenu, MAINWNDPROC | done — captured parent and flyout, saved subchoices, current inversion and release. Script exercises all seven and Start Game | Local | experiment |
| Active icons 14500–06 and 14550–56 | SetExpTool, RibbonToolsMenu | done — D29 shared DOS 5100 to 5106 and inversion with active cursor. Checked pressed and released renders | type | experiment |
| 0 Ant Info | DoTool, H396 | done — held W29 on occupied cells, worker information captured during live placement | inspect | experiment |
| 1 W12 5001 connected Wall / Rocks | DropWall, H397 | done — live connected segments, rocks and Ctrl erase exercised. Split and whole strokes compare equal | PaintWall | experiment |
| 2 W15 5002 Dig / Fill | ExpDig, H398 | done — live dig and fill, Ctrl inversion in nest and immediate surface refusal exercised | Excavate, DigRefused | experiment |
| 3 W16 5003 Black / Red | ExpAddAnt, H399 | done — both sides exercised, only sampled cells passed to ExpAddAnt | PlaceAnt | experiment |
| 4 W17 5004 One / Scatter | ExpAddFood, IncFoodHere, H400 | done — One, Ctrl removal and Scatter on Shift+Map exercised | PaintFood | experiment |
| 5 W13 5005 black nest/trail, red nest/trail, alarm | ExpIncSmell, H401 | done — All five fields and Ctrl reduction. processExp has no clock gate. Use one stationary sample per logical tick while held, independent of render cadence. | PaintScent | experiment |
| 6 W14 5006 Spray / Stream | ExpKillAnts, H402 | done — Spray and Stream repeat on the same logical ticks as W13. The original loop supplied no fixed rate. | Kill | experiment |
| 7 Start Game | RibbonToolsMenu, DoExpMenu | done — LeaveExperiment returns to the player after the tools script | LeaveExperiment | experiment |
| Drawing on Map and surface while Yard open | processExp, DoTool, Δ processExp | done — shared live strokes in Edit and Shift+Map. Yard Edit resolves to surface, traced in local | same strokes on surface or nests | experiment |
| Alternate direct Edit/Map controls | ProcEditEvent, ProcMapEvent, EditToolsMenu, MapToolsMenu, MapToYellowAnt | done — inactive with ribbon. W0.7 and W1.16/23 lack win_FindObject bit 2. W34 calls RibbonToolsMenu and has no MapToYellowAnt modifier branch | Special add_food/add_ants | experiment |

## Control panels, graphs, Status and Info

| Window or control | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| W18 Behavior 4600, knob 1400 | ProcModeEvent, UpdateModeWindow, H531 | done — 111×96 triangle, IsPointInIsoTri press, BoundPointToTri capture and GetTriLatDist / SetTriLatPoint knob. Tested outside, both corners and apex | settings.behavior, SetBehavior | controls |
| W19 Caste 4620, knob 1400 | ProcCasteEvent, UpdateCasteWindow, H528 | done — 109×96 triangle with the same captured geometry. Tested outside, both corners and apex | settings.caste, SetCaste | controls |
| Auto / Manual in each | ProcModeEvent, ProcCasteEvent, W18/19.4–5 | done — manual and automatic selection per group, text buttons per owner | SetAutomatic | controls |
| Sets 1, 2, 3 in each | W18/19.6–8, D25 | done — D25 preset recall tested after dragging both panels | SetPreset, Ratios.presets | controls |
| Corner buttons and fields 9–11,15–17 | DrawControlLevels | done — requested shares × 100 or job total / black brood with +0x3fff before division by 65535. Both switches tested | Ratios.shares/counts | controls |
| Bar region 12 | DrawControlLevels | done — share heights, fifth-width bars and gaps, DOS palette and outlines checked against 4600/4620 | Ratios.shares | controls |
| Both Help buttons 3 | ProcModeEvent, ProcCasteEvent, DoWinHelp | done — direct numeric contexts 1200 and 1300 hex tested in frontend_panels | Local | help |
| W23 population 14002 | DrawCastePopUp | done — Twelve lines, paired bars excluding brood, two-tick capture, release and lesson action. Right edge under ribbon gauges, clamped to client. Tested bounds and lesson 46. | ColonyInfo, LessonAction inspect_population | statistics |
| W21 History 16000 | HistUpdate, ToggleHistButton, win_DrawHistoryWindow | done — starts empty, newest four retained, oldest evicted and lowest free colour reused. Tested selection and removal | statistics.retained_history | statistics |
| Graph rendering and press | drawHistGraph, ProcHistoryEvent, H5379 | done — 64 samples, paired scales, integer steps and slot offsets. Four ordered labels fit at minimum scale. Captured tied endpoints, held values and wrap at 4250 steps, see G2. | statistics.history, retained_history | statistics |
| W21.3 BPop | drawHistGraph → HistGraphs[0], H5379 | done — transposed button 0 checked by frontend_panels | black_population | statistics |
| W21.4 RPop | drawHistGraph → HistGraphs[5], H5380 | done — transposed button 1 checked by frontend_panels | red_population | statistics |
| W21.5 BFood | drawHistGraph → HistGraphs[1], H5381 | done — transposed button 2 checked by frontend_panels | black_food | statistics |
| W21.6 RFood | drawHistGraph → HistGraphs[6], H5382 | done — transposed button 3 checked by frontend_panels | red_food | statistics |
| W21.7 BHealth | drawHistGraph → HistGraphs[2], H5383 | done — transposed button 4 checked by frontend_panels | black_health | statistics |
| W21.8 RHealth | drawHistGraph → HistGraphs[7], H5384 | done — transposed button 5 checked by frontend_panels | red_health | statistics |
| W21.9 SFood | drawHistGraph → HistGraphs[3], H5385 | done — transposed button 6 checked by frontend_panels | surface_food | statistics |
| W21.10 Eaten | drawHistGraph → HistGraphs[8], H5386 | done — transposed button 7 checked by frontend_panels | black_eaten | statistics |
| W21.11 Expired | drawHistGraph → HistGraphs[4], H5387 | done — transposed button 8 checked by frontend_panels | black_expired | statistics |
| W21.12 Killed | drawHistGraph → HistGraphs[9], H5388 | done — transposed button 9 checked by frontend_panels | black_killed | statistics |
| W21.13 Help | ProcHistoryEvent, H5376 | done — direct 1500 hex opens History Window, object help uses 150D | Local | statistics |
| W24 Status 13000 | ScoreDialog, win_DrawScoreWindow, H Status Window | done — W24 fields and continue prompt 1010/14, captured Quick, Full, Experimental and Tutorial. Dismiss on key or press | statistics, type | statistics |
| Colony ratings | CalcScore, Δ CalcScore, H Colony Ratings | done — first four bind health, foraging, eggs hatched and fights won across modes | mean_health, food_share, brood_survival, loss_share | statistics |
| Universe ratings | win_DrawScoreWindow, H Universe Ratings | done — Full shows all four percentages, other modes use MiscStrs[16] | colony_share, colony_survival, yard_occupancy, house_occupancy | statistics |
| Overall score | win_DrawScoreWindow | done — Experimental uses MiscStrs[17,18], others show the named scenario and score | score, type | statistics |
| W5 card file, title and first page | OpenInfoWindow, DisplayCard, C E-cards | done — reopen at card 128 with reset history, Windows title in caption. Tested close and reopen | Local, SHARED 17/19 | info |
| 53 cards 127–179, text and illustration frames | DisplayCard P/T, win_PrintStyleTextInRect, X other_differences | done — rendered all 53 records with framed styled text. Checked navigation-only 127/129, Windows title 163 and bodies 802/865, including the picture after text on 160 | Local, information_card | info |
| Absent illustrations | C E-illustrations, records.log | done — loaded 18 Windows SHARED monochrome pictures 151,161–169,171,211,212,430,570,860,875,877. Checked 212 on card 160 | Local | info |
| Picture buttons Back, Previous, Top | ProcInfoEvent, H522–524 | done — 16-slot ring, tested Previous, subject and Top, traversed authored picture targets. Target 2 on navigation-only cards has no card record and reports that error | Local | info |
| Definitions | ProcInfoEvent, PopUpInfoWindow | done — styled glossary spans and negative picture targets, half-width popup anchored above or below, tested press and release | Local | info |

## Help, keyboard and pointer

| Action | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| WinHelp contents, glossary, strategies and credits | H256, X help.topics, ProcMenu | done — rendered 339 topics, flowing paragraphs with bold runs, H534 centring, Contents, Back, links and scroll | Local, read_winhelp | help |
| Illustrations and tabbed diagrams | H bm17–65, C Win-help | done — decoded all 66 bm streams with their palettes, checked ant plates, ribbon and command art and H501 score columns | Local | help |
| Search, browse and popup links | X help, SIMANT.HLP keywords, HelpTopic | done — search over 128 keywords and 196 references, authored previous/next chain and popup plates. Tested Glossary lookup and worker popup | Local | help |
| Right button, Shift+F1, Delete, Escape | MAINWNDPROC, HelpKeyDown, Δ DoWinHelp | done — right-click, Shift+F1 and Delete arm or disarm context mode, Escape cancels. Tested with dummy video | Local | help |
| Menu help for Events and Messages | H64820–21, SHARED/6/0, ProcMenu | done — tested FD34 Messages and FD35 Events against numeric contexts, preserving the original order | Local | help |
| Click for context or select menu while armed | DoEvent, DoMenuEntry, ProcMenuHelp | done — Edit 4, Map/Yard 102 hex, History buttons, both ribbon banks with remaps, FD48 bookmarks and FDxx menus. Tested series and menus, captured bookmark Help | Local | help |
| Yellow, spider and queen context | YellowHelp, H65792/131328/196864 | done — numeric YellowHelp priority spider, new queen, yellow ant. Captured yellow and founder topics | player, individual | help |
| Heading mnemonics | SHARED/6/0, InitMenu | done — Alt+F/W/V/O/S and printed item mnemonics parsed by systemMenu | Local | menu |
| Ctrl+F4 or keypad minus · FDA0 | RC, MAINWNDPROC | done — closes the front child, Ctrl+keypad minus aliases it | Local | desktop |
| Ctrl+Space · FDA1 | RC, MAINWNDPROC | done — opens front child system menu with availability, pointer and keyboard selection | Local | desktop |
| Ctrl+F6 or keypad plus · FDA2 | RC, DoNextWindow | done — cycles open children, Ctrl+keypad plus aliases it | Local | desktop |
| Ctrl+P · FDA3 | RC, MAINWNDPROC | done — move with arrows, Enter commits and Esc cancels. Persisted position tested | Local | desktop |
| Ctrl+A · FDA4 | RC, MAINWNDPROC | done — RC lines 73 and 108 assign the same chord. Use earlier FD06 Save As. Size remains available on the child menu. | Local | desktop |
| Ctrl+Z · FDA5 | RC, MAINWNDPROC | done — Edit maximize and restore tested | Local | desktop |
| Ctrl+Up/Down/Left/Right · FDA6–9 | RC, DoEditScroll | done — held key repeat pans by one cell per arrow event. All four directions exercised | Local | camera |
| Ctrl+U · FDAA | RC, MAINWNDPROC | done — reserved no-op | Local | input |
| Ctrl+V · FDAB | RC, MAINWNDPROC | done — exercised the version and title from MAINWNDPROC | Local | dialogs |
| Ctrl+F · FDAC | RC, MAINWNDPROC | done — Tested no capture, W24 and the tool palette. Traced transient menus, Mini Map, drag and placement release before the question. Focus loss clears capture. | Local | dialogs |
| Bare arrows | DoKeyDown | done — moves the pointer eight artwork pixels per key with bounds and hover update. Desktop checks both axes | Local | input |
| Insert and Space | DoKeyDown, DoEvent | done — simulate pointer press and release with 50 ms ribbon feedback. Checked Pause and Unpause under pointer | Local | input |
| Backspace, Shift+Backspace | YellowCommandKey | done — Stop while moving, centre idle actor, Shift requests GotoMyAnt | Stop, player, spider | input |
| Home | YellowCommandKey, GotoMyAnt | done — acknowledgment 15 then GotoMyAnt including Experimental rejection | individual | input |
| 0 through 4, main and keypad | YellowCommandKey | done — main and keypad route alarm, ant recruitment, queen and spider alternatives, half and all release. Shift speed aliases retained | SetAlarm, Recruit, Release, QueenDropOrLift, FoundNest, SelectTarget, ToggleSpider | input |
| Ctrl+2 or Ctrl+keypad 2 | YellowCommandKey | done — both bindings dispatch RecruitCount::all, follower count checked after release and recruit | RecruitCount::all | orders |
| X | YellowCommandKey | done — body targeting and transfer to spider exercised | SelectTarget | orders |
| Tab+J | YellowCommandKey | done — Tab+J routes to laser toggle. Directed SpiderScan test checks the origin survives subsequent movement | ToggleSpider laser | orders |
| Four-letter rolling input, Enter reset | DoKeyDown, CheatKeys, data_07_cheats | done — DoKeyDown case-sensitive rolling buffer, Enter reset, original codes 0-22 in table order. Desktop checks just and X priority | SpecialAction red_queen_stock through colony_health_toggle | input |
| data, serv, clie | CheatKeys 23–25, D13 | retired — D13 excludes database, DDE and NetBIOS connections. | Excluded | input |
| RC R00 HELPCURSOR | HelpKeyDown, SetHelpCursor | done — RT_CURSOR 1 matches R00.CUR, decoded hotspot and AND/XOR planes. Host cursor installation traced only under dummy video | Local | help |
| RC R01–07 MAG, ROCK, DIG, ANT, FOOD, DROP, SPRAY CURSOR | SetFancyCursor, LoadFancyCursor | done — R01 to R07 masks and hotspots from SIMANTW.EXE on foreground Edit or Shift+Map. Dummy-rendered cursor inspected | type | experiment |
| Busy and restore | MAINWNDPROC, SetSimCursor | done — Busy cursor during resize, game creation, listing and save/load and on deactivation. Host loop restores arrow, Help or tool cursor. | Local | main |
| Tracking, disabled and pressed feedback | win_DoProxMenu, win_SetObjSelectedState, DoKeyDown | done — W36 slide selection, outside cancellation, disabled controls and pressed or 50 ms activation feedback on pictures, ordinary controls and captions. Captured Manual outside the ribbon. | can | paint |

## Files, dialog templates and system messages

| Trigger and template | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| Common Open/Save dialogs | FileSelect with COMMDLG.DLL | done — Traced Win32 native filter, extension, return path and cancellation. Dummy video exercises the fallback only. | Local | files |
| OPEN fallback Load Ant Hill, 150×110 | RC OPEN, FileSelect → OPENDLG | done — Measured RC equivalent. Directory and file selection, editing, double-click, scrolling with arrows, keyboard and wheel, position indicator and cancellation. | Engine::load | files |
| SAVEAS fallback Save As, 150×120 | RC SAVEAS, FileSelect → SAVEASDLG | done — Same scrolling list as Open, with UTF-8 editing, path selection, extension and overwrite confirmation. | save | files |
| Empty filename in either fallback | OPENDLG, SAVEASDLG | done — Open and Save share the empty-name alert and return to the edit control | Local | files |
| Replace existing name | FileSelect | done — displays the filename. Tested No, traced Yes and Cancel and direct subsequent Save | save | dialogs |
| Save current ant hill before Load or Quit | LoadGame, MenuQuit, DoMenuEntry | done — separate Load and Quit captions and guards. Tested Yes with cancelled Save As, No, Cancel and New | save, state | dialogs |
| Load success, current file and title | LoadGame, DoLoadInitializations, SetEditWinTitle, Δ load-state | done — Traced layout, camera and transient reset. Desktop bounds are profile data. Full Game loaded paused, resumed and matched the unsaved continuation after 620 steps. | Engine::load, state | files |
| DOS import and Windows save compatibility | Δ save-records, LoadGame | partial — DOS import advanced from 658 to 659. Native save and reload tested. Does a Windows-authored file encode the six OptionStates words at offset 47962 and subsequent flags as import_dos expects? Need a fixture for tu_antedit_8E56 LoadGame before DoLoadInitializations. See engine.md, DOS import. | simant_import, Engine::load | files |
| Load tutorial basename special case | LoadGame, Δ tutorial-file | done — mixed-case Tutorial.Ant generates populated Full without reading a file. Tested separately from lesson mode | Engine::practice_colonies, G4 | files |
| Save to previous path, new path and success box | SaveGame | done — tested new and previous paths with filename and success message | save | files |
| Insufficient disk space | SaveGame | done — Traced available space guard against 125% of native bytes. No live disk exhaustion test. Legacy integer overflow retired. | Local | files |
| Open/create/write errno and failed read | LoadGame, SaveGame → Error | done — Separate open, read, create and write errors. Missing and invalid paths tested. Traced write and close failure cleanup before rename. No physical short write induced. | load result, save | files |
| Installation, usage, memory and configuration | WINMAIN → PopMsg, IBMInitStuff, ReadConfig | done — Usage, asset paths and invalid profile reported. No Win16 installer or segmented memory requirement. | Local | main |
| Low memory, pause and termination | MAINWNDPROC, RallocFindMem → PopMsg | retired — RallocFindMem is the legacy allocator recovery path. No matching heap or Win16 memory limit in the product. Process allocation failures reach the fatal host handler. | Local | main |
| Internal dialog errors | DialogClearWaitInit, DialogWaitInit | retired — M10 DialogWaitInit and DialogClearWaitInit guard depth eight. DialogDone clamps underflow. The product queues notices and has no nested wait index. | Local | dialogs |
| Internal animation errors | hanim_RemoveAnimObject, hanim_SetObjectPos | retired — M69 guards a failed hanim_FindObject. M88 resets removed IDs to -1. The frontend draws current objects directly and owns no mutable animation handles. | Local | dialogs |
| General messages and fatal errors | PopMsg, Error, Punt | done — In-client message and error boxes. Startup exceptions go to stderr and an SDL error box on interactive video only. | Local | dialogs |
| Menu, bitmap, resource and window failures | IBMInitStuff, LoadMonoPats, win_ObjAddr, win_LoadWindow, win_LoadAllWindows, win_SetObjBitmap, win_SetButtonBitmaps → Punt | done — Validates menus, prompts, W34-36, offsets and bitmap IDs. Win16 pattern and pointer diagnostics have no resource counterpart. | Local | assets |
| Drawing failures | MakeBalloon, win_PrintStyleTextInRect, map_render_immediate, anim_lock_render_buffers, hanim_HideObject, hanim_ShowObject → Punt | done — Checks RGBA sizes and texture calls. Text is measured dynamically. No DOS buffer lock or hidden object list. | Local | paint |
| Pack and file failures | DBRecall, DBPack, OpenDB, DosPunt → Punt | done — Reader reports path and record errors. Mutable DBPack, temporary packing and DOS file limits retired. | Local | assets |
| Index and cache failures | OpenIndex, DeleteCurrentIndex, AddIndex, DeleteIndex, ch_AddEntry, ch_DumpOldest → Punt | retired — No writable resource index or cache ageing on the read-only path. | Local | assets |
| Database access failures | db_SetDataBase, db_LoadObject, db_PurgeObject, db_PurgeHandle, db_ReleaseObject, db_UnhookObject, db_ReplaceObject, db_SaveObject → Punt | done — Reports missing files and resource IDs. No manual purge or handle-release cache. | Local | assets |
| Database and network errors | CheatKeys 23/24/25 | retired — D13 excludes database, server and client operations and their errors. | Excluded | dialogs |


## Tutorial

T means Windows Feedback → RunTutor → GiveLesson and LessonDone, X tutorial.lists and C.
Numbers below identify the Windows text list and optional picture. Read each goal as
GameState.tutorial progress plus LessonGiven, with LessonAction for UI gestures. See
[lessons.cpp](../core/src/lessons.cpp) for the corresponding DOS predicates. “Move” tests
a change of x + y. Poll every eighth call, wrap after 1024, reissue after more than 15
unsuccessful polls and passing TimeTemp. Even introductory cards force W30 before proceeding.
Game flow captures in build/frontend/flow use directed saves for each card, including
both branches of lesson 55. They verify the forced W30 presentation separately from
the listed objective checks. The continuous test starts a new Tutorial, checks the
lesson number and actual W30 text at each stop through 56, then verifies exit.
GiveLesson issues 44 in the same poll as 43, so there is no separate W30 for 43.
LessonAction carries the latest sampled condition through the poll. Recenter and
population inspection remain latched gestures.

| Lesson and Windows test | Source and material | State | Goal | Area |
|---|---|---|---|---|
| 1 Welcome | T 11000 | done — frontend_flow stopped for Welcome before further steps | advance | tutorial |
| 2 Yellow ant | T 11002 + 17000 | done — captured the yellow ant above the Windows introduction | advance | tutorial |
| 3 Dig more than two and stop | T 11004 | done — captured Windows black dirt wording and traced dug threshold | dig_and_stop | tutorial |
| 4 Dig more than ten more and stop | T 11006 | done — captured W30 with Windows lines and traced dig and stop | dig_and_stop | tutorial |
| 5 Go outside | T 11008 + 17001 | done — captured W30 with Windows lines and illustration and traced reach surface | reach_surface | tutorial |
| 6 Surface | T 11010 | done — captured W30 with Windows lines and traced advance | advance | tutorial |
| 7 Move, stop, wait past 600 ticks | T 11012 | done — captured W30 with Windows lines and traced move and wait | move_and_wait | tutorial |
| 8 Recenter | T 11014 | done — traced recenter marker from focusPlayer | center_player | tutorial |
| 9 Scroll or wait past 600 ticks | T 11016 | done — captured arrow and thumb instructions and checked scroll sum or deadline | scroll_or_wait | tutorial |
| 10 Map in front | T 11018 | done — checked W1 foreground at poll, excluding Yard | focus_map | tutorial |
| 11 Map overview | T 11020 + 17014 | done — Captured the surviving MWINNT 17014 lettering with yellow player and green food on Map brown. D30 colour treatment. No matching WINGANT colour record. | advance | tutorial |
| 12 Edit in front | T 11022 | done — checked Edit foreground at poll without requiring a second gesture | focus_local | tutorial |
| 13 Surface terrain above 0x47 | T 11024 + 17002 | done — captured W30 with Windows lines and illustration and traced reach food | reach_food | tutorial |
| 14 Eat from health 8 to above 90 | T 11026 + 17002 | done — captured W30 with Windows lines and illustration and traced health above 90 | health_above_90 | tutorial |
| 15 Restored health | T 11028 | done — captured W30 with Windows lines and traced advance | advance | tutorial |
| 16 Take food | T 11030 | done — captured W30 with Windows lines and traced carry food | carry_food | tutorial |
| 17 Eating and set point | T 11032 + 17013 | done — captured shortened Windows explanation | advance | tutorial |
| 18 Go home | T 11034 + 17003 | done — captured W30 with Windows lines and illustration and traced enter black nest | enter_black_nest | tutorial |
| 19 Drop food | T 11036 | done — captured W30 with Windows lines and traced empty worker | empty_worker | tutorial |
| 20 Outside again | T 11038 | done — captured W30 with Windows lines and traced reach surface | reach_surface | tutorial |
| 21 Take rock | T 11040 + 17004 | done — captured W30 with Windows lines and illustration and traced carry pebble | carry_pebble | tutorial |
| 22 Drop rock | T 11042 | done — captured W30 with Windows lines and traced empty worker | empty_worker | tutorial |
| 23 Pebble walls, add 10 black ants | T 11044 | done — captured W30 with Windows lines and traced advance | advance | tutorial |
| 24 Recruit ten, count above one | T 11046 | done — captured W30 with Windows lines and traced two followers | two_followers | tutorial |
| 25 Recruited ants | T 11048 | done — captured W30 with Windows lines and traced advance | advance | tutorial |
| 26 Followers, move, stop and wait past 600 | T 11050 | done — captured W30 with Windows lines and traced move and wait | move_and_wait | tutorial |
| 27 Move, stop with alarm on | T 11052 | done — captured W30 with Windows lines and traced move leaving alarm | move_leaving_alarm | tutorial |
| 28 Alarm scent | T 11054 | done — captured W30 with Windows lines and traced advance | advance | tutorial |
| 29 Exchange introduction | T 11056 | done — captured W30 with Windows lines and traced advance | advance | tutorial |
| 30 Exchange, clear alarm | T 11058 | done — captured W30 with Windows lines and traced exchange lives | exchange_lives | tutorial |
| 31 New body | T 11060 | done — captured W30 with Windows lines and traced advance | advance | tutorial |
| 32 Map in front again | T 11062 | done — checked W1 foreground at poll | focus_map | tutorial |
| 33 See Yard, MapPlane 0 | T 11064 + 17005 | done — captured upper-left instructions and traced both routes to MapPlane 0 | view_yard | tutorial |
| 34 Current patch | T 11066 | done — captured W30 with Windows lines and traced advance | advance | tutorial |
| 35 Reproduction | T 11068 | done — captured W30 with Windows lines and traced advance | advance | tutorial |
| 36 House mode 1 | T 11070 + 17006 | done — captured upper-left instruction and checked House mode | view_house | tutorial |
| 37 Drive people out | T 11072 | done — captured W30 with Windows lines and traced advance | advance | tutorial |
| 38 Patch surface, MapPlane 1 | T 11074 + 17007 | done — captured upper-left instruction and checked surface plane outside Yard | view_surface | tutorial |
| 39 Behavior in front | T 11076 + 17008 | done — captured Windows control and menu directions and checked foreground | focus_behavior | tutorial |
| 40 Behavior panel | T 11078 + 17008 | done — captured W30 with Windows lines and illustration and traced advance | advance | tutorial |
| 41 Change sum of first two levels | T 11080 + 17008 | done — captured W30 with Windows lines and illustration and traced change behavior | change_behavior | tutorial |
| 42 Return to Map | T 11082 | done — tested leaving Map before the poll and returning for the next poll | focus_map | tutorial |
| 43 Empty list, skip into next case | T 11084 | done — tested immediate skip to 44 with zero waits, including reload. See G5 | advance to 44, G5 | tutorial |
| 44 Help buttons | T 11086 + 17009 | done — captured 17009 with Windows Help warning at the skip | advance | tutorial |
| 45 Colony bars | T 11088 + 17010 | done — captured upper-right directions with colony bars | advance | tutorial |
| 46 Population breakdown | T 11090 + 17010 | done — opening population advanced to 47. Removed the History trigger | inspect_population | tutorial |
| 47 Caste in front | T 11092 + 17011 | done — captured Caste and menu directions after population | focus_caste | tutorial |
| 48 Caste panel | T 11094 + 17011 | done — captured W30 with Windows lines and illustration and traced advance | advance | tutorial |
| 49 Edit in front, add 80 black, clear 2048 alarm bytes | T 11096 | done — checked Edit foreground and traced additions and alarm reset | focus_local | tutorial |
| 50 Center on yellow ant | T 11098 + 17012 | done — captured Windows alternatives and traced recenter marker | center_player | tutorial |
| 51 Attack reds | T 11100 | done — captured W30 with Windows lines and traced advance | advance | tutorial |
| 52 Recruit fifty, count above forty | T 11102 | done — captured key 2 guidance and traced follower threshold | forty_one_followers | tutorial |
| 53 Ready | T 11104 | done — captured W30 with Windows lines and traced advance | advance | tutorial |
| 54 Enter red or black nest, set branch | T 11106 | done — traced branch selection on black and red nest entry | enter_either_nest | tutorial |
| 55a Entered red nest | T 11108 | done — captured the red-nest attack text using LessonGiven.text | advance | tutorial |
| 55b Attack failed in black nest | T 11110 | done — captured black-nest failure with 11110 using LessonGiven.text | advance | tutorial |
| 56 Finish, strategy guide | T 11112 | done — captured Windows ribbon Help instruction | advance | tutorial |

## Prompts, pictures, events and endings

Lists 1010 and 1020 are zero-based prompts and advice. N references X notice_ids and
[events.hpp](../engine/include/simant/events.hpp). For each N row with a generic picture,
Game::refresh queues each picture ahead of decisions, preserving the original lines.
The simulation stops until dismissal or timeout. W26 sequences are separate from W30.
The scripted Full win and loss, meal, spider, ant lion and replay checks use directed
saves at 1280×720, 1920×1080 and 3840×2160 with dummy video and audio.

| Template, trigger and content | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| W31 About, 3000/3001 | AboutDialog, X 1700 | done — captured 3000/3001 and clipped scroll. Traced both holds, 72 entries and return to previous pause state | Local | dialogs |
| Pause and resume, 1010.0–2 | SetPause, SetMenuEntries | done — SetMenuEntries uses menu captions independently of 1010.0/1. Persistent pause uses 1010.2 | Pause | ribbons |
| Exchange 3 and spider chase 17 | SetPause, StartLifeTransfer, X | done — Windows 3 or 17 follows paused selection and restores the default on exit. X toggling checked in desktop script | player.selection | ribbons |
| Red nest 4, fed 11, donation 12, brood 13 | X, PromptKey, D simulation/life_tiles.c | done — original Windows list offsets with Prompt.duration_ticks through EditMessage | Prompt | game |
| Mate 5/6 and Full-only 15–16 | X, RibbonToolsMenu, YardArea, H543 | done — Windows timed messages and refusal effect routed through both ribbons | MatingFlight, can | ribbons |
| Placement 7–10, no colony 19 and choose 20 | X, PlaceQueenInYard, SpecialXfer | done — exercised stock exhaustion, repeat placement, invalid target and empty colony. Verified 7–10, 19 and 20 in W25.22 | PlaceQueen, Relocate, can | property |
| Continue 14, click to continue 18, empty 26 | X 1010, ScoreDialog | done — Continue is W4.5 and W24.12. No WindPromptStrs reference to 18 or 26 found in the recovered Windows call sites. No additional prompt scheduled. | Local | dialogs |
| Dig refusal 21–22 | ExpDig, X | done — SHARED 1010.21 shortened text and .22, 180 and 120 Mac ticks. Captured surface Fill and waited 3300 ms | DigRefused | experiment |
| Advice 1020.0–4 | Feedback, EditMessage | done — urgent overrides occupied prompt, others respect Messages and existing text. 120 ticks scaled by 3/2, common map and Yard expiry | Advice, settings.advice | game |
| Attack warning 1020.5 | StartAttack, EditMessage | done — mode 0 respects Messages and occupied prompt, duration 120 ticks | ColonyAttack | game |
| W30 forced and optional | PictStrnDialog → PictureDialog | done — Centred text and picture, modal stop, outside rejection and 15-unit wait. Focus loss freezes the wait. Releases need a new press for each card. | Picture, settings.pictures | dialogs |
| N10000 Full only, 10002 population low, 10004 no colony | XferPatch | done — captured Full-only refusal and traced the other two Transfer admission results to separate forced W30 lists | can(Transfer) | dialogs |
| N10006 Yard, 10007 House | XferPatch | done — traced optional destination events through the picture queue before normal input resumes | Picture, Transferred | dialogs |
| N10010 black queen dead, 10011 defeated by reds | CountAnts | done — forced Picture events remain separate before Result. Verified ordered dismissal in frontend_play | Picture, Result | dialogs |
| N10012 red queen dead, 10013 defeated reds | CountAnts | done — same ordered capture for red losses. Tested multiple messages before payoff | Picture, Result | dialogs |
| N10015 black and 10016 red queen starvation | SimQueenB, SimQueenR | done — captured starvation ahead of the loss explanation. Both colours use the forced queue | Picture | dialogs |
| N10020 worthless money | CheatKeys FUND | done — Shift+FUND reaches Special action 3 through rolling input and queues Picture | Special, Picture | input |
| N10022 riddle and 10024 Elvis | CheatKeys, MysteryButton | done — Ctrl+E then typed JOKE. Checked 10022 across focus loss and 10024 on dismissal. | Special, Picture | dialogs |
| N10026 ants and 10028 madness | YellowDeath, Events on | done — traced both Events-gated notices to W30. Spider has a separate W26 path | Death, Picture | dialogs |
| N10030 initiated fight lost and 10032 enemy attack, 9156 | YellowDeath | done — Separate picture and text with 9156. Six rolls precede W30. Captured the initiated loss and its notice. | Death, Picture | dialogs |
| N10034 foot 9155, 10036 mower 9152 | YellowDeath | done — M6 YellowDeath cases 5 and 6 queue the death song then the optional notice on the impact step. Edit and Property read the same step, with simulation stopped for W30. | Death, Picture | dialogs |
| N10038 drowned 9150, 10040 starved 9154 | YellowDeath | done — traced illustrations and mandatory hold through W30 | Death, Picture | dialogs |
| N10042 spray 9151, 10045 electrocuted 9156 | YellowDeath | done — Spray uses the pre-death neighbourhood. M6 case 10 runs 32 shock effects and poses before the optional notice. | Death, Picture | dialogs |
| 10044 ant lion | X notice_ids, LionDialog | done — M6 YellowDeath case 2 calls LionDialog when events are enabled. No PictStrnDialog call with 10044 (0x273c) found. | Predator | dialogs |
| N10046 spider and 10050 ant lion killed | MoveSpider, DoAntLions | done — traced optional kill pictures and Events gate | Picture | dialogs |
| W26 spider kills player, N10047 drained or 10048 venom | YellowDeath → SpiderDialog, C F-dialogs | done — captured 12000 and AnTab overlay at (46,77), followed by a forced choice of 10047 or 10048 before relocation | Predator, local presentation choice | dialogs |
| W26 ant lion kills player | YellowDeath → LionDialog | done — captured effect delay and 9200–3 at both offsets. Traced 30 and 300 deadlines and alternate effects | Predator | dialogs |
| W26 eating | EatMyFood → YellowDialog | done — captured 9110 and 9111 at (72,62) after 45. Tested Events off and traced second delay | Meal, settings.pictures | dialogs |
| W26 killed, reborn or worker 1010.23–25 | YellowDeath, YellowBirth → YellowDialog | done — Prompts, colour guard, 9100/9101 and waits. Clear the held press at each transition and discard unmatched releases. | Notice, Birth | dialogs |
| N10059 existing ant | YellowDeath | done — separate forced W30 before the following birth notice | Picture, Birth | dialogs |
| N10058 choose another colony | YellowDeath → SpecialXfer | done — captured mandatory text over Strategic, dismissed it and retried before choosing a live site | Picture, Decision.relocation | property |
| N10052 last red colony gone, 10055 take house next | SimColonies | done — captured last-colony notice before congratulations and traced the separate House prompt | Picture, yard | dialogs |
| N10054 evict occupants above 24 house colonies, 10053 eliminate remaining reds | SimColonies | done — Separate forced victory stops and independent sound barriers. Property draws the sale sign. | Picture, evicted | dialogs |
| N10056 no breeders left | YellowDeath, SimColonies | done — captured explanation before loss and replay | Picture, Result | dialogs |
| N10057 eviction and no reds | SimColonies | done — captured congratulations before payoff | Picture, Payoff | dialogs |
| W26 Full victory and special payoff | DrawSimPayoff, C F-sequences | done — Exterior, lead, six positions and tail captured. Standalone path traced. Dummy playback verifies the second song on completion. | Payoff, Decision.payoff, Acknowledge | dialogs |
| W4 end on win or loss, 16100 | EndGameDialog, win_DrawEndGameWindow, X 1900 | done — captured Full win and loss with scenario, score and rating. Traced four thresholds, Full scaling and loss offset in observations.cpp | Result, statistics, type | dialogs |
| W4.1 release to New Game or exit | EndGameDialog → NewGame, frontend_play | done — both W4 picture releases return to W2. Tested replay into Experimental and traced second song and exit on Cancel | Decision.result, Acknowledge, NewGame | dialogs |

## Sound, music and speech

A refers to S/audio/model.json requests by caller, compared with the named Windows procedures.
Numbers are logical cue IDs. For dispatch rows, **done** covers the request from core through
Game::audioRequests to Mixer::dispatch. The SDL mono U8 pump runs at 5576 Hz. Audible balance,
overlap and platform timing remain unverified. D12 keeps presentation choices independent of
simulation randomness. Speech here means written balloons. The Windows Silly switch controls
these. There is no separate spoken narration switch in the menu.

| Cue | Source | State | Engine or observation | Area |
|---|---|---|---|---|
| Driver, volume, priority, rate and completion | Δ sound-and-clock, myBeginSong, myBeginSound | done — tu_gr_768C_7712 plays one replaceable U8 mono wave at 4096 Hz, ignores pitch and priority and returns 1 for mySoundIsDone. SDL clears the old stream. M70 song completion uses the sequencer. Device latency and MIDI balance unmeasured. | take_audio | sound |
| Deactivate, stop and restore on activate | MAINWNDPROC, Δ sound-and-clock | done — dummy log checks duplicate focus loss, stop, suppression and restoration without restarting music | Local, settings | sound |
| 10001 introduction and New | ShowIntro, ProcMenu | done — checked startup playback and logged New | settings.music | sound |
| 10003–5 recurring ant themes | TryAntTheme, A | done — traced core cycle through the song queue | take_audio | sound |
| 11002 transfer, 11003 placement and relocation | XferPatch, PlaceQueenInYard, SpecialXfer | done — traced successful transfers, placement and relocation through the song queue | take_audio | sound |
| 11003 leave experiment, 11006 exchange | A, RibbonToolsMenu, ExchangeLives | done — traced successful switches through the song queue | take_audio | sound |
| 11013/14/15 recruit 5/10/all, 11016/17 release half/all | YellowCommand | done — logged all five keyboard commands including Ctrl+2 | Recruit, Release, take_audio | sound |
| 11018 attack, 11020/21 black/red queen death | StartAttack, CountAnts | done — traced attack and queen death requests to song dispatch | take_audio | sound |
| 20000 initial, 20001 birth, 11005 replacement | YellowBirth | done — logged Full founding, 20000 then 28 after completion, 49 and 20001 after 39 ticks. Replacement uses the same brood phases and 11005 | BirthSong, take_audio | sound |
| 20007–11 death variations | YellowDeath | done — traced all five engine song choices after Predator, logged the spider and lion holds separately. W26 visual sync unverified | Death, take_audio | sound |
| 20002 reds gone, 20003 eviction, 20005 victory | SimColonies | done — One barrier per W30, including multiple notices before a decision. Directed test releases the first cue while holding the next until its own dismissal. | take_audio, Picture | sound |
| 20003 then 20004 on song completion | DrawSimPayoff | done — dummy sequencer logged 20003 at tick 299 and 20004 on completion at 427, once each | Payoff, settings.music | sound |
| 10010 loss or 10008 win then 10003/4 once | EndGameDialog | done — logged both results through completion and one follow-up theme each | Result, settings.music | sound |
| 1 reject, 2 accept, 15 command | A, YellowCommand, ExchangeLives, SetAlarmDropState, ProcYardEvent | done — logged command refusal, Home, empty bookmark, disabled Mate and Place clicks and out-of-bounds placement. Traced targeting, experiment tools and special command feedback | can, take_audio | sound |
| 17 black dig, 18 red dig and entrance, 19 dig | DoDigInB, DoDigInR, SetLife, ExpDig | done — traced dig and entrance requests, logged 19 during Full founding | take_audio | sound |
| 28 egg/birth/ant, 29 food, 30 rock and pit | A, YellowBirth, ExpAddAnt, ExpAddFood, DoAntLions | done — traced action requests and logged 28 before brood phases | take_audio | sound |
| 44 eat and 10 food or wall | EatMyFood, MoveSpider, DropWall | done — traced food and wall requests, tested cycle reset, Silly gate and half chance for 10 | Meal, SpiderMealCycle, take_audio | sound |
| 32 scatter/add and 40 remove wall, 27 scent, 9 kill | AddFood, ExpAddFood, DropWall, ExpIncSmell, ExpKillAnts | done — traced add, wall and scent requests, logged all eight ExpKillAnts calls without a spray alert | take_audio | sound |
| 41 rain and alarm command | DoWater, YellowCommand | done — traced rain and alarm requests | take_audio | sound |
| 47 spider moving and 44 eating | MoveSpider | done — traced movement and eating to the single wave path. Windows multimedia ignores rate and priority arguments | take_audio | sound |
| 55 spider laser | DoLaserFire | done — logged 55 on LaserHit and suppressed it when inactive or muted. Edit animation tracked separately | LaserHit | sound |
| 13 cat, 21/22/23 bark, 35 foot, 9 spray | SimCat, MakeBark, FootFall, SimKidInside | done — traced Yard and House guard on cat and dog only, foot and spray pass through in order | take_audio, environment | sound |
| 7 bird raid and 14 cat jump | SimBird, SimCat | done — logged raid coin flip and jump in property views, suppressed in Patch and strategic views | activity changes, take_transitions | sound |
| 24 indoor action and 36 mower | SimKidInside, DrawMower | done — tested both doorway routes and frame guards, logged 24 in both views and 36 on running unpaused redraw | DoorMovement, environment.pushing_mower | sound |
| 49 birth and 37/49 animated fight | YellowBirth, AnimYellowFight | done — logged birth 49 and all 32 shock frames. Six seeded fight rolls with intervening facing draws yielded 37 at ticks 1, 4, 7 and 10 | take_audio, Fight | sound |
| 38 trap then 37 on odd frames | LionDialog, DoAntLions | done — logged 38 then five 37s on odd frames before tick 100 and silence with pictures disabled | Predator | sound |
| 42 first bite and 45 follow-up or spider loop | YellowDialog, SpiderDialog | done — logged 42 followed by 45 after 15 ticks and 45 every fourth spider frame until interrupted | Meal, Predator | sound |
| Reverse 32, lists 0/1 and section 38 | MysteryButton, CheatKeys, DoAntLions, myBeginSoundReverse, myBeginSoundList, myBeginSoundSection | done — traced MysteryButton and CheatKeys through unchanged 32, no calls added for the empty Windows list and section handlers | Special, take_audio | sound |
| Balloon layout and suppression | DrawCurBalloons, AddMsgBalloon, BalloonIsVisible, MakeBalloon, DrawBalloons, C F-speech | done — tested first visible, retained speaker, plane, three-row clearance, pause and scent. sound.py matched mask, tail and text pixel for pixel at 720p, 1080p and 2160p | settings.chatter, Event.place | sound |
| 1200 boy | SendBoyMsg, DrawSimKid | done — traced the 300 Mac-tick deadline, pose visibility and character-relative origin. Captured indoor and mower speech, compared 1200/4 including text and tail pixel by pixel | HumanMessage, environment.speech | property |
| 1210 spider | DrawSpider | done — traced five lines per mode, 180 + rand64 half chance and 30 + rand32 reset. Captured 1210.0 at all three scales | spider, individual | sound |
| 1220 black and 1230 red | DrawCurBalloons | done — tested independent black and red rolls with two seeds, strict 60 + rand32 deadline and line cycling | Fight | sound |
| 1240 egg | DrawCurBalloons | done — traced 170 + rand32 and independent index, tested quarter-chance rejection | EggChatter | sound |
| 1250 queen | DrawCurBalloons | done — traced 180 + rand32, quarter chance and shared position fallback, tested independent queen line | QueenChatter | sound |
| 1260 rest | DrawCurBalloons | done — traced 120 + rand64, half chance and shared position fallback, tested rest line | Resting | sound |

## ENGINE GAP register

These are requirements for parity, pending engine review under D12 and D13. They are
not simulation changes in this move. The Windows-only cases need a decision before
changing a tested DOS rule. No renderer needs writable simulation state.

* **G1 — Yard actions and phase.** Done. [Environment::motion](../engine/include/simant/state.hpp)
  reports the human task, route and progress, dog direction and actual motion origins
  and phases for the human, dog, cat and bird. [DoorMovement](../engine/include/simant/events.hpp)
  preserves all four SimKidInside transitions across batched steps. [Directed checks](../tests/engine/test_identity.cpp)
  cover the planted foot, hidden interval, gaits, crossings, departures and reload.
  Offsets, art, sound 24/36, balloon, rain and swarm drawing remain in the frontend.
* **G2 — Full graph history.** Done. [Engine::statistics](../engine/src/state.cpp)
  exposes all 64 retained_history samples from HistStart in drawHistGraph order.
  The existing history interval still covers HistCnt (at most 63) for scaling and
  scoring. [test_engine](../tests/engine/test_engine.cpp) checks initial padding,
  wrap after 70 updates, observation purity and save/load order.
* **G3 — Warning threshold zero, resolved.** PointInRect includes the left edge.
  After win_Recalc and win_GetObjRect, W34.34/35 and W35.31/32 have the same
  horizontal range [566,630) in ribbon pixels. ProcMapRibbonEvent tests the P
  rectangles and calls DoHealthSetY and DoWarnSetB with 231F/2320 hex, as on Y.
  [SetWarning](../engine/include/simant/commands.hpp) accepts 0–100 for both subjects.
  [client](../tests/engine/client.cpp) round-trips both zeros through a save.
  [desktop](../app/tests/desktop.txt) exercises left-edge zero on P and midpoint 50 on Y.
* **G4 — Generated tutorial file.** Done. LoadGame recognizes MiscStrs[0] without
  reading a save. Engine::practice_colonies uses generate_tutorial, resets the
  warnings and stores and reseeds simulation. tutorial_boundaries checks 30 sites,
  seed and reload. frontend_flow covers mixed-case input and separate guided lessons.
* **G5 — Exact lesson 43 timing.** Done. GiveLesson advances directly to 44 in
  the same poll. tutorial_boundaries checks the last sampled condition at 42,
  reload before the skip, the single 11086 event with illustration 17009, zero
  waits and progression to 45 without a Help action.

## Parallel work packages

Each row owns its listed files under app/. Agree on declarations, event routing and
test fixture names before parallel edits. Only the desktop owner edits game.hpp,
game.cpp, build files and string tables. Other owners supply their integration needs
to that owner and use separate scripts under tests/. Engine work G1–G5 is a prerequisite
for exact parity in the affected rows and can be reviewed separately.

| Package | Exclusive source files | First acceptance checks |
|---|---|---|
| Desktop, menu and ribbons | main.cpp, game.hpp, game.cpp, desktop.cpp, menu.cpp, ribbons.cpp, input.cpp, paint.cpp, assets.cpp, ui/, strings/, CMakeLists.txt, script.cpp | Window activation, resizing, capture, shortcuts, assignments, bookmarks, health thresholds and option restore at all three sizes |
| Property | property.cpp | Compare an entire walking cycle, indoor exit, dog run, cat jump, mowing, rain, mating, sale, placement and relocation. Capture all four modes including after load |
| Edit, Map and Experimental | camera.cpp, edit.cpp, map.cpp, orders.cpp, experiment.cpp | Follow each body between planes, check scent patterns and threats, scroll, mini-map, held menus and every live tool stroke |
| Panels and reference | controls.cpp, statistics.cpp, info.cpp, help.cpp | Drag and presets, four simultaneous graphs through wrap, all score modes, card links, Help contexts and illustrations |
| Game flow | dialogs.cpp, files.cpp, tutorial.cpp | Test chooser, special and ordinary loads, save failures, tutorial branches, forced and optional pictures, predation, relocation, both endings and replay |
| Sound and speech | sound.cpp | Log cue order with dummy audio, check focus changes, independent speaker timing, visibility by view and completion of the payoff songs |
WINGANT kind 0 records 128 and 129 are metadata. win_LoadAllWindows reads the window, colour and group counts from 128 and six bytes per colour from 129.

