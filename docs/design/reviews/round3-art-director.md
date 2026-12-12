# Round 3 sign-off review: art director / UI lead

Design reviewed: `shots-e` only. Read at full size: all 17 views at 1920x1080 and
1280x720; `forage`, `home`, `colony`, `yard`, `busy` at 3440x1440; `forage`, `colony`,
`busy` at 1366x768 and 3840x2160@2x. Nothing else was opened.

## 1. Verdict

**Ready after the listed fixes.** The structure is right and should not be redesigned:
one top bar, one bottom bar, one right-hand drawer, the world everywhere else. It reads as
a game, not as an emulator or a set of dialogs. But four things would ship as visible
defects if implemented "exactly as drawn": the scent overlay destroys the world image, the
small-window layout silently deletes functions, the full-screen moments (menu, victory,
defeat, yard) are framed by dead black slabs, and the persistent floating panels cost too
much of the world at 720p/768p.

| Criterion | Score | One line |
|---|---|---|
| Visual coherence and artistic direction | 7 | One warm dark chrome, cream/amber accents, serif-italic "game voice" against a grotesk UI face: a real direction. Broken by black slabs and the overlay. |
| Information hierarchy | 7 | Ant status left, colony right, alert top centre is correct. The census, score bars and history charts are under-designed. |
| Readability and typography | 6 | Chrome text is clean at every size. The world under a scent overlay is not readable; 16 px caste icons in the census are mush; dash-pattern chart lines are indistinguishable at 1 px. |
| Discoverability | 7 | Contextual action popup with keys, edge pointers with step counts and SHOW ME are excellent. Find, Strategic/Graphic, presets and several chips are unexplained. |
| Use of screen space | 5 | Yard/house, victory/defeat and menu waste 30 to 45 % of the screen on flat black; at 720p the floating thumbnails and map take the right quarter of the world. |
| Interaction consistency | 7 | One drawer, Esc closes, same segmented control everywhere. Two competing view switchers on the yard; tutorial bar is a different height; tool mode shows two unrelated tooltips. |
| Feels like a finished game | 6 | In play, yes. Title, victory and defeat still look like assets pasted on a page. |
| Keeps SimAnt's personality | 8 | Triangles, ratings ("Aardvark Fodder"), ant chatter bubbles, lawn-mower man, original illustrations: all present and given room. |
| Behaviour across sizes | 5 | 1920 and 4K@2x are good. Ultrawide is merely stretched. 1280x720 and 1366x768 lose content without any affordance. |

## 2. Problems

### Blocking (fix before implementation), most severe first

**B1. The scent overlay turns the world into noise.**
`forage` and `busy`, every size (worst at 1280x720 and 1366x768). The overlay is a 1-pixel
blue checkerboard dithered over the already dithered ground art. Result: the left 55 % of
`forage-1920x1080` and the left 60 % of `busy-1920x1080` shimmer; black ants inside the
scented area are reduced to blue-black hatch marks (`busy-1920x1080`, the whole block
x 0 to 900, y 50 to 1000: roughly a hundred black ants there are not countable, while the
red ants on the right are clear). The game's "173 black vs 150 red" fight looks like a red
army attacking a rock. Rocks are tinted too, so terrain is damaged as well. In motion this
pattern will moiré and crawl when the view scrolls.
Fix: draw scent beneath sprites, never over them. Render it as a flat or two/three-step
translucent tint per tile (no sub-tile dither), with a 1 px contour at the field edge;
exclude rocks; draw all ants, food and the nest hole on top at full contrast, and give
black ants a 1 px light keyline while any overlay is active. Re-shoot `busy` with the
overlay on and require that every black ant can be counted.

**B2. Small windows silently drop functions.**
At 1280x720 and 1366x768:
- Bottom bar loses the Behavior and Caste read-outs entirely (`forage`, `raid`, `busy`:
  only "Black 22 Red 23 Colony Tab" remains). `experiment-1280x720` shows two bare
  triangle icons with no values.
- `colony-1280x720`/`1366x768`: the "now 48 % · 12 ants" actual-allocation lines and both
  explanatory sentences are gone, yet the legend "what the ants are doing now" stays.
  The white ring marker is then the only trace of it on Behavior and Caste has none.
