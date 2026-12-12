# Round 2 review: the critic

Reviewed from screenshots only: all 16 views of `b` and `d` at 1920x1080 and 1280x720;
`forage`, `home`, `colony`, `yard`, `log` at 3440x1440; `forage` and `colony` at 1280x1024
and 3840x2160@2x. Positions are given in the pixels of the named size.

Short version: neither is ready to ship. `b` is a pleasant HUD laid over a game it does
not fully expose; `d` is a complete game presented as an instrument panel. `d` is the one
to build, after it gives the world back a good part of the screen and loses its
window-manager habits.

## 1. Finalist B

**What it is.** A full-bleed world with rounded dark "islands" floating in the corners:
ant status top left, time top right, map bottom left, colony bottom right, and everything
deeper in slide-over panels. It is the more immediately game-like of the two and the
world is the star. It also looks like a well-made mobile or web app skin: pill buttons,
toggle switches, card lists, and a permanent keyboard cheat sheet.

**Scores**

| Criterion | Score | Why |
|---|---|---|
| Visual coherence, art direction | 7 | One consistent warm-brown and yellow system; but a generic rounded-sans "app" look with nothing ant-specific about it. |
| Information hierarchy | 6 | The ant and the pointer action are clear; the colony, the thing SimAnt is about, is two 40-pixel grey triangles in a corner. |
| Readability, typography | 7 | Large, heavy, legible at every size; secondary grey on brown ("eats below 30") is weak; no typographic voice. |
| Discoverability | 6 | Actions are shown three times; views (red nest, surface from the nest) are only reachable through whichever preview card happens to be showing, or a hotkey. |
| Use of screen space | 6 | `forage`: about 74% of the screen is unobstructed world at 1920x1080, about 60% at 1280x720, where the four islands nearly meet. |
| Interaction consistency | 5 | Action bar, pointer bubble and radial wheel are three vocabularies for the same commands; preview cards change subject per view; the HUD dims in `history` but not in `colony`. |
| Feels like a finished game | 6 | In `forage`, `raid` and `danger` at 1080p, yes. `saves`, `log`, `colony` are web settings pages. |
| SimAnt personality and identity | 6 | Speech bubbles, logo, ratings and event art survive; the triangles are demoted and drained of colour; the three-views-at-once character is gone. |
| Behaviour across sizes | 5 | Fine at 1080p and 4K@2x; collides at 1280x720; at 3440x1440 the islands sit 3000 px apart and the nest is a small lit box in a dark field. |

**Ten problems, most severe first**

1. **The colony controls are hidden and lifeless.** `forage` 1920, bottom right: the
   Behavior and Caste triangles are 40 px grey glyphs with "auto/manual" under them. To
   touch them you open a panel (`colony`, right 45% of the screen) where both triangles
   are flat brown-grey, 190 px wide, with no colour per corner. The original's signature
   control is the dullest thing on screen. Fix: make the corner triangles live and
   draggable at about 110 px, coloured per corner, and keep the panel for census and presets.
2. **The two-row action bar is a keyboard cheat sheet nailed to the world.** `forage`,
   top left under the ant card: "My ant D Dig E Eat G Pick up F Attack / Orders Recruit
   1 5 2 10 Release 3 1/2 4 All A Alarm scent X Exchange 0 Help Q Wheel". 780 px wide:
   41% of the width at 1920, 61% at 1280. The pointer bubble ("Pick up food / Eat it")
   and the wheel already say the same. Fix: one row of recruit/release/alarm/exchange
   buttons attached to the ant card; drop the "My ant" row, since the pointer bubble covers it.
3. **The radial wheel lands on the fight.** `raid` 1920, centre: a 370 px ring over
   the ant during combat, hiding the nearest enemies; it also contains "Field guide" and
   "Help", which are not orders. Fix: if it stays, six order segments only, smaller, and
   translucent; otherwise cut it.
4. **1280x720 is overcrowded and breaks.** `forage`: map panel (430x235) and colony
   panel together fill the bottom third; `experiment`: toolbar, map, colony and the
   inspect card form a solid wall and the card overlaps the colony panel at (900-1135,
   410-550); `guide`: the "Read next" chips touch the bottom edge at y=685; `menu`: the
   four new-game cards run to y=712 with their last line at the edge; `victory`: the
   sparkline cards and "Main menu" are simply dropped. Fix: a real compact layout
   (map collapsed to its thumbnail, scent list in a popover).
