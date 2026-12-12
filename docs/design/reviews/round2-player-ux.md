# Round 2 review: player UX (new player, mouse and keyboard)

Seat: a player who has never seen SimAnt, on 1080p/1440p and on a 1280x720 or 1366x768
laptop. Read at full size, for both finalists: all 16 views at 1920x1080 and at 1280x720;
`forage`, `home`, `colony`, `yard`, `log` at 3440x1440; `forage` and `colony` at 1280x1024
and 3840x2160@2x. Nothing else was opened. Coordinates are in the pixels of the named
screenshot.

World share is estimated by eye from panel sizes, not measured.

## 1. Per finalist

### B

A full-screen world with rounded, warm brown panels floating over it: ant card and key
strip top-left, time and menu top-right, two small live cameras under them, map and scents
bottom-left, colony summary bottom-right. The pointer carries a yellow bubble that says what
a click will do ("Pick up food / Eat it", "Drop egg", "Attack"), and a radial wheel holds
the orders. It reads as a game from the first second; its weaknesses are clutter and
collisions on a laptop, and a nest view that leaves most of a big screen dead.

| Criterion | Score | Why |
|---|---|---|
| Visual coherence and artistic direction | 8 | One panel style, one accent yellow, one friendly typeface everywhere; the world is the picture and the UI sits on it. |
| Information hierarchy | 7 | My ant, then the pointer bubble, then everything else; spoiled by the two-row key strip, which is the loudest thing on screen and the least important. |
| Readability and typography | 8 | Large, high-contrast labels at every size; only the disabled key caps and the census pills are weak. |
| Discoverability | 7 | Acting on things is obvious; switching the main view to a nest, zooming, and what `− +` does are not. |
| Use of screen space | 7 | World is full-bleed. Unobstructed by panels in `forage`: about 80% at 1920x1080, about 65% at 1280x720. |
| Interaction consistency | 7 | Same bubble for every action, same "Go"/"Show me" pattern; but three parallel ways to give an order (strip, wheel, bubble) and tutorial text that contradicts the bubble. |
| Feels like a finished game | 8 | Yes, except `home`/`colony`/`log` nest views and the end screens. |
| SimAnt personality and identity | 7 | Speech bubbles, ratings, logo and the yard art are all there; the voice of the messages is flatter than in D. |
| Behaviour across sizes | 6 | Good from 1080p up; at 1280x720 panels overlap each other and the warning toast is cut off. |

Ten most important problems, most severe first:

1. **Panels collide at 1280x720.** `history-1280x720`: the Records panel lies on top of the
   map panel from x=370, cutting it to "Surfac", "Black nes", "Red trai". `colony-1280x720`:
   the Colony panel covers the whole key strip and comes within 20 px of my ant at (478,305).
   `raid-1280x720`: the "Egg eater!" bubble at (1033,527) is half under the colony panel.
   Fix: at small sizes an open side panel replaces the map/cameras column instead of
   stacking on it; the world camera re-centres on the free area; speech bubbles avoid panels.
