# Windows frontend completion checklist

This is a source audit of the first product frontend under [D29](decisions.md#d29-the-interface-follows-the-windows-edition-with-original-graphics-and-dos-colours-owner-2026-12-14).
See [layout and differences](windows-interface.md) for coordinates and DOS substitutions.
The reference is the colour Windows game with its ribbon enabled. Historical host diagnostics,
debug keys, alternate layouts and D13 exclusions are identified so they do not become implicit requirements.

**379 checks** across the Windows interface. 67 done, 237 partial, 68 missing, 7 not established. Five engine gaps are detailed below.

Count one row per independently reviewable check, including families explicitly enumerated in a row.
**done** means the named operation was traced in product code or exercised in the script.
A working opener gives no credit for the contents of its window. **partial** specifies remaining work.
**missing** means no equivalent was found. **not established** means evidence does not settle a path or match.
The 42 software captures compare the move with the previous build. They cannot establish Windows fidelity.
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
| Five headings File, Window, View, Options, Speed and keyboard navigation | InitMenu, H Menus | partial — Alt immediately opens File, no native menu focus or help dispatch | Local | menu |
| File dividers 02,07, View 25, Speed 42 | SHARED/6/0, InitMenu | done — resource rows and separators | Local | menu |
| 01 About | ProcMenu → AboutDialog | partial — opens static pictures, lacks credits roll | Local | dialogs |
| 03 New · N | ProcMenu, NewGame | partial — extra save question, no new-game music | NewGame | menu |
| 04 Load · L | DoMenuEntry, LoadGame | partial — in-game native-save list only, see files | Engine::load | files |
| 05 Save · S | DoMenuEntry, SaveGame(1) | partial — current name still prompts overwrite | save | files |
| 06 Save As · A | DoMenuEntry, SaveGame(0) | partial — restricted browser and editing | save | files |
| 08 Quit · Q | MenuQuit, MAINWNDPROC | partial — unconditional menu prompt, host close bypasses it | save | files |
| 11 Edit · E | OpenEditWindow | done — raise or reopen child 0 | Local | desktop |
| 12 Map · M | OpenMapYard | done — raise or reopen shared slot 1 | Local | desktop |
| 13 Behavior · B | OpenModeWindow | done — raise or reopen 2 | Local | desktop |
| 14 Caste · C | OpenCasteWindow | done — raise or reopen 3 | Local | desktop |
| 15 History · H | OpenHistoryWindow | done — raise or reopen 4 | Local | desktop |
| 16 Info · I | OpenInfoWindow | done — raise or reopen 5 | Local | desktop |
| 17 Status · T | ProcMenu → ScoreDialog | done — opens score surface | statistics | statistics |
| 18 Help · F1 | ProcMenu, HelpKeyDown | partial — opens first topic, no context mode | Local | help |
| 21 Yard · Y | ProcMenu, SetYardMode(0) | done — selects exterior and raises property | yard | menu |
| 22 House · 5 | ProcMenu, SetYardMode(1) | done — selects cutaway | yard | menu |
| 23 Strategic · 6 | ProcMenu, SetYardMode(2) | done — selects occupation | yard | menu |
| 24 Graphic · 7 | ProcMenu, SetYardMode(3) | done — selects strengths | yard | menu |
| 26 Surface · 8 | SetMapPlane, MakeEditOpen | partial — loses saved surface position | plane(surface) | edit |
| 27 Black Nest · 9 | SetMapPlane, MakeEditOpen | partial — recentres on actor or queen instead of retaining BMapPnt | plane(black_nest) | edit |
| 28 Red Nest · 0 | SetMapPlane, MakeEditOpen | partial — loses RMapPnt | plane(red_nest) | edit |
| 31 AutoTrack · G | SetMenuEntries, H64817 | partial — tracking doubles as preference, forced on by start/body change, cleared by pan | player.body, individual | camera |
| 32 Music · J | ProcMenu, StopSong | partial — checked toggle, Windows stop and activation sequence absent | SetNotification music, take_audio | sound |
| 33 Sound Effects · K | ProcMenu, SetMenuEntries | done — checked effects toggle | SetNotification effects | menu |
| 34 Events | ProcMenu, YellowDialog, PictureDialog | partial — checked toggle, some mandatory and optional sequences absent | SetNotification pictures, Picture.mandatory | dialogs |
| 35 Messages | ProcMenu, Feedback | partial — checked toggle, Yard can retain old advice | SetNotification advice, Advice | ribbons |
| 36 Silly | SetMenuEntries, DrawCurBalloons | partial — checked toggle, incomplete voices and timing | SetNotification chatter | sound |
| 41 Pause / Unpause · Shift+0 | SetPause, Δ pause-and-speed | done — changes caption and pause state, walking exception delegated | Pause, paused | menu |
| 43 Slow · Shift+1 | ProcMenu, MYTIMERFUNC | done — checked speed 0, D14 interval 21 | advance | game |
| 44 Normal · Shift+2 | ProcMenu, MYTIMERFUNC | done — checked speed 1, interval 9 | advance | game |
| 45 Fast · Shift+3 | ProcMenu, MYTIMERFUNC | done — checked speed 2, interval 4 | advance | game |
| 46 Ultra · Shift+4 | ProcMenu, MYTIMERFUNC | done — checked speed 3, interval 1 | advance | game |
| Shift+numpad 0,1,2,3,4 aliases | RC FD41,43–46 | done — explicit keypad conversion | Pause, advance | main |
| Preference defaults and restoration | data_08a_controls OptionStates, WINMAIN, CleanUp | missing — 0/1/1/1/1/0 plus profile overrides for tracking, music, effects, events, messages, Silly and two button banks. No profile round trip | settings + Local | menu |

## Desktop, selection and child windows

| Surface | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| AntRoot, RibbonWindow and client, active child and clipping | InitInstance, MAINWNDPROC, win_Open, win_Close | partial — one host and movable client frames, no child system menus, incomplete occlusion/hit isolation | Local | desktop |
| Default placement, resize and raise | SetDefaultWindows, W0/1/18/19/25, NewGame | partial — opening order approximated by stack, resize retiles and resets saved rectangles | Local | desktop |
| Final USER frame margins and restored offsets | win_offsets, CreateWindow | not established — authored bounds alone cannot establish final rectangles | Local | desktop |
| Minimized game and winner icons | MYTIMERFUNC, RC SIMANT, ANT0–7, BLACKWIN, REDWIN | missing — no running icon cycle or outcome icon | paused, winner | main |
| Existing game activation | WINMAIN → FindWindow(AntRoot) | missing — no previous-instance raise | Local | main |
| W3 title and intro, 2001/2000 | WINMAIN, ShowIntro, W3 | missing — skips captured title, song, 40 tick wait and abort | Local | dialogs |
| Customer identification after intro | WINMAIN → CustomerIDDialog | missing — six-line registration picture dialog, historical installation data | Local | dialogs |
| W2 Select a Game 2500 | DoScenario, H Select A Game Window | partial — chooser present, Enter starts Quick instead of Full, no original capture loop | Local | dialogs |
| 202 Quick | NewGame, H Quick Game | done — illustrated choice starts Quick | NewGame quick | dialogs |
| 203 Full | NewGame, H Full Game | done — choice starts founding queen | NewGame full | dialogs |
| 204 Experimental | NewGame, RibbonToolsMenu | done — starts without player control, tool 0 | NewGame experimental | dialogs |
| 205 Cancel | DoScenario, WINMAIN, EndGameDialog | done — leave startup or return to running game | Local | dialogs |
| 206 Tutorial | NewGame, RunTutor | partial — starts lessons but misses automatic Edit maximization, Windows skip and presentation differ below | NewGame tutorial | tutorial |
| 207 Load | NewGame, LoadGame | partial — cancel/failure does not consistently loop back to chooser during New | Engine::load | files |
| W0 Edit, W1 Map, W25 Yard switch | SetMapPlane, MapToYard, YardToMap | partial — same Map frame reused, world stays visible behind property, previous plane and scroll state not fully restored | plane, yard | desktop |
| W18 Behavior and W19 Caste child chrome | win_Open, W18/19 | partial — fixed artwork sizes, positions reset on resize, see controls | settings | desktop |
| W5 Info, W21 History child chrome | OpenInfoWindow, OpenHistoryWindow | partial — centred defaults, incomplete rectangle preservation and clipping | Local | desktop |
| W22 file, W27 continue, W28 debug, W33 save confirmation | WINGANT/0, D scenario_dialogs and save_load, FileSelect | not established — records present, no separate live Windows opener established. See actual RC and picture paths below | Local | dialogs |

## Ribbon drawings and hit states

P = ProcMapRibbonEvent with W34/14301. Y = ProcYardRibbonEvent with W35/14300.
R = DoUserButton, SetUserButton and DoUserButtonUpdate. All fixed numbers below give the up
picture, alternate = up + 50. See the [crop table](windows-interface.md#ribbon-inventory).
Both strips are 73 units high and swap in one space. W34 and W35 use decimal object numbers below. P2–5 act momentarily. P11–15 select one scent or none. Y3–5 form one selection group. R updates selected state only for functions 5, 7 and 9–13.

| Button or field | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| Swap and backgrounds | WINMAIN, win_Swap, W34.1/35.1 | done — header selects 14301/14300 and reads authored geometry | Local | ribbons |
| P2 Yard 14414 | P, MapToYard | partial — opens exterior even when another Yard mode should return | yard | ribbons |
| P3 Black 14415 | P, ClearMapScentButtons | partial — clears scent, loses last origin | plane | ribbons |
| P4 Red 14416 | P, ClearMapScentButtons | partial — clears scent, loses last origin | plane | ribbons |
| P5 Surface 14417 | P, SetMapPlane | partial — clears scent, loses last origin | plane | ribbons |
| P6 Mini-map 14418 | P, OpenMiniMapWin | partial — wider DOS crop, toggled overlay instead of held locator | plane | map |
| P7 Spider 14419 | P, GotoSpider | partial — centres present spider, dims absent instead of rejection cue | spider, individual | ribbons |
| P8 Help 14420 | P, DoWinHelp | partial — title lookup lacks context and Windows LessonTemp write | LessonAction map_help | help |
| P9 Status 14421 | P, ScoreDialog | done — momentary opens Status | statistics | ribbons |
| P10 Experimental 14422 | P, RibbonToolsMenu | partial — DOS 5107 or 5100–06 over crop, no persistent submenu states or original press tracking | type, EnterExperiment | experiment |
| P11 Black nest marker 14409 | P, SetMapModeAnt 4 | done — exclusive toggle, surface, second press clears | scent.black_home | ribbons |
| P12 Black trail 14410 | P, mode 5 | done — same toggle | scent.black_trail | ribbons |
| P13 Alarm 14411 | P, mode 8 | done — same toggle, separate from depositing | scent.alarm | ribbons |
| P14 Red nest marker 14412 | P, mode 6 | done — same toggle | scent.red_home | ribbons |
| P15 Red trail 14413 | P, mode 7 | done — same toggle | scent.red_trail | ribbons |
| Y2 Patch 14400 | Y, YardToMap | partial — forces surface instead of previous patch view | plane | ribbons |
| Y3 House 14401 | Y, H8963 | partial — always selects 1, should toggle 0↔1 or return from 2/3 to 0, 2303 should stay selected in both modes | yard | ribbons |
| Y4 Strategic 14402 | Y, SetYardMode | done — switches and latches 2 | yard | ribbons |
| Y5 Graphic 14403 | Y, SetYardMode | done — switches and latches 3 | yard | ribbons |
| Y6 Mate 14404 | Y, H543 | partial — starts flight and prompt, disabled refusal lacks sound and timed Full-only/no-reproductives messages | can(MatingFlight), flight_remaining | ribbons |
| Y7 Place 14405 | Y, PlaceQueenInYard | partial — toggle instead of held place/manual state, disabled when stock empty, see placement | PlaceQueen | ribbons |
| Y8 Help 14406 | Y, DoWinHelp | partial — direct title only | Local | help |
| Y9 Auto 14407 | Y, UpdateLayQueenModeDisplay | done — selected iff automatic dispersal, D13 default | SetDispersal true | ribbons |
| Y10 Manual 14408 | Y, UpdateLayQueenModeDisplay | partial — selectable, Place does not immediately switch mode | SetDispersal false | ribbons |
| Y26 Queen reservoir | DrawYardData, H543 | done — numeric stored queens beside mating controls | black.stored_queens | ribbons |
| Y29–30 colony totals | DrawYardData | done — both totals | black/red.colonies | ribbons |
| P31 prompt area | DrawRibbonMessage, EditMessage, X 1010 | partial — priority and scrolling approximate, DOS text for 3/5/8/15/16/17/21, no empty 26 | Prompt, Advice, Notice | ribbons |
| P32–33 / Y27–28 adults | DrawMapData, DrawYardData | done — both sides | black/red.adults | ribbons |
| P34–36 / Y31–33 health | DrawEditGraphs, DrawYardData, DoHealthSetY, DoWarnSetB | partial — three fills and two warning lines, no empty-red suppression, different marks and minimum. ENGINE GAP G3 | player.health, colony.health, SetWarning | ribbons |
| P37–38 / Y34–35 population | DrawMapData, DrawYardData | partial — correct max(1,B,R), direct pixel division instead of win_DrawHBar two-stage fixed-point fill and background clear | adults | ribbons |
| P39 / Y36 graph hit region | P, Y, DrawCastePopUp | partial — population bars alone open popup, remaining non-warning hits omitted | black/red census | ribbons |

### User buttons and bookmarks

| Slot or function | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| P16–23 / Y11–18 slots 1–8 | data_startup_buttons, WINMAIN | done — defaults 15,0,1,3,7,6,5,10 on both banks | Local | ribbons |
| W36 7200 assignment, 2402–2411 hex | R, H User Definable Buttons | partial — Ctrl sets both, Ctrl+Shift one, lacks current-choice highlight and captured slide/release | Local | ribbons |
| 0 Behavior 14423 | R | done — momentary raise | Local | ribbons |
| 1 Caste 14424 | R | done — momentary raise | Local | ribbons |
| 2 History 14425 | R | done — momentary raise | Local | ribbons |
| 3 Info 14426 | R | done — momentary raise | Local | ribbons |
| 4 Trails 14427 | R, H567 | partial — shares scent selector, surface moves only. DoUserButtonUpdate has no selected state for Trails | take_transitions | ribbons |
| 5 Pause 14428 | R | done — mirrors pause | Pause | ribbons |
| 6 Speed 14429 | R | partial — cycles 0–3, shortened notice | advance | ribbons |
| 7 Music 14430 | R | done — mirrors option | SetNotification music | ribbons |
| 8 Mystery 14431 | R, MysteryButton | done — calls the randomized action, no frontend RNG draws | Special mystery | ribbons |
| 9 Effects 14432 | R | done — mirrors option | SetNotification effects | ribbons |
| 10 Silly 14433 | R | done — mirrors option | SetNotification chatter | ribbons |
| 11 AutoTrack 14434 | R | partial — mirrors transient camera follow | player.body | ribbons |
| 12 Events 14435 | R | done — mirrors option | SetNotification pictures | ribbons |
| 13 Messages 14436 | R | done — mirrors option | SetNotification advice | ribbons |
| 14 Save 14437 | R, SaveGame(1) | partial — same extra overwrite prompt as File Save | save | files |
| 15 Go to my ant 14438 | R, GotoMyAnt | partial — opens Edit, lacks Experimental rejection | individual, LessonAction | ribbons |
| P24–30 / Y19–25 shared bookmarks 1–7 | DoBookMark, ClearBookmarks, H64840 | partial — Ctrl stores centre instead of MapPnt, recall omits original Edit raise in Yard, no empty rejection. Cleared on start/load/transfer | Local, Transferred | ribbons |
| Unset 14439–45 / 14489–95 and set 14507–13 / 14557–63 | W34/35, DoBookMark, C Win-buttons | done — both strips use indexed up/down pairs | Local | ribbons |

## Edit, Map and picture commands

| View or gesture | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| Edit surface outdoors and indoors | win_DrawEditWindow, DoCalcTile, D ui/edit_view.c, C G-banks | partial — WorldArt paints 16px ground and Life, food, entrances, bodies and loads. Missing transient overlays and authentic weather below | plane, terrain_art, occupant | edit |
| Edit black and red nests | DoCalcTile, H Black Nest / Red Nest | partial — tunnel borders, soil, flooded areas, brood, queens and cargo from tile banks, missing birth/fight staging and retained origins | plane, occupant.brood_phase | edit |
| Walking, turning, load and plane changes | DoAntMoveY, D ui/edit_view.c | partial — step poses from heading, load and part. No staging of intervening poses when advance spans steps or specific exchange feedback | take_transitions, player | camera |
| Spider | PreDrawSpider, DrawSpider, DrawLegs, DrawPalps, C F-strides | partial — directional body, stride and death via render/spider.cpp, no original target, laser flash or bubble | spider.motion_phase, prey, LaserHit | edit |
| Sowbug, caterpillar and pit | DoSow, DoPillar, SetAntLion, C F-sequences | partial — draws stamped terrain as it changes, no presentation of intermediate trap sequence | CellInfo.creature, terrain_art, Predator | edit |
| Rain, footprints and mower | DoWater, DrawMapFoot, D simulation/yard.c | partial — 120 synthetic streaks and stretched Map pictures 1200/1 and 1210 in Edit. Map overlays absent, see below | environment, plane | edit |
| Birth, combat and madness in place | YellowBirth, AnimYellowFight, AnimYellowInsane, D12 | missing — no player birth phases, timed fight or insanity animation. Ordinary fight tiles alone render | BirthSong, BroodDevelopment, Fight, Death, Picture | edit |
| Scrolling and focus | DoEditScroll, SetMapPlane, H Moving | partial — thumbs, tracks, drag, edge pan and wheel zoom. No line arrows or original thumb and range behaviour | Local | camera |
| Normal and double click | processEdit, Δ processEdit, H Moving / Digging / Picking Up And Putting Down | partial — click walks, double chooses first available action, extra same-cell timer, lacks Windows hold and Shift rules | Walk, Dig, PickUp, Drop, Attack, RequestFood | orders |
| Target modes | StartLifeTransfer, EndLifeTransferMode, processEdit, processSpider | partial — selection, prompts and Escape, incomplete target cursor, cancellation via Unpause and speed gesture | SelectTarget, Exchange, TargetPrey, SpiderWalk.fast | orders |
| W6 Edit scent menu 6000 | ProcEditEvent, EditScentMenu | missing — no independent none/alarm/black home/black trail/red home/red trail chooser. Legacy Edit control reachability with ribbon not established | CellInfo.scent | edit |
| Map surface | GenOverMap in asmmod_ColorMap, D ui/map_window.c, C map.cells | partial — DOS runs and flat occupant colours. Missing packed patterns, mark precedence and moving threat layers | plane(surface), terrain_art, occupant | map |
| Map black and red nests | GenNestMap, MapAreaEvent | partial — solid approximations, lacks centred 64-column aperture, margins, exact Life colours and pattern changes | plane, occupant | map |
| Five chemical views in both windows | SetMapModeAnt, ELayerMode, PherColorTab, H549 | partial — boolean map colours, translucent squares in Edit. Match intensity steps, substrate and occupancy precedence, independent alarm display | Scents | map |
| Spider on Map | DrawMapSpider, C 1100–07 | partial — always 1100 centred instead of directional anchored animation | individual(spider.id).direction | map |
| Foot and mower on Map | DrawMapFoot, C 1200–03,1210–11 | missing — FootX/Y ×4, BoyDir & 3 and inverted low bit for mowing. No such layer in overview | environment.foot/mower, human.direction | map |
| Map lens and movement | DrawMapCursor, EraseMapCursor, ToggleMapCursor, MapAreaEvent | partial — outlined static lens, no two-pixel inversion, drag and Shift forwarding differ, Ctrl also sends orders | Local, same orders as Edit | map |
| W20 mini-map | OpenMiniMapWin, Mini_DrawMapI, DrawMiniMapCursor, H8710 | partial — reuses full overview in Edit. Missing own raster, captured release to open Map, paused tracking and inverted cursor | plane | map |
| W7 worker 4500 | AntMenu, YellowCommand, H449 | partial — Recruit 5/10, Release half/all, Exchange, Help work as clicks. Missing slide, Shift+10 for all and release-to-choose | Recruit, Release, SelectTarget | orders |
| W8 founding queen 4502 | AntMenu, H196867–68 | partial — Dig Hole and Start Brood call correct commands, Help by title. Missing held selection, context and conditional feedback | QueenDropOrLift, FoundNest | orders |
| W32 spider 4504 | AntMenu, H131331–32 | partial — Chase, Hunt, Exchange, Help, missing held selection, contextual feedback | SelectTarget, ToggleSpider, Exchange | orders |
| Command menu help pictures 4501/3/5 | YellowHelp, Δ DoWinHelp, C | not established — DOS overlays exist, Windows uses mode-specific Help contexts instead | Local | help |
| W29 magnifier 4510 | MagnifyMenu, win_DrawExamineWindow, H396 and bm17–27 | partial — name, activity and load with generic labels, also opens on empty cells and persists. Missing original hold, precise caste/egg descriptions and placement | inspect, occupant | orders |
| Alarm feedback | SetAlarmDropState, H451 | partial — 0 toggles deposit, no coupled Edit layer or selected state | SetAlarm, Alarm | edit |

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
| W25 exterior, mode 0 | SetYardMode, Yard draw win_DrawYardWindow, DrawYard, UpdateYard | partial — DOS 7000 + 7003 side by side at x+281, Windows uses width−1 seam and display-specific 7002/3, 512×226 viewport. Missing occlusion and animation | yard, individuals | property |
| House, mode 1 | SetYardMode, win_DrawYardWindow, H540 | partial — swaps to 7001 but keeps same actors, no indoor action/exit sequence. Windows permits visible indoor poses here | yard, individuals, ENGINE GAP G1 | property |
| Composition and clipping | Yard draw Draw_SimYard, hanim_AddAnimObject, hanim_SetObjectPos, hanim_RemoveAnimObject, hanim_RenderAnimSet | missing — lifecycle and masking of cat, dog, kid, mower, bird, sign, rain, swarm and balloon objects. Product loops in individual order, clips to client | individuals, environment | property |
| Man walking, standing and mowing | Yard step DoSimYard, SimKidOutside → Yard draw DrawSimKid | partial — 8000/8100 only. Need 8000+BoyFrame, dirFrame + stepAnim[cycle & 3], foot hold, standing 20+dir and mowing +100, kidX/Y, kidStandX/Y and kidMowX/Y. Hide negative frames and indoor man in exterior | human cell, direction, mowing, ENGINE GAP G1 | property |
| Man inside and at exits | Yard step SimKidInside → DrawSimKid | missing — node/count poses including actions at 0–15,20,21, exit table 30–38, invisible intervals, speech anchoring. Frames ≥200 use motion origin | human, environment.speech, ENGINE GAP G1 | property |
| Dog | Yard step SimDog → Yard draw DrawDog | partial — only 8500. Need 8500+DogFrame, four dogC phases per walking direction, two phases for directions 4/5, dogWalkX/Y or dogRunX/Y offsets and suppression on sale | dog cell/direction, evicted, ENGINE GAP G1 | property |
| Cat | Yard step SimCat → Yard draw DrawSimCat | partial — only 1300. Need east 0→1/2, west 3→4/5, sit 10→11/12, jump 20–29 then hide, catWalk and catJump offsets from 10/20 | cat presence, activity, ENGINE GAP G1 | property |
| Bird | Yard step SimBird → Yard draw DrawSimBird | partial — only 1250. Alternate 1250/1 at (−10,−3)/(−9,−1), remove on departure | bird, bird_destination, ENGINE GAP G1 | property |
| Parked and moving mower | Yard draw DrawMower | missing — 8800 at (98,181) outside states 3/4. While mowing 103–105 place 8801 at (+19,+15), 109–111 place 8802 at (−15,+15), otherwise remove. Surface mower coordinate is separate | mowing, human, ENGINE GAP G1 | property |
| For sale | Yard draw DrawForSale, SimColonies | missing — sign at (170,186) and animal/house state change | evicted, Payoff | property |
| Rain | Yard draw DrawRain, Draw_SimYard | missing — fourteen animated drops in 400×150 range starting x=50, clear on stop. Keep decorative random draws local | environment.raining | property |
| Flying queens | Yard draw DrawSwarm, TooFar | missing — up to 16 per side limited by stock, drifting around (178+28x−10y,46+10y) while Yard active | patch, swarm, stored_queens | property |
| Boy balloon and Yard message | SendBoyMsg, DrawSimKid, MakeBalloon, DrawAnimYardMessage | partial — no timed boy balloon, separate bottom advice strip instead of 1916 hex and original expiry | HumanMessage, speech, Prompt | property |
| Current patch and selected target | Yard draw InvertPatch, DrawYardCursor, EraseYardCursor, YardArea | partial — gold/white strips instead of inverse patch, hit test uses continuous dy in x rather than row×10, lacks flashing active patch (H539) and captured preview | patch, yard.current | property |
| Strategic, mode 2 | SetYardMode, DrawSimColonies, TrapFill, H541 | partial — flat short strips over cutaway. Need strategic 7020 or stacked 7022/21/20 by display, full 12×16 patchRgn2 trapezoids, separate fill and edge tables for empty, black, red and both. No walking figures expected | yard.black/red | property |
| Graphic, mode 3 | SetYardMode, DrawColonyBars, H542 | partial — same wrong backdrop. Both lengths ceil(strength/4) update, but original left 168+28x−10y, baseline 71+10y, width 9, red offset 12 and patterned fill differ | yard.black/red | property |
| Visit or abandon a patch | YardArea, XferPatch | partial — double click transfers. Missing original modifier handling, silent current-site no-op, refusal pictures and destination transition | can(Transfer), Transferred | property |
| Forced site choice | YellowDeath, SpecialXfer | partial — switches to strategic and accepts decisions, missing captured retry, correct foreground and no-colony prompt. Long sequence unverified | PatchLost, Decision.relocation, Relocate | property |
| Fertilize, store and disperse | ProcYardEvent, ProcYardRibbonEvent, SimColonies, MaintainSwarm, H543 | partial — stock and mode work, missing visual flight, eligibility and progress feedback | MatingFlight, SetDispersal, flight_remaining, swarm | property |
| Place one or repeat with Shift | PlaceQueenInYard | partial — issues command and repeats, no pause, automatic-to-manual change, clipped ±3 preview, out-of-bounds delay, stock exhaustion or focus-loss exit | can(PlaceQueen), PlaceQueen, SetDispersal | property |

## Experimental and alternate picture menus

| Menu or tool | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| W10 Quick 5010 | RibbonToolsMenu, EditToolsMenu, MapToolsMenu | partial — conversion works, extra automatic palette and tool reset | EnterExperiment | experiment |
| W11 Full 5011 | RibbonToolsMenu | done — refusal picture dismisses without conversion | can(EnterExperiment) | experiment |
| Tutorial ribbon tool | RibbonToolsMenu switch | partial — no tutorial case in Windows, product treats denial like Full | type | experiment |
| W9 5000 selection, seven tools and Start Game | DoExpMenu, MAINWNDPROC | partial — separate click layers instead of captured flyouts, current highlight and per-tool ExpSubStates absent | Local | experiment |
| Active icons 14500–06 and 14550–56 | SetExpTool, RibbonToolsMenu | partial — DOS 5100–06, no matching native cursor or flyout tracking | type | experiment |
| 0 Ant Info | DoTool, H396 | partial — opens on empty cells, see W29 | inspect | experiment |
| 1 W12 5001 connected Wall / Rocks | DropWall, H397 | partial — both and Ctrl erase, missing live placement and connected preview | PaintWall | experiment |
| 2 W15 5002 Dig / Fill | ExpDig, H398 | partial — holes, tunnels and fill, no Ctrl inversion, deferred refusals | Excavate, DigRefused | experiment |
| 3 W16 5003 Black / Red | ExpAddAnt, H399 | partial — side choice, interpolated release instead of sampled placement while held | PlaceAnt | experiment |
| 4 W17 5004 One / Scatter | ExpAddFood, IncFoodHere, H400 | partial — one, scatter and Ctrl removal, no live feedback | PaintFood | experiment |
| 5 W13 5005 black nest/trail, red nest/trail, alarm | ExpIncSmell, H401 | partial — all five and Ctrl reduction, missing repeated stationary samples and field feedback | PaintScent | experiment |
| 6 W14 5006 Spray / Stream | ExpKillAnts, H402 | partial — scatter vs single, no continuous stationary samples | Kill | experiment |
| 7 Start Game | RibbonToolsMenu, DoExpMenu | done — leaves experiment and returns to ant | LeaveExperiment | experiment |
| Drawing on Map and surface while Yard open | processExp, DoTool, Δ processExp | partial — Edit stroke on release, Shift-map sends a single point, no shared live sampling or plane-0 treatment | same strokes on surface or nests | experiment |
| Alternate direct Edit/Map controls | ProcEditEvent, ProcMapEvent, EditToolsMenu, MapToolsMenu, MapToYellowAnt | not established — older no-ribbon handlers include Ctrl food and Ctrl+Shift ants. No alternate strips in product, applicability to W34 path unclear | Special add_food/add_ants | experiment |

## Control panels, graphs, Status and Info

| Window or control | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| W18 Behavior 4600, knob 1400 | ProcModeEvent, UpdateModeWindow, H531 | partial — forage/dig/nurse respond, uses rectangular clamp instead of IsPointInIsoTri, GetTriLatDist and SetTriLatPoint during captured drag | settings.behavior, SetBehavior | controls |
| W19 Caste 4620, knob 1400 | ProcCasteEvent, UpdateCasteWindow, H528 | partial — breeder/worker/soldier respond, same hit geometry and knob motion differences | settings.caste, SetCaste | controls |
| Auto / Manual in each | ProcModeEvent, ProcCasteEvent, W18/19.4–5 | done — pressed state and command per group, text buttons per owner | SetAutomatic | controls |
| Sets 1, 2, 3 in each | W18/19.6–8, D25 | done — remembers dragged settings and selects immediately under D25 | SetPreset, Ratios.presets | controls |
| Corner buttons and fields 9–11,15–17 | DrawControlLevels | partial — percentage uses +32767 instead of +0x3fff. Counts show actuals instead of levels × total | Ratios.shares/counts | controls |
| Bar region 12 | DrawControlLevels | partial — bars follow actual counts instead of requested levels, missing outlines and exact spacing | Ratios.shares | controls |
| Both Help buttons 3 | ProcModeEvent, ProcCasteEvent, DoWinHelp | partial — matching topics by name, no object help routing | Local | help |
| W23 population 14002 | DrawCastePopUp | partial — paired black/red brood, workers, soldiers, males, young queens, queens with bars except brood. Missing measured 12-line spacing, capture, release and lesson signal | ColonyInfo, LessonAction inspect_population | statistics |
| W21 History 16000 | HistUpdate, ToggleHistButton, win_DrawHistoryWindow | partial — ten independent toggles instead of four newest slots, eviction and colour reuse | statistics.history | statistics |
| Graph rendering and press | drawHistGraph, ProcHistoryEvent, H5379 | partial — one global maximum and stretched history, no paired AltHistGraphs scale, slot offsets, framed end labels or held current values. ENGINE GAP G2 | HistoryPoint | statistics |
| W21.3 BPop | data_04_history_ptrs HistGraphs[0] | done — series 0 selects black population | black_population | statistics |
| W21.4 BFood | HistGraphs[1] | partial — plots red population | black_food | statistics |
| W21.5 BHealth | HistGraphs[2] | partial — plots black food | black_health | statistics |
| W21.6 SFood | HistGraphs[3] | partial — plots red food | surface_food | statistics |
| W21.7 Expired | HistGraphs[4], HistUpdate | partial — plots black health | black_expired | statistics |
| W21.8 RPop | HistGraphs[5] | partial — plots red health | red_population | statistics |
| W21.9 RFood | HistGraphs[6] | partial — plots surface food | red_food | statistics |
| W21.10 RHealth | HistGraphs[7] | partial — plots eaten | red_health | statistics |
| W21.11 Eaten | HistGraphs[8] | partial — plots expired | black_eaten | statistics |
| W21.12 Killed | HistGraphs[9] | done — series 9 selects killed | black_killed | statistics |
| W21.13 Help | ProcHistoryEvent, H5376 | done — opens History Window topic | Local | statistics |
| W24 Status 13000 | ScoreDialog, win_DrawScoreWindow, H Status Window | partial — eight percentages and extra end rating, missing type-specific overall title, continue prompt, capture and layout | statistics, type | statistics |
| Colony ratings | CalcScore, Δ CalcScore, H Colony Ratings | done — first four bind health, foraging, eggs hatched and fights won | mean_health, food_share, brood_survival, loss_share | statistics |
| Universe ratings | win_DrawScoreWindow, H Universe Ratings | partial — started, held, yard and house values even outside Full, missing MiscStrs[16] | colony_share, colony_survival, yard_occupancy, house_occupancy | statistics |
| Overall score | win_DrawScoreWindow | partial — Experimental should use MiscStrs[17,18], other types named with score | score, type | statistics |
| W5 card file, title and first page | OpenInfoWindow, DisplayCard, C E-cards | partial — starts at 128, reopening retains old card and stack. Caption replaces card title region | Local, SHARED 17/19 | info |
| 53 cards 127–179, text and illustration frames | DisplayCard P/T, win_PrintStyleTextInRect, X other_differences | partial — reflows plain text, ignores style and keyword spans. Check navigation-only 127/129, card 163 title and bodies 169/174 (802/865) against Windows | Local, information_card | info |
| Absent illustrations | C E-illustrations, records.log | partial — skips DOS 151,161–169,171,211,430,570,860,875,877. Verify individual Windows equivalents before substitution | Local | info |
| Picture buttons Back, Previous, Top | ProcInfoEvent, H522–524 | partial — positive targets and previous implemented, unbounded back stack instead of 16-entry ring, verify subject and top navigation across all cards | Local | info |
| Definitions | ProcInfoEvent, PopUpInfoWindow | partial — negative picture links open centred notes. Missing styled text links, anchored held popups and authored placement | Local | info |

## Help, keyboard and pointer

| Action | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| WinHelp contents, glossary, strategies and credits | H256, X help.topics, ProcMenu | partial — 339 decoded topics including glossary and strategy pages, Contents, Back, click links and scroll. Runs break lines separately, no paragraph layout or all authored styles | Local, read_winhelp | help |
| Illustrations and tabbed diagrams | H bm17–65, C Win-help | missing — picture and tab runs skipped including command/ribbon illustrations | Local | help |
| Search, browse and popup links | X help, SIMANT.HLP keywords, HelpTopic | missing — 128 keywords, 196 references, no next/previous chain or popup distinction | Local | help |
| Right button, Shift+F1, Delete, Escape | MAINWNDPROC, HelpKeyDown, Δ DoWinHelp | missing — no armed question cursor, right-click instead opens details or tip, Shift+F1 treated as F1 | Local | help |
| Menu help for Events and Messages | H64820–21, SHARED/6/0, ProcMenu | missing — Help labels FD34 Messages and FD35 Events in reverse menu order. Preserve the observed distinction when checking context dispatch | Local | help |
| Click for context or select menu while armed | DoEvent, DoMenuEntry, ProcMenuHelp | missing — Edit 4, Map/Yard 102 hex, object remaps, per-user contexts, bookmarks FD48 and FDxx menu topics | Local | help |
| Yellow, spider and queen context | YellowHelp, H65792/131328/196864 | partial — title scan, duplicates including The Yellow Ant, no numeric dispatch | player, individual | help |
| Heading mnemonics | SHARED/6/0, InitMenu | done — Alt+F/W/V/O/S and printed item mnemonics parsed by systemMenu | Local | menu |
| Ctrl+F4 or keypad minus · FDA0 | RC, MAINWNDPROC | missing — close front child | Local | desktop |
| Ctrl+Space · FDA1 | RC, MAINWNDPROC | missing — child system menu | Local | desktop |
| Ctrl+F6 or keypad plus · FDA2 | RC, DoNextWindow | missing — cycle children | Local | desktop |
| Ctrl+P · FDA3 | RC, MAINWNDPROC | missing — move front child | Local | desktop |
| Ctrl+A · FDA4 | RC, MAINWNDPROC | not established — Edit size handler exists, FD06 Save As duplicates chord earlier in RC. Product selects Save As | Local | desktop |
| Ctrl+Z · FDA5 | RC, MAINWNDPROC | missing — maximize/restore Edit | Local | desktop |
| Ctrl+Up/Down/Left/Right · FDA6–9 | RC, DoEditScroll | partial — smooth impulses instead of held line repeat | Local | camera |
| Ctrl+U · FDAA | RC, MAINWNDPROC | done — reserved no-op | Local | input |
| Ctrl+V · FDAB | RC, MAINWNDPROC | missing — version MessageBox under SimAnt For Windows | Local | dialogs |
| Ctrl+F · FDAC | RC, MAINWNDPROC | missing — debug capture question with window index, release and close, or no-capture information message | Local | dialogs |
| Bare arrows | DoKeyDown | partial — move cell aim or focus rather than pointer by 8 px | Local | input |
| Insert and Space | DoKeyDown, DoEvent | partial — Space activates focus, missing pointer simulation, press/flash and Insert | Local | input |
| Backspace, Shift+Backspace | YellowCommandKey | missing — stop moving ant or spider, centre idle actor, Shift goes to player | Stop, player, spider | input |
| Home | YellowCommandKey, GotoMyAnt | partial — centres, missing acknowledgment and Experimental rejection | individual | input |
| 0 through 4, main and keypad | YellowCommandKey | partial — ordinary alarm, recruit 5/10, release half/all and 1/2 queen or spider commands. Missing unshifted keypad aliases | SetAlarm, Recruit, Release, QueenDropOrLift, FoundNest, SelectTarget, ToggleSpider | input |
| Ctrl+2 or Ctrl+keypad 2 | YellowCommandKey | missing — recruit 1000 | RecruitCount::all | orders |
| X | YellowCommandKey | done — toggles body targeting | SelectTarget | orders |
| Tab+J | YellowCommandKey | missing — spider laser | ToggleSpider laser | orders |
| Four-letter rolling input, Enter reset | DoKeyDown, CheatKeys, data_07_cheats | missing — oops/rand/erad, FUND/joke, hole/HOLE, qeen/QEEN, eggs/EGGS, heal/HEAL, zhea/ZHEA, just, will, mick, jeff, joel, fred, jenn, susi map in order to actions 0–22 | SpecialAction red_queen_stock through colony_health_toggle | input |
| data, serv, clie | CheatKeys 23–25, D13 | missing — DDE and NetBIOS intentionally excluded, including connection errors below | Excluded | input |
| RC R00 HELPCURSOR | HelpKeyDown, SetHelpCursor | missing — ordinary host cursor remains | Local | help |
| RC R01–07 MAG, ROCK, DIG, ANT, FOOD, DROP, SPRAY CURSOR | SetFancyCursor, LoadFancyCursor | partial — icon beside pointer only in Edit. Windows replaces cursor on foreground Edit or Shift+Map for tools 0–6 | type | experiment |
| Busy and restore | MAINWNDPROC, SetSimCursor | missing — no wait cursor around work. Distinguish USER wait from legacy SetSimCursor calls | Local | main |
| Tracking, disabled and pressed feedback | win_DoProxMenu, win_SetObjSelectedState, DoKeyDown | partial — hover, focus, press and dim overlays, missing slide selection, outside-release cancellation and flash timing | can | paint |

## Files, dialog templates and system messages

| Trigger and template | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| Common Open/Save dialogs | FileSelect with COMMDLG.DLL | missing — native *.ANT picker, directories, filename completion and default extension | Local | files |
| OPEN fallback Load Ant Hill, 150×110 | RC OPEN, FileSelect → OPENDLG | partial — labels 400/402/403, edit 401, list 404 and Open/Cancel 1/2 approximated. Fixed Saves, seven visible entries, no full editing or navigation | Engine::load | files |
| SAVEAS fallback Save As, 150×120 | RC SAVEAS, FileSelect → SAVEASDLG | partial — same IDs plus Directory 405, directory list and Save/Cancel. Product lists saves, filename limited to 24 alphanumerics | save | files |
| Empty filename in either fallback | OPENDLG, SAVEASDLG | missing — error box replaced by disabled action | Local | files |
| Replace existing name | FileSelect | partial — Yes/No/Cancel dialog omits actual name, cancellation and repeated Save paths differ | save | dialogs |
| Save current ant hill before Load or Quit | LoadGame, MenuQuit, DoMenuEntry | partial — shared question instead of SimAnt Load/Quit captions and Load gGameNeedsSaving and Quit quitFlag guards, extra New prompt, close event bypass | save, state | dialogs |
| Load success, current file and title | LoadGame, DoLoadInitializations, SetEditWinTitle, Δ load-state | partial — native read resets some UI, missing file title, pause-on-import path and complete view/menu restoration | Engine::load, state | files |
| DOS import and Windows save compatibility | Δ save-records, LoadGame | missing — native bytes share extension. Wire descriptors agree, Windows semantic round trip unverified. Connect existing import library for DOS, validate Windows separately | simant_import, Engine::load | files |
| Load tutorial basename special case | LoadGame, Δ tutorial-file | missing — case-insensitive MiscStrs[0] triggers GenerateTutorial without a file read | ENGINE GAP G4 | files |
| Save to previous path, new path and success box | SaveGame | partial — native temp/rename exists, no “Saved correctly” with filename, menu and user-button reuse differ | save | files |
| Insufficient disk space | SaveGame | missing — no specific warning. Historical free-space arithmetic is documented in Δ SaveGame | Local | files |
| Open/create/write errno and failed read | LoadGame, SaveGame → Error | partial — single generic inline error, no differentiated error dialog or failed-load recovery | load result, save | files |
| Installation, usage, memory and configuration | WINMAIN → PopMsg, IBMInitStuff, ReadConfig | missing — bad install, usage, insufficient memory and config messages. Modern failures go to stderr | Local | main |
| Low memory, pause and termination | MAINWNDPROC, RallocFindMem → PopMsg | missing — low-memory notification, pause warning and fatal exhaustion, historical host cases | Local | main |
| Internal dialog errors | DialogClearWaitInit, DialogWaitInit | missing — two nested-wait overflow boxes | Local | dialogs |
| Internal animation errors | hanim_RemoveAnimObject, hanim_SetObjectPos | missing — missing-object diagnostics in SimAnt Internal Error boxes | Local | dialogs |
| General messages and fatal errors | PopMsg, Error, Punt | missing — Message, Error Message and Fatal Error templates. The following diagnostic paths identify original triggers including obsolete host cases | Local | dialogs |
| Menu, bitmap, resource and window failures | IBMInitStuff, LoadMonoPats, win_ObjAddr, win_LoadWindow, win_LoadAllWindows, win_SetObjBitmap, win_SetButtonBitmaps → Punt | missing — menu or patterns absent, bad object address, missing window, missing resource or incorrect object type | Local | assets |
| Drawing failures | MakeBalloon, win_PrintStyleTextInRect, map_render_immediate, anim_lock_render_buffers, hanim_HideObject, hanim_ShowObject → Punt | missing — bad font, string length, Yard during Map drawing, undersized buffer or unknown object | Local | paint |
| Pack and file failures | DBRecall, DBPack, OpenDB, DosPunt → Punt | missing — buffers, temporary pack, handle exhaustion, DOS file limit or operating system error detail | Local | assets |
| Index and cache failures | OpenIndex, DeleteCurrentIndex, AddIndex, DeleteIndex, ch_AddEntry, ch_DumpOldest → Punt | missing — index open/create, allocation, duplicate or absent ID, deletion on empty index, cache ageing | Local | assets |
| Database access failures | db_SetDataBase, db_LoadObject, db_PurgeObject, db_PurgeHandle, db_ReleaseObject, db_UnhookObject, db_ReplaceObject, db_SaveObject → Punt | missing — database absent or closed, cache full, missing purge or release target | Local | assets |
| Database and network errors | CheatKeys 23/24/25 | missing — unable to access database, server or client, excluded under D13 | Excluded | dialogs |


## Tutorial

T means Windows Feedback → RunTutor → GiveLesson and LessonDone, X tutorial.lists and C.
Numbers below identify the Windows text list and optional picture. Read each goal as
GameState.tutorial progress plus LessonGiven, with LessonAction for UI gestures. See
[lessons.cpp](../core/src/lessons.cpp) for the corresponding DOS predicates. “Move” tests
a change of x + y. Poll every eighth call, wrap after 1024, reissue after more than 15
unsuccessful polls and passing TimeTemp. Even introductory cards force W30 before proceeding.
Game::refresh and coach keep only one current number and picture. They reconstruct the DOS
text index, place a dismissible strip over live play and omit art if there is no space to its
left. **partial** below always includes this timing, capture and layout discrepancy.
The rows call out the fourteen changed Windows lists as well as action-routing differences.

| Lesson and Windows test | Source and material | State | Goal | Area |
|---|---|---|---|---|
| 1 Welcome | T 11000 | partial — nonmodal card | advance | tutorial |
| 2 Yellow ant | T 11002 + 17000 | partial — nonmodal card | advance | tutorial |
| 3 Dig more than two and stop | T 11004 | partial — missing black dirt wording | dig_and_stop | tutorial |
| 4 Dig more than ten more and stop | T 11006 | partial — nonmodal card | dig_and_stop | tutorial |
| 5 Go outside | T 11008 + 17001 | partial — nonmodal card | reach_surface | tutorial |
| 6 Surface | T 11010 | partial — nonmodal card | advance | tutorial |
| 7 Move, stop, wait past 600 ticks | T 11012 | partial — nonmodal card | move_and_wait | tutorial |
| 8 Recenter | T 11014 | partial — nonmodal card | center_player | tutorial |
| 9 Scroll or wait past 600 ticks | T 11016 | partial — missing scroll bar arrows and thumb instructions | scroll_or_wait | tutorial |
| 10 Map in front | T 11018 | partial — front state tested as a gesture | focus_map | tutorial |
| 11 Map overview | T 11020 + 17014 | partial — 17014 suppressed in coach | advance | tutorial |
| 12 Edit in front | T 11022 | partial — raise alone does not report focus | focus_local | tutorial |
| 13 Surface terrain above 0x47 | T 11024 + 17002 | partial — nonmodal card | reach_food | tutorial |
| 14 Eat from health 8 to above 90 | T 11026 + 17002 | partial — nonmodal card | health_above_90 | tutorial |
| 15 Restored health | T 11028 | partial — nonmodal card | advance | tutorial |
| 16 Take food | T 11030 | partial — nonmodal card | carry_food | tutorial |
| 17 Eating and set point | T 11032 + 17013 | partial — missing Windows shortened explanation | advance | tutorial |
| 18 Go home | T 11034 + 17003 | partial — nonmodal card | enter_black_nest | tutorial |
| 19 Drop food | T 11036 | partial — nonmodal card | empty_worker | tutorial |
| 20 Outside again | T 11038 | partial — nonmodal card | reach_surface | tutorial |
| 21 Take rock | T 11040 + 17004 | partial — nonmodal card | carry_pebble | tutorial |
| 22 Drop rock | T 11042 | partial — nonmodal card | empty_worker | tutorial |
| 23 Pebble walls, add 10 black ants | T 11044 | partial — nonmodal card | advance | tutorial |
| 24 Recruit ten, count above one | T 11046 | partial — nonmodal card | two_followers | tutorial |
| 25 Recruited ants | T 11048 | partial — nonmodal card | advance | tutorial |
| 26 Followers, move, stop and wait past 600 | T 11050 | partial — nonmodal card | move_and_wait | tutorial |
| 27 Move, stop with alarm on | T 11052 | partial — nonmodal card | move_leaving_alarm | tutorial |
| 28 Alarm scent | T 11054 | partial — nonmodal card | advance | tutorial |
| 29 Exchange introduction | T 11056 | partial — nonmodal card | advance | tutorial |
| 30 Exchange, clear alarm | T 11058 | partial — nonmodal card | exchange_lives | tutorial |
| 31 New body | T 11060 | partial — nonmodal card | advance | tutorial |
| 32 Map in front again | T 11062 | partial — front state tested as a gesture | focus_map | tutorial |
| 33 See Yard, MapPlane 0 | T 11064 + 17005 | partial — missing upper left instruction and House route | view_yard | tutorial |
| 34 Current patch | T 11066 | partial — nonmodal card | advance | tutorial |
| 35 Reproduction | T 11068 | partial — nonmodal card | advance | tutorial |
| 36 House mode 1 | T 11070 + 17006 | partial — missing upper left instruction | view_house | tutorial |
| 37 Drive people out | T 11072 | partial — nonmodal card | advance | tutorial |
| 38 Patch surface, MapPlane 1 | T 11074 + 17007 | partial — missing upper left instruction | view_surface | tutorial |
| 39 Behavior in front | T 11076 + 17008 | partial — missing button position and menu alternative | focus_behavior | tutorial |
| 40 Behavior panel | T 11078 + 17008 | partial — nonmodal card | advance | tutorial |
| 41 Change sum of first two levels | T 11080 + 17008 | partial — nonmodal card | change_behavior | tutorial |
| 42 Return to Map | T 11082 | partial — front state tested as a gesture | focus_map | tutorial |
| 43 Empty list, skip into next case | T 11084 | missing — DOS exercise still shown, requires Help. ENGINE GAP G5 | map_help | tutorial |
| 44 Help buttons | T 11086 + 17009 | partial — missing warning to avoid pressing Help | advance | tutorial |
| 45 Colony bars | T 11088 + 17010 | partial — missing upper right instruction | advance | tutorial |
| 46 Population breakdown | T 11090 + 17010 | partial — History raise sends action, population dialog does not | inspect_population | tutorial |
| 47 Caste in front | T 11092 + 17011 | partial — missing button position and menu alternative | focus_caste | tutorial |
| 48 Caste panel | T 11094 + 17011 | partial — nonmodal card | advance | tutorial |
| 49 Edit in front, add 80 black, clear 2048 alarm bytes | T 11096 | partial — raise alone does not report focus | focus_local | tutorial |
| 50 Center on yellow ant | T 11098 + 17012 | partial — missing ribbon and scroll alternatives | center_player | tutorial |
| 51 Attack reds | T 11100 | partial — nonmodal card | advance | tutorial |
| 52 Recruit fifty, count above forty | T 11102 | partial — missing key 2 guidance | forty_one_followers | tutorial |
| 53 Ready | T 11104 | partial — nonmodal card | advance | tutorial |
| 54 Enter red or black nest, set branch | T 11106 | partial — nonmodal card | enter_either_nest | tutorial |
| 55a Entered red nest | T 11108 | partial — nonmodal card | advance | tutorial |
| 55b Attack failed in black nest | T 11110 | missing — ignores LessonGiven.text and shows success | advance | tutorial |
| 56 Finish, strategy guide | T 11112 | partial — missing ribbon Help instruction | advance | tutorial |

## Prompts, pictures, events and endings

Lists 1010 and 1020 are zero-based prompts and advice. N references X notice_ids and
[events.hpp](../engine/include/simant/events.hpp). For each N row with a generic picture,
Game::refresh and frame queue a Picture for 8500 ms. Game::notices draws the art on the left,
joins the text and wraps it. It ignores mandatory capture, and simulation continues. With a
pending decision the same code instead appends text to ending and discards the picture.
Only the result sheet prints ending. W26 sequences are separate from W30 text.

| Template, trigger and content | Windows source | State | Engine or observation | Area |
|---|---|---|---|---|
| W31 About, 3000/3001 | AboutDialog, X 1700 | partial — fixed image, missing clipped scrolling, initial holds, pause restore and 72 Windows entries vs 64 DOS | Local | dialogs |
| Pause and resume, 1010.0–2 | SetPause, SetMenuEntries | partial — paused text and menu change, verify use of first two strings vs hardcoded labels | Pause | ribbons |
| Exchange 3 and spider chase 17 | SetPause, StartLifeTransfer, X | partial — DOS text, missing persistent override and restoration | player.selection | ribbons |
| Red nest 4, fed 11, donation 12, brood 13 | X, PromptKey, D simulation/life_tiles.c | partial — correct list offsets, ignores duration_ticks | Prompt | game |
| Mate 5/6 and Full-only 15–16 | X, RibbonToolsMenu, YardArea, H543 | partial — success 6, disabled hover reasons in place of Windows refusals | MatingFlight, can | ribbons |
| Placement 7–10, no colony 19 and choose 20 | X, PlaceQueenInYard, SpecialXfer | partial — shows 8/9/20, no authored retry and bounds prompts | PlaceQueen, Relocate, can | property |
| Continue 14, click to continue 18, empty 26 | X 1010, ScoreDialog | missing — no corresponding instruction regions, DOS list ends at 25. Verify each live use before adding | Local | dialogs |
| Dig refusal 21–22 | ExpDig, X | partial — correct pair, missing shortened text and 180/120 timing | DigRefused | experiment |
| Advice 1020.0–4 | Feedback, EditMessage | partial — critical below 10, hungry, low colony health, start or enlarge nest shown, no urgency override, 120 tick arbitration or separate map deadline | Advice, settings.advice | game |
| Attack warning 1020.5 | StartAttack, EditMessage | partial — unconditional toast lacks mode 0 suppression when occupied or Messages off | ColonyAttack | game |
| W30 forced and optional | PictStrnDialog → PictureDialog | partial — missing stop/restart, centred lines below picture, font metrics, wait 15, flush, capture, outside beep and restore on lost focus | Picture, settings.pictures | dialogs |
| N10000 Full only, 10002 population low, 10004 no colony | XferPatch | missing — mandatory refusals replaced by admission strings | can(Transfer) | dialogs |
| N10006 Yard, 10007 House | XferPatch | partial — optional destination messages use generic picture path | Picture, Transferred | dialogs |
| N10010 black queen dead, 10011 defeated by reds | CountAnts | partial — forced notices folded into result when pending | Picture, Result | dialogs |
| N10012 red queen dead, 10013 defeated reds | CountAnts | partial — same loss of separate forced notices | Picture, Result | dialogs |
| N10015 black and 10016 red queen starvation | SimQueenB, SimQueenR | partial — generic picture path, missing forced hold | Picture | dialogs |
| N10020 worthless money | CheatKeys FUND | missing — no rolling key route | Special, Picture | input |
| N10022 riddle and 10024 Elvis | CheatKeys, MysteryButton | partial — Mystery triggers possible, no typing route or optional modal wait | Special, Picture | dialogs |
| N10026 ants and 10028 madness | YellowDeath, Events on | partial — generic text, no full transition from spider death | Death, Picture | dialogs |
| N10030 initiated fight lost and 10032 enemy attack, 9156 | YellowDeath | partial — generic picture, no fight transition | Death, Picture | dialogs |
| N10034 foot 9155, 10036 mower 9152 | YellowDeath | partial — generic picture, no timed impact sequence | Death, Picture | dialogs |
| N10038 drowned 9150, 10040 starved 9154 | YellowDeath | partial — generic picture with no forced hold | Death, Picture | dialogs |
| N10042 spray 9151, 10045 electrocuted 9156 | YellowDeath | partial — generic picture, no final electrocution fight | Death, Picture | dialogs |
| 10044 ant lion | X notice_ids, LionDialog | not established — enum exists but absent from the shared notice set. Windows plays W26, no verified text call | Predator | dialogs |
| N10046 spider and 10050 ant lion killed | MoveSpider, DoAntLions | partial — optional generic picture path | Picture | dialogs |
| W26 spider kills player, N10047 drained or 10048 venom | YellowDeath → SpiderDialog, C F-dialogs | missing — ignores Predator, no 12000 with 12001–3 at (46,77), four-phase AnTab every eight ticks, sound restart or random forced follow-up | Predator, local presentation choice | dialogs |
| W26 ant lion kills player | YellowDeath → LionDialog | missing — wait for effect then 9200–3, repeat 2/3 every 30 ticks until input or 300, LionTrapPnts offsets and odd-frame sound | Predator | dialogs |
| W26 eating | EatMyFood → YellowDialog | missing — 9110 then 9111 overlay at YellowEatPnt with two 45 waits and effects | Meal, settings.pictures | dialogs |
| W26 killed, reborn or worker 1010.23–25 | YellowDeath, YellowBirth → YellowDialog | partial — prompt alone. Missing 9100/9101, display-type guard, Events gate, 300 delay, flush and capture | Notice, Birth | dialogs |
| N10059 existing ant | YellowDeath | partial — no forced transfer acknowledgement before rebirth | Picture, Birth | dialogs |
| N10058 choose another colony | YellowDeath → SpecialXfer | partial — opens relocation, appended explanation never shown there | Picture, Decision.relocation | property |
| N10052 last red colony gone, 10055 take house next | SimColonies | partial — no separate forced stops, combined victory can swallow these at payoff | Picture, yard | dialogs |
| N10054 evict occupants above 24 house colonies, 10053 eliminate remaining reds | SimColonies | partial — no separate forced stops or synchronized sale change | Picture, evicted | dialogs |
| N10056 no breeders left | YellowDeath, SimColonies | partial — explanation folded into end screen | Picture, Result | dialogs |
| N10057 eviction and no reds | SimColonies | partial — text held for result, missing separate congratulations before animation | Picture, Payoff | dialogs |
| W26 Full victory and special payoff | DrawSimPayoff, C F-sequences | partial — static 16200 on decision only. Missing exterior reset, 150 lead, six positions cycling 16210–12 after 30 then every eight, input/600 deadline, 300 tail and standalone event | Payoff, Decision.payoff, Acknowledge | dialogs |
| W4 end on win or loss, 16100 | EndGameDialog, win_DrawEndGameWindow, X 1900 | partial — score/rating and continue work, missing scenario name, verify loss and five win levels against thresholds 214220/428440/642660/856880 | Result, statistics, type | dialogs |
| W4.1 release to New Game or exit | EndGameDialog → NewGame, frontend_play | partial — OK acknowledges and returns to title, missing captured picture hit, song follow-up, abort-all and cancel/quit semantics | Decision.result, Acknowledge, NewGame | dialogs |

## Sound, music and speech

A refers to S/audio/model.json requests by caller, compared with the named Windows procedures.
Numbers are logical cue IDs. For dispatch rows, **done** covers the request from core through
Game::audioRequests to Mixer::dispatch. The SDL mono U8 pump runs at 5576 Hz. Audible balance,
overlap and platform timing remain unverified. D12 keeps presentation choices independent of
simulation randomness. Speech here means written balloons. The Windows Silly switch controls
these. There is no separate spoken narration switch in the menu.

| Cue | Source | State | Engine or observation | Area |
|---|---|---|---|---|
| Driver, volume, priority, rate and completion | Δ sound-and-clock, myBeginSong, myBeginSound | not established — DOS samples and tick mixing, no Windows playback comparison, audio requests drained in batches | take_audio | sound |
| Deactivate, stop and restore on activate | MAINWNDPROC, Δ sound-and-clock | missing — no temporary mute, stop and restore on application focus change | Local, settings | sound |
| 10001 introduction and New | ShowIntro, ProcMenu | missing — neither starts intro music | settings.music | sound |
| 10003–5 recurring ant themes | TryAntTheme, A | done — cycle requests via core step | take_audio | sound |
| 11002 transfer, 11003 placement and relocation | XferPatch, PlaceQueenInYard, SpecialXfer | done — successful actions dispatch songs | take_audio | sound |
| 11003 leave experiment, 11006 exchange | A, RibbonToolsMenu, ExchangeLives | done — dispatch on successful switches | take_audio | sound |
| 11013/14/15 recruit 5/10/all, 11016/17 release half/all | YellowCommand | partial — dispatch available, recruit-all input missing | Recruit, Release, take_audio | sound |
| 11018 attack, 11020/21 black/red queen death | StartAttack, CountAnts | done — requests dispatched | take_audio | sound |
| 20000 initial, 20001 birth, 11005 replacement | YellowBirth | partial — songs dispatched without animation waits | BirthSong, take_audio | sound |
| 20007–11 death variations | YellowDeath | partial — song dispatched, no ordering against predation animation | Death, take_audio | sound |
| 20002 reds gone, 20003 eviction, 20005 victory | SimColonies | partial — requests dispatched without notice holds | take_audio, Picture | sound |
| 20003 then 20004 on song completion | DrawSimPayoff | missing — no playback sequencing | Payoff, settings.music | sound |
| 10010 loss or 10008 win then 10003/4 once | EndGameDialog | missing — result sheet has no music handler | Result, settings.music | sound |
| 1 reject, 2 accept, 15 command | A, YellowCommand, ExchangeLives, SetAlarmDropState, ProcYardEvent | partial — dispatch for engine actions. Refusals stopped by can and local ribbon, tool or menu feedback often silent | can, take_audio | sound |
| 17 black dig, 18 red dig and entrance, 19 dig | DoDigInB, DoDigInR, SetLife, ExpDig | done — dispatch for dig and entrance events | take_audio | sound |
| 28 egg/birth/ant, 29 food, 30 rock and pit | A, YellowBirth, ExpAddAnt, ExpAddFood, DoAntLions | done — action requests dispatched | take_audio | sound |
| 44 eat and 10 food or wall | EatMyFood, MoveSpider, DropWall | partial — player and wall sounds dispatched, spider interaction 10 unverified | Meal, take_audio | sound |
| 32 scatter/add and 40 remove wall, 27 scent, 9 kill | AddFood, ExpAddFood, DropWall, ExpIncSmell, ExpKillAnts | partial — requests dispatched, effect 9 also produces unrelated spray alert in product | take_audio | sound |
| 41 rain and alarm command | DoWater, YellowCommand | done — dispatch | take_audio | sound |
| 47 spider moving and 44 eating | MoveSpider | partial — dispatch, missing rate and priority distinctions | take_audio | sound |
| 55 spider laser | DoLaserFire | missing — no effect on hit or matching animation | LaserHit | sound |
| 13 cat, 21/22/23 bark, 35 foot, 9 spray | SimCat, MakeBark, FootFall, SimKidInside | partial — dispatch, Yard visibility, positioning and timing differ | take_audio, environment | sound |
| 7 bird raid and 14 cat jump | SimBird, SimCat | missing — no Yard-visible raid coin flip or jump cue | activity changes, take_transitions | sound |
| 24 indoor action and 36 mower | SimKidInside, DrawMower | missing — node 20 counts 3/6 and 21 counts 1/3 under frame guards, running mower states 3/4 | ENGINE GAP G1 | sound |
| 49 birth and 37/49 animated fight | YellowBirth, AnimYellowFight | partial — birth dispatched, fight animation effects absent | take_audio, Fight | sound |
| 38 trap then 37 on odd frames | LionDialog, DoAntLions | missing — no full trap effect or fight repeats during W26 | Predator | sound |
| 42 first bite and 45 follow-up or spider loop | YellowDialog, SpiderDialog | missing — no two-stage effects or every fourth spider frame | Meal, Predator | sound |
| Reverse 32, lists 0/1 and section 38 | MysteryButton, CheatKeys, DoAntLions, myBeginSoundReverse, myBeginSoundList, myBeginSoundSection | partial — Windows forwards reverse unchanged, list and section handlers empty. Check DOS special-action differences before enabling any extra sounds | Special, take_audio | sound |
| Balloon layout and suppression | DrawCurBalloons, AddMsgBalloon, BalloonIsVisible, MakeBalloon, DrawBalloons, C F-speech | partial — one plain two-line box for 2100 ms chosen by step modulo list length, missing masks, tail, scent suppression, independent clocks and first-visible arbitration | settings.chatter, Event.place | sound |
| 1200 boy | SendBoyMsg, DrawSimKid | missing — 300 tick message at character offset, including indoor and departure lines | HumanMessage, environment.speech | property |
| 1210 spider | DrawSpider | missing — five lines per mode, idle, walk, pursue, eat and flee groups. Half chance after 180 + rand64, reset after 30 + rand32 | spider, individual | sound |
| 1220 black and 1230 red | DrawCurBalloons | partial — Fight parity chooses one side. Each should have independent half chance after 60 + rand32 and cycle its own lines | Fight | sound |
| 1240 egg | DrawCurBalloons | partial — no quarter chance after 170 + rand32 or independent index | EggChatter | sound |
| 1250 queen | DrawCurBalloons | partial — no quarter chance after 180 + rand32 or last position fallback | QueenChatter | sound |
| 1260 rest | DrawCurBalloons | partial — no half chance after 120 + rand64 or last position fallback | Resting | sound |

## ENGINE GAP register

These are requirements for parity, pending engine review under D12 and D13. They are
not simulation changes in this move. The Windows-only cases need a decision before
changing a tested DOS rule. No renderer needs writable simulation state.

* **G1 — Yard actions and phase.** [Individual](../engine/include/simant/individual.hpp)
  has coordinates, partial headings and coarse activities. [Environment](../engine/include/simant/state.hpp)
  gives mowing and local impact geometry. Neither supplies the action in progress and its
  phase at an arbitrary observation, especially after load or several steps per frame.
  Expose indoors, outdoors, hidden and exit state, walking, planted foot, standing,
  pushing or mowing and indoor action progress for the man. Include indoor action changes
  for sound 24, both dog run directions and gait, cat walk/sit/jump phase and bird wing
  phase. See BoyHere, BoyFrame, NodeNum/NodeCnt, DogDir 4/5, DogFrame, CatFrame and
  BirdFrame in the Yard sources above. Keep offset tables, sprite IDs, balloon placement,
  mowing sound on redraw and rain and swarm decoration in the frontend.
* **G2 — Full graph history.** Windows drawHistGraph scales over HistCnt but draws all
  64 points from HistStart. [history_update](../core/src/step.cpp) caps count at 63.
  [Engine::statistics](../engine/src/state.cpp) returns precisely that count, excluding
  the oldest plotted point after wrap. Provide the full chronological graph samples
  with the valid scaling interval, including on load. Preserve the existing scoring window.
* **G3 — Warning threshold zero.** DoHealthSetY and DoWarnSetB compute a percentage
  from horizontal distance, including zero at the left edge. Verify hit inclusion for
  231F/2320 hex and the P ribbon's use of the same bounds. If reachable, admit and
  round-trip zero for both subjects. [SetWarning](../engine/include/simant/commands.hpp)
  and [admission](../engine/src/commands.cpp) currently require 1–100.
* **G4 — Generated tutorial file.** LoadGame and SpecialTutorialInit recognize a special
  basename and call GenerateTutorial. Provide a seeded operation for the private
  [generate_tutorial](../core/src/world_generation.cpp) path, including initialization
  and reseed semantics from Δ tutorial-file. It builds from Quick, adds 32 per side,
  counts, switches to Full and populates 30 table patches. The ordinary Tutorial choice
  runs type 0 lessons. File recognition and title belong in the frontend.
* **G5 — Exact lesson 43 timing.** Δ GiveLesson advances directly to 44 in the same
  Windows poll. The engine emits 43 and waits for map_help. Hiding the card and sending
  LessonAction can unblock play but cannot reproduce that poll, objective or wait count.
  Resolve the edition rule in RunTutor/GiveLesson with a directed timing and reload test.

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

