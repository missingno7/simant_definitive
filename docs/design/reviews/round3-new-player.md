# Round 3 sign-off review: new-player seat (design E)

Reviewer role: UX researcher, first-time-player playtests. Seat: a player who has never
seen SimAnt, on a 1080p monitor and on a 1366x768 laptop. Source: only the rendered
screenshots in `shots-e/`. Read at full size: all 17 views at 1920x1080 and 1280x720;
`forage`, `home`, `colony`, `yard`, `busy` at 3440x1440; `forage`, `colony`, `busy` at
1366x768 and 3840x2160@2x. Coordinates below are pixels in the named screenshot.

## 1. Verdict

**Ready after the listed fixes.** The frame is a finished, coherent game UI and most of
it should be built as drawn. It is not ready as drawn because the one thing the brief
asks a new player to do first (read the world at a glance) fails whenever a scent overlay
is on, and because the small-screen layout silently drops things instead of collapsing
them.

| Criterion | Score | One line |
|---|---|---|
| Visual coherence and artistic direction | 8 | One warm dark palette, one serif italic "voice" for the game talking, pixel art left alone. Consistent across every view. |
| Information hierarchy | 7 | Alert pill, YOU marker, health block and context menu are in the right order; the right edge (two thumbnails + map) is too heavy for what it gives. |
| Readability and typography | 6 | UI text is crisp and well sized; the world under a scent overlay is not readable, and 16px census/tool icons are mush at 1x. |
| Discoverability | 6 | The pointer context menu is excellent; the follower bar, "Exchange", the triangles in the bottom bar and the map markers explain nothing. |
| Use of screen space | 6 | Good at 1080p; at 720/768 the overlays eat the right quarter of the world; at 3440 panels do not grow and leave dead bands. |
| Interaction consistency | 7 | Key caps everywhere, Esc/Tab closing, same panel slot for Colony/Records/Messages/Guide/Pause. Yard "SHOW" control mixes two axes. |
| Feels like a finished game | 8 | Menu, victory, defeat, saves all look shippable. |
| Keeps SimAnt's personality | 9 | Ratings ("Aardvark Fodder"), ant chatter bubbles, the lawn-mower man, the original cut-scene art, the logo. Nothing sanitised. |
| Behaviour across sizes | 5 | 1080p and 4K@2x are fine. 1280x720 and 1366x768 lose labels, lose content with no scroll cue, and lose the map when a panel is open. |

## 2. Problems

### Blocking (fix before implementation), most severe first

**B1. The scent overlay destroys the world.** `forage` and `busy`, every size. The
"Black nest" scent is drawn as an opaque blue/white checker dither on top of terrain and
sprites. In `forage-1920x1080` the whole left two thirds (x 0-1100) is blue static: the
plants at (190,465), (640,910), (520,910), the ants around the nest entrance at
(450-520,720) and the rocks all dissolve into it. In `busy-1920x1080` the roughly 170
black ants west of the rock (x 0-900) are a grey hash; I cannot count them, see which way
they face, or see the follower marks (thin yellow lines at about (575,437), (510,566),
(640,630)). Food (green blobs at (170,465), (275,465), (530,830)) is nearly lost. At
`busy-1280x720` it is worse: the left half is noise. A new player who presses S once will
think the game is broken, and the overlay is exactly where the player's own colony lives.
*Fix:* draw scent under the sprites, as a flat low-opacity tint with intensity steps (or
contour bands), never as a 1-pixel checker over 16px dithered art; draw every ant, food
item and the follower mark on top with a 1px dark outline while an overlay is on. Re-shoot
`busy` with the overlay and prove that black ants can be counted.

**B2. Followers are not marked strongly enough to answer "who follows me".** The only
cue is a 1-2px yellow underline under an ant (`raid-1920x1080` at (575,502), (703,502),
(831,502), (512,630)...; `forage-1920x1080` at (1215,245), (1408,310)...). It is the same
colour as the dry-grass specks in the ground, it has no legend anywhere, and it vanishes
in `busy` (B1). In `raid` it works only because the scene is staged sparse. *Fix:* a
clearer mark that survives crowds (yellow bracket corners smaller than the YOU bracket, or
a yellow dot above the ant), explained once by the "N followers" pill on hover and in the
tutorial; show followers as yellow dots on the minimap.