2. **The critical warning is truncated on a laptop.** `danger-1280x720`, top centre (415..770):
   "Your health is low - Find som…". The one message a new player must read is the one cut.
   Fix: let the toast wrap to two lines or shrink the time controls first (drop "Slow/Normal/
   Fast/Ultra" labels to icons before truncating a warning).
3. **The permanent two-row key strip** (`forage`, all sizes, (25,120)-(800,190) at 1080p). It
   is a cheat sheet glued to the screen: 14 key caps, greyed and lit, "0 Help", "Q Wheel".
   It duplicates both the pointer bubble and the wheel, costs 6% of a laptop screen and is
   what makes `forage-1280x720` feel crowded. Fix: one row showing only what is possible now
   (lit actions and Recruit/Release with the follower count), collapsible to nothing once the
   player has used each key; the full list stays in the pause sheet where it already is.
4. **No explicit way to change the main view.** There is no Surface / Black nest / Red nest
   control. The player must infer that "Go" on a camera thumbnail (`forage-1920`, (1838,99))
   moves the main view, and that the map's "Surface | Nests" toggle (`forage-1920`, (385,846))
   only changes the minimap. Two different things look like the same switch. Fix: take D's
   view tabs.
5. **Nest views waste the screen.** `home-1920`: the nest is a dashed box (570..1465) inside
   darker earth; `home-3440`: the playable area is about 26% of the width, the rest is dead
   brown. `forage-1920`/`-3440`: a black band below y=1000 where the world ends, with the map
   panel straddling it. A stray caption "Undug earth. Dig to make room D" floats at
   (1515,752) in `home-1920` and is cut by the log panel in `log-1920` (1398,612). Fix: scale
   the nest to fill, or centre it between the panels and use the margin for the nest's facts
   (queen, eggs, larvae, depth) as D does; never show the world's edge as a black strip.
6. **Tutorial text contradicts the interface.** `tutorial-1920`, bottom: "Double-click on
   another piece to pick it up" while the bubble 300 px above says click or G. A new player
   will double-click and probably pick up and drop. Fix: lesson text must be written against
   the new controls, with the same key caps the bubble shows.
7. **`− +` next to the speeds is unexplained** (`forage-1920`, (1585,48)-(1610,48)). Speed?
   Zoom? The pause sheet says speed, which duplicates the four buttons beside it. There is
   no visible zoom control at all; world scale exists only as "Wheel" in the key list and a
   setting. Fix: remove `− +` from the time group, put a labelled zoom on the view.
8. **The triangles are small and grey.** `colony-1920`: 190 px wide, one beige fill, on a
   panel that then leaves the lower right empty; at 3440x1440 the panel does not grow. The
   three vertices are told apart only by reading. The always-on mini triangles
   (`forage-1920`, (1790,965)) are 45 px and unreadable as state. Fix: larger triangles with
   a colour per vertex (D's), and the mini version showing the three percentages as text.
9. **End screens undersell the moment.** `victory-1920`: a banner over the bottom 40% with the
   headline "Full Game won" and the celebration picture cropped to a thumbnail (the "for
   sale" sign is gone); `victory-1280x720` drops the four sparklines. Fix: full-screen end
   screen as in D.
10. **Small unreadable marks.** Mouse glyphs in the bubbles ("Pick up food" at (1311,549))
    do not show which button at 1x; the census pills in `colony-1920` (1740..1830, 345..465)
    are too short to compare; follower underlines are the only mark of a recruit and will
    vanish among 200 ants; log entries have no times except "just now".

Keep: the full-bleed world; the pointer bubble with primary and secondary action; the
radial wheel on Q; the ant card ("99 health · eats below 30", follower chip); "Show me /
Set behavior / Guide" on a log entry; "Back to my ant · Home"; the yard screen with its
patch card and colony strength list; the Experimental tool bar with the inspect card and
"Read about it in the guide"; the guide card with inline glossary, "In your colony now" and
"Opened from Help on your ant"; the three-column pause sheet with "Replace this save?"
inline; plain preset names ("All foraging", "Half breeders"); two separate history charts
with "then / now"; the menu's Continue card.

### D

A docked instrument layout: top bar, a main camera with two side cameras, and a bottom deck
that always shows my ant, both colonies' census, both triangles and the map. Everything the
game has is on screen at once and nothing overlaps, and the italic serif gives the game's
messages a real voice. It is also the one that looks like a control room: on the default
screen half the pixels are instruments, and a new player meets three windows, twelve
readouts and two triangles before meeting the ant.

| Criterion | Score | Why |
|---|---|---|
| Visual coherence and artistic direction | 7 | Consistent and distinctive (serif voice, mono figures, thin rules), but the direction is "terminal", and it boxes the art into frames. |
| Information hierarchy | 6 | Everything is the same weight; my ant's health is one of forty numbers of similar size. |
| Readability and typography | 6 | Deck text is 12-13 px at 1x; slashed mono zeros ("0 followers", census) read as a symbol; three type families. |
| Discoverability | 8 | View tabs, triangles, census, scents, find, pointer legend are all visible without opening anything. |
| Use of screen space | 5 | Main camera in `forage`: about 49% at 1280x720, about 52% at 1920x1080 (about 64% and 71% counting the two side cameras, which are not where I play). |
| Interaction consistency | 7 | Sheets always open on the right with "Back to the cameras"; but triangles appear twice when the sheet is open, and each camera has its own five window buttons. |
| Feels like a finished game | 5 | End screens and menu do; the play screen reads as a tool. |
| SimAnt personality and identity | 7 | Best voice ("Nothing needs you right now", italic messages, big rating); multi-window idea is true to the original but that is also what makes it feel old. |
| Behaviour across sizes | 7 | Docking survives every size with no overlap; one clear break at 1280x1024. |

Ten most important problems, most severe first:

1. **The default screen is a dashboard.** `forage-1920`: deck from y=835 (23% of the height),
   side cameras from x=1398 (27% of the width). `forage-1280x720`: the main camera is
   962x472. A new player's ant is 40 px in a 472 px high window. The folded deck exists
   (`raid-*`) but is not the default. Fix: start folded, with the deck opening on Tab or
   when a warning needs it; side cameras off until the player opens one.
2. **Scent overlay as outlines.** `forage-1920`/`-3440`/`-4K`: light-blue contour lines across
   the entire main camera and a blue wash on half of it. It buries the ants and the art and
   is the single most "debug view" image in either set. Fix: B's dithered fill, limited in
   opacity, no outlines.
3. **Colony sheet breaks at 1280x1024.** `colony-1280x1024`: both triangle cards stretch to
   y=805 with about 400 px of empty card between the triangle (ends y=350) and "Sets"
   (y=782). Fix: cards size to content; give the height to the census.
4. **The same control twice.** `colony-1920`: large Behavior/Caste triangles in the sheet
   (1230..1895) and the same two, live, in the deck (490..1200). Which one do I drag? Fix:
   when the sheet is open the deck shows something else (history, or folds).
5. **Three windows, fifteen window buttons.** Each camera carries follow chip, `−`, `2×`, `+`,
   expand, close (`forage-1920`, (1780..1895,72) and (1780..1895,464)). Unlabelled icons at
   the top right (1865,21), (1897,21). This is window management, not play. Fix: one zoom
   on the main view; side cameras get only "swap with main" on click.
6. **"Sets 1 2 3"** (`forage-1920`, (752..1065,1048)): six unlabeled coloured bars. Nothing
   says they are presets or what each does until the sheet is opened. Fix: B's named presets.
7. **Small, dense deck text.** `forage-1280x720`: census rows at (345..500,613..698) are about
   12 px with bars 3 px tall; "Below 30 it eats what it picks up" disappears at 720;
   the folded bar at 720 (`raid-1280x720`) drops Alarm scent, Exchange and both triangles
   with no hint they exist. Fix: fewer things, larger; overflow goes into a labelled "More".
8. **One history chart with two axes.** `history-1920`: counts on the left (0..25), percent on
   the right (0..100%), four lines crossing. A new player cannot tell which line reads on
   which side. Fix: B's two stacked charts (population; health).
9. **"0" everywhere.** In an early game the deck is columns of slashed zeros (`home-1920`,
   (555..670,965..1055)); the design copes with emptiness by showing all of it. Fix: hide
   castes that do not exist yet, or dim the rows.
10. **Edge fit.** `yard-1920`: "Soldiers" at (1840..1908,1000) ends 12 px from the screen edge
    and the caste triangle is jammed; `guide-1920`: the lower half of the sheet is empty while
    the picture is a 215 px thumbnail; "Silly" (`saves-1920`, (1588,652)) is an unexplained
    name for ant chatter.

Keep: view tabs with the game's goal under the title ("Goal: kill the red queen", "Black
colonies in 12 of 192 patches · house 7 of 25"); the status pill "Nothing needs you right
now" / warning with SHOW ME; the "POINTER" legend that changes with what is under the mouse;
"Space · Drop the food" on the ant; nest captions ("1 queen · 8 eggs · 6 larvae…"), depth
ruler and "Water table: the nest is flooded below this line"; coloured triangles with caste
icons and "now 48% · 12 ants"; the yard deck ("To win the full game: 1 red colony left, 7
of 25 house patches", legend of patch colours, "Mating flight M"); the full-screen victory
and defeat; message times and the pins on the history line; the folded deck bar; "New
game" and "Load a game" on the pause sheet.

## 2. Functionality check

| Item | B | D |
|---|---|---|
| Walk, dig, pick up, drop, eat, attack | found (bubble, strip) | found (bubble, pointer legend); **eat not found** as an action, only "Below 30 it eats what it picks up" |
| Recruit, release, alarm, exchange | found (strip, wheel) | found (deck); hidden in the folded bar at 720 |
| Own health, what it carries | found | found |
| Black against red health and population | found | found |
| Behaviour and caste triangles, auto/manual, presets | found; triangles small | found and always visible; presets cryptic ("Sets") |
| Census by caste, both colonies | found (Colony panel) | found (always in deck) |
| Switch surface / black nest / red nest | **with difficulty** ("Go" on thumbnails; no surface-from-red-nest path seen except "Nest hole · Go") | found (tabs) |
| Overview map | found | found |
| Five scent overlays | found | found |
| Find own ant, queens, spider | found | found; own ant under a separate "Find" in the ant panel |
| Yard and house, ownership and strength | found | found |
| Mating flight, queen placement | found | found |
| Move to another colony | found | found |
| History, ten series, four at a time | found ("up to four at a time") | found ("4 of 4 shown") |
| Score with rating | found | found |
| Messages, warnings, log | found | found |
| Pause and four speeds | found; `− +` unclear | found |
| Experimental tools | found | found |
| Tutorial lessons | found (lesson list, skip) | found (again, skip, up next) |
| Encyclopedia, linked cards, glossary | found | found (separate Glossary button too) |
| Save, load | found | found |
| Options (six) | found | found; "Silly" unclear |
| Interface scale, world scale | found in settings only | found in settings and on each camera |
| New game of four types | found on menu; from a running game only via "Leave game" | found on menu and on pause sheet |
| Victory, defeat | found | found |
| Colony controls while in the yard | **not found** (`yard-*` has no Colony/Records buttons) | found |

## 3. Verdict

**Build B.** Confidence: moderate, about 65%.

From the new player's seat the deciding question is the owner's own: does it feel like a
contemporary game or like a tool. B's play screen is a world with a few things floating on
it and a pointer that tells me what I can do; D's is a well-made control room. D is the
more complete and the more robust design, and the list of what B must take from it is long.
But B's faults are fixable layout and wording faults; D's fault is its premise, and
removing it (fold the deck, hide the cameras) turns D into B with a different skin. Neither
is ready to implement as drawn: B at 1280x720 is not shippable until its panels stop
overlapping.

Bring from D into B:

1. `forage` top bar: the Surface / Black nest / Red nest / Yard tabs, and the goal line
   under the game title.
2. `forage`, `home`: the status pill in its idle state ("Nothing needs you right now").
3. `raid`: the folded one-line deck, as the form B's key strip should take.
4. `yard`, `house`: "To win the full game" counters and the patch-colour legend.
5. `victory`, `defeat`: the full-screen end screens.
6. `colony`: coloured triangles with caste icons and "now N% · N ants" at each vertex.
7. `home`, `danger`: nest caption, depth ruler, water-table line.
8. `log`: message times; pins on the history line (optional).
9. `saves`: "New game" and "Load a game" on the pause sheet.
10. `forage` bottom-left: the pointer legend's wording (left: walk, right: act), merged into
    B's bubble as clear left/right mouse glyphs.

Changes B needs before implementation, most important first:

1. A layout rule for small screens: side panels replace, never overlap; warnings never
   truncate; bubbles avoid panels (problems 1, 2).
2. Replace the two-row key strip with a one-row contextual bar that can fold away.
3. Explicit main-view tabs; separate "what the minimap shows" from "where I am".
4. Nest views that fill the screen, with no world-edge band and no stray captions.
5. Rewrite lesson text against the new controls.
6. Larger, coloured triangles; readable mini state.
7. Remove `− +` from time; add a visible zoom.
8. Full-screen end screens.
9. Scent list as a compact control, so the map panel shrinks on a laptop.
10. Recruit markers that survive 200 ants; times and scrolling in the log.

## 4. A first hour of play in B

**Menu (minute 0).** Four cards, Tutorial first, Quick Game pre-selected with "Start ·
Enter". Clear. *Annoyed:* Enter starts Quick Game although I have never played; the
highlight should be on Tutorial when there is no finished lesson. On a laptop the cards end
8 px above the screen edge.

**Tutorial (minutes 1-15).** The lesson card sits bottom-centre between the map and the
colony panel; "Lesson 16 of 56", "Lessons", "Skip". *Lost:* 56 lessons with no chapters; I
cannot tell how long this is or where fighting starts. *Lost:* the text says double-click,
the bubble says click or G. *Lost:* the key strip shows fourteen keys during a lesson about
one of them. *Annoyed:* on a laptop the lesson card, map, colony panel and key strip leave
a window of roughly 800x330 clear in the middle. The speed is set to Slow, which is right.

**First foraging trip (minutes 15-25).** I point at a green ball; "Pick up food / Eat it"
appears. This is the best moment in either prototype. "carrying food" shows on my card.
*Lost:* where do I take it? "Nest hole 22" at the left edge is the only hint, and 22 of
what is not said. *Lost:* how do I get into the nest: nothing on screen says the hole is a
door until I hover it. Inside, *lost:* how do I get back up; there is no "to the surface"
label on the tunnel mouth. *Annoyed:* the nest is a small box in a sea of dark earth and a
grey sentence about undug earth hangs to the right of it. I drop the food with G. Nothing
tells me that this helped: no number moves that I am watching.

**First warning (minute 25).** "Your nest needs expansion · Show me · Space". Good: one
key takes me there. *Lost:* expansion means digging; "Show me" should end on the Dig bubble.

**Followers and first fight (minutes 25-40).** I press 1, "5 followers" lights on my card
and five ants get yellow underlines. Clear. I find Q; the wheel is readable and pauses my
attention nicely. *Lost:* the wheel, the strip and the number keys all do the same; I
wonder what the difference is. Red ants appear; "Attack" bubble on the one I point at.
*Lost:* am I winning? My health bar is top-left, the fight is centre-right, and enemy
health is not shown anywhere near it. *Annoyed:* on a laptop a red ant's speech bubble is
under the colony panel. I die. "You have been reborn!" goes to the log; *lost:* nothing
on the world shows where I now am except the yellow ring, and Home is known only from the
yard screen and the key list.

**First look at the colony controls (minutes 40-55).** "Colony · C" bottom-right. Two
triangles, Auto/Manual on each. I switch Behavior to Manual and drag the dot. "Foraging
74% now 48%", the diamond trails behind: I understand target against actual, which is
the hard idea, in about a minute. *Lost:* why is Caste "set by the colony" and may I touch
it. *Lost:* three more rows under the presets ("Foraging 12, Digging 0, Nursing 13")
repeat the "now" numbers as ant counts without saying so. *Annoyed:* the triangle is small
for the most important control in the game, and on a laptop the panel hides my key strip
and nearly my ant while the game keeps running. The census on the right is clear; the
pills beside the numbers are not.

**Records, log, pause (minutes 55-60).** H: two charts and a score with "Weak Link in the
Food Chain", which makes me laugh and want a better one. *Annoyed:* on a laptop the panel
sits on the map. L: the list is clear, "Set behavior" on "Your colony needs food" is
exactly the right shortcut. Esc: Paused, save slots, settings and keys in one sheet. I
save. *Lost:* "World scale 1× 2× 3× 4×" is the zoom I was looking for half an hour ago.