5. **The nest view is a box in a void.** `home`, `colony`, `log`: the diggable area is
   a lighter rectangle with a dashed border (1920: x 570-1465) and darker earth around
   it; at 3440x1440 it occupies about a quarter of the screen. A grey caption "Undug
   earth. Dig to make room [D]" floats outside it at (1515, 750) and is cut by the log
   panel in `log` 1920 ("Undug ear"). Fix: scale or centre the nest to fill, and state
   the limit as an edge, not a frame.
6. **Views are not a first-class control.** There is no Surface / Black nest / Red nest
   switch. The top-right preview cards show "Black queen + Yard" in `forage`, "Nest hole
   + Red queen" in `home`, "Nest hole + Black queen" in `danger`. A player cannot learn
   where the red nest is. Fix: a fixed view switch; previews as an addition.
7. **The log does not survive a busy game.** `log` 1920: each message is a 60 px card,
   eight fill the panel; no times except "just now". At 1280x720 the same log shows "All
   6 / Warnings 3 / Events 3" against "All 8 / 4 / 4" at 1080p: the mock-up shortened the
   data to fit. A dozen messages need scrolling immediately. Fix: single-line rows with
   time, expand on selection.
8. **Victory and defeat are notifications.** `victory`/`defeat` 1920: a banner on the
   bottom 40% with the event picture at 500 px and the headline "Full Game won" in the
   same sans as a button. After hours of play this is an anticlimax. Fix: full-screen
   ending with the picture large.
9. **Small unexplained controls.** Top right, `forage` 1920: "−" and "+" after "Ultra"
   (speed? zoom?), gone at 1280 along with the word "Pause"; "No red" with two dashes
   in the colony card; "Strategic / Graphic" in `yard`; a dark dead band under the world
   at y>1000 in `forage` that panels half-cover. `saves` 1920: "Aardvark Fodder, score
   274,…" truncated in a 300 px column with room to spare.
10. **The yard map carries no numbers.** `yard`/`house`: colonies are black and red
    ovals; strength lives only in the right-hand list. Fix: strength on the patch.

**Keep.** Full-bleed world and the size of the ant on screen; the pointer bubble with
two choices ("Pick up food / Eat it"); the dithered cyan scent rendering that looks like
part of the pixel art (`forage`); "5 ant lengths down", "Flooded below here", "Way out
54" (`danger`); the main menu with the world behind it and the continue card with real
numbers; the guide page with the large illustration and "Opened from Help on your ant";
log actions "Show me / Set behavior / Guide"; two small history charts instead of one;
yellow underlines for followers; "Ant chatter" as the name of that option.

## 1. Finalist D

**What it is.** A docked layout: a top bar, one main camera with two smaller cameras
beside it, and a bottom deck holding the ant, the colony with both triangles live, and
the map. A serif italic carries the game's voice (advice, speech, ratings), a mono face
the numbers. It is complete and it has character, and it is also the one that looks most
like a monitoring console, and gives the game world about half the screen.

**Scores**

| Criterion | Score | Why |
|---|---|---|
| Visual coherence, art direction | 8 | A real direction: field notebook plus instrument; coloured triangles; pixel brackets on the ant. Square 1 px chrome everywhere pulls it toward a tool. |
| Information hierarchy | 6 | Everything is present at once at similar weight; the census table competes with the world. |
| Readability, typography | 6 | Good at 1080p and above; at 1280x720 the deck is 11-12 px mono and small caps, and labels like "1 5", "2 10" read as numbers. |
| Discoverability | 8 | View tabs, find, scent, recruit, triangles, history, messages are all on the first screen with their keys. |
| Use of screen space | 5 | `forage`: main camera about 52% at 1920x1080 and 49% at 1280x720; the side cameras add 19% and 15% of other views; the deck takes 23% and 28% of the height. With the deck folded (`raid`) the main camera is 64%. |
| Interaction consistency | 7 | One pointer vocabulary (left walk, right act, Space carry) repeated in the "Pointer" row; right-hand sheet for everything deeper. Duplicate triangles when the sheet is open. |
| Feels like a finished game | 6 | `yard`, `house`, `victory`, `log`, `tutorial` do; `forage` at first glance is a dashboard. |
| SimAnt personality and identity | 8 | Three views at once, triangles always in hand, the dry advice voice ("Nothing needs you right now"), "Silly". This is recognisably the same game grown up. |
| Behaviour across sizes | 8 | The same structure holds from 1280x720 to 3440x1440, where it gains a third camera, a history strip and a flow diagram; 4K@2x is clean. Weak spots below. |

**Ten problems, most severe first**

