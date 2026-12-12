# Round 1 review: the veteran's view

Reviewer brief: someone who knows the 1991 game well, checking that nothing a player
could do has been lost or buried, that the humour and the teaching survive, and that it
no longer feels like a 1991 program. Judged from screenshots only: for each direction all
15 views at 1920x1080, `forage`/`colony`/`yard` at 1280x720 and 3440x1440, and `forage`
at 3840x2160@2x. I did not open the log, radial or menus myself, so anything that only
appears after an interaction I could not see is reported as "not shown".

Short verdict: **B is the only one that looks like a game. A is the only one where I can
find everything.** Build on B and move A's completeness into it.

---

## 1. Per direction

### Direction A: the paper field notebook

A cream, serif "naturalist's notebook" frame with the world in the middle: surface, black
nest and red nest are always on screen together, with your ant and commands in a left
column and both triangles, census and sparklines in a right column. It is the most
complete and the most legible of the four, and almost nothing is more than one click
away. It also reads as a well-made web dashboard around a game, not as the game.

| Criterion | Score | Why |
|---|---|---|
| Visual coherence, art direction | 7 | One consistent paper/serif language from menu to victory; but cream chrome against saturated EGA brown is a constant clash. |
| Information hierarchy | 6 | Everything is the same weight; the right column (census, two triangles, history) competes with the world all the time. |
| Readability, typography | 8 | Best body text of the four; guide and history are comfortable to read. |
| Discoverability | 9 | Commands, scents, find buttons, triangles, presets, census all visible and labelled, with hotkeys. |
| Use of screen space | 6 | About 600 px of 1920 is permanent side panel; left column is half empty below the find buttons. |
| Interaction consistency | 7 | Same overlay pattern for history, guide and pause; but the left column changes meaning between views. |
| Feels like a finished game | 5 | Feels like a document app. Toggle switches, radio lists and bordered buttons everywhere. |
| SimAnt personality | 7 | Humour kept (balloons, "This yard needs mowing", rating in quotes), original title art respected; tone is a little museum-like. |
| Across sizes | 7 | 3440 is good (three views side by side); 1280 colony view breaks. |

Ten problems, most severe first:

1. **a/colony 1280x720**: opening the right column expands it to half the screen; it
   covers the red nest entirely and most of the surface, and the world shrinks to a
   370 px strip. Fix: at this size the colony panel must be a closable overlay over one
   view, or a single triangle at a time.
2. **All gameplay views**: the game is a 1280 px window inside 640 px of permanent
   cream forms. That is the "application around a game" the owner ruled out. Fix: make
   the right column collapsible by default (the collapsed rail in a/forage 1280 is
   already the better design) and darken the chrome.
3. **a/experiment 1920, left column**: the Tools list replaces Commands, so in
   Experimental I can no longer see recruit, release, alarm or exchange; yet a/raid (also
   Experimental) shows Commands and no tools. No visible switch between the two. Fix: a
   visible Ant / Tools tab at the top of that column.
4. **a/forage, a/home**: nest views are three fixed strips; I cannot see how to give the
   nest I am standing in the big pane. In a/home the black nest is large, in a/forage it
   is a strip, with no visible control that did it. Fix: a visible "enlarge" on each
   view header.
5. **a/yard 1920, bottom band**: "The property" card, a pale 12x16 grid and "Your patch"
   take a third of the screen to say "1 black, 1 red". The colony-size grid is almost
   invisible (pale green on pale green, one 20 px yellow box). Fix: shrink to one strip;
   draw sizes on the yard itself.
6. **a/yard 3440, top-left thumbnail**: the yard icon shows stray clipped text
   ("Fu / Bla / vs. / Re / xperimental"), a sprite-sheet bleed. Fix the crop.
7. **a/forage right column, presets**: three identical tiny triangle outlines labelled
   1, 2, 3 with an 8 px dot. I cannot tell what each preset is without clicking. Fix:
   name them (the original had meaningful defaults) or show the percentages on hover and
   draw the dot larger.
