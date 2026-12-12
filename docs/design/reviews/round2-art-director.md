# Round 2 review: art director / UI lead

Basis: rendered screenshots only. For both finalists I read all 16 views at 1920x1080 and
1280x720, `forage`, `home`, `colony`, `yard`, `log` at 3440x1440, and `forage`, `colony` at
1280x1024 and 3840x2160@2x. Coordinates are in the pixels of the named screenshot.
The 3440 and 3840 shots were displayed to me downscaled (about 75% and 67%), so my
statements about small text at those two sizes are less certain than at 1080 and 720.

Short version: **build D, with B's interaction layer and warmth grafted on.** Confidence
about 65%. Neither is shippable as drawn. B is the more inviting first screenshot, D is the
better game to live in for forty hours and by far the better layout system.

---

## 1. Per finalist

### B

A full-bleed world with rounded brown "pill" panels floating in the four corners, a yellow
accent and a friendly geometric typeface. It reads immediately as a game, the pointer
tells you what a click will do, and the main menu is the best single screen in either set.
It is also the more generic of the two: take away the pixel art and the chrome could
belong to any cosy management game or a well-made web app, and it does not adapt to the
window at all.

| Criterion | Score | One line |
|---|---|---|
| Visual coherence and art direction | 7 | One consistent material (brown pill, yellow accent, keycap chip) but it is a safe, borrowed look; nothing in the chrome says SimAnt. |
| Information hierarchy | 6 | The ant card is right; then a two-row key legend outranks the colony, and the colony's state is two unlabeled 40 px triangles. |
| Readability and typography | 8 | Large, high-contrast, comfortable at every size; a single voice for everything, so jokes, warnings and labels all sound the same. |
| Discoverability | 7 | Everything about the ant is on screen; views of the red nest, the census and the presets are one or two steps away and not signposted. |
| Screen space | 6 | World is 100% of the frame behind the HUD; unobscured about 80% at 1920x1080, about 65% at 1280x720. But in nests and the yard a third to a half of that is dark void. |
| Interaction consistency | 6 | Same action offered four ways (legend bar, pointer menu, wheel, pause key list); the right-hand preview slot changes what it shows from view to view. |
| Feels like a finished game | 7 | Menu, pointer menu and yard do; the pause modal and the Colony panel are a settings page and a card dashboard. |
| SimAnt personality | 6 | Keeps the art and the texts; loses the "many windows on one ant world" character and gives the humour no typographic stage. |
| Behaviour across sizes | 5 | Panels are the same pixel size from 720p to 3440; it only crops. 720p is crowded, ultrawide is four islands 3,000 px apart. |

**Ten most important problems, most severe first**

1. **The permanent key legend.** `forage-1920x1080`, bar at x 24-803, y 120-192; at
   `forage-1280x720` it is x 17-795, 61% of the width, on top of the world's upper left.
   It is a cheat sheet (D E G F, 1 2 3 4, A X 0 Q) shown forever, and it is the second
   thing the eye lands on. *Fix:* remove it from the resting HUD. Keep the pointer menu as
   the primary affordance, show orders as a compact row attached to the ant card only
   while followers exist or a modifier is held, and move the full list to a hold-to-show
   overlay.
2. **No size adaptation.** `forage-1280x720`: map panel (17-445, 470-703), colony card
   (952-1263, 538-703), legend, ant card and previews cover about a third of the frame,
   and the player's ant at (718, 590) sits in the 500 px slot between the two bottom
   panels. `tutorial-1280x720`: the lesson card (460-938, 588-703) is wedged between them
   and hides the ground the lesson is about. `guide-1280x720`: "Read next" chips touch the
   bottom edge (y 685). *Fix:* a compact tier below about 900 px of height: minimap
   without the scent list, colony card as a single strip, previews collapsed by default.
