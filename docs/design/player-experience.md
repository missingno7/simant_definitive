# The player's experience: research and design directions

Phase 3 of the work queue (`STATUS.md`), written under decision D6 (`docs/decisions.md`):
the presentation is designed anew and the original interface is reference only. This page
studies SimAnt as a player meets it, states what a modern presentation has to do, and
briefs four substantially different design directions for prototyping. It prescribes no
code.

**How sources are cited.** `commands.json`, `content.json`, `state-machines.json` and
`presentation-effects.json` are the generated export of `simant_recon`
(`build/current/handoff/export/`); a name in code type such as `player.recruit` is a
command id of `commands.json`, a name such as `strings.advice` is an item id of
`content.json`. `recon:` followed by a path is a file of `simant_recon`. Screenshot names
(`map.png`) are files of `build/review/screens/` in this repository, the rejected
interface. Web pages are listed in "References" with what was actually read. Original
game text is paraphrased here and cited by record; prototypes take the text from the game
data at run time and never hard-code it (AGENTS.md rule 8).

**Owner decisions after this page was written (2026-12-12; `docs/decisions.md` D8).**
Desktop is the primary target. Touch is kept in mind where reasonable but does not
constrain the desktop experience or drive interface decisions; tablets are addressed once
there is a desktop experience we are happy with. Where this page sets touch-driven
minimums for every control (principle 7's 48-pixel targets, the touch columns, screen 30),
read them as notes for later, not as requirements of the desktop design or as selection
criteria. Ant chatter stays a supported feature with the original default (off) until it
can be judged in the new presentation, and it need not be a prominent new-game option.

---

## 1. The game as the player meets it

### 1.1 Who the player is

The player is not one ant. The game's own strategy card says it directly: the player is
the intelligence of a colony, hopping into and out of individual ants and using them as
tools; ants die, including the one being ridden, and the colony goes on (`info.strategy`,
text record 850). The yellow ant is the cursor of that intelligence inside the world. Two
allocation controls, behaviour and caste, are its hands on the colony as a whole. Death of
the yellow ant costs time and releases the recruited followers; it is not defeat
(`info.war`, record 870; `strings.window_prompts` entries "killed" and "reborn").

### 1.2 Four game types

| Game | What the player is trying to do | How it ends | Source |
|---|---|---|---|
| **Tutorial** | Follow 56 lessons that teach walking, digging, going outside, the overview, eating and carrying food, pebbles, recruiting, alarm scent, exchanging bodies, the yard and house, both allocation controls, help, population, and finally a raid on the red nest. | No ending of its own: after the last lesson play continues in the tutorial world. | `strings.tutorial_*` (57 text items for the 56 lessons, each with its lesson, step and picture); `recon:src/simulation/tutorial.c` (`RunTutor`, `GiveLesson`, `LessonDone`); `recon:docs/mac-comparison.md` "Tutorial generation" |
| **Quick Game** | One patch of yard. Black colony against red colony for food and ground. Found a nest, grow faster than red, kill the red queen. | Red queen dies: win. Black queen dies with no way to continue: loss. Then score, a rating title and the game chooser. | `info.objectives` (record 855); `strings.red_queen_died`, `strings.defeated_reds`, `strings.black_queen_died`, `strings.defeated_by_reds`; `dialog.end_game_continue` |
| **Full Game** | The whole property: 192 patches, of which 155 are yard and 37 are house. Breed males and new queens, launch mating flights, seed neighbouring patches, move the player between colonies, push toward the house, drive the humans out and remove red from the yard. | Win: red eliminated from the yard and the humans evicted (more than 24 house patches held). Loss: no black queens, breeders or eggs anywhere. | `info.campaign` (record 875); `yard.mating_flight`, `yard.place_queen`, `yard.transfer_patch`; `strings.reds_eliminated_from_yard`, `strings.humans_driven_out`, `strings.full_game_won`, `strings.no_black_breeders`; `recon:docs/dos-windows.md` "Yard and scoring" |
| **Experimental** | No goal. The player is a human with tools: barriers, dig and fill, add ants, add food, lay scents, insecticide, a magnifier. Food never appears by itself. A Quick Game can be turned into an experiment and back. | Never. No score. | `info.experiment` (record 877); `experiment.*` (10 commands); `strings.miscellaneous` 17-18 |

### 1.3 The loop of play

**Second to second: ride the ant.** Click to walk. Act on a target to dig, pick up, drop,
eat, attack an enemy or beg food from a nestmate; the target decides the verb
(`player.walk`, `player.dig`, `player.pick_up`, `player.drop`, `player.attack`,
`player.request_food`). The ant eats what it picks up only when its health is under a
threshold the player sets (`player.health_warning`; lesson text
`strings.tutorial_food_health_setpoint`). Passing through a nest entrance changes world:
the surface is seen from above, each nest from the side.

**Minute to minute: lead.** Find food on the overview, walk there, recruit 5, 10 or every
black worker and soldier, then release them so that they carry the food home and lay a
trail (`player.recruit`, `player.release`; `info.gathering`, record 860). Lay alarm scent
to make ants defend a place (`player.alarm_toggle`). Avoid or exploit the hazards: spider,
ant lion pits, caterpillar, human feet, the lawn mower, rain that floods nests and washes
scent away, and in the house electricity and insecticide (`strings.death_*`,
`picture.death_*`; `recon:docs/mac-comparison.md` "Yard, creatures and world generation").
Jump into a better body when it helps: a soldier for a fight, an ant near the food
(`player.exchange_begin_or_cancel`, `player.exchange`).

**Every few minutes: steer the colony.** Two triangles. Behaviour divides the workers
between foraging, digging and nursing; caste divides new eggs between workers, soldiers
and breeders. Each has automatic and manual operation and three presets
(`behavior.automatic`, `behavior.preset`, `behavior.weights`, the `caste.*` twins). The
player reads colony health and population against red, the caste breakdown, the history
curves, and corrects. The feedback loop is the game's own flowchart card: foraging brings
food, food sets health, health and nursing set the queen's laying rate, laying sets
population, and starvation, predation and fights drain it (`info.flow` with glossary
records `info.popup.950` to `info.popup.962`).

**Across a Quick Game:** start as a worker in a small black nest (`InitYelloAnt`,
`recon:src/simulation/world_generation.c`), out-forage red, build soldiers, march a
recruited army into the red nest and kill its queen.

**Across a Full Game:** start as a new queen on bare ground, dig the first nest and
become a worker (`player.queen_drop_or_lift`, `player.queen_become_worker`), play the
first patch as above, then breeders, a mating flight, new
queens stored and placed within three patches of the current one, automatically or by
hand (`yard.queen_placement_mode`, `yard.place_queen`), transfer of the player to
another colony (`yard.transfer_patch`), colonies simulated in the background, the front
line with red, the house, eviction, the last red patch.

### 1.4 What makes SimAnt SimAnt

A modern presentation has to keep all five. Each is content the export already holds.

1. **The backyard.** A suburban house and lawn seen as a place: a person who mows, a dog,
   a cat, a bird, rain, a "for sale" sign at the end (`yard.human`, `yard.dog`,
   `yard.cat`, `yard.bird`, `yard.mower`, `yard.rain`, `yard.for_sale`,
   `picture.payoff_background`). The ant-scale world and the human-scale world are the
   same world at two magnifications. That contrast is the game's signature image.
2. **Two colours of ant and one yellow one.** Black is us, red is them, yellow is me. Every
   original screen uses those three colours with that meaning (health gauge Y/B/R in
   `behavior.png`, population bars in `map.png`).
3. **Deadpan, slightly gruesome humour.** Thought balloons from eggs, queens, resting
   workers, fighting ants, the spider and the human when "Silly" is on
   (`strings.egg_balloons`, `strings.queen_balloons`, `strings.rest_balloons`,
   `strings.black_fight_balloons`, `strings.red_fight_balloons`,
   `strings.spider_balloons`, `strings.human_balloons`); death notices written with
   relish, one per cause (`strings.death_*`); ten end-of-game rating titles
   (`strings.end_game_ratings`); a Mystery button and riddles (`cheat.mystery`,
   `strings.glen_campbell_riddle`). A 1992 review singles the wisecracks out
   (References, COMPUTE!).
4. **A real natural-history book inside the game.** 52 linked cards on anatomy, castes,
   life cycle, social insects, species and strategy, with 39 pop-up glossary definitions
   (`info.*`, `info.popup.901` to `info.popup.967`), and credits that thank E. O. Wilson
   (`strings.credits`). The play vocabulary is the science vocabulary: trophallaxis,
   pheromone, caste, instar (`strings.egg_stages`, `strings.caste_names`,
   `strings.activity_names`).
5. **The triangles.** Two three-way allocations set by dragging one point. They are the
   original's most recognisable control and the owner names them as worth keeping.

---

## 2. Player tasks

Frequency: **C** continuous (every few seconds), **F** frequent (several times a minute to
every few minutes), **O** occasional (a few times per game), **R** rare (once per game or
session). Every one of the 132 commands of `commands.json` appears in this table or in
"Commands not placed" below.

| # | Task | Freq. | What the player needs | Commands |
|---|---|---|---|---|
| T1 | Steer the yellow ant | C | See the ant, the ground ahead, what a click will do before committing; stop and re-centre | `player.walk`, `player.stop`, `player.center`, `view.focus_player`, `view.scroll`, `view.center_tile` |
| T2 | Act on the world: dig, pick up, carry, drop, eat | C | The verb for the target under the pointer; what is carried; own health against the eat threshold | `player.dig`, `player.pick_up`, `player.drop`, `player.health_warning` |
| T3 | Forage: find food, bring ants to it, send them home | F | Where food is on the whole patch; how many followers; trail scent | `player.recruit`, `player.release`, `view.open_map`, `view.minimap`, `view.map_scent`, `view.edit_scent` |
| T4 | Fight and defend | F | Where red ants and the red nest are; own caste and health; followers; alarm scent on or off; odds | `player.attack`, `player.alarm_toggle`, `player.recruit`, `player.request_food`, `view.focus_red_queen` |
| T5 | Survive hazards | F | Spider, ant lion pits, feet, mower, rain and flooding visible early, also off-screen | `view.focus_spider`, `options.toggle` (autotrack), `player.stop` |
| T6 | Change body | O | Which bodies are eligible; their caste and place; cancel | `player.exchange_begin_or_cancel`, `player.exchange` |
| T7 | Found the nest (Full Game: at the start, and when travelling as a new queen) | R | That the queen must dig; where digging is possible; when to become a worker | `player.queen_drop_or_lift`, `player.queen_become_worker` |
| T8 | Go underground and back; look at the nests | F | Both nests' layout, queen, brood, stored food, flooding; which entrance leads where | `view.plane`, `view.focus_black_queen`, `view.focus_red_queen`, `view.switch_primary`, `view.open_edit` |
| T9 | Set what the colony does | O to F | Current split forage/dig/nurse, automatic or manual, the actual distribution, the effect | `behavior.automatic`, `behavior.preset`, `behavior.weights`, `behavior.display_toggle`, `view.open_behavior` |
| T10 | Set what the colony breeds | O | Current split workers/soldiers/breeders, automatic or manual, actual castes | `caste.automatic`, `caste.preset`, `caste.weights`, `caste.display_toggle`, `view.open_caste`, `view.population` |
| T11 | Watch colony health and the rival | C (glance) | Black and red health and population side by side; the warning threshold | `colony.health_warning` |
| T12 | Read trends and score | O | Ten series over time, up to four at once; exact value at a moment; the score and its eight components | `history.toggle_series`, `history.inspect`, `view.open_history`, `view.score` |
| T13 | Expand across the yard (Full) | O | Which patches are black, red, empty; stored queens; where a queen may be placed; breeders available | `view.yard_mode`, `yard.select_patch`, `yard.mating_flight`, `yard.queen_placement_mode`, `yard.place_queen`, `view.return_patch` |
| T14 | Move to another colony (Full) | O | Which patches hold black colonies and how strong; confirmation of where one is going; forced choice after a colony dies | `yard.transfer_patch`, `yard.relocate_after_death` |
| T15 | Take the house (Full) | O | House interior with its patches; house hazards; progress to eviction | `view.yard_mode` (house), `yard.select_patch`, `yard.transfer_patch` |
| T16 | Control time | F | Paused or running at a glance; four speeds; while paused the world still advances one step per move of the ant | `simulation.pause_toggle`, `simulation.speed` |
| T17 | Read advice, warnings and events | C (glance) | The current advice; what just happened; what was missed | `dialog.continue`, `options.toggle` (messages, events) |
| T18 | Learn: help and the encyclopedia | O | What a control does, in place; a card on the thing being looked at; links, back, glossary | `view.help`, `view.open_info`, `info.follow_link`, `info.back`, `info.popup` |
| T19 | Follow the tutorial | R (once) | The current step, what to do, that it was done | `dialog.continue` and every command the lessons ask for |
| T20 | Experiment | F in Experimental | The tool and its variant; add and remove; where it applies; inspect any creature | `experiment.enter`, `experiment.leave`, `experiment.select_tool`, `experiment.inspect`, `experiment.wall`, `experiment.dig`, `experiment.add_ant`, `experiment.add_food`, `experiment.scent`, `experiment.kill`, `dialog.cancel_popup` |
| T21 | Ride the spider | R | That one is the spider now; prey selection; hunt mode | `spider.walk`, `spider.target_begin_or_cancel`, `spider.target`, `spider.hunt_toggle` |
| T22 | Start, save, load, leave | R | Game types explained; saved games with enough description to choose; unsaved-changes safety | `session.new_game`, `session.cancel_new_game`, `session.load`, `session.save`, `session.quit`, `dialog.save_decision`, `dialog.choose`, `file.select`, `file.name`, `file.accept`, `file.cancel`, `dialog.end_game_continue` |
| T23 | Set preferences | R | Sound, music, messages, story pauses, ant chatter, camera follow | `options.toggle` (six options), `view.about` |
| T24 | Play with the toys | R | The Mystery button; the original's cheats for those who know them | `cheat.mystery`, `cheat.add_ants`, `cheat.remove_ants`, `cheat.add_food`, `cheat.remove_food`, the 23 typed cheats `cheat.red_queen_stock` to `cheat.colony_health_toggle`, `spider.laser_toggle` |

**Commands not placed as player-facing controls (class 3 or 4 of `docs/inventory.md`):**

- `window.move`, `window.resize`, `window.zoom`, `window.close`, `window.lower`,
  `window.focus_step`, `window.focus_or_dismiss`: the DOS window manager. A unified
  workspace has no windows to manage. Where the engine needs the logical open or closed
  state of a view, the frontend supplies it.
- `view.open_edit`, `view.open_map`, `view.open_behavior`, `view.open_caste`,
  `view.open_history`, `view.open_info`, `view.switch_primary`, `view.minimap`: listed in
  the table for the task they served, but in every direction below they stop being
  navigation. The content is on screen; the frontend issues the logical command when the
  engine or a tutorial lesson needs to observe it.
- `file.navigate`: drive and directory navigation of the DOS file selector. Replaced by a
  list of saved games.
- `debug.memory_statistics`, `debug.flush_cache`, `debug.heap_report`, `debug.version`:
  DOS memory diagnostics. Dropped (already excluded in `STATUS.md`).
- `view.map_traces_toggle`: a shipped but unexplained toggle of the Map that keeps old
  cell colours. I could not find a player purpose for it in the content. Recommendation:
  keep it reachable as a low-prominence overview option ("leave traces") so that nothing
  is lost, and ask `simant_recon` whether the manual names it.

Typed cheats and the modifier-click cheats are placed under T24 but their presentation is
an owner question (section 9).

---

## 3. Information needs

| Tier | Information | Why | Where the original put it |
|---|---|---|---|
| **Always** | The yellow ant: where it is, also when off-screen or on another plane | It is the player's body | Centre of the Edit view only; a dot on the Map |
| **Always** | Yellow ant health and the eat threshold | Decides eat versus carry, and survival | Unlabelled vertical bar "Y" (`behavior.png`) |
| **Always** | What the ant carries; caste of the body ridden | Decides the next verb and the odds in a fight | Not shown; inferred from the sprite |
| **Always** | Black against red: colony health and population | The score of the match | Edit: two unlabelled bars "B", "R". Map: four bars P/H (`map.png`). Split over two windows |
| **Always** | Time state: paused or one of four speeds | Pause is also a play mode (single step) | Menu, bottom strip |
| **Always** | The current advice line | The game's own tutor: hungry, colony needs food, dig, nest too small, red attack | Ribbon over the view (`strings.advice`, `recon:src/simulation/tutorial.c` `Feedback`) |
| **Often** | The whole patch: food, both nest entrances, enemies, spider, the mower's foot | Route planning | Map window, exclusive with the Edit view on a 640x480 screen |
| **Often** | Number of recruited followers | Size of the army or work party | Not shown. Derivable from the per-mode tally (`TallyModePop`, mode `ANT_MODE_RECRUIT`); needs a field in the semantic interface |
| **Often** | Behaviour split, automatic or manual, and the actual distribution | The main lever | Behaviour window, opened and closed each time |
| **Often** | Caste split and the caste census of both colonies | The second lever | Caste window; census only while a button is held (`population.png`) |
| **Often** | The home nest: queen, brood, food store, water | Health of the colony made visible | Plane switch replaces the surface view |
| **Often** | Scent fields: alarm, two nest scents, two trails | Explains where ants go | Popup menu in Edit, button row in Map |
| **Often (Full)** | The yard: ownership per patch, stored queens, colonies black and red | The strategic game | Yard window with four modes |
| **On demand** | Trends: ten history series | Diagnosis | History window |
| **On demand** | Score and its eight components | Curiosity, end of game | Modal status dialog |
| **On demand** | What a creature is and does (caste, activity, load) | Curiosity, learning | Magnifier popup (`inspect.png`) |
| **On demand** | Encyclopedia, help on a control | Learning | Info window; hold-to-view help callouts |
| **On demand** | The red nest interior | Scouting before a raid | Plane switch |
| **Noise** | Window titles, close boxes, frames, the name "Edit" | Implementation | Everywhere |
| **Noise** | Which window is in front; the Window menu | Implementation | Menu bar |
| **Noise** | File names, drives, DOS error numbers | Platform | File selector, `SHARED` string list 2000 |
| **Noise** | Raw percentages without a referent (three "Set" buttons with no indication of what they hold) | Unlabelled state | Allocation windows |

**Hidden by the original, ambient in the new game.** In order of value: (1) overview and
close view at the same time; (2) both triangles, always visible or one glance away; (3)
the black-red comparison in one place with labels; (4) the home nest while the ant is
outside; (5) follower count and carried load; (6) a short history trace beside the health
and population it explains; (7) the yard in a Full Game, at least as a locator.

---

## 4. Decisions and interruptions

The original stops the game for every one of these with a window and "click to continue".
Three classes replace that: **Interrupt** (the simulation waits and the player must
answer), **Ambient** (shown in place, the game goes on), **Log** (recorded in a message
log that the ambient line opens). An interruption is justified only when the player must
decide, or when the body they control has changed.

| Moment | Original form | Source | New class |
|---|---|---|---|
| Advice: hungry, critical hunger, colony needs food, dig a nest, nest too small, red attack | Timed ribbon; critical hunger ignores the Messages option | `strings.advice`; `recon:src/ui/ribbon_messages.c` `EditMessage`; `recon:src/simulation/tutorial.c` `Feedback` | Ambient advice line with an icon and a "show me" jump; also Log. Critical hunger additionally marks the health display. |
| Prompts: exchange mode, mating started, no queens, place the queen, out of bounds, colony started, entered the red nest, feel better, food donated | Ribbon | `strings.window_prompts` | Ambient, at the place of the action (next to the ant, on the patch). Log. |
| Refusals: transfer only in a Full Game, population too low to transfer, no black colony there, fill tool not on the surface, no room for a hole | Modal text or ribbon | `strings.transfer_full_game_only`, `strings.transfer_population_too_low`, `strings.no_black_colony` | Never shown as a dialog: the control is disabled with the reason on it. If attempted anyway, ambient at the control. |
| The yellow ant dies (a dozen causes, each with its own text, six pictures) | Modal animation, then a rebirth dialog | `strings.death_*`, `picture.death_*`, `picture.yellow_death_dialog`, `picture.yellow_birth_dialog` | **Interrupt**, short, in the world: a death card where it happened, then the camera goes to the new body. The humour of the text is the reward; keep picture and text. See section 9, question 2. |
| The ant eats; the ant became a worker | Modal animation | `picture.yellow_dialog_eating`, prompt "became worker" | Ambient: animation at the ant, health bar reacts. Log. |
| Spider killed, ant lion killed | Modal picture and text | `strings.spider_killed`, `strings.ant_lion_killed`, `picture.spider_dialog_*`, `picture.ant_lion_dialog_frame_base` | Ambient notification card with the picture, jump to place. Log. |
| A queen died or starved (either colour) | Modal text | `strings.black_queen_died`, `strings.red_queen_died`, `strings.*_queen_starved` | Interrupt only as part of the end of a game or a forced move; otherwise ambient card. Log. |
| Transfer to a patch in the yard or house | Modal confirmation text | `strings.transfer_to_yard`, `strings.transfer_to_house` | Ambient: the view travels there; no confirmation after the fact. |
| Colony wiped out in a Full Game: choose another black colony | Modal yard prompt without cancel | `yard.relocate_after_death`, `strings.select_another_colony` | **Interrupt**: the yard with eligible patches highlighted. A real decision. |
| Milestones of a Full Game: red gone from the yard, humans driven out, what remains to do | Modal text | `strings.reds_eliminated_from_yard`, `strings.eliminate_reds_to_win`, `strings.humans_driven_out`, `strings.take_house_to_win` | Ambient banner, larger than a notification; a persistent objective line updates. Log. |
| Victory and defeat | Modal text, payoff animation in a Full Game win, then final score with rating, then the chooser | `strings.defeated_reds`, `strings.defeated_by_reds`, `strings.full_game_won`, `strings.no_black_breeders`, `strings.end_game_ratings`, `picture.payoff_*`, `dialog.end_game_continue` | **Interrupt**: a full end screen (section 7, every direction). |
| Tutorial lesson | Modal picture and text for each of 56 steps | `strings.tutorial_*`, `picture.tutorial_*` | Ambient coach panel that stays while the player does the step; only the welcome and the end are interrupts. |
| Status and score on request | Modal dialog | `view.score` | On demand, non-modal panel. |
| Save before loading or quitting; overwrite a saved game; file error | Modal choices | `dialog.save_decision`, `dialog.choose`, `text.save_before_quitting`, `text.save_before_loading` | **Interrupt**, one sheet, never nested: the overwrite question is asked in the save list itself. |
| Cheat feedback, riddles, the money joke | Modal text | `strings.money_is_worthless`, `strings.glen_campbell_riddle`, `strings.elvis_minus_two` | Ambient card. Log. |
| Thought balloons (Silly) | Drawn in the world | `strings.*_balloons` | Stay in the world, redrawn as speech bubbles in the interface typeface at interface scale, anchored to the creature. |

The original options "Messages" and "Events" (`options.toggle`; `PictureDialogsEnabled`
in `recon:src/simulation/tables.c`) keep their meaning: Messages silences non-critical
advice, Events decides whether story moments show their picture.

---

## 5. Problems of the original presentation and of the current screens

Observed on the 55 screens of `build/review/screens/` and the four contact sheets.

1. **Close view and overview exclude each other.** The Map opens as a centred window over
   the play view with grey dead space around it (`map.png`); the original flips between
   them with Tab (`view.switch_primary`). The player navigates blind or stops playing to
   look.
2. **One allocation window at a time, on top of the world.** `behavior.png`: the Behaviour
   window covers about a third of the view and the caste triangle is not visible; the
   caste census needs a third place and a held button (`population.png`). The colony's
   state is never on one screen.
3. **Four navigation systems for the same destinations.** A DOS menu bar (`menu.png`,
   `windows.png`, `views.png`), a bottom strip (Slow, Normal, Fast, Ultra, Map, Behavior,
   Caste, Yard, Menu), the left icon column (MAP, planes, focus buttons, PAUSE, SCENT) and
   the Map's own icon ribbon all reach planes, Behaviour, Caste and pause, with four
   different looks. This is the duplication the brief forbids.
4. **A menu called "More".** `more.png` lists 25 unrelated items, from cheats to "Find
   red queen". There is no information architecture, only a list of functions.
5. **Unlabelled picture buttons at 28 pixels.** The left column in `quick-surface.png` and
   the ribbon in `map.png` cannot be read without the callout sheets, and the callout
   sheets need 17 labels for one column (`help-edit.png`) and overlap each other in
   6-pixel text (`help-map.png`).
6. **Health as three anonymous bars.** "Y B R" with one-pixel threshold marks
   (`behavior.png`, left). No numbers, no label that the marks are draggable thresholds
   (`player.health_warning`, `colony.health_warning`).
7. **Window chrome as decoration.** Yellow four-pixel frames, dithered title bars with
   cyan text, a red prohibition sign as close box (`history.png`, `yard.png`, `info.png`).
   None of it carries information.
8. **Three type systems.** The 8x14 ROM font in menus, the game's bitmap fonts in windows,
   lettering baked into pictures (`chooser.png`, `end.png`). Bitmap text is scaled with
   the art, so its size is tied to the world zoom.
9. **Interface scale tied to world scale.** Icons, text and tiles are all doubled
   together. A larger window gives grey margins (`yard.png`, `map.png`, `graphic.png`),
   not more world or more legible controls.
10. **Empty pixels.** A nest view early in a game is a brown rectangle with one tunnel
    (`quick-black_nest.png`, `full-black_nest.png`) and its inset overview is blank. The
    Strategic and Graphic views in a Quick Game are an empty green grid
    (`strategic.png`, `graphic.png`).
11. **Modal boxes for everything.** A magenta-framed box explains that "Edit is the main
    view" (`message.png`), an implementation fact shown to a player; the overwrite
    question is a second magenta box (`overwrite.png`); lessons, score and every event
    stop the game with "click here to continue" (`picture.png`, `score.png`).
12. **Duplicated controls in the chooser.** `chooser.png` shows the original picture with
    its own five targets and, beside it, a second column of six buttons for the same
    choices.
13. **History without scale or meaning.** `history.png` is an empty white box at the start;
    `history-late.png` draws four curves with tiny tags, no axes, no time, and ten toggle
    buttons whose labels (`strings.history_graph_labels`) are abbreviations.
14. **The yard is a small picture in a frame.** The game's signature image is shown at
    one fixed size inside a window, with the advice ribbon pasted over the roof
    (`yard.png`) and its controls as another row of picture buttons.
15. **Arbitrary colour.** Yellow highlight on the strip, cyan on grey in menus, magenta
    for alerts, blue for experiment tools (`tools.png`), while yellow, black and red
    already mean something in this game.
16. **The end is an anticlimax.** `end.png`: final score and rating in a small grey box on
    black. Nothing about the game that was just played.

Problems 1, 2, 5, 6, 11 and 13 are in the 1991 original as much as in the current
application; the rest come from recomposing its windows.

---

## 6. Design principles

Each can be checked on a screenshot.

1. **The world is the screen.** In any play screenshot at 1920x1080 at least 60% of the
   pixels are world views, and nothing is centred over the player's ant.
2. **Five answers at a glance.** Without any click a screenshot shows: where my ant is and
   how healthy; black against red; what the colony is set to do and breed; what needs
   attention; whether time is running.
3. **No windows.** No title bars, close boxes, frames that can overlap, or dialogs opened
   from dialogs. At most one overlay layer above the workspace.
4. **One home per function.** A command has exactly one visible control per screen.
   Keyboard shortcuts and gestures are accelerators, not second controls.
5. **Two independent scales.** World art is drawn at an integer number of screen pixels
   per art pixel. Interface text and controls are drawn at interface scale in a modern
   typeface and never inside scaled bitmaps. Changing either scale leaves the other
   unchanged. Smallest text is 13 logical pixels.
6. **Three colours are reserved.** Yellow means the player's ant, the black colony has one
   neutral colour, red means the red colony. Green means food. No other element uses
   those hues, and state is never carried by hue alone (shape or label accompanies it).
7. **Nothing needs hover.** Everything a hover shows is also reachable by tap or key, and
   every touch target is at least 48 logical pixels with 8 between targets (Material
   Design asks 48 dp, Apple 44 pt; References).
8. **Interrupt only for a decision or a changed body.** Everything else is ambient and
   logged (section 4).
9. **The voice stays.** Advice, death notices, ratings, balloons and encyclopedia text are
   the original's, set in the new typography; a screenshot of a death, an end screen or a
   chatter moment shows the original wit.
10. **One skeleton for four games and all sizes.** Tutorial, Quick, Full and Experimental
    use the same regions; from 1280x720 to ultrawide regions reflow or collapse to a
    summary, and no command becomes unreachable.

---

## 7. Design directions

Four directions follow. They share the principles above and the facts in "Common ground",
and differ in information hierarchy, interaction model, arrangement of the world views,
panel arrangement and where controls appear.

| | A. Ant Farm | B. Six Legs | C. Backyard | D. Observatory |
|---|---|---|---|---|
| Idea | One continuous cutaway world in a museum case | Ride the ant; the world is the interface | The property is a map; zoom from house to ant | Every view live at once on a research desk |
| Hierarchy starts from | The colony as a living diorama | The ant | The territory | The data |
| World views | One canvas: surface above, both nests below | One full-bleed view that follows the ant, with pinned live lenses | One zoomable map with level and lens switches | A mosaic of live camera tiles |
| Controls live | In persistent margins | On the world at the selection: verb chips and a radial menu | On cards anchored to map objects and in a drawer | On a keyed command deck and in tile headers |
| Colony management | Always visible, right margin | A pulse summary that opens a sheet | A drawer tab | Always visible, deck instruments |
| Look | Light, naturalist field guide | Dark soil, bold and playful | Light, cartographic plan | Dark, instrument panel |
| Strongest for | Understanding the colony; teaching | Feel of play; touch | The Full Game | Watching, experimenting, large screens |

### Common ground for all directions

**World geometry** (from the reconstruction; prototypes should not rediscover it).

- The surface of a patch is 128 x 64 tiles seen from above. Each nest is 64 x 64 tiles
  seen from the side with a grass row on top. Tiles are 16 x 16 art pixels
  (`recon:docs/dos-windows.md` "Representation and persistence"; `terrain.yard`).
- The black nest belongs to the west half of the surface, the red nest to the east: a
  hole entered at surface x above 64 leads to the red nest (`EnterNest`,
  `recon:src/simulation/yellow_ant.c`).
- A nest column does not lie under a surface column. A hole at surface row *y* opens into
  nest column *y*; leaving nest column *c* comes out at the hole recorded for row *c*
  (`EnterNest`, `ExitNest`, `HoleMapB`, `HoleMapR`, same file). Any layout that draws
  nest and surface together must pair each surface hole with its nest exit by a shared
  marker and must not suggest vertical alignment.
- The property is 12 x 16 patches, 155 yard and 37 house. The original shows it as an
  isometric picture with the house (`picture.yard_mode_background_base`), as an interior
  (House), and as two flat grids: ownership (Strategic) and colony size (Graphic)
  (`view.yard_mode`, `yard.occupancy`, `yard.strategic_background`).
- The overview is not a shrunken picture: it is one flat colour cell per tile, for each
  plane and for each of five scent fields (`map.cells`; Map modes 1 to 8 in `STATUS.md`
  "Scenes").

**Two renderings of the world, both integer.** *Art*: the 16-pixel tiles at 1, 2, 3 or 4
screen pixels per art pixel (16, 32, 48, 64 pixels per tile). *Cells*: one flat cell per
tile at 2 to 10 screen pixels per tile, the original overview rendering. Zooming out
below art scale 1 switches to cells; art is never scaled by a fraction. The interface
scale (1.0 at 1920x1080 and at 1280x720, 1.5 and 2.0 for dense displays) is a separate
setting.

**All views are live.** Any direction may show the surface, both nests, the yard, and
inspectors at the same time, updated every frame. Rendering is passive.

**Input model shared by all.**

| Intent | Mouse and keyboard | Touch |
|---|---|---|
| Walk there | Click | Tap |
| Act on target (dig, pick up, drop, eat, attack, ask for food) | Double-click or right-click; the cursor names the verb | Tap shows a verb chip at the target; tap the chip, or double-tap the target |
| Ant commands (recruit, release, alarm, exchange, help) | In the one place each direction gives them; keys 1 2 3 4 0 X as in the original (`info.keyboard`, record 865) | The same place, by tap |
| Pan, zoom | Drag with the middle button, or with Ctrl held as in the original; wheel | One-finger drag on empty ground pans after 8 pixels of travel; pinch zooms in integer steps |
| Explain this | Hover shows a label after 400 ms; F1 or the "?" mode | Touch and hold 500 ms; or the "?" mode, then tap anything |
| Pause | P | The pause button |

Actions fire on release, never on press, so that a hold can turn into "explain".

**Semantic colours.** Player yellow, black colony neutral (ink on light themes, bone
white on dark themes: a black marker is invisible on a dark interface, so the colony's
interface colour is the theme's strongest neutral and the word "Black" stays), red
colony red, food green, water and scent information blue. Each direction gives its own
hex values for these roles.

**The triangles.** An equilateral triangle with a draggable point, corner labels with
percentages, a legend showing the actual distribution as three bars, a segmented
Automatic/Manual switch, and three preset slots that show their stored split as a
miniature triangle (the original's "Set 1 to 3" show nothing). Behaviour corners: Forage,
Dig, Nurse. Caste corners: Workers, Soldiers, Breeders (`behavior.png`, `caste.png`;
`behavior.weights`, `caste.weights`: only points inside the triangle are valid inputs).
Smallest usable size: 160 logical pixels on a side with a 48-pixel hit area on the point.

**History.** Ten series (`strings.history_graph_labels`): black and red population, food
and health; surface food; ants expired, eaten and killed. At most four at a time
(`history.toggle_series`). Every direction gives the series full names, a labelled value
axis, and a readout under the pointer or finger (`history.inspect`).

**Message log.** One list, newest first, of everything classed Ambient or Log in section
4, each entry with a jump to its place when it has one.

---

### Direction A. Ant Farm

**Idea.** The whole patch is one continuous specimen: the ground seen from above and,
beneath it, both nests in cross-section, in one pannable, zoomable canvas like a museum
ant farm. Everything the player manages is permanently in the two margins, labelled like
a field guide, so that nothing is ever opened or closed.

**Workspace at 1920x1080.**

| Region | Rectangle (x, y, w, h) | Content |
|---|---|---|
| Top bar | 0, 0, 1920, 48 | Left: menu button, game type and objective line (for a Full Game: yard and house progress). Centre: advice line with icon; click opens the message log as a list dropping from the bar. Right: pause and four speed steps as one segmented control. |
| Ant margin | 0, 48, 304, 1032 | "You": the body's sprite at art scale 4 on a paper chip, caste, activity, load (`strings.caste_names`, `strings.activity_names`, `strings.carried_load_names`); health bar with a draggable eat-threshold notch; follower count. Actions as labelled buttons in a 2 x 4 grid: Recruit 5, Recruit 10, Recruit all, Release half, Release all, Alarm scent (toggle), Exchange, Stop. "Find": Black queen, Red queen, Spider (the "You" chip itself centres on the ant). "Scents": Off, Alarm, Black nest, Black trail, Red nest, Red trail, as a list with colour keys. Bottom: the yard locator (12 x 16 grid, 240 x 180), which opens the yard. |
| Canvas | 304, 48, 1280, 1032 | The cutaway on a dark mat. |
| Colony margin | 1584, 48, 336, 1032 | "Black against Red": two health bars (black with a draggable warning notch) and two population bars with numbers; caste census as six rows, black and red columns (larvae, workers, soldiers, males, new queens, queens: `population.png`). Behaviour triangle (200 on a side) with switch, presets and actual bars. Caste triangle, same. History strip: four sparklines of the selected series, 336 x 120; click expands history over the canvas. |

**World views.** One canvas of 128 x 128 tiles: the surface (128 x 64) on top, a soil lip
eight screen pixels high, then the black nest (64 x 64) under the west half and the red
nest (64 x 64) under the east half, separated by a strip of undisturbed earth. At cell
rendering of 8 pixels per tile the whole patch is 1024 x 1024 and fits the canvas: the
entire world on one screen. The wheel steps through cells 8, art 1, art 2, art 3; the
default is art 2 centred on the ant, about 40 x 32 tiles. Because nest columns
correspond to surface rows (Common ground), each hole carries a small lettered tag (A,
B, C) repeated on its nest exit, and when the ant passes through, a thin line animates
from one tag to the other while the camera glides. The camera follows the ant unless
the player pans; a "Back to my ant" chip appears when it is out of view. The yard is one
level out: the locator or zooming out past the whole patch replaces the canvas by the
property (the original isometric picture at integer scale, Strategic and Graphic as
switches on it, House as a cut-open roof), with the yard controls in the ant margin in
place of the ant actions (Mating flight, stored queens, placement Automatic or By hand,
Move here).

**Interaction model.** Direct manipulation on the canvas plus persistent labelled
controls in the margins. Nothing is contextual except the verb under the pointer.

- *Mouse and keyboard:* the shared model. Dragging the triangle points and threshold
  notches; clicking a census row or a history sparkline highlights that caste or series.
- *Touch (tablet landscape, 1366x1024 logical):* margins stay, 264 wide each; action
  buttons 56 high; the triangles keep 200 pixels; the scents list becomes a segmented
  row. Pinch moves between the same integer zoom steps with a short snap. Touch and hold
  on any label opens its field-guide note.

**Visual identity: a naturalist's field guide.** Warm paper, ink, restrained colour; the
world sits in it like a plate in a book.

| Role | Hex | Use |
|---|---|---|
| Paper | `#F3EDE0` | Margins, top bar |
| Paper shade | `#E6DDC9` | Inset wells, inactive segments |
| Rule | `#CBBFA6` | Hairlines, triangle outline |
| Ink | `#1F1B16` | Text; the black colony |
| Ink soft | `#6B6256` | Secondary text |
| Mat | `#26221D` | Frame of the canvas |
| Player yellow | `#F2C200` fill, `#8A6A00` on paper for text and lines | The yellow ant, selection, thresholds of the player |
| Red colony | `#B3261E` | Red colony, danger |
| Moss | `#4F6B3A` | Food, positive change, primary buttons |
| Water | `#2F6F8F` | Rain, flooding, links into the encyclopedia |

Typefaces: **Fraunces** (SIL OFL, github.com/undercasetype/Fraunces) for headings,
numbers on the end screen and card titles; **Inter** 4.1 (SIL OFL, available at
`C:/tools/fonts/inter-4.1/files`) for everything else, tabular numerals. Sizes 13, 15,
18, 24, 40. Icons: ink line drawings, 2-pixel stroke on a 24 grid, used only beside
text. Creatures in the interface are the original sprites at integer scale on paper
chips with a one-pixel ink keyline, like specimens on a card. The canvas has a 12-pixel
mat and a one-pixel inner highlight; cells and art keep hard pixel edges; nothing in the
interface imitates pixel art.

**The rest of the experience.**

- *Main menu:* a book cover. The property picture large on the left; on the right four
  game types as chapters with two lines each on what one does there, then Continue and
  Load. Game selection is this screen, not a dialog.
- *Tutorial:* the top bar's advice line becomes the lesson line with step count
  ("12 of 56"); the control or place a lesson is about gets a hand-drawn ink ring. No
  modal steps except welcome and end.
- *Encyclopedia:* the canvas area turns into a two-page spread (contents tree on the
  left page, card on the right, original card pictures as plates at integer scale);
  glossary words open a margin note on tap. Margins stay, the game keeps running or
  pauses by setting. Every margin heading has a small book mark that opens its card
  (castes from the census, trophallaxis from the eat threshold, pheromones from the
  scent list).
- *Experimental:* the ant margin's action grid is replaced by the tool list (Magnifier,
  Barriers, Dig and fill, Add ants, Add food, Scents, Insecticide, Return to the ant)
  with the variant choices inline under the selected tool and an Add/Remove switch
  (`experiment.select_tool` subtypes; the original uses a modifier key for remove).
- *Pause menu, saves, settings:* one sheet over the canvas with three tabs. Saves as a
  list with game type, colonies black and red, population and date; overwrite is
  confirmed in the row.
- *Victory and defeat:* the canvas zooms out to the whole patch (Quick) or the property
  (Full; the original payoff picture and animation play in the canvas). A page slides
  over the colony margin and widens to half the screen: the outcome in the original's
  words, the rating title in Fraunces at 40, the score with its eight components
  (`score.png`: colony health, foraging, eggs hatched, fights won; colonies started and
  held, yard and house filled), the four history curves of the whole game, then "Play
  again", "Choose a game".

**Sizes.** 1280x720: top bar 40; the colony margin collapses to a 72-pixel spine showing
two miniature triangles and the four bars, and expands over the canvas edge on click;
ant margin 216 with icon-and-label buttons; whole-patch view at 5 pixels per tile.
Ultrawide 3440x1440: the cutaway becomes a triptych, black nest, surface, red nest side
by side (256 x 64 tiles, 2560 x 640 at 10 pixels per tile, or art 1 with panning), which
puts each colony's home on its own side of the battlefield; margins 360.

**Best at:** making the colony legible as one living thing; zero navigation; teaching;
calm. **Worst at:** screen economy on small displays (two permanent margins); the
fold between top view and side view is a convention the player must learn; least
dramatic of the four.

---

### Direction B. Six Legs

**Idea.** The player is the yellow ant and the screen is what surrounds it: one
full-bleed view that follows the ant through the surface and the nests, with controls
appearing on the world where the ant or the finger is. The colony is a pulse at the
edge of vision that opens when wanted.

**Workspace at 1920x1080.** The world fills the screen at art scale 3 (40 x 22 tiles).
Interface elements are separate rounded chips with a soft shadow, 24 pixels from the
edges, nothing docked.

| Element | Rectangle | Content |
|---|---|---|
| Ant capsule | 24, 24, 336, 88 | Body sprite, caste and load in words, health bar with eat-threshold notch (drag), follower count as a number beside a small trailing-ants glyph. |
| Advice toast | centred, y 24, up to 640 x 48 | Current advice or prompt; a count badge opens the log as a sheet. |
| Time pill | 1576, 24, 256, 48 | Pause plus four speed dots. Menu button 48 x 48 at 1848, 24. |
| Lenses | right edge, from y 96, each 304 x 190 | Up to three pinned live views chosen by the player: Home (black queen's chamber), Rival (red nest or the red queen), Overview (whole surface in cells), Yard (Full Game). Each has a title and a pin; tapping it moves the main view there ("free look"); a lens that needs attention gets a red or yellow edge. |
| Colony pulse | 1576, 944, 320, 112 | Black and red health and population as four short bars; two miniature triangles showing the current behaviour and caste points; "Auto" tags. Opens the colony sheet. |
| Map chip | 24, 852, 320, 204 | Surface in cells at 2 pixels per tile with the view rectangle, tabs Surface, Black nest, Red nest, Yard. Tap or drag to free-look. |
| Ant button (touch layouts) | 1272, 960, 80, 80 | Opens the same radial menu as pressing the ant, for when the ant is under a chip or off screen. |

**World views.** One main view. It follows the ant and crosses planes with it: entering
a hole, the surface slides up and the nest cross-section rises from below over 300 ms
(the ant stays at the same screen position). "Free look" is any view not following the
ant: reached through a lens, the map chip or a drag; a "Back to my ant" chip sits at the
bottom centre for as long as it lasts, and commands to the ant keep working (walking to
a spot in the red nest while looking at it is the normal way to raid). The lenses are
the answer to "what is happening at home": always live, never opened or closed, only
pinned or unpinned. The yard is the furthest zoom-out step and a lens.

**Interaction model.** Contextual. The world proposes the verb; a radial menu on the ant
holds the commands.

- *Verb chips.* Pointing at or tapping a tile on which acting differs from walking shows
  a chip at the tile: Dig, Pick up, Drop here, Eat, Attack, Ask for food, Go inside, Go
  outside. The chip names what `player.dig`, `player.pick_up`, `player.drop`,
  `player.attack` or `player.request_food` would do there.
- *Radial menu on the ant.* Eight slices, fixed positions so that they become muscle
  memory: Recruit 5 (N), Recruit 10 (NE), Recruit all (E), Release half (SE), Release
  all (S), Alarm scent (SW), Exchange (W), What am I? (NW, opens the body's
  encyclopedia card and help). As a queen without a nest the menu has the two founding
  commands; as the spider, Choose prey and Hunt (`spider.*`). Maxis itself moved to pie
  menus for character commands in The Sims (References, pie menu), and the original's
  click-and-hold menu on the ant (`context.png`) is their ancestor.
- *Exchange* dims the world, rings every eligible body, and each lens becomes a way to
  pick a body elsewhere.
- *Colony sheet.* From the pulse: a panel 480 wide on the right edge (a bottom sheet 420
  high on touch) with both triangles side by side at 200 pixels, the census, the black
  warning threshold and a history strip. The world stays live beside it. It is the one
  overlay; it closes on tap outside.
- *Mouse and keyboard:* click walks, right-click acts, click on the ant or Q opens the
  radial (flick in a direction without waiting for it to draw), 1 2 3 4 0 X as in the
  original, Tab cycles lenses into the main view, Home returns to the ant, wheel changes
  art scale 2, 3, 4.
- *Touch:* tap walks; tap on an actionable target shows the verb chip (56 high) for two
  seconds, tap it to act; press the ant for the radial (slices 72 pixels deep, opens
  offset so the finger does not cover it); a one-finger drag free-looks, pinch changes scale;
  lenses are 48-pixel-plus targets by nature. No information depends on hover: the
  verb chip and the lens titles are always drawn.

**Visual identity: bold, warm, playful.** A dark soil ground so that the saturated 1991
palette glows; big rounded shapes; one loud colour, the player's yellow.

| Role | Hex | Use |
|---|---|---|
| Soil | `#17120E` | Letterbox, sheet background |
| Loam | `#2B2119` | Chips |
| Root | `#4A3A2C` | Chip borders, tracks |
| Bone | `#F4EFE6` | Text; the black colony's bars and marks |
| Dust | `#A3978A` | Secondary text |
| Player yellow | `#FFD23F` | The ant's ring, primary action, selected slice |
| Red colony | `#E5484D` | Red colony, danger edge |
| Leaf | `#5BBF4A` | Food, healthy |
| Sky | `#58B8E8` | Water, scent overlays, information |

Typefaces: **Rubik** (SIL OFL, github.com/googlefonts/rubik) weights 500 and 700 for
verbs, numbers and headings; **Inter** for running text. Sizes 14, 16, 20, 28, 56. Icons:
filled, rounded, two-tone glyphs on 48-pixel rounded squares. Corner radius 16 on chips,
24 on sheets. The world is full-bleed with no frame: art scale 3 by default makes each
art pixel a deliberate 3 x 3 block; the yellow ant always has a 2-pixel yellow ring so
it is never lost. Balloons are redrawn as rounded speech bubbles in Rubik at interface
scale.

**The rest of the experience.**

- *Main menu:* the live world behind (a colony at work, unattended), the title, four
  large cards for the game types with one sentence each, Continue on top if a save
  exists.
- *Tutorial:* the natural home of this direction. Each lesson is a verb chip that is
  already there, pulsing, plus one line in the advice toast; lessons about the overview,
  the yard and the triangles point at the map chip, a lens and the pulse.
- *Encyclopedia:* a full-height sheet from the right, 640 wide, one card at a time with
  large plates, back and contents at the top, glossary words expanding in line. "What am
  I?" and touch-and-hold on any creature open the right card.
- *Experimental:* the radial menu becomes the tool wheel (seven tools and Return to the
  ant); the chosen tool shows as a brush chip at the bottom centre with its variants as
  a row of options and an Add/Remove switch; dragging paints. The magnifier shows its
  result as a chip on the creature.
- *Pause menu, saves, settings:* pausing dims the world and shows a centred column of
  five large buttons (Resume, Save, Load, Settings, Leave); saves are cards with a small
  capture of the world.
- *Victory and defeat:* the camera pulls back from the ant to the whole patch or the
  property while the outcome text types on; then a card rises with the rating title at
  56, score and components, the curves, and two buttons. The player's death uses the
  same grammar in small: a card at the place of death with the original picture and
  text, then the camera flies to the new body.

**Sizes.** 1280x720: art scale 2 (40 x 22 tiles), two lenses, chips 20% narrower, the
map chip and the pulse keep their size. Ultrawide: art scale 3 or 4, lenses in two
columns, up to six. Tablet: the reference layout of this direction; all targets 56 or
more.

**Best at:** the feel of being an ant; immediacy; touch; the tutorial; screenshots that
look like a game. **Worst at:** colony management is one step away; players who want to
watch rather than ride; the Full Game's strategy layer is the furthest from the ant;
floating chips over a busy world need care for legibility.

---

### Direction C. Backyard

**Idea.** The property is a map and the player a strategist with one field agent: a
single zoomable view runs from the house and lawn down to one tile, with levels for the
underground and lenses for scents. Selection drives everything: a patch, a nest, an ant
or the yellow ant is selected and its card, anchored to it on the map, holds the
commands.

**Workspace at 1920x1080.**

| Region | Rectangle (x, y, w, h) | Content |
|---|---|---|
| Top bar | 0, 0, 1920, 56 | Breadcrumb of place: Property, Patch (column, row), Surface or a nest. Objective chips for the game type (Quick: red queen alive; Full: yard patches black and red, house patches of 37, humans in or out). Advice line. Menu. |
| Map | 0, 56, 1520, 936 | The zoomable world. |
| Level and lens rail | floating in the map, 16, 72, 56, 400 | Level buttons Surface, Black nest, Red nest (56 x 56 each); below them lens buttons: none, alarm, nest scent, trails, and at property zoom ownership and colony size. |
| Drawer | 1520, 56, 400, 936 | Tabs along its top: Colony, Property, History, Guide. Open by default at this width. |
| Timeline | 0, 992, 1920, 88 | Left 256: pause and speeds. Rest: a strip of the whole game so far, black and red population as two lines with event pins (deaths of the player, raids, rain, flights, colonies founded); scrubbing shows values, clicking a pin opens its log entry. |

**World views.** One view, three ranges of zoom, continuous by wheel or pinch.

1. *Property.* The original isometric yard and house picture at integer scale, every
   patch a selectable cell tinted by owner; the mower, dog, cat and bird live on it.
   The House switch cuts the roof open. Lenses give the original Strategic and Graphic
   readings as overlays. Stored queens appear as a counter on the home patch; valid
   placement patches are outlined when a queen is being placed.
2. *Patch.* The surface in cells at 10 pixels per tile (1280 x 640), food, holes, ants
   by colour, the spider, the foot of the human.
3. *Ground.* Tile art at 1, 2, 3.

The level buttons swap the surface for a nest in place, like floors in a building, at
the same zoom range; a nest at patch zoom shows both nests side by side as cells. A
minimap is not needed: zooming out is the minimap. A small inset (240 x 135) in the
map's lower left shows the yellow ant's surroundings in art whenever the main view is
elsewhere, and clicking it returns there.

**Interaction model.** Select, then act on the card.

- *Cards on the map.* Selecting a patch shows its card beside it: owner, population of
  each colour, queens, buttons "Move here" (`yard.transfer_patch`), "Place queen"
  (`yard.place_queen`), "View". Selecting a nest entrance: "Look inside", "Send my ant
  in". Selecting a creature: caste, activity, load, "Open in guide". Selecting the
  yellow ant, or pressing the "My ant" chip always present at the map's bottom centre:
  the ant card with health, threshold, followers and the eight commands as a labelled
  grid. With the ant card open, clicking the ground walks and acting works as in the
  shared model, at every zoom range including patch cells.
- *Drawer.* Colony: both triangles stacked, census, health and population against red,
  warning threshold. Property: stored
  queens, placement mode, mating flight, list of black colonies with strength, each a
  jump. History: the ten series with full names as a checklist (four at most), large
  plot. Guide: the encyclopedia.
- *Mouse and keyboard:* wheel zooms through all ranges around the pointer; PageUp and
  PageDown change level; F2 to F6 lenses; 1 2 3 4 0 X as in the original; Home selects
  the ant. Hover gives labels on map objects.
- *Touch:* pinch zooms; tap selects and shows the card (cards have 48-pixel rows and
  never open under the finger: they attach to the side with more room); the drawer
  becomes a bottom sheet with three heights (peek 96, half, full); the level and lens
  rail stays at the left with 56-pixel buttons; touch and hold explains.

**Visual identity: a landscape architect's plan.** Light, precise, quiet; colour belongs
to territory.

| Role | Hex | Use |
|---|---|---|
| Sheet | `#FAFAF6` | Bars, drawer, cards |
| Grid | `#D8DCCF` | Rules, patch grid, axes |
| Graphite | `#22262B` | Text; black colony territory and lines |
| Pencil | `#6C737A` | Secondary text |
| Lawn tint | `#CFE3C2` | Unowned yard cells in overlays |
| House tint | `#C9D3E6` | House cells in overlays |
| Player yellow | `#F2B705` with a graphite keyline | The ant pin, selection |
| Red colony | `#D64533` | Red territory and lines |
| Leaf | `#3E8E41` | Food, positive |
| Signal | `#1F77B4` | Lenses, links, water |
| Amber | `#E07A00` | Warnings on pins |

Typefaces: **Barlow Condensed** (SIL OFL, github.com/jpt/barlow) semi-bold capitals for
map labels, tabs and counters; **Inter** for text and numbers. Sizes 13, 15, 18, 22, 44.
Icons: outline map symbols, 1.5-pixel stroke, pins with a point. Cards have a 1-pixel
graphite border, radius 6, a short leader line to their object, a 0-2-8 shadow. The map
sits edge to edge under the bars; at property zoom the original picture is centred on
the sheet colour with a drawn north arrow and a scale bar in "ant lengths", which makes
the low-resolution picture read as an illustration on a plan. Cells are drawn with
1-pixel gaps at 8 and 10 pixels per tile so that they read as a designed grid.

**The rest of the experience.**

- *Main menu:* the plan of the property, empty, with the four games as four places to
  start: a lesson flag on the lawn, one patch outlined (Quick), the whole lot outlined
  (Full), a laboratory bench drawn beside the house (Experimental). Saved games are
  pins in a list at the right.
- *Tutorial:* a checklist in the drawer (56 steps in the original's groups) with the
  current step expanded and a leader line from the step to the thing on the map.
- *Encyclopedia:* the Guide tab at 400 wide, or expanded to cover the map; contents as
  a tree, search over card titles and glossary terms, breadcrumbs for
  `info.follow_link` and `info.back`.
- *Experimental:* a tool palette replaces the level rail's lower half; tool variants in
  the drawer's first tab; painting on the map at ground zoom, stamping at patch zoom.
- *Pause menu, saves, settings:* a sheet from the top bar's menu, the map visible
  behind. Saves as rows with a miniature ownership grid of the property.
- *Victory and defeat:* the map zooms to the property, ownership animates through the
  whole game along the timeline (a replay of the strip, not of the simulation), then
  the result card: outcome, rating, score components as a table, buttons. In a Full
  Game win the payoff picture and animation play on the property.

**Sizes.** 1280x720: drawer closed to a 56-pixel tab spine by default and overlaying
when open; timeline 64; patch zoom at 8 pixels per tile. Ultrawide: drawer 480 and a
second, pinned map on the right third (for example the red nest) with its own level
and lens. Tablet: as described under touch.

**Best at:** the Full Game, territory, breeding and placement; orientation; scents as
map lenses; players who think in maps. **Worst at:** the Quick Game's first minutes,
where the property range is empty of meaning; riding the ant feels indirect; the
tutorial's early lessons; the least "ant's-eye" of the four.

---

### Direction D. Observatory

**Idea.** A research station watching a colony: the surface, both nests and the
property are all on screen as live camera tiles, and under them a deck of instruments
shows the colony's numbers and holds the commands on keys. Nothing is hidden, and the
player decides which camera is the big one.

**Workspace at 1920x1080.**

| Region | Rectangle (x, y, w, h) | Content |
|---|---|---|
| Top bar | 0, 0, 1920, 40 | Menu, game and objective, advice line, layout presets (four numbered buttons), pause and speeds. |
| Main tile | 8, 48, 1200, 744 | The camera the player acts in. |
| Side tiles | 1216, 48, 696, 368 and 1216, 424, 696, 368 | Two more cameras. |
| Deck | 8, 800, 1904, 272 | Six instruments, left to right: Ant 300, Behaviour 232, Caste 232, Colonies 300, History 512, Property 288, with 8-pixel gaps. |

Each tile has a 28-pixel header: what it shows (Surface, Black nest, Red nest, Property,
House), what it follows (Me, Black queen, Red queen, Spider, Fixed), scale stepper, lens
(scent overlay) and a "make main" button; a tile's header turns yellow when the yellow
ant is in it. Presets: 1 Field (main surface following the ant; sides black nest on the
queen and red nest on its queen), 2 Home (main black nest), 3 Raid (main red nest, sides
surface and black nest), 4 Property (main the yard, sides surface and the ownership
grid). The ant can be commanded in any tile; clicking in a side tile acts there without
promoting it.

**Deck instruments.**

- *Ant:* sprite, caste, activity, load, health with threshold, followers; a command
  bar of eight keys with their key caps drawn on them: 1 Recruit 5, 2 Recruit 10,
  Alt-2 Recruit all, 3 Release half, 4 Release all, 0 Alarm, X Exchange, Backspace
  Stop (the original's keys, `info.keyboard`). This is the only place these commands
  appear.
- *Behaviour* and *Caste:* triangle 168 on a side, switch, presets, actual bars.
- *Colonies:* black and red health and population as horizontal bars with numbers and
  the warning threshold; the census as a compact table.
- *History:* always plotting, series chosen by a legend of ten chips with full names.
  The instrument can be switched to "Flow": the original flowchart card
  (`info.flow`) drawn as a diagram with the live values on its nodes (foraging, food,
  health, laying rate, population, starvation, predation, fights), each node opening its
  glossary note (`info.popup.950` to `info.popup.962`). It turns the encyclopedia's best
  diagram into a live instrument.
- *Property:* the 12 x 16 ownership grid, stored queens, Mating flight, placement mode.

**Interaction model.** Persistent and keyed. The mouse acts in tiles; the deck is
operated by mouse or by keys; a command palette (Ctrl-K or the "/" key) lists every
command by name for those who prefer typing "release".

- *Mouse and keyboard:* the shared model inside tiles; F1 to F4 presets; Tab cycles the
  main tile; number keys as printed on the command bar; wheel changes the tile's scale.
- *Touch:* the mosaic reduces to the main tile and one side tile that pages through the
  others by swipe; the deck becomes a horizontally scrolling row of instrument cards 320
  wide with snap; command keys are 56 high; double-tap a tile header to make it main.
  Lens and follow choices are menus opened by tap, never by hover.

**Visual identity: an instrument, not a toy.** Dark, exact, a little like a field
recorder; the world tiles are the only colourful things.

| Role | Hex | Use |
|---|---|---|
| Carbon | `#101214` | Background between tiles |
| Panel | `#1A1D21` | Deck instruments, headers |
| Rule | `#2C3138` | Borders, grid lines |
| Text | `#E6E8EB` | Text; the black colony's series and bars |
| Muted | `#8B939E` | Labels, axes |
| Player amber | `#FFC21A` | The ant, the active tile header, focused key |
| Red colony | `#FF5A4F` | Red series and bars, alarms |
| Green | `#3DDC84` | Food, nominal |
| Cyan | `#4CC9F0` | Lenses, scent overlays, links |

Typefaces: **IBM Plex Sans** for labels and text and **IBM Plex Mono** for every number,
key cap and coordinate (both SIL OFL, github.com/IBM/plex). Sizes 13, 15, 20, 36. Icons: 1.5-pixel line, square ends. Radius 4. Tiles have a
1-pixel rule border and no shadow; the art sits in them at integer scale with the
unused remainder filled by the tile's own background colour sampled from the plane
(soil brown for nests, surface dirt for the surface), so a tile never shows a grey
margin. Labels are upper case at 13 with 6% letter spacing; values are large.

**The rest of the experience.**

- *Main menu:* the station idle: the mosaic showing an unattended colony, the four
  game types as a row of large keyed buttons (T, Q, F, E) with descriptions, saved
  games as a table.
- *Tutorial:* a seventh instrument, "Lesson", takes the place of History: step text,
  picture, progress; the relevant tile or instrument gets an amber outline.
- *Encyclopedia:* replaces the two side tiles with a reader 696 wide; the main tile and
  the deck keep running. Instruments have an "i" that opens their card.
- *Experimental:* this direction's strongest mode. The Ant instrument becomes Tools
  with the seven tools on keys and variants as a second row; the magnifier's result
  fills the Colonies instrument for the creature under the cursor; every tile accepts
  the tools.
- *Pause menu, saves, settings:* a panel over the side tiles; saves as a table with
  sortable columns (game, date, population black and red, patches).
- *Victory and defeat:* the main tile shows the final view or the payoff; the deck is
  replaced by a debrief: outcome in the original's words, rating title, score and
  components, and the full-game history across the whole width with event marks.

**Sizes.** 1280x720: main tile 840 x 468, one column of two side tiles 416 x 230, deck
200 high with Ant, Behaviour, Caste, Colonies and one tabbed slot for History, Flow and
Property. Ultrawide: a third column of tiles (property and house permanently), deck
instruments at full width with the Flow diagram permanently beside History.

**Best at:** watching several places at once; Experimental; diagnosis and learning how
the simulation works; large and multiple monitors; keyboard players. **Worst at:**
small screens and tablets; it is the direction most at risk of feeling like a tool
rather than a game, which the brief warns against, so it stands or falls on the
quality of its tiles and typography; each view is smaller than in any other direction.

---

## 8. Screens and states every prototype must show

Each screen is a moment of real play: a real game state, the original artwork, the
game's own text, with the interface in the state the moment requires. Where the handoff
package of `simant_recon` has a scenario that reaches the moment
(`build/current/handoff/scenarios-v2/`), it is named; the others are to be produced by
playing or scripting the game. All at 1920x1080 unless stated. Reviewers compare the
same number across directions.

**Starting**

1. **First launch.** Main menu and game selection with one saved Full Game present. The
   player is about to choose; the four game types explain themselves.
2. **Founding (Full Game, first seconds).** The yellow queen stands on the bare surface,
   the advice says a nest must be dug, the property is almost empty. The player is about
   to dig. State: start of `full-founding-flight`. Beside it, the first frame of a Quick
   Game (a worker in a one-tunnel nest, start of `quick-normal`), to show how each
   direction handles a nearly empty underground.
3. **Tutorial, lesson on carrying food.** The ant stands on a food pile outside; the
   lesson asks to pick a piece up; health is above the eat threshold. The coach element
   and the thing it points to are both visible. State: tutorial world after the eating
   lesson (`strings.tutorial_pick_up_food`).
4. **Tutorial, lesson on the behaviour triangle.** The lesson asks the player to drag
   the point (`strings.tutorial_drag_behavior_knob`); the pointer is mid-drag.

**Riding the ant**

5. **Foraging run.** Mid Quick Game, surface. The yellow worker carries food toward the
   nest with about ten recruits behind it; a food patch is in view; the black trail
   scent overlay is on. State: `colony-recruitment` or `player-food-carry`.
6. **At home.** Black nest: queen, eggs and larvae, stored food, nurses; the player
   drops food in a chamber; with ant chatter on, one egg or queen balloon is showing.
   State: `brood-carry`.
7. **Spider.** Surface: the spider is closing on the ant and speaking; the ant's health
   is under a third and the critical-hunger advice is up. The player is fleeing toward
   the nest hole. State: `player-spider`.
8. **Rain.** Rain on the surface, water rising in the black nest, scent washed out.
   The player is underground. State: `save-during-flood` or `rain-drowning`.
9. **Death and rebirth.** The ant has just died in an ant lion pit: the death notice
   with its picture and text, then the new body. Two frames. State: `player-ant-lion`.
10. **Changing body.** Exchange is active: eligible ants are indicated, the prompt asks
    to pick one; the player is choosing a soldier near the red nest. State:
    `exchange-queen` for the mechanism.
11. **Raid.** The player leads about fifty recruits across the surface to the red hole;
    red ants meet them; fights and fight balloons; the red-attack advice or the alarm
    scent overlay is visible. State: `experimental-raid` or the end of the tutorial.
12. **Inside the red nest.** The ant and its followers in the red tunnels, the red
    queen in view, the "entered the red nest" prompt. State: `player-queen-attack`.
13. **Paused, single step.** Pause is on; the player walks the ant one tile at a time
    through a fight. The paused state must be unmistakable without covering the world.

**Running the colony**

14. **A manual correction.** Colony health is low and the hunger advice is up. Behaviour
    is manual with the point being dragged toward Forage; the caste triangle, the census
    of both colonies and health and population against red are all readable in the same
    frame. State: `colony-weights`, `health-warnings`.
15. **Diagnosis.** Late Quick Game. History with four series (black and red population,
    black food, ants killed) and a value read out at one moment; the score with its
    eight components. State: any game past 2,000 steps (`history-late.png` shows the
    data shape).
16. **What happened?** The message log open after a busy minute: a death, a spider
    kill, rain, a red attack; one entry selected and the view jumped to its place.

**The Full Game**

17. **Mating flight.** The property with several black and red patches, the person
    mowing with a balloon, the dog; three stored queens; placement by hand, the pointer
    over a valid patch within three of home, an invalid patch visibly refused. State:
    `full-founding-flight`, `full-yard-controls`, `yard-mower`.
18. **Moving house.** The player has chosen another black colony and is being
    transferred; the destination patch's surface appears. State: `full-relocation`.
19. **Colony lost.** The colony the player was in has died out; the game requires the
    choice of another black colony; eligible patches are clear. State:
    `full-relocation` (forced variant), `full-loss` for the case with none left.
20. **In the house.** A house patch: floor tiles, an electrical outlet, the interior
    view of the house with black colonies in several rooms; progress to eviction
    visible. State: `full-house`.

**Experimenting**

21. **Maze.** Experimental: the barrier tool with its variant chosen, a half-built maze,
    food at the far end, ants finding the way along a trail; the magnifier's reading of
    one ant (caste, activity, load). State: `experimental-subtypes`.
22. **Mischief.** Experimental: insecticide just used, or the player riding the spider
    with prey being chosen. State: `experimental-spider`, `spider-commands`.

**Learning, leaving, ending**

23. **Field guide.** The encyclopedia open on the caste or trophallaxis card, entered
    from the thing it explains, with one glossary word expanded and the way back
    visible. The game is visible or its absence is deliberate.
24. **Saving.** Pause menu on the save list with three saves, one about to be
    overwritten; and the settings with the six original options and the two scales.
25. **Victory.** Quick Game won: the red queen is dead; outcome text, rating title,
    score, components, the game's history. State: `player-queen-victory`.
26. **Defeat.** Same for a loss, with a loss rating. State: `full-loss`.
27. **The house is ours.** Full Game won: the payoff picture and animation in the new
    frame, then the result. State: `full-victory`.

**Sizes and input**

28. Screens 5, 14 and 17 at **1280x720**.
29. Screens 5 and 17 at **3440x1440**.
30. Screens 5, 11, 14 and 21 on a **tablet in landscape (1366x1024 logical, touch)**,
    with a finger-sized pointer drawn at the active target to show clearance.
31. Screen 5 at interface scale 1.5 with the world at the same art scale as in the base
    screen, and screen 5 at art scale one step higher with the interface unchanged: the
    proof that the two scales are independent.

---

## 9. Open product questions

1. **May the lesson texts be rewritten for the new controls?** The 56 lessons name
   original controls ("press Tab", "double-click", "the icon at the lower left"). The
   sequence, goals and completion conditions stay as the original defines them; the
   wording would follow each input device, in the original's voice. *Recommendation:
   yes. Keeping the original sentences would teach an interface that no longer exists.*
2. **Which moments may stop being interruptions?** Section 4 turns eating, the spider's
   and ant lion's defeat, transfers and most notices into ambient cards, and keeps a
   short in-world interruption for the player's death, a forced colony choice and the
   end of a game. The frontend would acknowledge the original's "continue" at once for
   the ambient ones; the rules are unchanged but a game flows differently from 1991.
   *Recommendation: accept the table in section 4, and let the original "Events" option
   read "Pause for story moments" for players who want every picture.*
3. **Cheats and the Mystery button.** The original has 23 typed four-key cheats, four
   modifier-click cheats on the overview and a visible Mystery button. *Recommendation:
   keep the Mystery button as a visible toy; keep the typed cheats exactly as typed
   secrets on a keyboard and list them on one "Curiosities" page of the field guide that
   also triggers them (the only way to reach them by touch); do not show them in menus.*
4. **Is the tablet a release target or a design constraint?** Every direction is
   specified for touch. If a tablet release is intended, Direction B and C are the
   stronger bases and D the weakest; if desktop is the only near target, touch
   suitability should weigh less in the selection. *Recommendation: judge the
   prototypes on desktop first and treat touch as a pass/fail check, not a score.*
5. **Ant chatter by default?** The balloons are the most visible part of the game's
   humour, and the original ships with "Silly" off. Turning it on changes which random
   draws a game takes, which is original behaviour either way. *Recommendation: ask
   once, in the new-game screen ("Ant chatter: on"), default on, and keep it in the
   settings.*
6. **Saved games.** The original saves a world but not the random generators or clocks,
   and names files by eight letters; the current application has eight fixed slots.
   A modern game is expected to resume exactly and to autosave. *Recommendation: named
   saves without a fixed number, an autosave on leaving, in a format of our own once
   `STATUS.md` "Next in this repository" delivers it; original `.ANT` files stay
   loadable.*

---

## Notes for the semantic interface

Small requests and cautions that the directions raise; none changes the simulation.

- The engine's "logical view" is internal compatibility state that the frontend sets as
  the engine requires; no direction is shaped by it.
- Follower count (ants in recruit mode) and the pairing of each surface hole with its
  nest exit column (`HoleMapB`, `HoleMapR`) are needed as read-only state.
- Tutorial lessons complete on observations such as "the overview was opened" or "help
  was shown" (`recon:docs/presentation-effects.md`, "Tutorial observations"). The
  frontend needs to know which observation each lesson waits for, so that looking at an
  always-visible overview can count.
- Opening the score in the original computes and stores it (`presentation-effects.json`,
  "Score dialog"). An always-visible score must come from a read-only query.
- Balloons, advice and prompts must arrive as events with a creature or place attached,
  so that every direction can anchor them and log them.

---

## References

Read for this document on 2026-12-12. Pages that could not be read are listed as such.

**SimAnt and its editions**

- Wikipedia, "SimAnt": game modes, hazards, platforms, the Windows 3.x screenshot
  captioned as yard view with surface view underneath, Wright's own criticism, Wilson's
  book as source, pheromones informing The Sims, Empires of the Undergrowth as
  successor. https://en.wikipedia.org/wiki/SimAnt
- HandWiki mirror of the same article (image caption). https://handwiki.org/wiki/Software:SimAnt
- COMPUTE! issue 142, July 1992, review: "Windows-like" interface, the windows and what
  each shows, the HyperCard-like Information window, tutorial and manual, the wisecracks.
  https://www.atarimagazines.com/compute/issue142/80_SimAnt.php
- OpenAnt wiki, "SimAnt Background & Quick Tutorial", an extract of the manual: the
  player as the colony's intelligence, four windows open at the start of a Quick Game,
  message bar and health graph, the ant's menu, pause as single step.
  https://github.com/Rinum/OpenAnt/wiki/SimAnt-Background-&-Quick-Tutorial
- The Let's Play Archive, SimAnt, update 2 (the page does not name the edition; its
  numbered menus suggest the Super NES one): how a player describes behaviour, caste, history and status, and
  what felt tedious. https://lparchive.org/SimAnt/Update%2002/
- In `simant_recon`: `docs/enhanced-mode.md` ("What Win16 actually did", "How the
  Macintosh groups the same intent": the Macintosh has separate Edit, Map, Behavior,
  Caste, History, Info and Message windows; Windows adds a ribbon to the frame),
  `docs/dos-windows.md`, `docs/mac-comparison.md`.
- Not readable: StrategyWiki "SimAnt" (HTTP 403); PC Gamer "Saturday Crapshoot: SimAnt"
  (body truncated). The manual itself was not opened (a PDF download).

**Modern games and interface practice**

- Empires of the Undergrowth, developer post of 2016: a double minimap for surface and
  nest at the lower left, group information at the bottom centre.
  https://slugdisco.com/?p=886 . The official wiki's interface page
  (https://wiki.hoodedhorse.com/Empires_of_the_Undergrowth/User_Interface) returned
  HTTP 403; its content was seen only as search excerpts (minimap markers, resource bar
  at the top, numbered pheromone groups).
- Timberborn wiki, main screen: inventory summary, alerts with counts that cycle
  through their targets, a journal of events, a view-layer control, object detail panel.
  https://timberborn.wiki.gg/wiki/User_Interface/Main_Screen
- RimWorld wiki, user interface: resource readout top left, alerts top right, inspect
  pane bottom left, time controls and overlay toggles bottom right.
  https://rimworldwiki.com/wiki/User_interface
- Oxygen Not Included wiki, overlays: sixteen data overlays on function keys over one
  cross-section world. https://oxygennotincluded.wiki.gg/wiki/Overlays
- Against the Storm, "Interface hotfix": a flat redesign lost character; the developers
  restored frames, spacing and selected-state highlights while keeping the readable
  structure. https://eremitegames.com/interface-hotfix-we-hear-you/
- Game Developer on Mini Motorways: map-like clarity, mechanics made visible instead of
  explained, colour paired with shape for colour-blind players.
  https://www.gamedeveloper.com/audio/-i-mini-motorways-i-and-the-delicate-art-of-marrying-complexity-and-minimalism
- 80 Level on Dorfromantik: readability checked in greyscale first, noise treated as a
  defect. https://80.lv/articles/how-dorfromantik-expands-its-cozy-world-through-minimalist-design
- Wikipedia, "Supreme Commander": continuous strategic zoom from one unit to the whole
  map with icons replacing units; split views.
  https://en.wikipedia.org/wiki/Supreme_Commander_(video_game)
- Wikipedia, "Pie menu": pie menus in The Sims, fixed directions and muscle memory,
  three to twelve items. https://en.wikipedia.org/wiki/Pie_menu
- Touch target sizes (Apple 44 points, Material Design 48 dp, WCAG 2.2) and
  press-and-hold conventions were seen as search excerpts of developer.apple.com/design/tips,
  Material Design and a Cornell game design course; the pages themselves did not load
  as text.

What the references contributed: lenses over one world (Oxygen Not Included) to C and
the shared scent overlays; alerts that jump to their subject and a journal (Timberborn,
RimWorld) to the message log; two live maps for above and below ground (Empires of the
Undergrowth) to B's lenses and D's tiles; strategic zoom (Supreme Commander) to C; pie
menus (The Sims) to B; the Against the Storm episode to the rule that a flat, readable
structure still needs an identity, which is why each direction has a distinct one.