8. **Top bar, "Log" dropdown**: the log is a small chevron inside the message pill, easy
   to read as part of the message. Fix: separate button with an unread count.
9. **a/forage, find buttons**: "Red queen" is present in Quick Game but disappears in
   a/raid, a/saves (My ant / Queen / Spider only). Either it is unavailable there, in
   which case show it disabled with a reason, or it was dropped.
10. **a/victory, a/defeat**: half the screen is score tables with eight percentage bars
    in 13 px type; the joke rating is smaller than the word "Victory". The punchline of
    the original end screen is the rating. Fix: make the rating the headline.

Keep: the always-visible three views at 3440; hotkeys printed on every command; "eats
when below 30" tick on the health bar; scent radio list with all five overlays named;
My ant / Queen / Red queen / Spider buttons; the guide layout (a/guide: contents tree,
glossary side note, "opened from the census", linked cards); a/history with ten
checkboxes and the score beside it; a/saves with every option including Silly; the yard
"Show" list (Yard / House / Strategic / Graphic) and the explicit sentence "The humans
leave when black colonies hold 27 patches".

### Direction B: the world fills the screen

The world is edge to edge and everything else floats on it in dark rounded cards: your
ant top-left, time top-right, live picture-in-picture windows of the other places, a
minimap bottom-left, a small black-against-red card bottom-right, and a radial command
wheel around your ant. It is the only direction where the first impression is "a game",
and the ant chatter, the electrical outlet and the lawn-mowing man feel at home in it.
The price is that a large part of what the original put on screen is now one or two
steps away and some of it I could not find at all.

| Criterion | Score | Why |
|---|---|---|
| Visual coherence, art direction | 9 | One dark, warm, rounded language; yellow accent taken from the player's ant; the art is the hero. |
| Information hierarchy | 8 | You, the world, the threat; everything else recedes. |
| Readability, typography | 8 | Large clear type on cards; small grey sublabels ("health · eats below 30") are the weak spot. |
| Discoverability | 5 | Recruit, scents, find, log, yard views are hidden behind unlabeled or absent controls. |
| Use of screen space | 9 | Best by far at every size. |
| Interaction consistency | 7 | Contextual verb pill, "Back to my ant", Esc to close are consistent; hotkeys contradict the other directions and maybe the original. |
| Feels like a finished game | 9 | Yes. |
| SimAnt personality | 9 | Balloons everywhere, "Humans evicted at 25 house patches", the For Sale sign on victory. |
| Across sizes | 8 | Scales cleanly; at 1280 the picture-in-picture windows and cards cover about a third of the world. |

Ten problems, most severe first:

1. **b/forage: no visible way to recruit.** The radial in b/raid is the only place
   recruit, release, alarm and exchange exist, and nothing on b/forage tells me it
   exists or how to open it. A veteran looks for the recruit buttons first. Fix: a
   small persistent command strip (or a visible "Commands" key hint) next to the ant
   card; keep the radial as the fast path.