3. **You cannot hold both nests and the surface in your head.** The right-hand preview
   slot shows "Black queen" + "Yard" in `forage`, "Nest hole" + "Red queen" in `home`,
   "Nest hole" + "Black queen" in `danger`, one preview in `raid`. The only persistent view
   switch is "Surface | Nests" inside the map panel (330-445, 846). A new player will not
   learn where the red nest is. *Fix:* a fixed view switch (Surface, Black nest, Red nest,
   Yard) in the top bar, and previews with fixed identities.
4. **The colony at rest is illegible.** `forage-1920x1080`, bottom right (1765-1880,
   940-1020): two 40 px triangles with a dot, captioned "Behavior auto / Caste manual".
   No percentages, no corner labels, no census. The game's central control is an icon.
   *Fix:* three percentages per triangle at rest, or D's live deck triangles.
5. **Dead space in nests and yard.** `home-1920x1080`: the nest is a boxed column x
   570-1465, dark void either side; `colony-3440x1440`: the nest box is about a quarter of
   the width. The label "Undug earth. Dig to make room" floats in the void at (1515, 752)
   and is cut by the Log panel in `log-1920x1080` ("Undug ear", x 1398-1462). `yard`:
   the picture floats on near-black with a 200 px empty band left, right and below.
   *Fix:* use the void: the other nest's camera, the census, or scale the nest to fill.
6. **The scent list is always open.** Map panel, x 300-437, y 875-1010: seven rows of
   radio list for a mode most players change rarely, permanently on screen. *Fix:* one
   chip showing the current overlay, opening a popover; S cycles as now.
7. **The command wheel duplicates the legend and covers the fight.** `raid-1920x1080`:
   370 px ring centred on the ant (840-1200, 355-720) at the moment enemies are adjacent;
   every slice is also in the bar above and has a key. "Field guide F1" and "Help 0" are
   in a combat wheel. *Fix:* if it stays, six order slices only, opened at the pointer,
   half the size; otherwise drop it.
8. **Pause, save and settings is a web settings page.** `saves-1920x1080` (392-1528,
   213-868): three columns plus a key table, ten toggles and segmented controls, truncated
   save lines ("Aardvark Fodder, score 274,..." at 958, 521; "3,692,0..." at 958, 615).
   *Fix:* separate Pause (resume, save, load, guide, leave) from Settings; give saves a
   full-width row with a date; never truncate the score.
9. **Notifications break at small sizes and compete with chips.** `danger-1280x720`:
   "Your health is low - Find som..." truncated (460-690, 40), the Log link is gone, and
   "Way out 54" (582-697, 96) sits on the tunnel it points along. At 1920 the pill, the
   Log button badge and the highlighted preview frame all signal the same event.
   *Fix:* wrap to two lines instead of truncating; one signal per event.
10. **End screens are a bottom sheet, not a moment.** `victory-1920x1080`: the rating
    "Aphid Herder" (700, 870) is smaller than the title "Full Game won"; at 1280x720 the
    four sparklines and "Main menu" disappear. `defeat`: "no history to show" leaves the
    right block half empty. Also in play, `forage-1920x1080` y > 1000: the world ends and a
    black strip shows under the bottom panels. *Fix:* full-screen end card with the rating
    as the headline (see D), and clamp the camera so the world edge is never exposed.

**Keep from B**

* The main menu: logo left, live dimmed world behind, Continue card with patches held,
  house progress, score and rating, four new-game cards (`menu-1920x1080`).
