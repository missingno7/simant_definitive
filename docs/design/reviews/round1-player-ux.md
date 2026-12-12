# Review 1: player UX (simulation and strategy games, from the player's seat)

Basis: rendered screenshots only. For every direction all 15 views at 1920x1080, `forage`,
`colony`, `yard` at 1280x720 and 3440x1440, `forage` at 3840x2160@2x. Positions are given
as "view size: place on screen".

Short names: **a** = cream three-column "field notebook"; **b** = full-bleed world with
floating dark HUD; **c** = white "survey / blueprint" chrome with rails and a timeline;
**d** = dark "control room" with a main camera, side cameras and an instrument deck.

---

## 1. Per direction

### Direction a

A tidy, cream-coloured desktop application wrapped around three simultaneous world views:
everything the game can do is written out in words in two side columns. It is the
easiest of the four to learn in the first five minutes, and the calmest to read. After
an hour it feels like operating a well-made web dashboard about ants, not like being an
ant: the world is a framed exhibit in the middle third.

| Criterion | Score | Why |
|---|---|---|
| Visual coherence, art direction | 6 | Consistent serif-plus-sans system, but pale paper chrome next to saturated dithered pixel art are two different products side by side. |
| Information hierarchy | 7 | "You" top left, rivalry top right, advice top centre: clear; but all six right-hand blocks have equal weight. |
| Readability, typography | 8 | Best body text of the four; dark on cream, generous sizes, numbers align. |
| Discoverability | 8 | Commands, scents, finders, triangles are all on screen with labels and keys. |
| Use of screen space | 5 | 1920: side columns take 620 px of width; both have dead lower thirds; the played view is small. |
| Interaction consistency | 7 | One pattern for overlays (History, Guide, Pause) with "Back to..." buttons; context hint at the cursor everywhere. |
| Feels like a finished game | 4 | Reads as a productivity or web app; no moment has drama (danger is a red pill and a red number). |
| SimAnt personality | 6 | Original art and balloons kept, three-window habit kept; chrome carries none of the humour. |
| Behaviour across sizes | 7 | 1280 collapses the right column to an icon rail (good); 3440 puts nests left and right of the surface (good); yard letterboxes. |

Ten most important problems:

1. **a/home, a/colony, a/danger 1920: the view I am playing in is not the big one.** When
   my ant is in the nest, the surface strip (y 55-360) and the red nest (x 1135-1590)
   still take 45 % of the world area and the red nest is 90 % empty dirt. Fix: the pane
   containing my ant is always the dominant pane; the others shrink to labelled thumbnails
   that expand on click.
2. **a/forage 1920: world gets 1290x1020 of 1920x1080 and is cut into three.** The surface
   I forage on is 1275x590. Fix: collapse the right column by default (as at 1280) and
   let the left column auto-hide its lower blocks; give the active view at least 70 % of
   the screen.
3. **All play views: cream panels beside dark earth produce constant glare and pull the
   eye off the world.** For an hour-long session the brightest thing on screen is empty
   paper (left column below y 770, right column below y 980). Fix: darken the in-game
   chrome (keep paper for menu, guide and end screens), or shrink it to floating cards.
4. **a/danger 1920: no urgency.** Health 19 is a small red number at (278,181) and the
   bar stays yellow; flood is a blue caption reading "flooding below row 50" (row numbers
   are developer language). Fix: bar turns red and pulses, portrait frame changes, the
   flood line gets a label in player terms ("water is rising, climb out") and "Show me"
   points to the exit.
5. **Dig, attack and eat have no visible control.** Only "Pick up food double-click" and
   "Drop the egg double-click" appear as cursor hints; the COMMANDS block has recruit,
   release, alarm, exchange, stop. A new player cannot learn digging from the screen.
   Fix: a small "what a click does here" legend under COMMANDS (walk, dig, pick up, eat,
   attack) that highlights the action currently under the cursor.