1. **The world is a tenant.** `forage` 1920: the main camera is 1380x775. Two side
   cameras (512x385 each) and a 245 px deck surround it permanently. In a game about
   being one ant on the ground, the ground gets half. Fix: default to one side camera
   column that can be closed, and a deck of about 150 px (ant, live triangles, map
   thumbnail); census, scent list and sets appear on hover or in the sheet.
2. **Window-manager chrome.** Each camera carries "−  2×  +  expand  close" plus a title
   tab and a follow chip (`forage` 1920, x 1775-1900, y 72 and y 464); depth rulers
   "4, 8, 12" with no unit run down every nest pane. Three sets of zoom buttons is an
   emulator front end. Fix: wheel zoom, one hover control per pane, and B's "5 ant
   lengths down" wording.
3. **The scent overlay looks like a debug layer.** `forage` at every size: pale blue
   outlines and a grey-green wash over about 60% of the main camera, hiding the terrain
   colour, with hard rectangular contours. Fix: B's dithered in-art rendering.
4. **Duplicate triangles.** `colony` 1920: the sheet shows Behavior and Caste at x
   1230-1895 while the deck still shows both at x 490-1200; two yellow handles for one
   setting. At 1280x1024 the sheet's triangle cards are mostly empty (y 360-770). Fix:
   when the sheet opens, the deck's colony section becomes the census, or folds.
5. **Jargon.** "Back to the cameras", "Open the deck", "Sets 1 2 3" (unnamed in the
   deck; "all Forage" only in the sheet), "This sheet" (`saves` keys), "F 60 D 20 N 20 /
   B 0 W 60 S 40" in the folded deck (`raid` 1920, x 1290-1570), "Strategic / Graphic".
   A player has no idea what a deck or a sheet is. Fix: plain names; name the presets.
6. **Eating is not an action.** B offers "Eat it [E]". D only says "Below 30 it eats
   what it picks up" in 12 px grey under the health bar. The 30 mark on the bar is
   unlabelled. Fix: an explicit eat choice in the pointer bubble.
7. **1280x720 deck density.** `forage` 1280: census rows at 12 px, six rows with bars 5
   px long; recruit and release take three rows of bordered buttons; the pointer row is
   clipped at the bottom edge (y 706). `saves` 1280 shows only one existing save; the
   others have no visible way to be reached. `raid` 1280 drops the triangles from the
   folded deck entirely.
8. **The menu is a launcher.** `menu` 1920: logo on black on the left, a flat panel on
   the right with empty bands above y=240 and below y=860; four bordered rows and small
   bordered buttons. Correct and lifeless. Fix: B's world backdrop and continue card.
9. **One chart, two axes.** `history`: four series on a shared plot with 0-25 on the
   left and 0-100% on the right, identified only by a legend below. Fix: B's two small
   charts (counts, percentages) with the marker read-out.
10. **Endings are half designed.** `victory`/`defeat` 1920: the picture floats in a
    black half with a void below it and the caption 250 px away at the bottom edge; the
    right half is a stat sheet. Far better than B, but the composition is unfinished.
    Also `guide` 1920: the illustration is a 215 px thumbnail and the sheet is empty
    from y=560 to y=940.

**Keep.** Live coloured triangles in the deck with "your setting / the colony now";
the view tabs "Surface / Black nest / Red nest / Yard"; the advice chip with its voice;
serif italic for everything the game says; the "YOU" bracket; edge pointers "Red nest
91", "Spider 39"; the pointer legend; brood summaries on each nest; the yard with
strength on the patches, teal reach, "To win the full game: 1 red colonies left, 0 of
25 house patches", and the picture-in-picture nest; the tutorial strip with "Up next";
the message list with numbered pins on a timeline and compact timed rows; the paused
sheet that leaves the world visible; Credits.

## 2. Functionality check