* The pointer menu: stacked actions at the cursor with mouse and key chips ("Pick up
  food / Eat it", "Drop egg", "Attack", "Move to this colony", "Place the queen here").
* The ant card: portrait ring that turns orange, large health number, the "eats below 30"
  marker on the bar, follower chip.
* Log entries with actions on the newest entry ("Show me", "Set behavior", "Guide").
* Records: two small charts split by unit, the marker with a "then / now" table.
* Yard patch card with the "Colony strength" list and per-colony "Go" buttons; the
  "Back to my ant - Home" pill.
* Colony panel wording: "set by you / what the ants are doing now", "now 48%".
* Plain-language depth labels ("5 ant lengths down"), "Flooded below here", "Way out 54".
* Experimental tool tray with numbered picture buttons and the inspect card with "Read
  about it in the guide".

### D

A docked layout: a slim top bar, up to three live cameras (surface, black nest, red nest),
and a bottom deck with your ant, the colony (census and both triangles live) and the map.
It has a real typographic idea: an italic serif for everything the game says to you, a
condensed sans for labels, monospaced numerals for data, which gives the original's dry
humour a voice. It is the faithful descendant of SimAnt's many-windows desk, and it is
also one notch too close to a monitoring console.

| Criterion | Score | One line |
|---|---|---|
| Visual coherence and art direction | 8 | A distinct, authored look (field notebook meets control desk); hard 1 px frames suit the pixel art; occasionally austere. |
| Information hierarchy | 7 | The three cameras and the deck have fixed jobs; inside the deck everything is the same weight and the player's health is too quiet. |
| Readability and typography | 6 | Best type system of the two, set too small and too grey: 12-13 px labels, grey-on-brown footers, slashed zeros that read as 8. |
| Discoverability | 8 | Almost the whole feature list is visible without opening anything; a few controls are cryptic icons or numbers. |
| Screen space | 7 | Main camera about 52% at 1920x1080 and 49% at 1280x720 (about 71% and 63% counting the two nest cameras); 64% main with the deck folded (`raid`). No void: every pixel has a job. |
| Interaction consistency | 8 | One pointer grammar, one sheet position ("Back to the cameras"), one place for views and speed; two styles of action chip next to the ant. |
| Feels like a finished game | 6 | `raid` (deck folded) and the end screens do; the default deck reads as a dashboard, the menu's right half as a form. |
| SimAnt personality | 8 | Multiple windows on one world, the triangles always in reach, the italic voice for "Your queen mates with termites!": this is recognisably SimAnt. |
| Behaviour across sizes | 9 | Genuinely designed for each: 720p compresses cleanly, 1280x1024 gains tall cameras, 3440 adds a third column, a History strip and the Flow diagram, 4K@2x is crisp. |

**Ten most important problems, most severe first**

1. **The default state is a dashboard.** `forage-1920x1080`: the deck is y 835-1075, a
   quarter of the height, with about fifteen live widgets under a world that gets 52%.
   The eye is pulled down to numbers while the ant is walking. `raid-1920x1080` proves the
   alternative: deck folded to one strip (y 1020-1072), world 1380x955, one nest camera.
   That frame is the best gameplay screenshot in either set. *Fix:* make the folded strip
   the default in play; the deck opens on Tab or when the pointer goes to the strip, and
   opens itself when the colony needs a decision. The strip must carry health, followers,
   carried item, black/red counts and the two triangle read-outs, as it already nearly does.
2. **Type too small and too low in contrast.** `forage-1920x1080`: pointer line (y 1057),
   census labels (y 965-1055), "Sets" rows (y 1048), camera footers ("1 queen - 4 eggs -
   6 larvae ...", y 414 and 806), message ages ("40 s", x 1865) are 12-13 px in grey on
   dark brown. The monospaced zero with a slash reads as 8 or theta ("0 followers" at
   118, 935; the census zeros at 559, 1000-1037). *Fix:* 14 px minimum at 100% scale,
   plain zero, raise secondary text contrast, default interface scale by resolution.
3. **Your own health is underplayed.** The bar is 100 px wide (80-183, 962). In
   `danger-1920x1080` with health 19 the only changes are an amber label and one line of
   amber text; the portrait does not react, the camera frame does not react. This is the
   number that kills you. *Fix:* B's ant card treatment (large number, ring that changes
   colour, threshold marker), a pulse on the strip and a vignette on the active camera
   below the eat threshold.
4. **"Eat" does not exist as an action, and the pointer line lumps verbs.** The deck says
   "Below 30 it eats what it picks up" and the pointer line says "Dig - Pick up - Attack"
   for one button. Near the ant there are two different chip styles: a yellow filled pill
   at the pointer ("Enter the nest", 247-378, 766) and an outlined "Space / Drop the
   food" box (627-770, 488). *Fix:* B's stacked pointer menu (primary action with mouse
   glyph, alternates with keys, including Eat), one chip style.
