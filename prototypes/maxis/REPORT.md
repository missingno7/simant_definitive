# Four Windows

SimAnt for Windows supplies the menu, interchangeable Patch and Yard ribbons and movable child windows. The game pictures use DOS VGA colors wherever possible, while the desktop controls use measured Noto Sans in SDL.

## From the Windows edition

See [WINDOWS-LAYOUT.md](WINDOWS-LAYOUT.md) for the recovered window records, Help illustrations, RC templates, button inventory and menu sources.
The program reads SHARED/6/0, both WINGANT ribbon layouts, backgrounds, Windows-only states, bookmarks, assignment pictures and WinHelp at runtime. It expects SIMANT_WINDOWS_ASSETS or simantw_recon/assets alongside simant_recon.
The DOS art supplies the world, common button crops and inverted states, controls, triangles, ant and experiment menus, game selection, property, events, endings and Info illustrations. No extra labels or button surrounds.
I compared the ribbon groups, user keys and ant menus against Help bm28-65 and the Windows sheets, and the common controls against the DOS sheets. The Help pieces do not establish a single final desktop rectangle for each window.

## Try this first

1. From the root run `.\play.cmd maxis`. Choose Quick Game or press Enter. Watch for a minute. Shift+0 pauses and resumes. Shift+1 through Shift+4 choose Slow, Normal, Fast and Ultra.
2. Press Ctrl+8 for Surface, Ctrl+9 for Black Nest or Ctrl+0 for Red Nest. Wheel over either view, drag to pan, click Map to look there, Shift-click Map to send the Yellow Ant. Home returns to it.
3. In Edit click to go, double-click to act, hold to ask. Click the Yellow Ant or press C. Use 1 or 2 to recruit 5 or 10, 3 or 4 to release half or all, X then click a body to exchange. Use arrows to aim, W to walk, E to pick up, D to drop, G to dig, T to attack and R to request food.
4. Choose Manual and Set 2 in Behavior, then drag toward Forage. Try Set 3 in Caste and drag toward Soldiers. Switch sets and back. Click a colored corner for counts. Compare the actual bars and try Auto again.
5. Toggle a trail picture and try Ctrl+click on a bookmark, then click to recall it. Ctrl+click a user picture to reassign it on both ribbons, Ctrl+Shift+click for one. Ctrl+H shows History, Ctrl+I Info, Ctrl+T Status and F1 Help.
6. Ctrl+N, No starts another selection. In Experimental Game click the current tool and choose Add Food, Scatter, then draw. In Full Game use Q to land, double-click a site, F to found. Ctrl+Y opens the Yard and Ctrl+5/6/7 show House, Strategic and Graphic.

## What to look for in the captures

0. Watch leaves both triangles and the Patch visible as the nest grows. The engine can replace the Yellow Ant without ending the game.
1. Start shows the illustrated chooser and the first tunnel so the player can see where the colony began.
2. Ant places the numbered command picture beside the body. The engine checks availability and refused commands have reasons.
3. Explore shows trail markers and the View menu. The Map rectangle connects the overview to Edit.
4. Nest follows an actual food pickup, return through the entrance and recruitment.
5. Behaviour shows two manual presets with their knobs and current population mixes, which change at different rates.
6. Fight follows a real encounter and separately shows the Quick Game loss, score and rating.
7. Property shows the founded colony and the cutaway. Double-click a Patch to transfer. Mate, Manual, Place and relocation use the engine's eligibility and decisions.
8. Threat shows a foot and the ribbon cue triggered by the audio request. Spray and mower requests have corresponding cues. There is no advance warning.
9. Experiment shows the tool menu after adding food, ants and rocks. Ant info, dig/fill, scent and insecticide are available too. Ctrl erases walls, food or scent. Start Game returns control to the ant.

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

## Gaps and verification

The three weakest points are cramped Map space at 720p, transient zoom shimmer and incomplete WinHelp reproduction.
The frontend lacks these child windows, WINGANT ribbon decoding and continuous camera. Local adaptations reuse its text, input, widgets and world art, plus the resource reader for packed Windows pictures. No shared implementation was edited.
The public engine provides the play commands. Exact historical chatter choice, UI timing and raw map display bytes are unavailable. The Map uses observed terrain, occupants and scent with the recovered colors. The presentation selects speech lines from the original lists.
`.\play.cmd maxis build` succeeded. `python tools/check.py --generator "MinGW Makefiles" --build-dir build/product` passed all 42 tests including maxis_play. The local Debug cache uses -Og -g1 to avoid MinGW's COFF string table limit in replay and variant-heavy sources.
Only dummy video, software rendering and script runs were used for the prototype. The 42 PNGs and three reproduction scripts are under build/prototypes/maxis, at 1280x720 and 1920x1080 at 100%, and 3840x2160 at 200%. The scripted play test also checks the ending and return to selection.