6. **a/colony 1280: opening the colony panel covers 610 px (x 670-1280) and hides the red
   nest and half the black nest.** Fix: at this size open only the block that was
   clicked (Behavior or Caste) as a 300 px card.
7. **Behavior and Caste triangles (a/forage 1920, x 1635-1790): two markers, a filled
   yellow dot and a hollow ring, with no legend; presets are three 22 px outline
   triangles labelled 1 2 3.** Fix: legend "set / now" as in d, presets as named buttons
   with a thumbnail of the mix.
8. **a/experiment 1920: tool rows show an unexplained grey word on the right ("Rocks",
   "Dig", "Red", "20 Pieces", "Spray").** It is not clear these are the current
   sub-options or how to change them; only Drop Trails expands. Fix: every tool expands
   the same way as Drop Trails, and tools get number keys.
9. **a/yard 1920: bottom strip is mostly empty.** "Colony sizes" (x 908-1207) is a blank
   green grid with one tick; "Mating flight / under way" at (16-287, 363) looks like a
   disabled text field; at 3440 the yard is letterboxed with 90 px black bands and the
   portrait at (55,103) shows overlapping broken text. Fix: merge property bars and the
   grid into one map that is also the navigator; make Mating flight a real button with
   state; fill the height at ultrawide.
10. **a/victory, a/defeat 1920: left half is two unrelated crops stacked (picture, then a
    cut-off strip of the property at y 755-1080).** It looks like a layout accident, and
    the win has no sense of occasion. Fix: one full-height picture, property strip as a
    captioned inset; rating larger than the score.

Keep: the written-out COMMANDS grid with key caps; SCENT SHOWN as a six-way radio list;
"My ant / Queen / Red queen / Spider" finder buttons under the patch map; the cursor hint
that names the action and the gesture; "eats when below 30" beside the health bar; advice
pill with "Show me" and "Log"; the save list with inline "Replace / Keep it"; Guide
header "opened from the census" and "Back to the colony"; 1280 icon rail; 3440
nest-surface-nest arrangement; `a/menu` "Continue" card and plain-language mode blurbs.

### Direction b

The world fills the whole screen and the interface is a handful of dark rounded cards in
the corners, with a radial wheel around the ant for orders. This is the only direction
where the first thing I see is the garden and my ant, and the only one that feels like a
game from the first frame. It pays for that by hiding or compressing a third of the
functionality behind unlabeled icons and keys.

| Criterion | Score | Why |
|---|---|---|
| Visual coherence, art direction | 8 | One confident look; dark warm cards sit well on the earth palette; yellow accent equals the yellow ant. |
| Information hierarchy | 8 | Ant top left, time top right, map bottom left, rivalry bottom right, advice top centre; nothing competes with the world. |
| Readability, typography | 7 | Large bold labels read well; secondary grey text and triangle lines on dark are faint. |
| Discoverability | 4 | Orders, scents, finders, census, log all need a key or an unlabeled icon. |
| Use of screen space | 8 | Best at 1920 and above; at 1280 the picture-in-picture cards crowd the right third. |
| Interaction consistency | 6 | Hints with mouse icon are consistent; but sheet, side panel, modal and bottom bar are four different container patterns. |
| Feels like a finished game | 8 | Yes; radial wheel, edge pointers ("Nest hole 22", "Way out 54"), danger tint on the ant card. |
| SimAnt personality | 7 | Balloons, art and jokes kept; "Work / Breed" renames the two famous panels; the three-window identity is reduced to thumbnails. |
| Behaviour across sizes | 7 | Scales cleanly; ultrawide leaves controls 3,300 px apart; 1280 gets cramped. |

Ten most important problems:

1. **b/forage, b/home 1920: there is no visible way to give orders.** The radial wheel
   (b/raid, centre) appears only in the raid view; nothing on the HUD says how to open it.
   The followers pill at (305,46) is an icon and a number with no label. Fix: a "Orders"
   button with its key on the ant card, opening the wheel; label the pill "5 followers".