**B.** Found: steer, dig, pick up/drop, eat, attack; recruit, release, alarm, exchange;
health and load; black against red; triangles with auto/manual and three presets each;
census; overview map; five scents; find ant, queens, spider; yard, house, ownership,
strength, mating flight, placement, move to colony; ten series, four at a time, score and
rating; messages and log; pause and four speeds; eight Experimental tools; tutorial;
guide with links and glossary; save, load, six options, both scales; four game types;
victory, defeat. Found with difficulty: switching to the red nest and from nest to
surface (only via a changing preview card, the map's "Nests" tab, or F-keys); setting
behaviour (panel only); loading a save from a running game (inside "Paused"); what "−/+"
does. Not found: credits; times on log entries.

**D.** Found: all of the above, with view switching, find and triangles on the first
screen, plus credits and message times. Found with difficulty: eat (automatic rule
only); presets (unnamed "Sets" until the sheet is open); the ant chatter option (called
"Silly"); guide and sound (two unlabelled icons, top right); other saves at 1280x720;
dropping what is carried is clear but "Space Pick up" next to right-click "Pick up" is
two ways with no reason given. Not found: an explicit eat command; a named release-to
count beyond half/all (same as B).

## 3. Verdict

**Build D. Confidence about 65%.** Neither is good enough to build as drawn. D wins
because its faults are of proportion and manner (too much chrome, too little world,
tool vocabulary) and its structure already works at every size, exposes every function
and still feels like SimAnt. B's faults are structural: the colony is hidden, views are
not navigable, three action systems overlap, and it has no answer for small or wide
screens. B is what D should feel like in the first ten seconds.

**Bring from B into D**

* `forage`: full-bleed feeling. Let the main camera run under a translucent top bar,
  and use B's dithered scent rendering.
* `forage`/`tutorial`: the two-choice pointer bubble ("Pick up food / Eat it [E]").
* `home`/`danger`: "5 ant lengths down", "Flooded below here", "Way out 54".
* `menu`: world backdrop, continue card with patches, house count, score, rating.
* `guide`: large illustration and "Opened from Help on your ant".
* `history`: two small-multiple charts and the "at the marker, then / now" read-out.
* `log`: per-message actions "Show me / Set behavior / Guide".
* `forage`: top-right preview card as the form of a closed side camera ("Black queen,
  2 brood, Go F2").
* `saves`: the option name "Ant chatter" with "Silly" kept as a subtitle.

**Changes D needs before implementation, most important first**

1. Give the main camera at least 65% of the screen in normal play at 1920x1080 and 60%
   at 1280x720: slimmer deck, side cameras optional and remembered.
2. Remove per-pane window controls and unit-less rulers; one quiet hover control.
3. Replace the scent overlay rendering.
4. Never show the same triangle twice; name the presets; rename deck, sheet, cameras.
5. Add eat to the pointer bubble and label the 30 mark.
6. A designed compact tier for 1280x720 (type no smaller than 13 px, save list scrolls,
   triangles survive the folded deck).
7. Rebuild the menu and finish the ending compositions.
8. Reveal the interface progressively in the Tutorial Game (see below).

## 4. A first hour in D

* **Menu.** "Tutorial Game [T]" is obvious. Nothing moves; the first impression is a
  settings page beside a logo.
* **Lesson 1-7.** The player meets three cameras, a red nest they have not been told
  exists, two triangles, a census and a scent list before learning to walk. Lost: where
  to look. The lesson strip is good, but it sits over the bottom of the camera where
  the ant often walks, and the blue frame around the whole camera says nothing.
* **Lesson text against controls.** The original lessons say "double-click" (B's
  lesson 16 shows it); D's pointer row says right-click or Space. Every such lesson will
  contradict the screen unless the text is rewritten. Annoyed.
* **First foraging trip.** Right-click food: "Pick up food". Then "Space Drop the
  food". Is Space also pick up? The row says so. Why two? The player's health drops and
  no eat command exists; the only hint is a grey line under the bar. Lost. Edge chips
  "Red nest 91", "Spider 39": 91 what? Turning on a scent floods the camera with blue
  outlines and the player turns it off for good.
* **Going home.** Right-click the hole: "Enter the nest". The main camera becomes
  "Black nest" and the surface jumps to the small side pane. Do the top tabs move the
  ant or only the view? Unclear. Depth ticks "4, 8" mean nothing. "TO THE SURFACE" at
  the tunnel mouth is good.
* **First fight.** "Recruit [1] 5 [2] 10 [⇧2] All" reads as "15" and "210". The deck
  folds by itself in `raid` and the triangles become "F 60 D 20 N 20"; the player
  thinks something broke; "Open the deck [Tab]" is the only clue. Right-click "Attack"
  is clear, speech bubbles are a delight. The ant dies; "You have been reborn!" appears
  only as a count on "Messages".
* **Colony controls.** The advice chip says "Your nest needs expansion" with "SHOW ME",
  which is the best moment of the hour if it opens the Behavior triangle. Dragging the
  yellow dot is natural; "your setting" against "the colony now" is understood on the
  second look. Caste is on Auto: does dragging do anything? No feedback shown. "Sets 1
  2 3" are coloured bars with no names. "Open" produces a second pair of triangles
  beside the first. "Back to the cameras" closes it. Mildly lost throughout, never stuck.
* **End of the hour.** The player can play and has seen everything, which B would not
  have managed, but has spent it reading panels rather than watching ants.