5. **The scent overlay damages the art.** `forage-1920x1080`: the black nest scent is a
   grey-green wash over half the surface with pale blue outline polygons and stray
   one-tile outlined squares (637, 235; 637, 521; 1117, 787; 1190, 808). It looks like a
   selection mask or a debug layer and flattens the tile art beneath. With five overlays
   and 200 ants it will be noise. *Fix:* B's dithered fill with intensity steps, no
   outlines, the world left at full colour where there is no scent.
6. **Opening a sheet duplicates and evicts.** `colony-1920x1080`: both triangles are on
   screen twice (deck 495-1200 and sheet 1230-1895), the counts three times; meanwhile the
   Map and scent panel have vanished from the deck (same in `history`, `guide`, `log`,
   `saves`) and both nest cameras are gone. *Fix:* when the Colony sheet is open the deck's
   colony slot gives way to the map; consider keeping one nest camera above a shorter sheet.
7. **Sheets are a fixed 37% column whatever the content.** `guide-1920x1080`: 380 px of
   empty panel between the article and "Read next" (y 560-940); `log-1920x1080`: empty
   from y 720 to 1020; `history-1920x1080`: one large chart with two axes (counts left,
   percent right) and no cue which series uses which; "Ants eaten" on a 0-25 axis next to
   health in percent. *Fix:* B's split charts and "then / now" table; let short sheets be
   short and return the space to a camera.
8. **Cryptic chrome.** The hamburger at (22, 22) is the only door to save, load and
   settings and has no label; the two icons at (1865, 22) and (1897, 22) are unlabeled;
   "Sets 1 2 3" are coloured bars with no names in the deck (named only in the open
   sheet); "(shift)2 All"; "Silly" as a setting; "Fixed" on the camera in `experiment`;
   two different "Open" buttons in the 3440 deck. *Fix:* text labels on the top bar
   ("Menu"), named presets, "Ant chatter" with "Silly" as the wink in the description.
9. **Menu and end screens have no world in them.** `menu-1920x1080`: the right half
   (x > 1056) is a flat near-black form with 240 px empty above and 290 px below, "Quit"
   alone at (1846, 822). `victory-1920x1080`: the picture sits in a black field (24-786,
   242-690) with the "FOR SALE" sign overlapping below it and 240 px of black above.
   `defeat-1920x1080`: the chart is an empty axis with a legend. *Fix:* B's menu
   composition (live world behind, richer Continue card); scale end pictures to fill the
   left column; hide the chart when there is nothing to draw.
10. **Yard is cluttered at the edges and thin in the middle.** `yard-1920x1080`: the nest
    picture-in-picture (1485-1903, 570-820) covers the lawn's right corner; a hint pill,
    a legend strip and status chips stack at bottom left (y 750-815); "That location is
    out of bounds" (903-1087, 423) is shown at the same time as the valid "Place the new
    queen - J11" chip, which reads as two pointers. The property deck has a hole (500-740,
    960-1030) and at 3440 one colony's bar stretches 860 px to show the number 7.
    *Fix:* B's patch card and strength list; move the nest inset into the deck; one
    pointer message at a time; cap bar widths.

Also: the tutorial banner (`tutorial-1920x1080`, 17-1381, 712-820) covers the bottom
110 px of the camera the lesson is teaching in; dock it in the deck's place instead.

**Keep from D**

* The three-camera layout with fixed identities, per-camera zoom, follow target ("You",
  "Black queen") and the brood line in each footer.
* The top bar: mode and goal at left, one advice line with "Show me", view tabs and speed
  as one segmented control.
* The folded deck strip (`raid`) and the Tab toggle.
* The type system: italic serif for the game's voice and speech bubbles, big serif rating
  on the end screens ("Aphid Herder", "Aardvark Fodder").