2. **Scent overlays are one cycling row: "Scent / Black trail scent / S" at (35-290,1035).**
   Five overlays behind one key, current one only; I cannot see what exists. Fix: clicking
   the row opens a six-item list (as in a), S still cycles.
3. **No finders.** Queen, red queen and spider cannot be located from the HUD; the
   picture-in-picture cards (top right) show a place, not a "go there" control, and their
   only button is an 18 px pin at (1875,101). Fix: finder chips on the minimap; make each
   card's title bar a visible "Go" button.
4. **b/house 1920 is unreadable as a place.** A 430x620 px electrical outlet on blue
   squares fills the screen; the label "Electrical outlet" is the only clue that this is
   a hazard inside a house patch, and the scale gives no sense of where the ant is. Fix:
   start house patches at a lower world scale, show the room name, mark the ant.
5. **b/forage 1280: overlays eat the playfield.** Two picture cards (x 1008-1265,
   y 73-430), colony card, minimap and ant card leave an L-shaped playfield, and the ant
   at (670,638) sits between minimap and colony card at the bottom edge. Fix: at this
   size show one picture card collapsed to its title, and keep the camera's safe area
   inside the free rectangle.
6. **Black colony is drawn in white** (b/colony 1920: bars at x 1630-1720 and the census
   pills; bottom-right card "Black 96"). On a dark panel "black" is cream and "red" is
   red; a newcomer reads white versus red. Fix: a black swatch with a light outline
   beside every "Black" label, or ant icons in colony colours as in d.
7. **Lightbulb icon at (1815,47) with an orange "1" is the message log.** Nothing says
   so, and it sits next to the menu icon as an equal. Fix: label it "Log" at 1920 and
   wider; open it from the advice pill as well.
8. **Speed control "▮▮▮▮ Ultra" at (1578-1660,47) does not look clickable** and four
   speeds are shown as a signal-strength glyph. Fix: four discrete segments with hover
   names, pause visibly separate, keys shown.
9. **b/colony 1920: triangles are dark grey lines on near-black (x 1110-1540, y 255-425);
   the handle in the Breed triangle is a white dot on the bottom edge that looks like
   decoration.** Presets are 40 px dark chips. Fix: lighter fill for the triangle, same
   yellow handle in both, corner labels attached to corners.
10. **b/victory 1920: a 1150x595 card floating on a mostly black screen with a dimmed
    house cut off behind it; b/defeat caption "Your ant has been killed" contradicts the
    headline reason (no queens left).** Fix: full-bleed picture, card as the lower third;
    caption must state the same cause as the text.