- `history-1280x720`: the whole COLONY / UNIVERSE score breakdown (8 bars) is cut. No
  scroll bar, no "more" cue.
- `guide-1280x720`: Glossary button is gone from the header; READ NEXT is clipped
  mid-row at the bottom edge (y 632 to 664), second row invisible.
- `house-1280x720`: Colony strength shows 3 of 12 rows ("strongest 3 of 12") with no
  way shown to reach the rest; "Go" for I6 onward is unreachable as drawn.
- Top bar: "Messages" loses its label and becomes an unlabeled document icon with a
  number; nest thumbnails truncate to "17 br...".
- `home-1280x720` shows "1 queen · 26 eggs · 20 larvae · 14 pupae" but
  `colony-1280x720` and `guide-1280x720` collapse the same chip to "17 brood"/"60 brood".
Fix: define the 1280x720 layout explicitly instead of letting it crop. Drawer content
scrolls with a visible scroll bar and a fade at the cut edge; nothing is removed, only
reflowed. Keep compact "Forage 60 %" / "Workers 60 %" chips in the bottom bar by dropping
the RECRUIT/RELEASE words (the buttons carry them: "+5", "+10", "All" need a single
"Recruit" label at most). Keep Glossary as an icon button. Never ellipsize a number.

**B3. Black slabs behind the original illustrations (menu, victory, defeat).**
- `menu-1920x1080`: the logo sits in a hard-edged pure-black rectangle (x 65 to 598,
  y 220 to 615) dropped on a textured, vignetted ground. It reads as an un-keyed image.
  The left column (logo, links, credits) floats at mid-height and aligns with nothing in
  the right column; the upper right 45 % of the screen is empty texture.
- `victory-1920x1080`: left half is a black field 845 px wide by 970 px tall; the
  picture floats off-centre in it, the "FOR SALE" sign pokes across the column boundary
  at x 810 to 970 and collides with the chart legend row; the caption sits 300 px below
  the art at the bottom edge. Right column is top-heavy with 170 px of nothing below
  the buttons.
- `defeat-1920x1080`: same slab; art 800x645 centred in 865x970 of black; right column
  leaves the bottom 280 px empty and (unlike victory) has no history chart.
Fix: key the logo's black out (or let the black bleed to a full-height left band with a
soft edge) and anchor the title block to a shared baseline grid with the game cards.
On the end screens, make the illustration panel the size of the art plus a designed mat
(the cream mat used in the Field guide works), caption directly under the art, sign
contained inside the art panel, both columns vertically centred on the same axis. Give
defeat the same "game as it went" chart as victory.

**B4. Yard and house views waste the screen and double the navigation.**
`yard-1920x1080`, `house-1920x1080`, `yard-3440x1440`: the isometric picture is boxed by
flat near-black on all sides (top 200 px, bottom 150 px, the whole lower-right triangle);
on ultrawide there are 140 px bars either side. The right panel has a 480 px hole between
COLONY STRENGTH and TO WIN in `yard`. There are two view switchers stacked: the top bar
"Surface / Black nest / Red nest / Yard" and directly under it "SHOW Yard / House /
Strategic / Graphic", with "Yard" lit in both. "Strategic" and "Graphic" are unexplained.
The bottom bar still shows the ant's health and "eats below 30" on a strategic screen.
The patch badge "7 | 10" on L9 has no legend (it is black vs red count; the legend strip
bottom left does not say so), and the "Red colony" swatch in the legend has no matching
patch on screen.
Fix: scale and position the property art to fill the stage (fit to height, sky or
ground colour bleed instead of black, and let it pan); move Yard/House into a sub-toggle
that only appears once Yard is selected and rename the other two to what they show;
explain the badge in the legend ("black ants | red ants"); pull TO WIN up under the
strength list.