* Coloured, corner-labelled triangles with "your setting" and "the colony now" markers,
  live in the deck; mirrored black/red census bars.
* Messages with numbered pins on a history line, source tags (You / Colony / Red) and the
  expanded entry with facts ("Red ants on the surface 22 - Black soldiers 8").
* Off-screen direction chips with distance ("Spider 39", "Red nest 91"), the "YOU"
  bracket, "TO THE SURFACE", the water-table line with its label.
* The ultrawide extras: Flow diagram and History strip in the deck.
* The field guide: breadcrumb, highlighted glossary term with the definition below, a
  Glossary button, "In your colony now", "Read next" tiles.
* Paused banner "The world moves one step each time your ant does"; keys grouped by
  Your ant / Orders / Views / Game.
* Property deck: "To win the full game" with the 25-patch pip row.

---

## 2. Functionality check

**B**

* Not found: a persistent control to view the **red nest** (only when the preview slot
  happens to show "Red queen - Go F3", or via Map > Nests); a **glossary index** (terms
  are only inline in cards); a quick **sound toggle** outside the pause modal.
* Found with difficulty: **census by caste** (only inside the Colony panel); **presets**
  (inside the Colony panel, unlabeled triangle icons with text); **Auto/Manual** state
  (legible only as the words "auto / manual" under 40 px icons at rest); **surface vs
  black nest switch** (in the map panel, not in the view); **new game** from inside a
  game (via "Leave game" only); **Yard** (a "Y" tab on the colony card and a preview
  that is not always there); **drop** (only contextual, "Drop egg").
* Found clearly: walk, dig, pick up, eat, attack; recruit 5/10, release half/all, alarm,
  exchange, help; health and carried item; black vs red health and population; overview
  map; five scent overlays; find ant, both queens, spider; yard and house, ownership and
  strength, mating flight, automatic/manual placement, move to a colony; ten history
  series, four at a time, score and rating; advice pill and log with filters; pause and
  four speeds; Experimental tools (eight, scent sub-row, paint/erase); tutorial lessons
  with list and skip; guide with linked terms; save, load, six options, both scales; four
  game types; victory and defeat.

**D**