Keep: full-bleed world; ant card with portrait, state ("carrying egg"), health with the
"eats below 30" tick and danger colouring; radial order wheel with key numbers; edge
pointers to off-screen targets; context action bubble at the target ("Pick up", "Drop
egg", "Found a colony here"); picture-in-picture "Home / Rival / Yard / Back to my patch"
cards as the modern form of SimAnt's extra windows; minimap with Surface/Nests tabs;
`b/tutorial` top lesson bar with progress and Skip; `b/guide` as a side panel that leaves
the world visible, with "Opened from 'What am I?'"; `b/experiment` bottom toolbar with
1-8 keys; `b/saves` three-column pause; `b/menu` Continue card with score and rating.

### Direction c

A white technical drawing: breadcrumb and counters across the top, a level-and-lens
switcher on the left, an icon rail on the right, a permanent history strip along the
bottom and one world view in the middle. Its inspection pop-ups and its property view
are the most thoughtful strategy tools of the four. As a place to play it is the least
inviting: it looks and behaves like survey software, and its own bars sit on top of the
ant.

| Criterion | Score | Why |
|---|---|---|
| Visual coherence, art direction | 6 | Internally consistent (grid paper, condensed caps, hairlines), but coldest match to the art. |
| Information hierarchy | 5 | Six chrome regions of equal weight frame the world; the player ant has no privileged place. |
| Readability, typography | 6 | Body text fine; condensed 10-11 px caps labels (rail, lens, counters) are small at 1080. |
| Discoverability | 7 | Levels, lenses, panels, commands all labelled; no overview map, no finders. |
| Use of screen space | 5 | Bottom strip costs 88 px always and is often empty; ant bar and pop-ups float over the action. |
| Interaction consistency | 7 | One drawer with tabs for Colony/Property/History/Guide/Lessons; one pop-up pattern. |
| Feels like a finished game | 3 | Closest to "a debugging tool" in the owner's list. |
| SimAnt personality | 4 | Balloons survive; the playful Maxis tone does not; patch coordinates (L9, J7) are a nice strategic touch. |
| Behaviour across sizes | 5 | Works at 3440; at 1280 overlays cover most of the world. |

Ten most important problems:

1. **c/forage 1920 and 3440: the ant bar covers my ant.** The yellow ring is cut by the
   bar at (420-1445, 875-975); at 3440 the ant at (950,870) is half under it. Fix: bar
   docks outside the world, or the camera keeps the ant above it.
2. **Whole direction: reads as a tool.** White panels, hairline boxes, compass rose,
   "5 ANT LENGTHS" scale, "No advice", "No samples in this saved state". Fix would be a
   new skin and tone; structure can stay.
3. **c/colony 1280: world is reduced to a 880x575 window of which the "My ant" inset
   (17-290, 360-542), level and lens boxes and the ant bar cover more than half.**
   c/yard 1280: the inset covers the yard and collides with the "out of bounds" label.
   Fix: inset collapses to its title at this size; drawer opens narrower.
4. **Only one world view and no overview map.** Surface, black nest and red nest are a
   switch (left rail); there is no patch minimap anywhere, only zoom. I cannot watch my
   nest while foraging except through the small inset, and cannot see where food is on
   the patch. Fix: add a patch map to the Colony drawer and allow a second inset.
5. **c/forage 1920 bottom strip: "THE GAME SO FAR ... No samples in this saved state"**
   occupies 1600x88 px with an empty grid. Even when filled (c/colony) it duplicates the
   History tab. Fix: collapse to a 24 px line unless hovered; never show an empty chart.
6. **c/menu 1920: four cards in four corners, title "SELECT A GAME" floating at
   (767,292), yard picture with numbered squares 1-4 that mean nothing.** Start buttons
   are far apart (1,000 px between Tutorial and Quick). Fix: one column or row of modes;
   drop the numbered yard conceit.
7. **Right rail mini gauges (c/forage 1920, x 1870-1915, y 290-590): "HEALTH", "ANTS"
   are bare vertical bars without numbers; "WORK", "CASTE" are 30 px triangles.** They
   cost attention and tell nothing. Fix: numbers, or remove.
8. **Trails lens (c/forage 1920 bottom, y 865-990) is a set of translucent blue
   rectangles that hide the ground and the nest hole.** Fix: draw scent as dots or
   contour on the tiles, strength by density.
9. **c/victory, c/defeat: end of game is a side drawer.** Speed buttons, lens switcher and
   timeline remain; "THE HOUSE IS OURS" shares the screen with "OWNERS / SIZES / HOUSE".
   Fix: a full-screen end state; "Look around" returns to this layout.
10. **c/saves 1920: thumbnails are abstract ownership grids, identical for Quick and
    Tutorial games; "Health warnings" and "Interface size AUTO" appear only here.**
    Fix: picture thumbnails as in a/b/d; world scale listed with interface scale.

Keep: inspection pop-ups with a leader line and a link into the encyclopedia
(`c/forage` "FOOD ... Foraging in the guide", `c/home` "QUEEN ... Queen in the guide",
`c/yard` "PATCH J7 ... Place the queen here"); the Property drawer (`c/yard` right:
ownership grid, new queens, Mating flight button, Automatic / By hand, colony strength
list with "HERE"); patch coordinates and breadcrumb; census as a caste-icon table
(`c/colony`, y 765-900); event pins on the history line; Lessons as a chaptered list
(`c/tutorial` right); search box in the guide; lens legend "weak ... strong".

### Direction d

A dark control room: a large main camera, two labelled side cameras, and an instrument
deck along the bottom that shows the ant, both triangles, both colonies, history and the
patch map at all times; F1-F4 switch between Field, Home, Raid and Property layouts. Of
the four it is closest to how SimAnt was actually played (several windows, glance and
adjust) and it never makes me open anything. It is also dense, small-typed and a little
stern; ten minutes in I know where everything is, but the first minute is a wall.

| Criterion | Score | Why |
|---|---|---|
| Visual coherence, art direction | 8 | Dark neutral chrome lets the art glow; mono numerals, italic serif for the game's voice; very consistent. |
| Information hierarchy | 6 | Main camera clearly primary; the deck is six equal boxes, nothing in it is primary. |
| Readability, typography | 6 | Numbers excellent; 11-12 px legends, dim "off" series and "set / now" keys are hard to read at 1080. |
| Discoverability | 7 | Nearly everything is on screen; several controls are cryptic (lens dots, preset glyphs, "i"). |
| Use of screen space | 7 | No dead chrome; but side cameras often show empty dirt and the deck takes 280 px of height. |
| Interaction consistency | 8 | Same deck in every view; right half swaps to History, Guide, Pause with "Back to the cameras". |
| Feels like a finished game | 7 | A finished, serious sim; borders on trading terminal. |
| SimAnt personality | 8 | Multi-window identity, balloons in italic, "FOR SALE any price" on the win screen. |
| Behaviour across sizes | 8 | Best adaptation: 1280 tabs History/Map and drops key caps; 3440 adds cameras and a Flow panel. |

Ten most important problems:

1. **d/home, d/colony 1920: side cameras are 700x365 each and mostly empty soil;
   together with the deck, the played view is 1200x740 of 1920x1080.** Fix: side
   cameras auto-fit to tunnels (zoom to content), and can be collapsed so the main
   camera takes the full width.
2. **Deck density on first contact (y 800-1075).** Six boxes, about 70 numbers, five
   legends. No box says "start here". Fix: default Field layout shows Your Ant, Colonies
   and Map; Behaviour, Caste and History appear as compact summaries that expand, or
   arrive with the tutorial.
3. **Lens control at (1637-1895, 986): "Nest ●○  Trail ○○  Alarm".** The dots are black
   and red selectors without labels; five overlays are encoded as three words and four
   dots. Fix: a labelled list or five chips with colony swatches.
4. **No message log and no visible guide entry in play.** Top bar has the advice line and
   "SHOW ME" only; the log and the encyclopedia are presumably behind the hamburger at
   (21,21) or the 12 px "i" marks. Fix: "Log" beside the advice line, book icon in the
   top bar.
5. **d/yard 1920: founding controls are hidden.** "Queens waiting 1" and a dim "In
   flight" chip are in the bottom-right 110x60 px corner (1780-1900, 1010-1060); no
   Automatic / By hand choice, no yard view modes (strategic, colony sizes, roof off),
   no "move to this colony". The main view has 45 % black around the picture. Fix: in
   Property layout replace Behaviour/Caste in the deck with a Property instrument
   (queens, Mating flight, placement mode, colony list with Go).
6. **Black colony drawn cream (Colonies box, x 820-880; history "Black population" white
   line).** Same confusion as b, partly mitigated by the ant portraits. Fix: swatches or
   outlined black.
7. **History legend (x 1452-1600, y 850-1050): six of ten series are dim grey and look
   disabled, not selectable; "up to four" is only stated in the expanded view.** Fix:
   checkbox look, counter "4 of 4 shown".
8. **Preset buttons (x 513-540, y 843-920) are three unlabeled triangle glyphs; "Alarm"
   at (22-98,1043) is greyed in forage with no reason given.** Fix: tooltips are not
   enough; label presets 1 2 3 with names, state why Alarm is unavailable.
9. **d/colony 3440: two identical "SURFACE / Black nest hole" cameras side by side
   (x 1130-1780 and 1790-2570, top row).** The extra space is spent on a duplicate.
   The Flow panel is interesting but is a systems diagram with 13 unlabeled arrows.
   Fix: never duplicate a target; give Flow a one-line reading guide or make it opt-in.
10. **d/victory, d/defeat 1920: picture floats on black with 240 px dead bands above and
    below; d/menu right column is empty above y 240.** Fix: scale the picture to the
    height; centre the menu block.

Keep: selection brackets and "YOU" tag on the ant; yellow underlines under followers
(`d/forage` centre) which no other direction has; camera title bars that name the target
("Black queen", "Red queen", "Black nest hole", "You") with their own zoom; F1-F4 layout
presets; "set / now" marks in the triangles; Colonies box with ant portraits and
mirrored census bars; patch map with facts ("Food on the surface 141, Spider west side,
Rain none"); italic serif for advice and balloons; pause strip "The world moves one step
each time your ant does"; guide with "In your colony now" live counts and "Read next"
cards; `d/tutorial` Lesson box with "Up next"; 1280 behaviour.

---

## 2. Functionality check

Found easily in all four: health and carried item of my ant; black against red health
and population; behaviour and caste triangles with Auto/Manual and three presets; census
for both colonies; pause and four speeds; history with ten series and score with rating;
tutorial lesson; encyclopedia card with links and glossary; save, load, the six options
and interface scale; four game types; victory and defeat; recruit, release, alarm,
exchange (b: raid view only).

Not found in any direction: an explicit control or legend for **dig, attack, eat** (only
walk, pick up, drop appear as cursor hints).

| Item | a | b | c | d |
|---|---|---|---|---|
| Orders (recruit, release, alarm, exchange) | easy | **hard**: wheel only, no button | easy | easy |
| Surface / black nest / red nest | all three shown | minimap tab + cards; red nest only via "Nests" tab, hard | level switch, one at a time | cameras, easy |
| Overview map | yes | yes | **not found** | yes |
| Five scent overlays | easy (list) | hard (cycle) | easy; nest and trail not split by colony in the switch (legend only) | hard (dots) |
| Find own ant / queens / spider | easy | own ant only ("Back to my ant") | own ant; spider label in experiment only | camera targets; spider as text "west side" |
| Message log | pill "Log" | bulb icon, hard | "LOG" | **not found** |
| Yard and house overview, ownership, strength | yes; colony-size grid weak | yard yes; ownership modes not found; house view confusing | best | picture yes; strategic/size modes not found |
| Mating flight | looks disabled | button + key | button | hard (tiny chip) |
| Queen placement auto / by hand | yes | yes | yes | **not found** |
| Move to another colony | yes ("Move here") | not found | yes ("Move a colony here", "Open this patch") | not found |
| Experimental tools | yes, sub-options unclear | yes | yes | yes |
| World scale | pause sheet | pause sheet | "Ground art x N" control on the map; absent from options | per camera + pause |
| Encyclopedia entry point in play | book icon | from wheel "What am I?" / pause | rail "Guide" | not visible in top bar |
| Colony strength per colony | partly | not found | yes | not found |

---

## 3. Comparison

Ranking for a player:

1. **b**. The only one that passes the owner's test at a glance: it looks like a game
   made today, the world is the screen, and the best moments (order wheel, edge
   pointers, action bubbles, danger colouring) are game design, not layout. Its defects
   are omissions and unlabeled controls, which are the cheapest kind to repair.
2. **d**. Most complete and most faithful to how SimAnt plays over an hour; strongest
   responsive behaviour. Loses to b on first impression and on the share of the screen
   given to the world, and it leans toward "instrument panel".
3. **a**. Clearest and most learnable; best copywriting. But it is a framed application;
   the paper chrome and the three fixed panes cannot be fixed without becoming b or d.
4. **c**. Good strategic ideas inside the wrong product.

**Build on b.** Bring in:

- from **a/forage** (left column): the labelled orders with key caps, as a slim bar or as
  the wheel's always-visible "Orders" button plus a first-run pinned list; the six-way
  scent list; the "My ant / Queen / Red queen / Spider" finders on the minimap; the
  "Log" pill beside advice.
- from **d/forage**: follower underlines and the bracket + "YOU" tag; camera title bars
  naming their target, applied to b's picture cards; "set / now" marks in the triangles;
  the Colonies box (ant portraits, mirrored bars) as the content of b's bottom-right
  card when expanded; F-key view presets (Field, Home, Raid, Property) to arrange b's
  cards; the pause explanation line from **d/saves**.
- from **d/guide**: "In your colony now" live counts and "Read next" cards.
- from **c/forage, c/home, c/yard**: inspection pop-up with leader line and guide link;
  from **c/yard**: the Property drawer content (ownership grid, new queens, placement
  mode, colony strength with "Go") for b's yard view; patch coordinates; from
  **c/colony**: event pins on the history line; from **c/tutorial**: chaptered lesson
  list behind b's lesson bar.
- from **a/victory**: the two-column end screen with full statistics, with b's art
  treatment at full height; from **d/victory**: the "FOR SALE" detail.

**Reject c outright.** Its chrome covers the player ant at 1920 and 3440, it has no
overview map and one world view, it is the weakest at 1280, and its tone (grid paper,
compass, coordinates, "No samples in this saved state") is exactly the "debugging tool"
the owner excluded. Its good parts are components and move to b without the skin.

---

## 4. Shared defects

1. **Dig, attack and eat are never taught by the interface.** Every direction relies on
   an unseen gesture. A simulation that hides its primary verbs needs a persistent
   "click does: ..." line or first-hour prompts outside the tutorial mode.
2. **Empty nests are not handled.** All four show hundreds of thousands of pixels of
   plain soil (a/home red pane, b/home whole screen, d side cameras). Nest views should
   frame the dug tunnels, and say "2 chambers, 14 brood" when there is nothing to see.
3. **Scent overlays are drawn as coarse blue dots or blocks that fight the tile art**
   (a/forage left half, b/forage bottom, c/forage bottom, d/forage left edge), without
   a strength scale except in c.
4. **"Step 1,580" is the only notion of time.** It is engine language; no direction
   translates it (day, season, minutes played) or explains what Ultra means; every
   screenshot runs at Ultra as if it were the default.
5. **Triangles are shown but not explained.** None says what dragging does or what the
   second marker is, except d's tiny "set / now". Presets are anonymous 1-2-3 everywhere.
6. **"Black" on dark themes (b, d) is white.** Colony identity needs a swatch or icon
   that survives the theme.
7. **Numbers disagree between directions and sometimes within one**: humans leave at 27
   (a) or 25 (b, d) house patches; yard is 154 + 38 (a, c), 192 and 25 (d), "24 of 37"
   (b/menu) against "4 / 25" (b/house). Player-facing rules must be stated once and
   identically.
8. **No key reference and no tooltips in evidence.** Key caps appear on some buttons;
   there is no help overlay listing them, and icon-only buttons (pins, "i", bulb,
   expand arrows) depend on hover text that the shots do not show.
9. **Sound has no in-play presence.** Music and effects exist only as switches in the
   pause sheet; no quick mute, no volume.
10. **End screens stop at statistics.** None offers "watch the colony carry on" as the
    primary reward or a replay of the history; "Look around" is a secondary button in
    a, c, d and absent in b.
11. **Ant chatter option is named three ways** ("Silly", "Ant chatter", "Silly: ants and
    humans speak in balloons"); events, messages and advice are also described
    differently. Pick one vocabulary.
12. **World scale leaves ants small at 1080p.** At x2 an ant is about 32 px on a
    1920-wide screen; x3 (d main camera) reads much better. The default should be the
    largest scale that still shows a useful area, per view.
