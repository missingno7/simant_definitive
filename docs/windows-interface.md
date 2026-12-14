# SimAnt for Windows layout evidence

Paths beginning with wf_ and tu_ are in D:/Prog/simantw_recon/src/recovered, using the function name or translation unit prefix to omit generated hashes. Record references are database / kind / number, followed by object index. The sources and asset files stay outside this tree.

## Ownership and placement

* wf_InitInstance and tu_simant_0000_01B6 (WM_SIZE, ribbon swap) create AntRoot with the SimAnt title, a RibbonWindow at the client top and a second AntRoot below it. The ribbon is 73 high. The same HWND alternates 0x2200 and 0x2300. There are no additional DOS strips inside Edit and Map.
* tu_simtwo_C0B2_E322 (CreateWindow, win_Open, win_Close) creates GenericWindow children with style OR 0x44000000, adds captions for types 12/18, shows, raises and hides them. tu_simtwo_B300_BC98 uses SetWindowText. This is a child hierarchy, no MDICLIENT found. tu_antedit_0000_00F4 uses horizontal and vertical system scroll ranges on Edit, 128 or 64 by 64 less visible cells. No separate SCROLLBAR-class child established.
* WINGANT/0 authored bounds (left top right bottom, before USER placement) are Edit 0 (14 22 418 347), Map 1 (118 24 634 302), Behavior Control 18 (86 285 300 477), Caste Control 19 (342 285 556 476), Yard 25 (123 18 639 295). wf_SetDefaultWindows opens Caste then Behavior then Map or Yard per MapPlane then Edit. tu_simant_D504 NewGame centres Edit. wf_SetMapTitle takes SHARED/4/1000 at MapMode or YardMode+9. Exact final offsets after USER frame adjustment and saved preferences are unknown.
* Additional WINGANT/0 records include scenario 2 (320 by 261), title 3, end game 4, Info 5 (311 128 635 348), mini 20, History Window 21 (302 258 626 459), population 23, Status 24 (318 by 186), magnifier 29 and About credits 31. Help topics General Info, Moving, Digging and Picking Up describe Edit click/double click and Map Shift equivalents. SIMANT.HLP bm17-27 depict ant information, bm28-46 ribbon pieces, bm47-62 user buttons, bm63-65 ant menus. The Win-help sheets show individual parts, not a complete desktop.
* src/resources/SIMANTW.RC OPEN and SAVEAS use STATIC labels 400/402/403 (+405), EDIT 401, LISTBOX 404 and BUTTON 1/2 Open or Save and Cancel. tu_antedit_8E56_9248 uses MessageBox for save confirmation and errors. No check-box class established. tu_gr_45FA InitMenu builds native menus. No explicit dialog font found in those templates. There is also custom game drawing, tu_gr_150E_457A requests Gaia8x8 and Gaia8x14 via CreateFont. The system face on a particular installation is unknown.
* WINGANT type 6 stores a picture, type 13 stores two bitmap IDs, type 1 is a hit region. In particular 18/19 objects 3-8 actually reference pairs 4607-4612 and 4613-4618 for Help, Auto, Manual and Sets 1-3. Per the owner's clarification the text controls are rendered as ordinary Windows buttons despite this evidence. Panel bases 4600,4620, knob 1400, fields 9-11, bars 12, triangle 13, help overlays 4601/4621 and corner toggles 15-17. History 16000 has ten series controls and Help. DOS HCEGANT/0 equivalents and tools/art_catalogue.cpp controls() establish crops and GRectInv states.

## Ribbon inventory

WINGANT/0/34 (0 17 639 90) object 1 = picture 14301. Source for meaning is ProcMapRibbonEvent, Help Patch Ribbon Bar and WINGANT object bounds. Windows alternate art is the listed picture +50. DOS equivalents are HCEGANT/0/window.object over 14000 (Map), 15000 (Edit) or 7010 (Yard).

|Object|Windows up|Action in object order|DOS|
|---|---|---|---|
|2-5|14414-17|Yard, black nest, red nest, surface|1.5,7,8,6|
|6-10|14418-22|mini-map, spider, help, status, experiment|0.5,12, 1.22,20,23|
|11-15|14409-13|black nest scent, black trail, alarm, red nest scent, red trail|1.9-13|
|16-23|14423 + function|user slots|see below|
|24-30|14439-45 or 14507-13|bookmarks 1-7 unset or set|Windows only|
|31-39|background|message, black/red adults, yellow/black/red health, black/red population and graph click region|dynamic|