**B5. Persistent floating panels are too expensive at 720p/768p and overlap the world
when the drawer is open.**
`forage-1280x720`: the two nest thumbnails (185x130 each) plus the map panel (275x205)
occupy the right 22 % of a 620 px-tall world, top to bottom; the "Red nest 92 steps"
pointer in `busy-1280x720` is half hidden behind the map (x 1120 to 1270, y 440).
`colony-1920x1080`, `history`, `guide`, `log`, `saves`: with the drawer open the
thumbnails and the map re-dock over the remaining world (x 1020 to 1255) and cover the
nest the player is looking at; at 1280 they vanish instead, so the map is unavailable
while a drawer is open.
Fix: thumbnails become a single collapsible strip (default one line each: "Black nest
17 brood F2") that expands on hover or by a pin; below 900 px height they are collapsed
by default. Edge pointers must avoid panel rectangles. Decide one rule for the drawer
state at all sizes (keep the map, drop the thumbnails).

### Non-blocking

1. **Followers are marked by a thin amber underline** (`forage`, `raid`, `busy`). Fine
   on bare ground (`raid`), invisible in the overlay and in a crowd. Use the same corner
   brackets as YOU in a thinner weight, or an amber keyline.
2. **Census icons** (`colony`, all sizes): the 16 px caste tiles at 1x are unreadable
   dither. Draw them at 2x or drop them for text. The Health row (a right-anchored
   partial bar, "31" both sides) is not understandable.
3. **History charts** (`history-1920x1080`): the plots are 310x120 px inside a
   620 px-wide panel with 250 px empty below; series are told apart by dash pattern on
   1 px lines, which fails for "Black health" vs "Ants killed". Make the charts full
   panel width, 2 px lines, colour plus dash, and put AT THE MARKER beneath or as a
   tooltip.
4. **Score bars** (history, victory, defeat): "Colony health 13", "Fights won 100" have
   no stated scale and "Foraging 0" on a won game reads as a bug. Add "/100" or a
   caption.
5. **Contextual action popup** sits glued to the pointer (`forage`, `raid`, `busy`).
   In `busy` it covers three enemy ants. Offset it further, show after a short dwell,
   and fade while the pointer moves.
6. **Experimental** (`experiment-1920x1080`): with tool 4 "Ant" active, an Inspect card
   ("Worker / Behavior Nesting") and an "Add a black ant" cursor label are both shown.
   One tool, one tooltip. The number badges overlap the tool icons' top-left corner.
7. **Tutorial**: the menu says "56 short lessons", the bar says "LESSON 7 OF 9 · part 1
   of 6". Pick one count. The bottom bar is taller here than in play (world jumps), and
   "Next: Recenter on ant" disappears at 1280.
8. **Guide**: the illustration is 370x190 in a 620x225 cream box (`guide-1920x1080`);
   scale it to an integer multiple that fills the mat. The chip "0 Opened from Help on
   your ant" is cryptic (what is the 0?). 110 px gap before READ NEXT.
9. **Key glyph "⇧2"** for Recruit all (bottom bar and key list) is unreadable to most
   players; write "Shift 2".
10. **Danger** (`danger-1920x1080`): the flood is clear and "Flooded below here" is a
    good touch; the 4 px hard red frame around the world is crude next to the rest and
    doubles the red glow. Keep the glow, drop the hard line. Nothing says the ant is
    drowning or how to get out except "Way out 54 steps".
11. **Disabled controls** (Release Half/All with 0 followers, Alarm scent in the nest)
    are dimmed with no reason given; add a tooltip.
12. **"Sound on"** in the top bar toggles what? Music and effects are separate in
    settings. Make it a mute-all with a clear state, or remove it.
13. **Ultrawide** (`forage-3440x1440`): top bar leaves the alert pill adrift at
    x 1100 to 1700 of 3440 and the left 60 % of the bottom bar's width is used while
    the right cluster is 1200 px away. Acceptable, not designed. Cap bar content width
    or centre the action cluster.
14. **Black colony colour**: black is shown as a hollow square and cream bars. It
    works, but in `house` "Red 0" in the bottom bar next to "1 red" in the Property
    header (different scopes: this patch vs the yard) will confuse; label the scope.
15. **Pause banner** "The world moves one step each time your ant does"
    (`saves-1920x1080`, bottom left) is an interesting rule buried in a chip; if true it
    belongs in the pause panel header.
16. **Speed control**: "Ultra" selected looks identical to a selected view tab two
    centimetres to its left. Separate the two groups more clearly (icon for speed).

## 3. Functionality check

Found without difficulty: steer and act (contextual popup: Enter the nest, Dig here,
Pick up food, Drop, Eat, Attack); recruit/release; alarm scent; exchange; own health and
carried item; black vs red population; both triangles with Auto/Manual and presets;
census by caste for both colonies; Surface/Black nest/Red nest switching and thumbnails;
overview map; scent menu (five overlays plus Off, `home`); yard and house overview with
strength; queen placement and Automatic/Manual; Mating flight; Move to this colony;
history with ten series and "4 of 4 shown"; score and rating; alert pill, message list
with pins on a timeline, Warnings filter; pause and four speeds; Experimental tools
(eight); tutorial; guide with breadcrumbs, linked terms, inline glossary, Read next;
save/load/replace; all six options; interface scale and world scale; four game types;
victory; defeat.

Found only with difficulty or not shown:
- **Find own ant / queens / spider**: only a closed "Find" dropdown; contents never
  shown. Cannot be signed off. "Back to my ant (Home)" is visible only on the yard.
- **Black vs red health** as a head-to-head: only the unclear "Health 31 | 31" census
  row inside the Colony drawer; the always-on bar shows population only.
- **Census, history and score at 1280x720**: partly cut (B2).
- **Records/history entry point**: the key list says R, but there is no visible button
  for Records anywhere in the bars; a mouse player cannot find it.
- **Glossary at 1280x720**: button removed.
- **Moving to another colony from the yard at 1280x720**: list truncated to three.
- **Red colony ownership on the yard map**: legend entry exists, no example visible.
- **Music vs effects quick control**: only in the pause panel.
- **Load from within a game** is under "Menu → Game Paused"; fine, but Menu also
  pauses, which the button does not say.

## 4. Can you read the world?

**forage 1920x1080.** Own ant: yes, instantly (YOU tag, amber brackets, yellow sprite).
Followers: the eight ants to the right with underlines, readable because they stand on
unscented ground. Food: the green blob the ant carries yes; the food source only via the
map's green cluster; in the world the green patch at x 860, y 290 is half dissolved by
the overlay. Enemies: none on screen; the edge pointer handles it. Terrain: right 40 %
clear; left 60 % under the overlay is shimmer, rocks turn blue, the nest hole at x 510,
y 790 is nearly invisible and is found only by its "BLACK NEST" label. In the way: the
overlay first; then the two thumbnails (top right) which cover followers at x 1680+.

**forage 1280x720.** Same, worse: the overlay covers 60 % and the thumbnails cut
through the follower group (ants at x 1060 to 1080 are under the panel edge). The map
occupies the lower right. The readable play area is about 55 % of the window.

**busy 1920x1080.** Own ant: yes. Enemies: yes, strongly, because they are on clean
ground. Own army: no. Followers: a handful of amber dashes at x 500 to 850; I cannot
tell twelve from six. Food: three or four green dots, lost. Terrain: rocks yes, ground
no. The stacked two-line alert in the top pill is cramped (two italic lines in a 40 px
bar) but legible. Speech bubbles are fine and do not hurt. The action popup covers the
fight's centre.

**busy 1280x720.** Unacceptable as drawn: overlay left, thumbnails and map right,
popup centre; the clean window onto the fight is roughly 420x380 px. The Red nest
pointer is clipped by the map panel.

**home 1920x1080.** Excellent. Tunnel, eggs, own ant, the dig target bracket and
"Dig here" are all immediate; the depth tick ("19 ant lengths down") and "Way out
19 steps" are the best ideas in the design. The brood chip bottom left is clear. The
open Scent menu covers the map, which is fine for a menu. Only complaint: the vast
unlit earth is flat; acceptable.

**home 1280x720.** Still good. The depth label at the left edge collides with the
action popup in `guide-1280x720` (x 0 to 175, y 345 to 440) when the drawer narrows the
world.

**raid 1920x1080.** Good: this is how the surface should always look. Own ant, six
followers with underlines, eight or so red ants, the red nest mound with label, rocks
and plants all read at a glance. The chatter bubbles carry the personality without
hiding anything important. Followers' underlines are still the weakest mark on screen.

**raid 1280x720.** Readable; thumbnails cover the top-right red ant and the map covers
the area just below the red nest. Spider pointer and zoom control stack tightly in the
bottom-left corner.

## 5. A first hour for a new player

1. **Menu.** Tutorial is preselected with an amber outline: good. "56 short lessons"
   sounds long; no indication it can be left and resumed.
2. **Tutorial lesson.** Clear instruction, ring at the pointer. But the bar says
   "Lesson 7 of 9, part 1 of 6": after "56 lessons" they do not know how far along they
   are. "Again"/"Skip" but no "Back".
3. **First Quick Game.** The alert "Your nest needs expansion" with SHOW ME is helpful.
   They hover the nest and learn Enter / Drop / Eat from the popup: very good.
4. **They press S or open Scent** to see what it is. The screen dissolves into blue
   static (B1). Most will turn it off and never use the mechanic again.
5. **Recruit.** "+5 1", "+10 2", "All ⇧2": the small boxed digits look like counts,
   not keys, next to "+5". A first-timer reads "+5 1" as nonsense. Put the key caps in
   a visibly different style or only on hover.
6. **Low health.** Red frame, "FIND FOOD", "eats below 30" marker on the bar: clear.
   They click SHOW ME; unknown what it does (pan? path?). In the flooded nest they do
   not learn that water is the danger, only that health is low.
7. **Colony drawer.** The triangle with "set by you: drag it" is immediately
   graspable; presets help. They will not understand why "Dig 44 %" shows "now 0 % · 0
   ants" without a line saying the colony drifts toward the target. On a laptop that
   information is not there at all (B2).
8. **Looking for the graphs.** No Records button anywhere; they find it only if they
   read the key list in the pause panel (R).
9. **Looking for their ant after scrolling.** "Find" is a small dropdown in the map
   panel footer; Home key is listed only in pause. A visible "Back to my ant" button
   exists on the yard but not on the surface, where it is needed most.
10. **First Full Game, yard.** "Place the new queen here" on hover plus the panel
    button is clear. They do not know what "Strategic" and "Graphic" are, what "7 | 10"
    means, or why there are two rows of tabs. "Mating flight M" is offered as a big
    button while a queen is still waiting; the relation between the two is not stated.
11. **Defeat.** "Aardvark Fodder" lands well. "Look at the property" as the primary
    (Enter) action on a lost game is odd; "Try again" should be primary.
12. **Messages.** Only a number on a laptop; the log itself (pins on the timeline,
    Show me, Guide link) is very good once found.

## 6. Keep exactly as it is

- The overall frame: top bar (game and goal, alert pill with SHOW ME, view tabs, speed),
  bottom bar (ant portrait, big health number, bar with the "eats below 30" tick,
  carried item; follower pill; colony summary), single right drawer closed by Esc.
- The YOU tag and amber corner brackets; the white bracket on the hovered target.
- The contextual action popup with the primary action in amber and keys for the rest
  (only its placement and timing change).
- Edge pointers with distance in steps ("Red nest 91 steps", "Spider 69 steps",
  "Way out 19 steps") and the depth tick "19 ant lengths down".
- Both triangles: gradient fill, amber "set" handle, white "now" ring with dotted
  tether, big percentages by each corner, Auto/Manual, three preset buttons with colour
  bars.
- The mirrored black/red census layout (after fixing icons and the Health row).
- The serif italic for everything the game "says" (alerts, messages, ratings, chatter,
  lesson text) against the grotesk for controls. This is the identity of the UI.
- Chatter bubbles in the world and the lawn-mower man's line on the yard.
- The message log: numbered pins on the population timeline, source tags (Colony / You
  / Red), expanded entry with figures, Show me and Guide.
- The pause panel: save slots with thumbnails, rating and score; inline
  "Replace this save?" confirmation; settings with one-line explanations; key list.
- The Field guide page: breadcrumb, original line art on a cream mat, linked terms,
  inline glossary block, "In your colony now" live numbers, Read next.
- Continue card on the menu with patches held, house progress, score and rating; the
  four game cards with their original pictures and taglines.
- The flood line with "Flooded below here" and the brood chip in the nest view.
- Ratings as the headline of victory and defeat.
