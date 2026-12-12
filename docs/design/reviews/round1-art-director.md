# Round 1 review: art director

Basis: rendered screenshots only. For each direction I read all 15 views at 1920x1080,
`forage`, `colony` and `yard` at 1280x720 and 3440x1440, and `forage` at 3840x2160@2x.
Scores are 1 to 10. Positions are given as view, size and place on screen.

Short names I use: **a** "field notebook" (cream paper, serif display type, three views
always open, two side rails); **b** "world first" (full-bleed world, dark floating HUD,
radial command wheel, picture-in-picture cameras); **c** "survey instrument" (white
technical chrome, condensed capitals, level and lens palettes, permanent timeline);
**d** "camera desk" (dark frame, one main and two secondary cameras, instrument deck
along the bottom, F1 to F4 camera presets).

---

## 1. Per direction

### Direction a

A calm, bookish SimAnt: you read your colony as much as you play it, with the ant on the
left, the three worlds in the middle and the colony on the right, all permanently open.
The typography is the most cultivated of the four and the cover, guide and end screens
look designed by someone with taste. In play, though, it is a cream web application
wrapped around a small game window, and the cream fights the saturated 1991 art.

| Criterion | Score | Justification |
|---|---|---|
| Visual coherence and artistic direction | 8 | One clear idea (naturalist's notebook) held from cover to defeat screen; serif plus grotesque used with discipline. |
| Information hierarchy | 7 | Your ant, then world, then colony reads correctly; but both rails carry equal weight to the world and nothing recedes. |
| Readability and typography | 8 | Best body text of the four (guide 1920 is a pleasure to read); only the census icons and red-on-cream numerals are weak. |
| Discoverability of functionality | 9 | Almost everything is a visible labelled button with its key; nothing to hunt for. |
| Efficient use of screen space | 6 | Rails take 610 of 1920 px; the lower third of both rails is empty; the red nest holds a third of the play area permanently. |
| Interaction consistency | 8 | Same segmented controls, same book icon for "explain this", same hint pill everywhere. |
| Feels like a finished game | 5 | Cover and end screens yes; in-play it reads as a well-made productivity app (form radios, outlined buttons, settings rows). |
| Keeps SimAnt's personality | 6 | The Maxis educational tone is there; the mischief is not. Cream paper is nobody's memory of SimAnt. |
| Behaviour across sizes | 7 | 3440 is the best ultrawide composition of the four (nests flank the surface); 1280 colony view crushes the world; yard at 3440 letterboxes. |

**Ten most important problems**

1. *All in-play views, 1920:* bright cream chrome (about 32% of the screen) surrounds
   dark, dithered, saturated EGA art. The eye goes to the paper, and the world looks
   dirty by comparison. **Fix:** keep the notebook for full-screen documents (cover,
   guide, history, end screens) and frame live play in a dark, low-chroma surround; or
   drop rail luminance by at least half.
2. *forage/home/raid 1920:* it does not feel like a game. Left rail "Scent shown" is six
   HTML radio buttons; "Commands" is a 2x4 grid of outlined form buttons; the right rail
   is a settings sheet. **Fix:** replace radios with pictorial swatches of each scent as
   it looks in the world; give commands icons drawn from the game art; give panels
   material and depth rather than hairlines on flat paper.
3. *colony 1280x720:* opening the colony sheet takes 610 px of 1280 and the world drops
   to a 380 px strip; the red nest disappears and the surface is a 200 px sliver.
   **Fix:** at this size the colony sheet must overlay the world (dismissable), not
   push it.
4. *forage 1920, play area:* three fixed panes. The red nest (x 955 to 1590, y 655 to
   1070) is given the same area as your own nest while you forage and it shows one queen
   in an empty tunnel. **Fix:** make secondary panes collapsible thumbnails that grow
   when something happens there.
5. *forage 1920, left rail y 780 to 1080 and right rail y 980 to 1080:* dead cream. The
   rails are sized for the longest state (experiment tools) and wasted otherwise.
   **Fix:** let the patch map grow into it, or shorten rails and return the space to
   the world.
6. *history 1920 and guide 1920:* the modal sheet sits over the play area while both
   rails stay live around it, and the "SURFACE seen from above x2" tab (x 313, y 70)
   pokes out above the sheet's top edge. Three layers compete. **Fix:** dim and inert
   the rails behind a sheet, and cover the pane labels.
7. *Right rail, "Black against red", all views:* red numerals (#b22-ish) at 13 px on
   cream, 6 px bars, 12 px census pictograms at x 1625. The single most important
   comparison in the game is the quietest thing on screen. **Fix:** double bar height,
   set the two populations as large facing numerals, enlarge caste icons to 24 px.
8. *yard 1920, bottom sheet:* "The property" block has two bars and a sentence in a
   540 x 300 box; "Colony sizes" is a nearly blank pale grid; at 3440 the yard picture
   is letterboxed with black bands above and below (y 48 to 140, y 990 to 1078) and the
   left-rail thumbnail at 3440 (x 20 to 95, y 65 to 143) shows clipped fragments of
   other artwork and text ("xperimental"). **Fix:** scale the yard to fill; fold the
   property numbers into a slim strip over the art; fix the thumbnail crop.
9. *victory 1920, left half:* event picture sits off-centre in a dark field with a
   cropped strip of the property jammed under it (y 755 to 1080), cut mid-roof.
   Two images, neither composed. **Fix:** one hero image at full height; put the
   property as a small inset on the right or drop it.
10. *Top bar, all views:* "Step 1,580" in grey and a row of five text pills
    ("II Slow Normal Fast Ultra"); the advice pill, "Show me" and "Log" are three
    nested pills inside a pill. Fussy and tool-like. **Fix:** one advice banner with
    one action; time as a compact dial with icons.

**Genuinely good, keep**

- Cover (menu 1920): the split between the original title art on black and the
  typographic list with roman numerals I to IV, a one-line pitch per game and a concrete
  Continue card. Best menu typography.
- Guide (guide 1920): contents tree, breadcrumb, serif body, marginal glossary note,
  plate caption in italic, "On this card" chips. This is the encyclopedia done right.
- The action hint at the pointer ("Pick up food double-click", "Drop the egg
  double-click", "Walk here click") with a dashed target tile.
- Defeat/victory right column: eyebrow, large serif verdict, italic rating in quotes,
  score, bars, "In numbers". The honest line "This game ended at step 44, before the
  first history sample was taken."
- 3440 forage: surface in the middle, black nest left, red nest right.
- Tutorial card (tutorial 1920, x 330 to 710, y 490 to 628) with dot progress.
- Save rows with a real thumbnail and an inline "Replace this saved game?" strip.

---

### Direction b

The only one that looks like a game at first glance: the world fills the screen and a
few dark rounded cards float on it. You play as the ant first and manage the colony when
you choose to open a panel. It buys that immediacy by hiding most of what SimAnt is, and
several of its floating elements are muddy or cramped.

| Criterion | Score | Justification |
|---|---|---|
| Visual coherence and artistic direction | 8 | Dark warm cards, one yellow accent, one rounded sans; consistent from cover to defeat. |
| Information hierarchy | 8 | World first, your ant second, everything else on request; the correct order for play. |
| Readability and typography | 6 | Headings strong; secondary text is 12 to 13 px grey on translucent brown; triangles and presets nearly invisible. |
| Discoverability of functionality | 4 | Commands, census, history, scents, queens, log all hidden behind unlabelled icons or a wheel with no visible trigger. |
| Efficient use of screen space | 8 | The world gets everything; picture-in-picture cards are the only waste. |
| Interaction consistency | 6 | Colony is a top-right panel, guide a right panel, pause a centre dialog, yard a bottom bar; "Back to my ant" appears only sometimes. |
| Feels like a finished game | 8 | Yes, most of the time; the yard and victory screens are the weak spots. |
| Keeps SimAnt's personality | 7 | Speech balloons over a full-screen garden feel right; depth and teaching are out of sight. |
| Behaviour across sizes | 7 | Corners anchor well at all sizes; at 1280 the two camera cards eat a quarter of the world; at 3440 the HUD is far from the action. |

**Ten most important problems**

1. *forage 1920:* there is no visible way to recruit, release, sound the alarm or
   exchange. The wheel in raid 1920 is good but nothing on the HUD says it exists; the
   follower count is a 40 px pill ("5") at x 285, y 46. **Fix:** a slim command strip
   under the ant card (the wheel's items as icons with keys), wheel kept as the fast
   path.
2. *forage 1920, bottom-right card:* behaviour and caste, the heart of SimAnt, are two
   30 px triangle glyphs labelled "Work auto / Breed manual"; census and history need a
   panel. A new player will not know the triangles are the main control. **Fix:**
   triangles at readable size (120 px) in the resting HUD, or a persistent "Colony"
   tab with a label.
3. *colony 1920, triangles x 1110 to 1540, y 255 to 425:* dark brown outline on
   near-black, inner guide lines barely visible; preset buttons (y 500) are dark
   triangles on dark chips. **Fix:** light strokes, filled corner colour for the
   dominant task, labelled presets.
4. *forage 1920 and 3440, bottom:* the scent overlay is opaque cyan squares on a 4x
   grid; with world scale 4x it becomes a garish chequer that hides ants and pebbles
   (x 300 to 1600, y 890 to 1070). **Fix:** render scent as soft low-alpha dots with
   intensity, never opaque tiles. The scent choice is also a single cycle button
   ("Scent ... S"); the five overlays cannot be seen or chosen directly.
5. *Top-right cluster, all views:* speed is a four-bar glyph plus one word; lightbulb
   with an orange "1" (messages? advice? log?) and a hamburger are unlabelled.
   **Fix:** label on hover is not enough; give the log a word, and show four speed
   steps as selectable.
6. *forage/home/experiment 1920, cards at x 1593 to 1895, y 82 to 455:* the
   picture-in-picture cameras cover live world, and "Home" is mostly empty brown soil
   with a small tunnel at its top edge; in forage the Yard card sits on the food patch.
   **Fix:** crop each camera to its subject (queen, entrance), half the height, and let
   them collapse to a title chip.
7. *yard 1920:* the whole lawn is darkened to about 40% and only the landing zone is
   lit. Clear, but the original art turns to mud, the scene floats in black, and the
   information is split between a bottom bar, a bottom-right legend and a bottom-left
   camera. **Fix:** keep full colour, mark unreachable patches with a light hatch,
   one consolidated yard panel.
8. *victory 1920:* the card sits on a black field with fragments of the dimmed house
   and fence sticking out left and right (x 195 to 385 and x 1535 to 1705): an
   accident, not a composition. In victory and defeat the largest words are the rating
   ("Aphid Herder", "Aardvark Fodder"); the words "won" and "lost" are 12 px caps.
   **Fix:** full-bleed event art or a clean backdrop; state the outcome as the
   headline, rating second.
9. *history 1920 (Records):* two charts 110 px tall each inside a 700 px panel, tooltips
   overlapping the plot; ten series chips above. Graphs are too small to read trends.
   **Fix:** one chart at twice the height with dual axes, or let Records go wide.
10. *house 1920:* the "house" view is a floor close-up with an outlet and the actual
    house overview is a 300 px thumbnail; the goal bar says "25 house patches" while
    the thumbnail says "4 of 37" and the cover says "24 of 37": the overview that
    carries ownership and strength is not really present, and the numbers disagree.
    **Fix:** a proper full-size house/yard overview with ownership colouring.

**Genuinely good, keep**

- Full-bleed world with the ant ring; the garden is the interface.
- The context bubble at the target ("Drop egg", "Pick up", "Found a colony here") in
  accent yellow with the mouse glyph: the clearest action affordance of the four.
- The command wheel (raid 1920): big numerals, keys, centred on the ant.
- Cover: the title art on black fading into a live garden, Continue card with four
  facts and a thumbnail.
- Pause dialog (saves 1920): three clean columns, Resume as the one yellow button.
- Guide panel: glossary term expands in place under the paragraph; "Opened from 'What
  am I?' on your ant".
- Edge pointers ("Nest hole 22", "Way out 54", "Flooded below here", "Red nest").
- Low-health state: the ant card turns orange (danger 1920).

---

### Direction c

SimAnt as a survey instrument: breadcrumb "Property > Patch L9 > Surface", level and
lens palettes, a scale bar in ant lengths, callouts with leader lines and a timeline
that never leaves. The information design is the most rigorous of the four. The look is
a GIS or analytics product, and almost nothing in it says Maxis, play or ants.

| Criterion | Score | Justification |
|---|---|---|
| Visual coherence and artistic direction | 6 | Consistent, but the direction is wrong for the brief: white graph paper, hairlines and condensed caps. |
| Information hierarchy | 7 | Where am I, what am I looking at, what happened: all answered; but white panels shout over the world. |
| Readability and typography | 6 | Condensed 10 to 11 px capitals for most labels at 1920; fine at 4K, tiring at 1080. |
| Discoverability of functionality | 7 | Level, lens, dock tabs and callouts are explicit; queen/spider finding is not. |
| Efficient use of screen space | 6 | Permanent 88 px timeline that is often blank; bottom ant bar floats over the play area. |
| Interaction consistency | 7 | One dock, one callout style, one palette style; solid. |
| Feels like a finished game | 3 | It is a tool. Victory is shown with the tool palettes and timeline still on screen. |
| Keeps SimAnt's personality | 3 | The cover demotes the logo to a corner tile. Balloons are the only humour left. |
| Behaviour across sizes | 6 | Scales cleanly up; at 1280 the dock takes 400 px and the command row disappears. |

**Ten most important problems**

1. *Whole direction:* white chrome with a drafting grid, 1 px black rules and
   all-caps condensed labels. Next to the 1991 art it looks like annotation software
   laid over a screenshot. This is the "debugging tool" the brief forbids. **Fix:** not
   a repair; the skin has to be replaced.
2. *menu 1920:* four cards pinned to the corners, a house floating in white between
   them, "SELECT A GAME" adrift at x 700, y 292, the logo in a box at top right, a
   header reading "SIMANT / PROPERTY". No focal point, no sense of a title screen.
   **Fix:** logo as hero; if the yard-as-menu idea stays, make the yard large and put
   the four choices on it.
3. *victory 1920:* level and lens palettes, breadcrumb, scale bar and timeline remain;
   the event picture is a 255 x 200 thumbnail; "THE HOUSE IS OURS" is one line of
   condensed caps. Winning the Full Game feels like opening a report. **Fix:** a
   full-screen moment with the chrome gone.
4. *forage 1920, x 130 to 1480, y 865 to 990:* the trail lens is drawn as grey-blue
   translucent blocks that smear rocks and nest holes, and the white ant bar then sits
   on top of the same area. **Fix:** dot-density scent; dock the ant bar outside the
   world or make it much smaller.
5. *Bottom strip, all in-play views:* the timeline takes the full width, and in forage,
   danger, raid and experiment it says "No samples in this saved state" or shows two
   flat lines. **Fix:** collapse to a thin line until there is history; expand on
   hover.
6. *colony 1280x720 and yard 1280x720:* the ant bar loses the entire command row
   (only "Go to my ant" remains); the "My ant" inset covers the yard's lower left and
   the out-of-bounds callout. Core verbs vanish at the minimum size. **Fix:** commands
   must survive every size; shrink the inset.
7. *Collapsed right rail (forage 1920, x 1865 to 1920, y 290 to 590):* "HEALTH" and
   "ANTS" are pairs of unlabelled 6 px vertical bars; "WORK" and "CASTE" are 30 px
   triangles. Unreadable as data. **Fix:** numerals, or remove.
8. *Top bar, all views:* 10 px caps labels ("YARD · 154 PATCHES", "HOUSE · HUMANS IN")
   over 14 px values with 9 px colour squares; the humans-out bar is a 75 px hairline.
   **Fix:** 13 px minimum for labels, bar at least 8 px tall.
9. *saves 1920:* save thumbnails are pale abstract ownership grids; three of four look
   identical. The washed-out world behind the menu is white-fogged, which makes the art
   look broken. **Fix:** real world thumbnails; dim to dark, not to white.
10. *house 1920, callout at x 1060 to 1387, y 255 to 548:* the patch preview is a flat
    cyan rectangle with a dot, and the callout covers the yard it describes;
    semi-transparent grey sheets over the house interior (x 600 to 1060, y 300 to 480)
    look like rendering faults. **Fix:** real patch thumbnail; ownership as outline and
    hatch on the floor, not veils.

**Genuinely good, keep**

- The timeline with event pins and a scrub readout ("Step 5,589 Black 5 Red 0"):
  the best single idea for making history part of play.
- The patch callout in the yard (yard 1920): owner counts, "2 patches away", and the
  action button on the callout itself ("Place the queen here", "Open this patch",
  "Move a colony here"). The best yard interaction of the four.
- Patch coordinates (J7, L9) and "Black colonies ... strength ... HERE" list.
- Lesson list by chapter with counts (tutorial 1920, right dock).
- Inspect callouts that link to the guide ("Queen in the guide", "Foraging in the
  guide").
- History chart at real size with a dual axis (ants left, health right).
- Scale bar in ant lengths: a small piece of wit in the right spirit.
- Census as a 2 x 6 table under caste pictograms (colony 1920).

---

### Direction d

A dark camera desk: one main camera, two smaller cameras, and a deck of six instruments
along the bottom, with F1 to F4 jumping between Field, Home, Raid and Property setups.
Nothing is modal; the guide, history and pause sheet replace the side cameras while the
main view keeps running. It is the most complete and the most consistent, and it frames
the pixel art well, but it is dense, small and a little stern.

| Criterion | Score | Justification |
|---|---|---|
| Visual coherence and artistic direction | 8 | Warm near-black, cream, amber, one red; grotesque for labels, serif italic for voices, mono for numbers. A real system. |
| Information hierarchy | 6 | Main camera is clearly primary; the six deck panels are all the same weight and all always on. |
| Readability and typography | 6 | Good at 4K and 3440; at 1920 the deck runs 11 to 12 px, dimmed legends and dark triangles. |
| Discoverability of functionality | 8 | Nearly everything is on screen with a key; message log and "move to another colony" are not. |
| Efficient use of screen space | 7 | Dense and purposeful; but the deck holds 26% of the height and the red-nest camera is often idle. |
| Interaction consistency | 8 | Every camera has the same header (name, target, zoom, expand); side sheets always replace the side cameras. |
| Feels like a finished game | 7 | Cover and end screens are release quality; in play it leans towards an observer console. |
| Keeps SimAnt's personality | 7 | Multiple windows on one colony is authentically SimAnt; italic advice and balloons carry the voice; too little warmth. |
| Behaviour across sizes | 8 | Best range: 1280 folds history/map into tabs, 3440 adds cameras and a Flow diagram, 4K is crisp. Some clipping at 1280. |

**Ten most important problems**

1. *Deck, all in-play views, y 800 to 1075 at 1920:* six bordered panels of equal
   size and equal contrast. The eye has no entry point, and the deck permanently takes
   a quarter of the screen. It reads as a console. **Fix:** three tiers: Your Ant
   always open and larger; Behaviour/Caste/Colonies as one "Colony" group; History and
   Map collapsible to a header strip so the cameras can grow.
2. *Deck text at 1920:* "Eats instead of carrying below 30", legend entries, "set/now",
   axis labels are 11 to 12 px; half the history legend is dimmed to about 35%
   contrast. **Fix:** 13 px floor; show only the active four series in the legend.
3. *Behaviour and Caste triangles (x 330 to 780, y 860 to 1035):* dark brown fill,
   thin grey outline, grey handle; the three preset buttons at the right are identical
   unlabelled triangle glyphs; the "i" at each panel corner is cryptic. The signature
   control of the game is the dullest object on screen. **Fix:** cream outline, amber
   handle, corner tint by dominant task, presets numbered and named.
4. *yard 1920, main camera:* the yard is drawn at about 1010 x 440 inside a 1200 x 740
   camera, with dark void above and below, then an italic caption and a legend at the
   bottom. The Property setup also keeps two patch cameras that are irrelevant while
   placing a queen. **Fix:** in F4 the yard takes the whole upper area; one inset for
   "your patch".
5. *house 1920, x 400 to 600, y 165 to 400:* colony-size bars are drawn as white
   pillars standing in the kitchen; they read as glitches. The surface camera shows a
   flat blue floor with a blob. **Fix:** size as a small stacked marker or a number on
   the patch; choose a meaningful camera target indoors.
6. *No message log anywhere:* the advice pill has "Show me" only; no Log button, no
   count. Also no visible "move to another colony", and mating flight is a 110 px
   ghost button ("In flight") at x 1782, y 1050. **Fix:** log chip beside the pill;
   property actions on the yard itself (take c's callout).
7. *forage 1280x720, x 695 to 932, y 545 to 705:* Colonies panel is clipped (the red
   portrait is cut at the panel edge), "Black 22 ants Red 23" collides; the main camera
   drops to 2x. **Fix:** at this width drop portraits and stack the panel.
8. *Top bar, x 1255 to 1910:* F-key chips, "STEP 1,580" in mono and five speed cells
   form a 650 px strip of small boxed text; the advice pill competes with it. It is the
   most "terminal" part of the design. **Fix:** group cameras as a segmented control
   with icons, hide F-keys until Alt is held, drop "STEP" to secondary.
9. *saves 1920:* the pause sheet runs to the bottom of the screen and covers History
   and Map, and the Colonies panel stretches to fill the gap; guide and history sheets
   do not behave that way. **Fix:** one rule for side sheets.
10. *Secondary cameras, forage/raid 1920, x 1215 to 1910:* "Black nest" and "Red nest"
    are large panes showing one tunnel on empty soil; during the raid the fight is in
    the main camera and both side cameras are idle. **Fix:** auto-frame on activity,
    allow one camera to be closed, and use the freed space for the main view.

**Genuinely good, keep**

- The dark warm frame: of the four, this is the one in which the original art looks
  best. Amber "SURFACE"/"YOU" tags echo the yellow ant.
- Type system: grotesque caps for instruments, serif italic for anything the game
  *says* (advice pill, balloons, rating, lesson text), mono for counts.
- F1 Field / F2 Home / F3 Raid / F4 Property presets, and the uniform camera header
  with target ("You", "Black queen", "Red queen", "Black nest hole").
- Side sheets that replace the side cameras (guide, history, pause) so play stays
  visible; "Back to the cameras".
- Cover (menu 1920): logo at full strength on black, Continue with rating in italic,
  2 x 2 game cards with key letters.
- End screens: full-height event art on black, "For sale, any price" sign, big serif
  rating, score line, chart, three buttons. Best victory of the four.
- 3440: third and fourth camera plus the "Flow" diagram (how the colony works, live):
  the only design that gives ultrawide players something new.
- "Water table: the nest is flooded below this line"; "set / now" on the triangles;
  follower underlines; guide card with "In your colony now" counts.

---

## 2. Functionality check

Items from the list that I could not find, or found only with difficulty.

**a.** Found nearly everything. Not shown: dig, eat and attack as actions (only walk,
pick up, drop appear as hints); the open message log (button present, list never
shown); auto-track is only in the pause sheet; "moving to another colony" exists as
"Move here" in the house view but is greyed and easy to miss; history's ten series are
all present. World scale and interface scale present.

**b.** Difficult: recruit/release/alarm/exchange (wheel only, no visible trigger);
census by caste (colony panel only); behaviour and caste (tiny glyphs until the panel
is opened); the five scent overlays (one cycle button, no list); four speeds (one glyph,
no visible choices); message log (unlabelled lightbulb). Not found: find queens or
spider; a full yard/house overview with ownership and strength modes (only the plain
yard, and the house as a thumbnail); moving to another colony; guide contents and
glossary index (a "Contents" button only). Dig, eat, attack not shown.

**c.** Found most. Difficult: find own ant is clear ("Go"), but queens and spider have
no finder (a "Spider" label appears only in experiment); caste presets at 1280 lose
their triangle icons; commands disappear at 1280 in colony and yard views. Scents are
three lenses (alarm, nest scent, trails) with colonies combined, so "five overlays" is
arguable. Glossary appears inline only. World scale is the "ground art x N" stepper,
not in options. Dig, eat, attack not shown.

**d.** Found most on one screen. Not found: message log; moving to another colony;
yard/house ownership and strength as selectable modes (only a legend "bars show colony
size"); glossary index. Difficult: mating flight (small ghost button in the map
panel); presets (unlabelled); automatic vs by-hand queen placement not visible in the
yard view; auto-track only in the pause sheet. Dig, eat, attack not shown.

---

## 3. Comparison

**Ranking**

1. **d** Most complete, most consistent, best frame for the art, best across sizes,
   strongest cover and endings. Its faults are density, small type and sternness: all
   fixable by subtraction.
2. **b** The best first impression and the right instinct (the garden is the game). It
   ranks second because what it hides is the substance of SimAnt, and putting it back
   means redesigning most of its HUD.
3. **a** The finest typography and documents, but the cream application shell is the
   wrong container for live play and gives the world the least room.
4. **c** The best information design in the wrong costume.

**Build on d.** Loosen it towards b: fewer permanent panels, a larger main camera,
action bubbles in the world.

**Bring into d**

- From **b**: the yellow context bubble at the target (home "Drop egg", tutorial
  "Pick up", yard "Found a colony here"); the command wheel (raid) as the fast path;
  edge pointers ("Nest hole 22", "Way out 54"); the ant card turning orange at low
  health (danger); the live-garden backdrop behind the cover's right half (menu).
- From **a**: the guide layout (guide: contents tree, marginal glossary, plate
  caption); roman numerals and one-line pitches on the cover (menu); the pointer hint
  with its input ("double-click"); the 3440 forage arrangement with nests flanking the
  surface; "In numbers" and the honest short-game sentence on the end screens.
- From **c**: the timeline with event pins and scrub readout (history, bottom strip)
  as the collapsed form of d's History panel; the patch callout with its action
  button and patch coordinates (yard, house); the chapter list of lessons (tutorial);
  the dual-axis full-size history chart; the ant-length scale bar; the census table
  under caste pictograms (colony).

**Reject outright: c.** Its skin is precisely what the owner ruled out (a tool, a
debugging view). The cover buries the title, victory has no occasion, white chrome
bleaches the art, and none of this can be patched: every surface would be redrawn.
Its ideas listed above survive; its look should not.

---

## 4. Shared defects

1. **Chrome and art are strangers.** All four set smooth vector type and generic line
   icons beside 16-pixel dithered art, and none builds a bridge: no icons drawn from the
   sprites, no palette taken from the EGA set, no pixel-true ornaments. Only d's amber
   tags and the reuse of caste portraits hint at it.
2. **Scent overlays are ugly everywhere:** opaque cyan squares (b, d), grey-blue veils
   (c), pale dot grid (a, the least bad). Nobody designed how a pheromone should look.
3. **The triangles are underdesigned in all four:** thin outline, small handle, weak
   labels, anonymous presets "1 2 3". This is SimAnt's most recognisable control.
4. **Empty nests are left as large flat brown fields** (home in all four). No design
   crops to the tunnel, shows depth, or uses the space.
5. **Dig, eat and attack are never shown** as actions; only walk, pick up, drop and
   place queen have a visible affordance.
6. **"Step 1,580" and "Slow / Normal / Fast / Ultra"** are engineering vocabulary shown
   raw in all four. No sense of time passing in the garden.
7. **Numbers disagree** across and within directions: yard 154 vs 192 patches; house
   38 vs 37; humans leave at 27 vs 25. Whatever is true, a reviewer should not be able
   to see three answers.
8. **Black colony on dark, red on light:** black-ant bars become white or cream in b and
   d, black in a and c; red numerals are thin in all. No direction has a robust
   two-colony colour pair that also works for colour-blind players.
9. **Finding the queens and the spider** is weak or absent in three of four.
10. **End screens lead with statistics.** Only a and d give the outcome a real
    headline; none uses motion-ready composition (everything is a static report).
11. **Balloon styling is unconsidered:** white rounded web tooltips in a, b, c; only d
    gives ant speech its own voice (cream, serif italic).
12. **Minimum size is an afterthought:** each direction loses something essential at
    1280x720 (a: the world; b: a quarter of the view to cameras; c: the command row;
    d: clipped panels).