**B3. 1280x720 and 1366x768 drop content instead of collapsing it.**
- `colony-1280x720`, `history-1280x720`, `guide-1280x720`, `saves-1280x720`,
  `log-1280x720`: when a side panel is open the overview map and both nest thumbnails
  disappear entirely. A laptop player cannot see the map while reading messages or setting
  the triangles, and "Show me" on a message (`log`, (800,380)) has no map to point at.
- `history-1280x720`: the COLONY and UNIVERSE score breakdown (present at 1080p, y 690-820)
  is gone, with no scrollbar or "more" cue at the bottom edge (y 600-660 is empty).
- `guide-1280x720`: the Glossary button (present at 1080p, (1750,65)) is gone; "Read next"
  shows one row of three and cuts the second row at y 662 with no scroll cue.
- `colony-1280x720` / `-1366x768`: the "now 48% · 12 ants" actuals and the one-line
  explanation of each triangle are dropped; a new player loses the sentence that says
  what caste is ("What the queen's eggs grow into") on exactly the screen that needs it.
- Bottom bar at 720/768 (`forage`, `raid`, `busy`): the Behavior/Caste summary is removed,
  the follower pill loses its word ("— 10"), Messages becomes an icon and a number.
  `experiment-1280x720` keeps two unlabeled triangle icons at (1112,692), (1150,692).
- `busy-1280x720`: the "Red nest 92 steps" edge pointer at (1195,448) is cut by the map
  panel.
- `forage-1280x720`: thumbnails (1085-1270, 48-318) and map (955-1270, 452-655) cover
  about a quarter of the play area and sit on top of the follower group at (1070,160-270).
*Fix:* at these sizes make the thumbnails and map collapsible with a visible toggle
(default: thumbnails collapsed to two labelled chips, map kept); keep a small map docked
inside or beside the open panel; give every panel a visible scroll affordance and never
remove a control (Glossary) without a replacement; keep the word "followers" by dropping
the "RECRUIT"/"RELEASE" captions first. Edge pointers must avoid panels.

**B4. The follower/command bar is undecipherable on first contact.** Every play view,
bottom bar: `RECRUIT +5 [1] +10 [2] All [⇧2] RELEASE Half [3] All [4] | Alarm scent [A]
Exchange [X]`. Nothing says what "Exchange" exchanges (bodies with another ant), what
alarm scent does, or why Half/All/Alarm are greyed in `home` (0 followers). No tooltip is
drawn in any of the 17 views. *Fix:* draw and specify the hover tooltip (one sentence +
key) for every bar control and render one in a screenshot; rename "Exchange" to "Swap
bodies" or "Become this ant"; a disabled control's tooltip states the reason ("No
followers yet").

**B5. Eggs, larvae and pupae are never identified in the nest.** `home-1920x1080`: the
grey ribbed objects along the tunnel ((815,528), (1105,195), (860,720)...) read as stones
to anyone who has not played. The strip at (288,990) lists "26 eggs · 20 larvae · 14
pupae" but nothing ties the words to the objects, and the context menu shown is for the
soil ("Dig here"). The player is "carrying an egg" and cannot tell what an egg looks
like. *Fix:* hovering any object names it in the context menu header ("Larva: Pick up"),
and the brood strip items highlight their objects on hover. Show this in `home`.

**B6. `experiment` shows two contradictory states.** `experiment-1920x1080`: tool 4 "Ant"
is selected and the pointer chip says "Add a black ant" (1162,480), while an Inspect card
("Worker / Behavior Nesting / Carrying Nothing", (1115,345)) is open and a selection box
sits on another ant (895,530). A player cannot tell whether a click adds an ant or
inspects one. Tool icons are 16-24px art with number badges as large as the icon; at
`experiment-1280x720` they are unreadable ((94,684)-(557,684)). "Return" (tool 8) and the
loose "ADD" label at (880,1049) are not self-explanatory. *Fix:* one state per screenshot;
inspect card only with the Inspect tool; tool icons at an integer 2x minimum; tooltip per
tool; "ADD" becomes part of the pointer chip or a real segmented control.