2. **b/forage bottom-left, "Scent · Black trail scent [S]"**: five overlays reduced to
   one cycling line. I cannot see which exist or jump to one. Fix: click opens a list
   of the five plus Off (A's radio list).
3. **No find buttons for queen, red queen or spider** in any B view. Only "Back to my
   ant" (b/history) and the picture-in-picture labels. Fix: locate buttons on the
   minimap card.
4. **b/yard: Strategic and Graphic views are gone.** Only Yard / House. Colony
   ownership is two blobs on one patch and there is no strength display at all; "move to
   another colony" is not shown anywhere. Fix: add the two map modes and a per-patch
   card (C's patch card).
5. **Top right, lightbulb with an orange "1"**: I read it as hints, not as the message
   log. If it is the log, the icon is wrong; if it is not, there is no log. Fix: a
   labelled log button.
6. **Top right, speed control**: four small bars and one word ("Ultra"). Four speeds
   exist but only the current one is named, and the bars look like a signal meter.
   Fix: name the four on hover and on click, or spell them out at 1920 and wider.
7. **b/raid radial hotkeys**: Recruit All = 3, Release 1/2 = 4, Release All = 5, while
   A, C and D use Alt+2, 3, 4. One of these is not the original. Settle it.
8. **b/forage bottom-right**: census by caste is only inside the Colony panel; the
   always-on card shows two bars and two 20 px triangles labelled "Work auto / Breed
   manual". "Work" and "Breed" replace the game's own words Behavior and Caste, which
   the guide and tutorial text still use. Fix: keep the original terms.
9. **b/history 1920**: two hover tooltips sit on top of the lines they describe, and
   the ten series are chips whose off state (dim text) is hard to tell from on. The
   panel also covers the right 40% of the world with no dim. Fix: tooltip beside the
   cursor line; filled vs outlined chips.
10. **b/defeat**: picture caption says "Your ant has been killed." while the text says
    the colony has no queens. b/yard and b/house also disagree with the other
    directions on the rule ("25 house patches", "of 37"). Facts must come from the game.

Keep: full-bleed world; the ant card (portrait, caste, carrying, followers, health with
the eat-below tick); contextual verb pill on the target tile ("Pick up", "Drop egg");
live picture-in-picture windows with one-line status ("Home · queen, 2 brood",
"Rival · red queen, 2 ants", "Yard · 4 black, 1 red"); edge pointer "Nest hole 22" and
"Way out 54"; "Flooded below here"; the Colony / Records panel with both triangles side
by side and "Ants doing it now"; guide opened from "What am I?" with inline glossary;
b/saves three-column pause; b/menu; victory and defeat cards with the rating as the
headline.

### Direction C: the surveyor's map

A white, ruled, technical-drawing frame: breadcrumb "Property > Patch L9 > Surface", a
Level switch and a Lens switch on the left, a tab rail on the right, the ant and its
commands in a bar at the bottom, and a permanent history strip under everything. It is
logically the cleanest model of the game (property, patch, nest are levels of one map)
and it teaches well through inspector cards. It looks like a GIS or planning tool, and
the game's character is nearly gone.

| Criterion | Score | Why |
|---|---|---|
| Visual coherence, art direction | 7 | Very consistent, but consistently the wrong mood: white, condensed capitals, hairlines. |
| Information hierarchy | 7 | Levels, lenses and tabs are clear; the top bar statistics change per view and are hard to learn. |
| Readability, typography | 7 | Condensed all-caps labels at 10-11 px ("ANTS AT WORK NOW") are tiring; body text is fine. |
| Discoverability | 7 | Views, commands, panels all labelled; scents and find are reduced. |
| Use of screen space | 7 | Good world area; the bottom timeline costs 90 px always and is empty in three of the shots. |
| Interaction consistency | 8 | The most rigorous: one level switch, one lens switch, one tab set, one card pattern. |
| Feels like a finished game | 5 | Feels like a mapping application. |
| SimAnt personality | 4 | One balloon per shot at most; "No advice"; victory is a report page. |
| Across sizes | 7 | 3440 good; at 1280 the command row disappears and presets lose their icons. |

Ten problems, most severe first:

1. **Whole direction**: white chrome with a graph-paper background (c/menu, c/yard,
   c/house) makes the EGA art look like an inserted illustration. The owner's "not a
   debugging tool" applies. Fix would be a full re-skin, at which point it is another
   direction.
2. **Lens, left rail**: Off / Alarm / Nest scent / Trails. The original has five
   overlays; black and red are merged with a two-colour legend, so I cannot look at the
   red trail alone. Fix: black/red sub-toggle on Nest scent and Trails.
3. **c/colony 1280x720**: the command row (recruit, release, alarm, exchange) is gone
   from the ant bar when the panel is open; only "Go to my ant" remains. Fix: never drop
   commands; drop the panel.
4. **c/colony 1280, presets**: three empty boxes "1 2 3" with no triangle glyph.
5. **No find for queen, red queen, spider.** "Red queen: Alive" in the top bar is a
   status, not a locator; the spider gets a label only when on screen (c/experiment).
6. **c/forage 1920**: inspector card ("Food ... 92 pieces"), ant bar, zoom box, scale
   bar, level rail, lens rail, legend and nest labels: eight floating white boxes on the
   world. Too many unrelated rectangles.
7. **Bottom timeline**: "No samples in this saved state", "The game has just begun":
   in half the shots it is a permanent empty band. Fix: collapse when empty.
8. **Top bar "No advice"**: a dead grey box most of the time; and the tone is flat next
   to A's "Nothing needs attention" or D's "Nothing needs you right now".
9. **c/house card, "Move a colony here"**: the action is the player moving to another
   colony; the wording suggests relocating a colony. Use the game's meaning.
10. **c/saves**: no world scale in options (it lives on the map as "Ground art x 3",
    which is fine but then say so), interface size stops at 150, and saves have no
    picture, only the 12x16 grid, so I cannot recognise a game.

Keep (as ideas, not as a skin): inspector cards that end in a guide link ("Foraging in
the guide", "Queen in the guide") which is the best expression of the game's teaching in
any direction; the patch card with "2 patches away / Place the queen here"; the
Property tab (new queens slots, Mating flight button, Automatic / By hand, black
colonies with strength bars and "HERE"); Owners / Sizes / House lenses on the property;
the tutorial lesson list by chapter with progress (c/tutorial); guide search; census as
a caste-icon table; the scale bar in ant lengths; event pins on the history line.

### Direction D: the control desk

A dark desk: a main camera on the left, two smaller cameras on the right (four at
ultrawide), and a dock of six instrument panels along the bottom: your ant, behaviour,
caste, colonies, history, patch map. Mode keys F1 Field / F2 Home / F3 Raid / F4
Property re-aim the cameras. Everything is on screen at once and it is internally
logical, but the bottom third of the screen is permanently instruments and the whole
has the air of a monitoring console.

| Criterion | Score | Why |
|---|---|---|
| Visual coherence, art direction | 7 | Dark warm chrome suits the art; italic serif for messages is a nice voice; monospaced numerals push it toward a terminal. |
| Information hierarchy | 5 | Six equal panels, three equal cameras; nothing leads. |
| Readability, typography | 6 | Dock text is 11-12 px at 1920 ("set / now", history legend, lens row); fine at 4K, poor at 1280. |
| Discoverability | 7 | Most things are visible; several are cryptic (lens circles, preset glyphs, "i" dots) and the log is absent. |
| Use of screen space | 6 | 290 of 1080 px is dock at all times; at 3440 a duplicate camera fills the gap. |
| Interaction consistency | 7 | Camera header pattern (name, target, zoom, expand) is consistent; side panel replaces cameras for history, guide and pause. |
| Feels like a finished game | 6 | Feels like a security-camera wall with gauges. |
| SimAnt personality | 6 | Balloons in italic serif are charming; "Nothing needs you right now"; but the frame is cold. |
| Across sizes | 8 | Adapts honestly: tabs History/Map at 1280, extra Flow panel and cameras at 3440. |

Ten problems, most severe first:

1. **Dock, all views**: both triangles, the census, a history chart and a map are
   permanently on screen while I am just carrying food. That is the original's window
   clutter rebuilt. Fix: dock collapsible to the ant panel plus one chosen instrument.
2. **No message log anywhere.** Top bar has the message pill and "Show me" only.
3. **d/forage, Lens row (bottom right)**: "Nest ● ○  Trail ○ ○  Alarm". The circles are
   black/red toggles but nothing says so; 10 px targets. Fix: named chips.
4. **d/house 1920**: tall white outlined bars stand on the house patches and cut
   through the kitchen and roof (around x 480-560, y 170-390). They read as a rendering
   fault. If they are colony sizes, they need a base, a colour and a cap.
5. **d/yard**: mating flight is a 100 px ghost button "In flight" in the corner of the
   Patch and Property panel; Automatic / By hand placement is not shown; no visible
   Yard / House switch; no "move to this colony". The Full Game's main verbs are the
   smallest things on the screen.
6. **d/colony 3440**: two identical "Surface · Black nest hole" cameras side by side.
7. **Behaviour and Caste panels**: presets are three unnumbered triangle icons stacked
   at the right edge; "set / now" legend in 10 px; target and actual markers are both
   small grey rings. Fix: A's or B's labelled presets and "ants doing it now" bars.
8. **Mode keys "F1 Field / F2 Home / F3 Raid"**: in d/raid the highlighted mode is
   Field, not Raid; "Raid" as a camera preset is an invented concept the player must
   learn, on top of three independent camera targets.
9. **d/saves**: the pause panel replaces the right cameras and also removes History
   and Patch map from the dock; the layout jumps. World scale offers 2x-4x only.
10. **d/menu and headers**: "155 patches", "192 patches", "house 0 of 25" disagree with
    each other and with A and C. Recruit "Alarm" key is greyed in most shots with no
    reason given.

Keep: camera headers with a named target ("You", "Black queen", "Red queen", "Black
nest hole") which is the best "find" idea of the four; yellow underline on recruited
followers (d/forage); the italic balloon and message voice; "Water table: the nest is
flooded below this line"; "In your colony now: 2 Workers ..." inside the guide card
(d/guide) and "Back to the Caste instrument"; the ultrawide Flow panel (how food becomes
health becomes eggs), which is a real teaching addition; the tutorial panel with "Up
next" list; Spider / Rain / Food status lines; honest adaptive layout.

---

## 2. Functionality check

Legend: ok = found at once; hard = found only by inference or in one view; no = not
shown in any screenshot I was given.

| Item | A | B | C | D |
|---|---|---|---|---|
| Walk; pick up; drop | ok (tooltip, "double-click") | ok (verb pill) | hard (tutorial text only) | ok ("Walk here") |
| Dig, eat, attack as actions | no | no | no | no |
| Recruit / release | ok | hard (radial only, b/raid) | ok (no key on Recruit all) | ok |
| Alarm scent, exchange | ok | hard (radial) | ok | ok (Alarm often greyed) |
| Own health, carrying, followers | ok | ok | ok | ok |
| Black vs red health, population | ok | ok | ok | ok |
| Behaviour and caste triangles, auto/manual | ok | ok (one click, renamed Work/Breed) | ok (one click) | ok |
| Presets | hard (unlabelled) | ok | ok (broken at 1280) | hard (unnumbered icons) |
| Census by caste, both colonies | ok | ok (in panel) | ok (in panel) | ok |
| Surface / black nest / red nest | ok (all three) | hard (PiP + minimap tab; no labelled switch) | ok | ok |
| Overview map | ok | ok | hard (no patch map; PiP of my ant only) | ok |
| Five scent overlays | ok | hard (one cycling line) | no (three, colonies merged) | hard (cryptic circles) |
| Find own ant | ok | ok | ok | ok |
| Find queen / red queen | ok (red queen missing in some modes) | no | no | ok (camera targets) |
| Find spider | ok | no | hard (label when visible) | hard (text "west side") |
| Yard and house overview | ok | ok | ok | hard (no visible yard/house switch) |
| Ownership (strategic) and strength (graphic) | ok | no | ok | hard (legend only, bars unclear) |
| Mating flight | ok | ok | ok | hard (tiny) |
| Queen placement auto / by hand | ok | ok | ok | no |
| Move to another colony | ok ("Move here") | no | hard (mislabelled) | no |
| History, ten series, four at a time | ok | ok | ok | ok |
| Score and rating | ok | ok | ok | ok |
| Messages and warnings | ok | ok | ok | ok |
| Log of messages | hard (dropdown in pill) | hard (lightbulb?) | ok | no |
| Pause, four speeds | ok | hard (speeds unnamed) | ok | ok |
| Experimental tools | ok (hides commands) | ok ("Start game" not shown) | ok | ok ("Start game" not shown) |
| Tutorial lessons | ok | ok | ok (best) | ok |
| Encyclopedia, linked cards, glossary | ok (best contents) | ok | ok (search) | ok |
| Save, load | ok | ok | ok | ok |
| Options: auto-track, music, sound, events, messages, chatter | ok | ok | ok | ok |
| Interface scale / world scale | ok / ok | ok / ok | hard (to 150) / ok (on map) | ok / hard (no 1x) |
| New game, four types | ok | ok | ok | ok |
| Victory and defeat | ok | ok | ok | ok |

Things that have become harder to discover than in 1991, where they were buttons on a
window: recruit (B), the scent choice (B, C, D), the red nest as a place to go (B), the
strategic and graphic yard maps (B, D), the message log (A, B, D).

---

## 3. Comparison

Ranking:

1. **B.** The only one that meets "a contemporary simulation game". The world is the
   screen, the ant is the subject, the jokes land. Its faults are omissions, and
   omissions can be added without changing its character.
2. **A.** The reference for completeness and wording. Its fault is structural (the game
   is the middle third of a form), which is harder to fix than B's.
3. **D.** Complete and adaptive, with good individual ideas, but its premise (cameras
   plus an instrument dock) is the monitoring tool the owner excluded.
4. **C.** The best model and the best teaching devices in the worst costume.

Build on **B**. Bring in:

* From **A**: the command list with printed hotkeys (a/forage left column) as a compact
  strip by B's ant card; the five-scent radio list; My ant / Queen / Red queen / Spider
  buttons; the yard "Show" list with Strategic and Graphic; "Move here" on a patch; the
  contents tree in a/guide; the wording throughout (Behavior, Caste, "Nothing needs
  attention").
* From **C**: inspector cards ending in a guide link (c/forage "Food", c/home "Queen");
  the patch card and Property tab contents (c/yard: new-queen slots, colony strength
  list); the tutorial chapter list (c/tutorial); guide search; event pins on history.
* From **D**: camera targets by name on B's picture-in-picture windows ("Black queen",
  "Red queen", "Black nest hole"); the follower underline (d/forage); "In your colony
  now" inside guide cards (d/guide); the Flow panel as a Records tab or guide page; the
  flood line label.

Reject outright: **C as a visual direction.** White graph paper, condensed capitals and
breadcrumbs make it a planning application; the personality score is the lowest and it
cannot be raised without replacing every surface. Keep its ideas, listed above. D is not
rejected outright only because its dark chrome and voice are compatible with B.

---

## 4. Shared defects

* **Dig, eat and attack are never shown as things the player does.** All four show walk
  and pick up/drop at most. If these are automatic or contextual, the interface should
  say so once (a verb pill "Dig here", "Attack").
* **Facts disagree between directions**: 154, 155 or 192 patches; house 37 or 38; humans
  leave at 25 or 27; hotkeys for Recruit all and Release. These are game facts and
  must be read from the game, not written by designers.
* **The message log is never shown open** in any direction, so it cannot be judged.
* **"Step 1,580"** is engine vocabulary in every top bar. The original did not ask the
  player to think in steps. Hide it or move it to Records.
* **Double-click to pick up** is carried over from 1991 in A, B's tutorial text and C;
  it is a platform habit, not a game rule.
* **Small colonies leave a dead brown field.** None frames the empty nest: no depth
  marks, chamber names or "dig here" suggestions; B copes best because nothing else
  competes, D worst because three cameras show three empty browns.
* **Balloons** use the interface font in rounded web tooltips in all four; they are the
  game's voice and deserve a distinct, slightly comic treatment (D's italic is closest).
* **Presets** are weak everywhere: no names, no preview of what 1, 2, 3 are.
* **No direction shows the red nest as a destination** (how do I walk into it?) or how
  the surface and the nest connect, apart from B's edge pointers.
* **End screens** in A, C and D lead with tables; only B and D lead with the rating.
* **Sound and music** have toggles but no volume in any direction.