WINGANT/0/35 (1 17 637 90), object 1 = 14300. tu_antedit_A4BC ProcYardRibbonEvent and Help Yard Ribbon Bar.

|Object|Windows up|Action|DOS|
|---|---|---|---|
|2-5|14400-03|Patch, House, Strategic, Graphic|25.7-10|
|6-8|14404-06|Mate, Place, Help|25.11,16,17|
|9-10|14407-08|automatic, manual dispersal|25.13-14|
|11-18,19-25|as above|user slots, bookmarks|as above|
|26-36|background|queen count, adult counts, colony totals, health and population|dynamic|

data_startup_buttons, tu_simant_0000_01B6 DoUserButton and DoBookMark, wf_UpdateUserButtons and simant_recon/evidence/semantic/windows/differences.json (view.user-buttons and view.bookmarks) give both defaults 15,0,1,3,7,6,5,10. WINGANT/0/36 uses 7200 with two columns of eight, Ctrl changes both, Ctrl+Shift one. Functions 0-15 are Behavior, Caste, History, Info, trails, Pause, cycle speed, Music, Mystery, Sound Effects, Silly, AutoTrack, Events, Messages, Save and go to my ant. DOS art counterparts 1.15,17,19,21,14, 0.15, Windows, Windows, 1.18, Windows for 9-14 and 1.16. Ctrl stores a shared bookmark, click recalls. No dedicated third disabled image established for two-state controls.

AntMenu and WINGANT/0/7,8,32 use 4500/4502/4504 (worker, queen, spider), help 4501/4503/4505. EditScentMenu 6 uses 6000. MapToolsMenu 9 uses 5000 (ant info, barriers, dig/fill, ants, food, trails, insecticide, start game). 10/11 are 5010/5011. Submenus 12-17 are 5001,5005,5006,5002,5003,5004 (barrier, scent, spray, dig, side, quantity). Active Windows tool pairs are 14500-06 and 14550-56.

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
* The menu bar and popups support Alt, heading shortcuts, arrows, Enter, Escape, checks, dividers and accelerators. Alt opens File immediately. Options adds interface sizes. There is no native system menu, accessibility bridge or separate check box template.
* Child frames raise, move by caption and hide with X. Reopen under Window. Edit, Map/Yard and Info resize at bottom right and maximize or restore by caption double-click. Triangle and History sizes follow the art. No iconization or saved desktop positions.
* Resize retiles Edit left, Map right and the triangles below Map instead of preserving the overlapping authored bounds. Yard expands when necessary. The host minimum is 640 by 480. Small layouts constrain Map. Integer artwork defaults to twice the display scale when it fits. System text has a readability floor.
* Edit scroll bars have clickable tracks and draggable thumbs without arrow buttons. Drag and Ctrl+arrows pan Edit, with edge scroll after motion. Map pans when enlarged. Wheel zoom eases around the pointer to integer stops with nearest sampling. Fractional motion can shimmer. No kinetic fling.
* Text buttons including Auto, Manual and Sets follow the owner's standard-control clarification even where WINGANT contains picture pairs. Hover, press, selected, disabled, Tab, Shift+Tab, Enter and Escape are implemented in SDL. Text labels, messages and tooltips are measured. No platform theme or native focus service.
* Modal dialogs and message boxes use in-client captions and push buttons. Menus and dialogs suspend the simulation clock. Picture menus stay open for a click. Hold and right-click show information. Pointer and feedback use simplified cues. Disabled pictures are dimmed where no third state was established. The wider DOS mini-map picture uses extra space.
* Open and Save use a scrolling list with Up/Down, wheel and double-click, static labels and a simple name field with letters, digits and Backspace. There is overwrite confirmation. Saves use engine data in Saves beside the executable. No system file browser, directory changes, clipboard, full edit control or DDE.
* F1 presents decoded topic text and links without full WinHelp formatting, embedded illustrations or search. Info uses original card content with reflowed text. Missing DOS picture references remain missing. Tutorial coaching, About, event timing, speech selection, population, history, status and Yard animation are approximations.
* No permanently unavailable simulation action identified in the five menus. Context limits include absent spider, tracking without a body, unavailable ant actions, Mate, Place and dispersal. Full Game uses the original experiment refusal picture. Tool strokes apply on release. Long Full Game victory, forced relocation, every lesson and physical audio output remain unverified.