### Non-blocking

- **N1. Minimap has no legend.** `forage-1920x1080` (1600-1860, 830-960): yellow ring,
  white ring, red ring, white diamond, green cluster, white rectangle. Six symbols, none
  explained. Add hover names; the Find menu is never shown open, so I could not confirm
  that queens and the spider can be found from it.
- **N2. Bottom-right summary is cryptic.** "Behavior · auto / Forage 60%" with a 28px
  triangle (1525,1048) shows one of three values at 1080p (all three at 3440). It does not
  look clickable. Either show the three values as a tiny stacked bar or make the whole
  cluster one obvious "Colony" button.
- **N3. "eats below 30"** under the health bar (190,1067) is ambiguous (who eats what?).
  Say "your ant eats what it carries below 30" in a tooltip, or "hungry below 30".
- **N4. "19 ant lengths down"** at the left edge of `home` (85,530) is decoration a new
  player will try to interpret. Drop it or make it a depth scale.
- **N5. Pause is an unlabelled "II"** (1483,22) next to four labelled speeds, and every
  staged shot has Ultra selected. A new player should start on Normal; label or tooltip the
  pause.
- **N6. "Yard" is greyed in Quick Game** (1427,22) with no reason. Tooltip: "Full Game
  only".
- **N7. Yard "SHOW" control** (`yard`, (200,69)): Yard / House / Strategic / Graphic are
  two different axes (where, and how drawn) in one segmented control, and "Yard" also
  duplicates the top-bar tab. Split into two controls.
- **N8. Pause hint** "The world moves one step each time your ant does"
  (`saves-1920x1080`, (328,991)) contradicts "Game Paused" for a new player. Reword: "Paused.
  You can still move: the world advances one step per move."
- **N9. Tutorial count mismatch.** Menu says "56 short lessons"; `tutorial` says "Lesson
  7 of 9 · part 1 of 6". Pick one unit. The blue ring at the pointer (1408,574) is not
  explained (target? click feedback?). There is no visible way to pick or revisit a lesson.
- **N10. Defeat's primary button is "Look at the property"** (`defeat`, (1100,722)); a
  player who just lost wants "Try again" as the Enter action. Victory is fine as is.