* Not found: an explicit **Eat** action (only the rule "below 30 it eats what it picks
  up"); **load a game** and **new game** are only at the foot of the pause sheet behind
  an unlabeled hamburger.
* Found with difficulty: **presets** in the deck ("Sets 1 2 3", colour bars, no names);
  **save/settings** (hamburger at top left); **attack / dig / pick up** as distinct verbs
  (one line, one mouse button); **ant chatter** (called "Silly"); the two unlabeled
  top-bar icons at far right; **dig** in Experimental versus the ant's dig (same word).
* Found clearly: walk, drop (Space), recruit 5/10/all, release half/all, alarm, exchange,
  help; health, carried item, followers; black vs red health and population and full
  census, always on screen; both triangles with Auto/Manual, always on screen; Surface /
  Black nest / Red nest / Yard tabs; map; five scent overlays with a strength key; find
  ant, both queens, spider, with distance chips; yard, house, strategic, graphic; colony
  list with strength and "Go"; mating flight, automatic/manual placement, "Move to this
  colony"; ten history series with a four-of-four counter, score and rating; advice line,
  Messages with count, log with timeline; pause and four speeds; eight Experimental tools
  with black/red; tutorial with "Up next"; guide with contents, glossary and links; save
  with replace confirmation, six options, world scale 2x-6x and interface scale; four game
  types; victory and defeat.

D exposes more of the list at rest than B does after two clicks.

---

## 3. Verdict

**Build D.** Confidence about 65%.

Why not B: its strengths are a layer (menu, pointer menu, ant card, wording) that can be
lifted onto another layout in days. Its weaknesses are structural: no layout system across
sizes, no fixed place for the three worlds the player has to watch, the colony reduced to
an icon, and void wherever the world is not a full rectangle. Fixing those means
rebuilding B into something like D.

Why D, and why only 65%: its weaknesses are mostly tuning (type size, contrast, default
deck state, overlay rendering, labels), and it already has the hard parts: a layout that
is right at five sizes, a typographic voice, and the triangles and census where SimAnt
players expect them. The risk is real, though: if the deck stays open by default and the
type stays small, D ships as "a monitoring tool around a small game window", which is
exactly what the owner said it must not be. The decision stands or falls on change 1
below. If the team will not commit to it, build B with D's top bar and cameras instead.

Is it good enough to build yet? The layout and system, yes. The resting play screen, the
menu and the end screens need one more design pass (below) before implementation, and
that pass should be reviewed on screenshots of a busy game: 200 ants, a nest 60 rows
deep, a dozen messages, two overlays in a session. Neither set shows one.

**Bring from B into D**

| From B (view, element) | Into D |
|---|---|
| `menu`: live world backdrop, Continue card with patches held / house / score / rating | Replaces D's flat right half; keep D's serif subtitles |
| `forage`, `home`, `raid`, `yard`, `house`: stacked pointer menu with mouse and key chips, including "Eat it" | Replaces D's yellow pill and "Space / Drop" box |
| `forage`, `danger`: ant card (ring that changes colour, big health number, "eats below 30" marker, follower chip) | Replaces the left of D's "Your ant" panel and the folded strip's ant block |
| `forage`, `danger`: dithered scent fill | Replaces D's wash and outlines |
| `history`: two charts by unit, "At the marker: then / now" table | Replaces D's dual-axis chart; keep D's checkbox legend |
| `log`: "Show me / Set behavior / Guide" on the entry | Added to D's expanded message |
| `yard`, `house`: patch card, "Colony strength" list with "Go", "Back to my ant - Home" | Into D's property deck and yard overlay |
| `colony`: "set by you / what the ants are doing now", named preset buttons | Labels for D's markers and "Sets" |
| `home`: "5 ant lengths down" | Replaces D's bare depth numbers once per camera |
| `experiment`: picture tool tray and inspect card with guide link | Replaces D's two-column tool list |
| `saves`: save rows with thumbnail, rating and score; `victory`: world behind the card | Into D's pause sheet; behind D's end screen |

**Changes D needs before implementation, most important first**

1. Folded deck is the default play state; deck opens on Tab, on hover of the strip, or
   when advice needs a colony decision. Verify at 1280x720 that the main camera gets at
   least 60%.
2. Type and contrast pass: 14 px floor, plain zeros, secondary text contrast up, interface
   scale chosen from the resolution on first run.
3. Health and danger: B's ant card, threshold behaviour on the strip, a reaction on the
   active camera frame.
4. Pointer menu from B with an explicit Eat; one chip style; split "Dig - Pick up -
   Attack" into what the pointer is actually over.
5. Scent overlay re-rendered (dither, no outlines), tested with each of the five and with
   a crowded surface.
6. Sheets: no duplicated triangles, the map stays reachable, short sheets are short,
   split charts.
7. Label the chrome: "Menu", named presets, "Ant chatter", tooltips on the two icons.
8. Menu and end screens: world behind the menu, end pictures fill the column, no empty
   charts.
9. Yard edge cleanup and patch card; tutorial banner out of the camera.
10. Soften the console: fewer 1 px boxes inside panels, more air in the deck, one accent
    colour for "yours" (yellow) used sparingly; keep the frames around cameras.

---

## 4. A first hour of play in D

**Minute 0, menu.** The logo is confident, the four game types are clear, the tutorial is
first. *Lost/annoyed:* nothing moves and the right half looks like a launcher dialog; a
new player does not yet know this is a game about a living patch of ground. "Credits"
has the same weight as "Field guide".

**Minutes 1-10, tutorial.** Lesson banner in italic serif inside the surface camera, a
progress row of 56 segments, "Up next" with three titles. This is good.
*Lost/annoyed:* (a) the screen opens with all three cameras and the full deck: two nests
the player has not met, two triangles, a census of zeros and a scent list, all before
lesson 7 "Move on surface". The tutorial should start with one camera and the folded
strip and introduce panels as lessons reach them. (b) The banner hides the bottom 110 px
of the camera; the ant can walk under it. (c) "Lesson 7 of 56" with 56 thin segments
looks like a long sit; group them into chapters. (d) Speed shows "Slow" selected with no
explanation why. (e) The top line says "Nothing needs you right now" while the lesson is
asking for something.

**Minutes 10-20, first foraging trip.** "YOU" bracket, direction chips to the nest and
the spider with distances, the pointer chip changes to "Pick up food". Recruiting with
1 and 2 is on the deck with its keys.
*Lost/annoyed:* (a) health drops and nothing tells them how to eat; "Below 30 it eats
what it picks up" is 12 px grey under the bar, and at 19 health the screen barely
changes. (b) Carrying food, two prompts appear near the ant in two styles ("Space Drop
the food" under the ant, a yellow pill at the pointer); which one is "the" action?
(c) They press S or click a scent to find the trail home and half the world turns
grey-green with blue outlines; many will think something broke. (d) "Spider 39": 39
what? (e) The pointer line at the very bottom, the one place the mouse grammar is
explained, is the smallest text on the screen. (f) The two nest cameras keep moving in
peripheral vision while they are trying to steer; there is no obvious way to learn that
the icon at (1865, 22) changes the layout.

**Minutes 20-35, first fight.** Red ants arrive; the advice line reads "The red ants are
attacking!"; speech bubbles in italic ("Better dead than red!") are a delight; the
pointer chip says "Attack"; the red nest camera shows what they are up against.
*Lost/annoyed:* (a) followers are a count ("7 followers") and thin yellow underlines
under ants; in a melee of 30 it will be hard to tell mine from the rest, and whether
"Recruit 10" worked. (b) "Alarm scent" and "Exchange" sit beside each other with no
hint what Exchange does or that it can save their life; a one-line tooltip is needed.
(c) Health is still a 100 px bar while they are being bitten. (d) When the ant dies, the
only trace is a line in Messages ("Your ant has been killed", "You have been reborn!");
the camera jump to the nest needs a beat and a card. (e) The deck's "(shift)2 All"
reads as a typo.

**Minutes 35-50, first look at the colony controls.** Advice: "Your nest needs
expansion - Show me". The triangles have been on screen all along; "Open" gives the large
version with "now 48% - 12 ants" at each corner and three sets.
*Lost/annoyed:* (a) "Show me" is the right button, but what it shows must be the Behavior
triangle with Dig highlighted; the screenshot does not show that link, and without it the
advice is a riddle. (b) Auto / Manual: dragging in Auto either does nothing or silently
switches mode; neither is shown. (c) "Set 1 / Set 2 / Set 3" mean nothing until opened;
"50 / 25 / 25" under Caste Set 1 is three numbers with no order given. (d) The open
sheet shows the same triangle again in the deck directly to its left; players will try
both and wonder if they are different settings. (e) The sheet has removed the map and
both nest cameras, so they cannot watch the diggers respond to the change they just
made, which is the whole pleasure of the control. (f) Caste: "Breeders 0%" with no word
on why one would ever raise it; a single line ("needed for new queens: Full Game") would
do. (g) "Back to the cameras" is the close button; Esc should do the same and say so.

**Minutes 50-60, saving and leaving.** They look for Save. It is behind the unlabeled
hamburger at top left, in a sheet titled "Game Paused" that also holds settings and a key
table. *Lost/annoyed:* pausing to save is fine, but the sheet opens on a replace
confirmation in the mock-up, the settings they did not ask for fill the middle, and "Load
a game / New game / Quit" are small grey buttons at the bottom. They will also discover
here, for the first time, that F1-F4 switch views and Tab folds the deck; those belong in
tooltips on the controls themselves.

Net: the first hour in D is never short of information and is twice short of guidance:
at the first low-health moment and at the first colony decision. Both are fixed by
changes 1, 3, 4 and 6 above.