- **N11. Victory/defeat score bars** ("Eggs hatched 100", "Fights won 100" beside "Eggs
  laid 0") have no unit; say "out of 100".
- **N12. History line styles.** "Black population" and "Ants eaten" are both solid
  off-white/grey lines (`history-1920x1080`, chips at (1380,149) and (1785,181)); they are
  hard to tell apart on the chart. Give each of the ten series a distinct colour+dash pair.
- **N13. Census icons** (`colony-1920x1080`, x 1292 and x 1896) are 16px dithered tiles;
  they add noise, not meaning. Draw at 2x or drop.
- **N14. Triangles are small for a drag target** (about 190px wide in a 620px panel at
  1080p, same absolute size at 3440x1440 with empty panel below y 930). Let them grow with
  the panel.
- **N15. 3440x1440:** side panels, thumbnails and map keep their 1080p size; the Property
  panel in `yard` has a 480px empty band (y 420-880). Acceptable, but the yard art could
  use the width instead of leaving dark margins left and right.
- **N16. Menu composition at 1080p** is lopsided: logo box floats at (65-600, 220-615)
  with dead dark space above and below, content packed bottom-right. The 720 layout is
  better balanced. The hard black rectangle behind the logo looks pasted on; fade its edge.
- **N17. Speech bubbles vs UI.** Chatter bubbles use the same cream as primary buttons
  (`raid`, (1185,270)); fine, but in `busy` one sits against the thumbnails (1380,216).
  Keep them clear of fixed UI.
- **N18. Danger view.** The red frame plus "FIND FOOD" under the health number works. The
  soil under the flood line is covered in the same checker dither as B1; the flooded
  tunnel reads, the "flooded soil" reads as a rendering fault. Tint instead.
- **N19. Red colony health** appears only inside the Colony panel census row "Health 31 /
  31" (`colony`, y 969), and the two bars there fill from opposite ends with the same number
  but different lengths, which looks wrong. Label what 31 means.

## 3. Functionality check

Found without effort: steer and act (pointer context menu), pick up/drop/eat, attack, dig,
recruit and release, alarm scent, own health and carried item, black vs red population,
behaviour and caste triangles with Auto/Manual and presets, census both colonies,
surface/black nest/red nest tabs and thumbnails, overview map, five scent overlays plus
Off, yard and house overview with ownership and strength, mating flight, queen placement
(manual/automatic), moving to another colony, history (ten series, "4 of 4 shown"), score
and rating, alert pill with Show me, message log with warnings filter, pause and four
speeds, Experimental tools, guide card with links and "Read next", save/load, all six
options, interface scale and world scale, four game types, victory, defeat.

Found only with difficulty or not verifiable:
- **Exchange bodies:** present as "Exchange [X]" but not understandable (B4).
- **Find own ant, queens, spider:** "Home / Back to my ant" exists; edge pointers show
  spider and nests; the "Find" menu is never shown open, so queens/spider are unverified.
- **Black vs red health:** only in the Colony panel, unclear (N19).
- **Glossary:** present at 1080p, missing at 1280x720 (B3).
- **Guide contents page:** button exists, never shown.
- **Tutorial lesson list / choosing a lesson:** not shown (N9).
- **Red nest view:** never shown as the main view; only as a thumbnail.
- **Strategic / Graphic yard modes:** buttons exist, never shown.
- **Behaviour/caste summary and message label at 720/768:** removed from the bar (B3).

## 4. Can you read the world?

**forage, 1920x1080.** My ant: yes, instantly (yellow, YOU tag, bracket at (1150,335)).
Followers: with effort; nine black ants to the right have yellow underlines, legible only
because that part of the screen is outside the scent. Enemies: none on screen; "Red nest 91
steps" pointer is good. Food: the piece I carry is visible; other food on the map is not
findable in the blue area. Terrain: right third yes; left two thirds no, the overlay
flattens rocks, plants and ground into one texture, and the nest entrance at (510,790) is
only findable through its label. In the way: the scent dither (B1).

**forage, 1280x720.** Same, worse: the clear strip is 350px wide and the thumbnails cover
its top. Two followers at (1070,160) and (1070,255) are half under the Black nest
thumbnail.

**busy, 1920x1080.** My ant: yes, the yellow sprite and YOU tag still win at (960,530).
Followers: no. I can find perhaps eight underlines if I hunt; the pill says 12. Enemies:
yes on the right half (red on brown is strong); in the left half red ants inside the scent
area ((770,272), (575,592), (890,770)) are easy to miss. Food: barely (small green blobs).
Terrain: only the big rock. Friend from foe in the melee (x 1050-1550): fighting pairs
merge into red/black knots, acceptable for a brawl. In the way: scent dither first;
thumbnails cover the top-right corner of the fight; the map covers its bottom-right.

**busy, 1280x720 / 1366x768.** My ant: yes. Everything black: no. The left half is
television static. The edge pointer is clipped by the map at 720. This is the worst
screenshot in the set and it is the laptop case.

**home, 1920x1080 and 1280x720.** My ant: yes. Terrain: yes, tunnel against soil is the
clearest view in the game, and "Way out 19 steps" is exactly the right help. What the
objects in the tunnel are: no (B5). Nothing gets in the way at 1080p; at 720 the open scent
menu covers the map, which is fine for a transient menu.

**raid, 1920x1080 and 1280x720.** Yes to everything: my ant centre, seven followers in
two rows with underlines, red ants distinct, red nest hole and label, spider pointer,
rocks and plants as terrain. The Attack / Alarm scent menu at the target is the best
teaching device in the design. At 720 the thumbnails and map take the right column but the
fight stays clear. This view proves the frame works when no overlay is on.

## 5. A first hour of play: where a new player is lost or annoyed

1. **Menu.** Tutorial is pre-selected: good. "56 short lessons" sounds long; no estimate
   of time.
2. **Tutorial, lesson shown.** Clear sentence, clear "Try it!". A blue ring follows the
   pointer and is not explained. "Lesson 7 of 9" after reading "56" is confusing. No way
   shown to go back more than one step or jump ahead to a topic.
3. **First Quick Game, first ten seconds.** The bottom bar presents seven follower
   controls and "Exchange" before the player has met another ant. No tooltip. The speed is
   on Ultra in every shot; if that is the default, the first game is a blur.
4. **"Your nest needs expansion · SHOW ME".** Good. But after Show me, in the nest, the
   player sees grey lumps and does not know they are brood (B5).
5. **Picks up food, "eats below 30".** Does not know whether to carry it home or eat it;
   the menu offers Enter/Drop/Eat with no hint which helps the colony.
6. **Presses S (the key is printed on the scent button).** The screen turns to blue
   static (B1). Does not know what scent is for; presses S four more times through five
   overlays to get back to Off.
7. **Recruits followers.** Pill turns yellow "10 followers": good. Cannot see which ants
   they are once a crowd forms (B2).
8. **First fight.** Attack menu is clear. Dies: messages "Your ant has been killed", "You
   have been reborn!" are in the log; fine.
9. **Opens Colony (Tab).** The legend "set by you: drag it / what the ants are doing now"
   is good. "Auto / Manual" is clear. On the laptop the explanatory sentences are gone, so
   "Caste" and "Breeders" mean nothing (B3). Opens Guide to look up "caste"; on the laptop
   there is no Glossary button.
10. **Looks at the minimap** to find the red nest. Six unexplained symbols (N1); uses the
    edge pointer instead, which works.
11. **Pauses to think.** "Game Paused" beside "The world moves one step each time your ant
    does" (N8) makes them unsure whether it is paused.
12. **Full Game, first mating flight.** Yard view is clear and charming; highlighted
    landing zone and "Place the new queen here (J11)" are right. "Strategic / Graphic" next
    to "Yard / House" is a puzzle (N7).
13. **Loses.** Defeat screen is good; Enter takes them to "the property" rather than to
    another try (N10).

## 6. Keep exactly as it is

- The pointer context menu: mouse icon for the click action, key caps for the alternatives,
  worded for the thing under the pointer ("Enter the nest", "Drop the food", "Dig here",
  "Attack"). Do not replace it with a toolbar.
- The YOU tag and yellow bracket; the white bracket on the pointer target.
- Edge pointers with distances ("Red nest 91 steps", "Spider 69 steps", "Way out 19
  steps").
- The alert pill in the top bar with "SHOW ME", and "Nothing needs you right now" as the
  calm state; the two-line red state in `busy`.
- The health block: big number, role, what is carried, and the red "FIND FOOD" state with
  the red frame in `danger`.
- Colony panel structure: two triangles, Auto/Manual per triangle, three presets each,
  the "set by you / doing now" pair of markers, mirrored census.
- Message log with numbered pins on the population line and the expanded entry with
  figures, Show me and Guide.
- Yard and house views: original isometric art, strength list with "Go", the win
  conditions block with the 25-segment house bar, the landing-zone highlight, "Back to my
  ant [Home]".
- Guide card: breadcrumb, original line drawing, inline glossary definition, "In your
  colony now" live figures, "Read next".
- Pause panel: save slots with thumbnails and inline "Replace this save?" confirmation,
  settings toggles with one-line explanations, the keys table.
- Victory and defeat: original cut-scene art, rating as the headline, the original text.
- Menu: Continue card with real progress figures, four game cards with original art and
  the original subtitles, the logo, credits line.
- Serif italic for the game's own voice (messages, ratings, chatter); the chatter bubbles.
- The brood strip in the nest ("1 queen · 26 eggs · 20 larvae · 14 pupae · 0 ants inside").
