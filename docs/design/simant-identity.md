# SimAnt's identity: what the original says the game is

Design research for the interface round in progress, written 2026-12-14. It reads the original manual, the SNES adaptation's manual, the game's own text and what designers, reviewers and players said, and turns that into requirements for every prototype and an assessment of the three planned directions (`reference-games.md` section 4: Antennae, Formicarium, Almanac). It prescribes no code and changes no simulation rule. `player-experience.md` is the earlier internal study; section 12 lists where the manual corrects or extends it.

**Labels.** Every finding is one of three kinds.

* **INTENT**: what Maxis wrote or built on purpose (manual, tutorial, in-game text).
* **PLAYER**: what reviewers and players report doing and feeling.
* **LIMIT**: so because of 1991 hardware, a 640x480 16-colour screen, or the mouse-and-menu conventions of the day.

**Citations.** `[M n]` is page n of the 108-page electronic copy of the Maxis manual (not the printed page numbers; see Sources). `[S n]` is the SNES manual page. `[game: id]` is an item of the reconstruction's content catalogue. `[read]`, `[snippet]` and `[memory]` are used as in `reference-games.md`; anything marked snippet or memory is unverified. Nothing is quoted beyond a short phrase.

---

## 1. What makes it SimAnt and not an ant-themed strategy game

1. **INTENT. You are the colony's mind, not its general.** The manual's first statement of the game: the player is "the intelligence of an ant colony", individual ants are like brain cells, the player hops between them and uses them as tools, and losing one hurts about as much as trimming a fingernail [M 2]. The science chapter says the same of real ants: the colony is a superorganism, one spread-out animal [M 71]. No unit is selected and ordered. There is one body at a time, and two dials on the whole.
2. **INTENT. It is a Software Toy.** The manual says SimAnt "isn't exactly a game", compares a ball with tennis, and tells the player not to limit play to winning: experiment, try things [M 4]. It names the simulator itself as the most important tool, for testing the player's own theories while colonies grow or decline [M 5]. An Experimental Game is won "when you decide you've won" [M 7].
3. **INTENT. Dying is not losing.** Stated three times [M 7, 24, 38]. The Yellow Ant is reborn from the next egg; the cost is time and the release of recruits. Each death is written up with relish, one text per cause [game: strings.death_*].
4. **INTENT. A backyard and a house, at two scales.** 192 Patches; a human who mows, a dog, a cat that annoys the dog, a bird that eats queens on the mating flight [M 22, 54]. The aim of a Full Game is to drive the humans out of their own house [M 23]. The ant-scale danger (a foot, the mower) is the human-scale routine.
5. **INTENT. Real myrmecology, told with jokes.** A science chapter, a glossary of about sixty terms, a bibliography headed by Hölldobler and Wilson's *The Ants* [M 66 to 105], in-game Info cards, and AntFacts in the margins. The play vocabulary is the science vocabulary (trophallaxis, caste, brood, initiator), and the manual says plainly that humour is being used to teach [M 68].
6. **INTENT. Three ways of leading, named by the manual:** the Caste Control Window, the Behavior Control Window, and "setting an example" as the Yellow Ant [M 22]. Two triangles and one body. This triple is the control scheme.
7. **INTENT. A rival with the same body plan.** The red colony has its own initiator, the Red Terminator, which recruits and meets the player's army in the field [M 32]. Red is bad "because a number of us were bit by red ants and it hurt" [M 44].
8. **PLAYER.** Reviewers of 1992 describe a small, approachable "war game" that mixes "education with bloodletting", praise the Info card file and the manual's puns, and single out the Silly remarks [COMPUTE! July and Sept. 1992, read]. Later players remember beating the spider and fighting in the kitchen more than the lessons [PC Gamer, snippet].

## 2. The player's role and what follows from it

The manual gives **three roles** [M 22]: the **Game Player** (runs the program: windows, speed, saves), an **Ant** (in Quick and Full Games the leader of the black ants, who may "sit back and watch" but will then lose to red), and a **Human** (in Experimental Games, with tools). It calls the Yellow Ant the player's "insect alter ego" and the colony's "initiator", the way to lead and teach "by example" [M 24, 35].

Implications:

* The interface is addressed to the colony's intelligence. The Yellow Ant is where that intelligence currently sits. It is not a hero with a health bar that ends the game.
* The camera is not the ant. The Edit Window scrolls freely; following the ant is an option (Auto Track) [M 40]; the ant can be driven from the overall view with Shift-click [M 35].
* Observation is a legitimate way to play and must not feel like idling. Both triangles have an Auto mode that does "a fairly good job" [M 57, 58].
* In an Experimental Game there is no ant role at all. The player is outside, with a hand full of tools. A design built around the ant's body has nothing to show here unless it plans for it.
* **LIMIT.** The "Game Player" role (arranging windows, menus) is 1991 desktop housekeeping, not part of the game.

## 3. How play alternates, and what triggers each switch

| Mode | What the player does | Enters it when | Leaves it when |
|---|---|---|---|
| **Being one ant** | Walk, dig, carry, eat, fight, recruit and release, lay alarm scent, change body | Food has been spotted; an army must be led; the queen needs moving; the colony is too small for Auto to matter [M 13, 17, 35] | The trail is laid ("You don't have to go back for more") [M 15]; the ant dies; the task needs the whole patch |
| **Influencing the colony** | Drag a triangle knob, recall a preset, switch Auto or Manual, move a warning line | Advice in the Message Bar; the mower or a foot is heard (send all ants to dig and nurse so they go underground) [M 33]; a raid is planned (soldiers); a mating flight is wanted (breeders) [M 19, 57] | The setting is made. It is a brief visit by design |
| **Observing** | Watch the overall view, turn scents on, hold on an ant for its info, read History, raise the speed and wait | Waiting for eggs, breeders or a trail to pay off (the tutorial tells the player to set the fastest speed and wait) [M 19]; checking why something happened | A message, a sound, a falling graph |
| **Strategic expansion** (Full Game) | Yard Level: Mate, Place queens within three Patches, double-click a Patch to transfer [M 20, 54 to 56] | Breeders exist; the current Patch is won or lost; a colony elsewhere needs help | Arrival in the new Patch; play resumes as one ant |

**INTENT.** The switches are driven by the simulation's own tempo (food found, trail established, brood maturing, breeders ready), by sound (footsteps and the mower are heard before they are seen) [M 33, 41, 45] and by the advice line. The original starts a game with **four windows open**: close-up, overall view, behaviour and caste [M 9]. All four modes are meant to be present at once and the player's attention moves between them.

**LIMIT.** On 640x480 those four windows overlap, so the player had to shuffle them. The shuffling is the limitation; the co-presence is the design.

**PLAYER.** A written play-through reports mostly recruit-and-release at food piles and never relying on trails, massed armies as the fun part, and combat that feels random [LP Archive, SNES, read]. A 1992 reviewer notes that luck (food drops, rain, the mower) can decide a game and that Full Games run for hours [COMPUTE! Sept. 1992, read].

## 4. What players do, by frequency

| Action or information | Class | Evidence |
|---|---|---|
| Click to move the Yellow Ant; double-click to dig, pick up, put down, attack, be fed | Essential, continuous | M 12, 35 to 37 |
| See the Yellow Ant in a crowd; re-centre on it (brief click on it, or the Yellow Ant button) | Essential | M 12, 35, 46 |
| Find food on the overall view, then return to the close-up | Essential, every minute | M 13, 29; tutorial lessons [game: strings.tutorial_open_map] |
| Recruit 5 or 10, release half or all | Essential, every minute | M 14, 36; PLAYER: the dominant habit |
| Health of yellow, black and red; black and red population | Essential, at a glance | M 15, 38, 53 |
| Message Bar advice | Essential, at a glance | M 9, 41 |
| Surface, Black Nest, Red Nest switch | Essential | M 46 |
| Pause (which is single-step: the world moves only while the ant moves) and four speeds | Essential | M 13, 41 |
| Hearing danger: footsteps, mower, spray | Essential when it happens | M 33, 41 |
| Behaviour triangle; Auto or Manual | Situational: emergencies and strategic moves | M 16, 33, 57 |
| Caste triangle | Situational: before a raid, before a mating flight | M 19, 58 |
| Exchange into a soldier, the queen, or an ant at the rear of the army | Situational | M 16, 25, 64 |
| Alarm scent to post guards (key 0) | Situational | M 37 |
| Scent display (nest markers, trail markers, alarm) | Situational: to understand where ants go | M 14, 30 to 31, 52 |
| Hold on any ant or brood for type, behaviour, load, health | Situational: curiosity, finding a soldier | M 12, 16, 48 |
| Moving the two warning lines on the Health Graph | Situational, set once or twice | M 38, 47 |
| Carrying pebbles to wall food or block the red entrance; leading the spider to the red nest; digging deep in the red nest so its queen drowns | Situational, discovered tactics | M 64 |
| Population report by caste (hold on the data section) | Situational | M 19, 53 |
| Yard Level: House, Strategic and Graphic views; Mate, Place, transfer | Rare in time, central to a Full Game | M 20, 54 to 56 |
| History graphs; Status and score | Rare, on demand | M 59, 62 |
| Info cards, Help overlays | Rare after the first hours | M 61 |
| Presets (three Set buttons, saved by the player) | Rare | M 57 |
| Experimental tools | Constant in that game, absent elsewhere | M 47 |
| Riding the spider | Rare; not in the manual text read. PLAYER: found with the X key, hard to work out [LP Archive, read] | [game: window.spider_command_menu] |

## 5. How the original teaches and invites experiment

* **INTENT. Two tutorials on purpose.** An on-screen one and a printed one, with deliberately different content, and a joke that most people want neither [M 6]. The printed one ends by telling the player to go and play [M 20].
* **INTENT. One verb at a time, in the order the player needs them:** dig, go outside ("You can die up here"), look at the map, reach food, eat, carry, drop, pebble, recruit, alarm, exchange, yard, house, behaviour, help, population, caste, then a raid [game: strings.tutorial_*]. Each step is confirmed with a word of praise. The last lesson is a real attack that may fail [game: strings.tutorial_attack_failed].
* **INTENT. Ask the screen.** Every control panel has a Help button that, while held, labels every button in place [M 9]. Holding on any creature answers "what is this and what is it doing" [M 12, 48]. Holding on the graphs gives numbers [M 59]. Click-and-hold is the original's universal "explain" gesture.
* **INTENT. AntFact, then rule.** The manual pairs a fact about real ants with how SimAnt models it, and says when it simplified: recruitment is "not very realistic" [M 31]; nurses are simulated but not drawn [M 28]; food appears from nowhere because that is how it looks to an ant [M 28].
* **INTENT. The Experimental Game is a lab with suggested experiments:** test whether trail markers have a direction by dropping ants in the middle of a trail, run mazes, stage a gladiator arena with ant lions, write your name in scent and watch it "come to life" [M 65]. A Quick Game can be turned into an experiment from the tool button [M 46]. The Status ratings then measure the ants "in the face of your interference" [M 62].
* **INTENT. Tactics are left to be found.** The strategy pages list tricks (wall food with rocks, lead the spider to the red nest, block the red entrance, exchange to the rear of the army) as hints, not as features with buttons [M 64].
* **PLAYER.** Reviewers found the basics learnable in an hour or two [COMPUTE! July 1992, read]. The Experimental Game is what a later player called the PC version's main draw [LP Archive, read].

## 6. How the interface communicates cause and effect

1. **INTENT. Scent made visible.** The player can switch on the trail the ant has just laid and watch others follow it [M 14]. The map's "Trails" button leaves a mark where ants have walked so foraging patterns can be seen; the manual stresses it is not pheromone and does not affect the game [M 52]. Ants act on scent whether or not it is shown [M 14].
2. **INTENT. The triangle answers at once.** The knob is "like a joystick"; corner boxes show percentages and toggle to actual counts; a bar graph beside it shows the real distribution [M 16, 57]. Set point and result are side by side.
3. **INTENT. Linked views.** Changing level in one of Edit and Map changes the other; a rectangle on the map shows what the close-up sees [M 10, 43].
4. **INTENT. Health means odds.** The Health Graph puts yellow, black and red side by side; the manual prints the battle odds by caste and says the healthier ant gains ten points [M 33 to 34]. The warning line is explained as a fuel-gauge light [M 38].
5. **INTENT. History names its causes.** Ants Eaten (predators), Ants Expired (hunger), Ants Killed (red ants and humans) are separate curves [M 60]. Status rates foraging, eggs hatched and fights won, each said to reflect one job [M 62].
6. **INTENT. The Info Window exists to explain "what happens in SimAnt, and why"** [M 61]; one card is the feedback loop itself [game: info.flow].
7. **INTENT. Events are told as small stories** with a picture (eating, death by cause, spider killed) and can be switched off [M 41].
8. **LIMIT.** No time scale on History [M 59]; three unlabelled bars; follower count not shown; the cause of a single fight's outcome is invisible (PLAYER: combat "seems random").

## 7. The educational, humorous, playful and scientific sides

* **Voice of the manual and messages (INTENT).** Second person, deadpan, fond of the gruesome: trophallaxis is the polite word for it [M 30]; a foot kills "in two seconds flat (very flat)" [M 33]; electronic ants leave no stains [M 65]. Death notices address the player directly and end the paragraph on the worst detail [game: strings.death_*]. End-of-game ratings are jokes [game: strings.end_game_ratings].
* **Silly (INTENT).** A named option for "wise remarks made by the ants and their friends" [M 41]: fight insults traded between black and red, the queen's complaints, eggs wondering what they will become, a resting worker's vomit break, the spider's and the human's thoughts [game: strings.*_balloons]. The humour is in the world, spoken by its inhabitants.
* **Science (INTENT).** Superorganism, castes, life cycle, colony founding, trophallaxis, aphids, written for a general reader with the technical words kept [M 66 to 86]. A chapter on ants in fable, quotation, film and artificial life places the toy in a culture [M 87 to 98]. Wright described his part as making specialist research accessible [Game Developer, read].
* **Play (INTENT).** Riddles, a worthless-money joke, cheats, the Mystery button [game: strings.glen_campbell_riddle, strings.money_is_worthless].
* **PLAYER.** The humour and the card file are what 1992 reviewers quote. A later judgement by Wright himself, that the game taught but stayed too simple, is reported second-hand [Wikipedia summary of a 1996 talk; primary not read, unverified].

The four sides are one voice: a naturalist who finds ants funny. A design that splits them (a serious encyclopaedia here, a joke layer there) loses it.

## 8. What remains good, and what was limitation

**Still good (keep the pattern):**

* One body, moved by a click; the target chooses the verb.
* A three-gesture grammar: click goes, double-click acts, hold asks (info, menu, help).
* The command menu at the Yellow Ant itself [M 12].
* Two triangles, each one knob, with Auto, Manual and the player's own saved presets.
* Close-up and overall view linked, with the ant drivable from either.
* Scent as a display the player turns on.
* Pause as single-step thinking time.
* Sound as early warning.
* Help that labels the live screen.
* A card file with links and pop-up definitions.
* Silly, Events and Messages as separate switches.
* Experiment reachable from a Quick Game.

**Limitation (replace freely):**

* Overlapping windows, the Window menu, scroll bars, title bars.
* "Edit" as the name of the close-up (the manual itself glosses it every time as "your close-up view").
* Picture buttons that need a held Help to read.
* Green balls for all food ("because of computer limitations") [M 29].
* Unlabelled Health bars; History without a time axis.
* Modal "click to continue" for every event.
* Shift-click as the way to drive the ant on the map.
* Key 0 as the only way to alarm.
* File and drive dialogs; black-and-white fallbacks.
* **Not a limitation, although it looks like one:** the Auto modes; the absence of unit selection; the ant choosing "the straightest path" and sometimes failing underground so that the player must dig [M 35]; a single spider and a single caterpillar [M 45].

## 9. What an experienced player expects to recognise

* **Words:** Yellow Ant, black and red, Patch, Forage / Dig / Nurse, Workers / Soldiers / Breeders, Recruit and Release, Exchange, alarm, the Red Terminator, Quick Game / Full Game / Experimental, Silly.
* **Controls:** the two triangles with a knob; the menu on the ant; Recruit 5 and Recruit 10; keys 1 2 3 4 0 and P [game: info.keyboard]; double-click to dig.
* **Views:** the brown side-on nest with the big queen; the green top-down surface with two anthills; the dot map; the isometric house and yard with the person, dog and cat; the Strategic grid of black, red and green.
* **Characters and events:** the spider; ant lion pits; the caterpillar; sow bugs that only get in the way; the foot; the mower; rain flooding the lower nest; insecticide indoors; the bird at the mating flight; the eating sequence that the manual warns is "not a pretty sight" [M 15].
* **Sounds:** footsteps and the mower approaching; the "disgusting" effects the manual jokes about [M 41]. Not heard in this study.
* **Texts:** the death notices, the ratings, the fight insults.

## 10. What the SNES version shows to be essential

Read from an OCR copy of the US manual through a summarising fetch, so page references are approximate.

| Kept | Changed for a pad | Dropped |
|---|---|---|
| The Yellow Ant with cursor-and-press: A moves and digs, B carries, feeds and attacks [S 6, 10] | The ant's menu opens with B on the ant; Recruit gains "all" [S 12] | The Experimental Game |
| Recruit, release, death and rebirth | The Yellow Ant has three lives in a scenario [S 20] | Riding the spider (PLAYER: felt as a loss) |
| Both triangles, as triangles, with Auto and manual, moved by pointing or dragging a cross [S 14, 16] | Windows become two screens, Close-up and Overview, on Select, with a mini-map in the close-up [S 8] | Manual mating and queen placement: expansion is automatic at population thresholds [S 18] (PLAYER: the PC's Mate and Place are "a big improvement") |
| Scent display, one kind at a time [S 26] | The property shrinks to 49 sections [S 18] | Free window arrangement |
| House and yard conquest, History, Status [S 28 to 32] | Eight scenario levels with seasons and new hazards [S 21 to 23] | Silly as an option: not seen in the manual |
| AntFacts, an in-game ant encyclopaedia, the jokes [S 5, 34] | On rebirth the player chooses the caste [S 10] | |

**What that teaches.** The port's authors could not keep windows, a mouse grammar or a menu bar, and kept: one ant under a cursor, recruit and release, two triangles, close-up against overview, visible scent, the house, the facts and the jokes. That is the irreducible SimAnt. What they cut is what a console audience of 1993 was thought not to want: open-ended experiment and manual strategy. Both are things PC players name as the better half. The port moved the toy toward a game (lives, levels), and a modern edition aimed at the original's identity should move the other way.

---

## 11. Concrete implications for the frontend

### Requirements (every prototype must)

1. Present the player as the colony's intelligence: the Yellow Ant is marked as "where you are now", never as a character whose death is failure. Death shows the original notice and continues.
2. Keep the triple of control on one screen or one step apart: the body, the behaviour triangle, the caste triangle. Both triangles are triangles with one knob, Auto and Manual, percentages that toggle to counts, the actual distribution beside the set point, and three slots the player saves.
3. Show a close-up and an overall view of the same Patch as linked peers. The camera can leave the ant; following is an option; returning to the ant is one gesture.
4. Let the ant be commanded at the ant (a menu on it) and by key. Recruit 5, Recruit 10, Release half, Release all, Exchange, and help on the ant.
5. Keep the three-gesture grammar or an explicit equivalent: go, act on target, ask. "Ask" works on every creature and every control, in place.
6. Make scent a display the player switches (nest markers, trail markers, alarm, each colony), and keep the walked-path "Trails" display separate from pheromone.
7. Keep pause as single-step with free looking, and four named speeds including one that trades smoothness for time.
8. Carry danger by sound first and keep the option to mute it, with a visual equivalent for players without sound.
9. Give watching a first-class state: with both triangles on Auto and the ant idle, the screen is still worth looking at and still explains itself (scents, info on hold, history).
10. Design the Experimental Game as its own role: a human hand with seven tools (Info, Barriers, Dig/Fill, Add Ants, Add Food, Drop Trails, Insecticide), no Yellow Ant, no score, entered from the chooser or from a running Quick Game and convertible back.
11. Show the property as a house and yard with its inhabitants, plus the Strategic and Graphic readings; Mate, Automatic or Manual, Place within three Patches, transfer by choosing a Patch.
12. Use the original text for advice, events, deaths, ratings, balloons, lessons and cards, loaded from game data. Silly, Events and Messages stay three separate switches.
13. Keep the card file as cards with links and pop-up definitions, reachable from the thing being looked at.
14. Teach one verb at a time in the original order, confirm each, and let the lesson be done in the live world.
15. Name causes: eaten, expired, killed stay distinct wherever losses are shown; health is shown where it decides a fight.

### Prohibitions (no prototype may)

1. Select, group or order individual ants, or add any command the manual's three ways of leading do not contain.
2. Tie the camera permanently to the Yellow Ant, or make the overall view a transient peek.
3. Replace a triangle with sliders, percentages, named policy cards or a single "stance". Presets are the player's own saved points, not designer-named doctrines.
4. Put either triangle more than one step away, or hide that it is on Auto.
5. Treat the Yellow Ant's death as a fail state, add lives, or add a penalty the original lacks.
6. Add information the simulation does not give the original player (for example a forecast of rain or of the foot) without an owner decision; the manual says the foot comes with "very little warning" [M 33].
7. Present the game as a stream of events to answer. Play is self-directed; messages advise.
8. Rewrite, soften or summarise the original's voice, or move the jokes out of the world into chrome.
9. Leave the Experimental Game as a mode switch on an ant-centred screen.
10. Frame the world as a laboratory specimen in Quick and Full Games. The fiction there is a backyard with people in it, seen from below.
11. Require window management, or keep "Edit" as a player-facing name.

### Vocabulary (player-facing terms, from the manual)

| Use | For | Avoid |
|---|---|---|
| Yellow Ant | the body the player is in | hero, avatar, player unit, "YOU" alone |
| black ants, red ants; the Red Terminator | the colonies; the red initiator | allies, enemies as the only words; red leader |
| Patch; yard; house | one play area; the property | map, level, sector, tile |
| Surface, Black Nest, Red Nest | the three levels of a Patch | overworld, underground base |
| close-up view; overall view (the Map) | the two views | Edit, minimap as the name of the overall view |
| Forage, Dig, Nurse | the three behaviours | gather, build, tend |
| Workers, Soldiers, Breeders (males and new queens) | castes at the triangle | units, classes, drones |
| brood: eggs, larvae, pupae | immature ants | babies, cocoons as a general word |
| Recruit 5 / Recruit 10, Release half / Release all | the ant's commands | follow, rally, dismiss, squad |
| Exchange | change body | swap, possess, switch unit |
| alarm scent; nest markers; trail markers | the three scents | pheromone overlay, heat map |
| knob; Auto, Manual; Set 1 to 3 | triangle parts | slider, AI, loadout |
| Health; warning level | the bars and their lines | HP, hunger meter, threshold |
| food (green balls in the original art) | food | resources |
| anthill | a nest entrance on the surface | door, spawn |
| Mate, Place, mating flight; Automatic, Manual | Full Game expansion | spawn queen, deploy |
| Quick Game, Full Game, Experimental Game, Tutorial | the four choices | skirmish, campaign, sandbox |
| Status; History; Info (cards); AntFact; Silly; Events; Messages; Auto Track | windows and options | stats, log, codex, banter |
| Slow, Normal, Fast, Ultra; Pause | speeds | 1x 2x 4x |
| spider, ant lion, caterpillar, sow bug, the foot, the lawn mower, insecticide | the cast | predators, hazards as the only words |

### The three directions against these findings

**Antennae** (one following view; the ant's senses; a ring at the ant; edge wisps; a breathing emblem).

* *Supports.* The ring at the ant is the original's own menu on the Yellow Ant, in the right place. Verb-from-target is the original's double-click. Near-empty screen suits being one ant. Wright is reported to have said in 2003 that he would remake the game in first person [Wikipedia, primary not read, unverified], so the pull toward the ant's eye is real.
* *Misreads.* It assumes the player is always the ant. The manual's player is the colony's intelligence, with three roles, who starts with four windows open and can drive the ant from the map. "The colony is felt, not read" inverts requirement 2: the triangles are the player's other two hands, and an emblem that "unfolds" makes them an occasional visit to a hidden place. The overall view as a held key breaks the linked-peer model and the most repeated loop (find food on the map, return). Wisps borrow the look of scent for interface hints while real scent is a simulated field the player is supposed to study; the two will be confused. It has no answer for the Experimental Game, where there is no ant, and a weak one for watching.
* *Changes to the brief.* Rename the premise from "what the ant senses" to "where the colony's attention is". Detach the camera (Auto Track on by default, one gesture to return). Make the overall view a persistent small peer that can be driven. Replace the emblem with the two triangles at reduced size, live, showing set point and Auto state, enlarging in place. Use edge markers that do not look like scent, and add the real scent display. Add hold-to-ask on every creature. Specify the Experimental screen: no ring, a hand and a tool tray.

**Formicarium** (surface above, nest below, in a framed case; lenses and brass dials on a rail).

* *Supports.* The closest to a Software Toy: watching is the default state and stays interesting. Lenses are the Scent button and the Trails display, in the right spirit. Dials on the frame keep both triangles always in reach, as triangles. It is the only direction with a natural Experimental Game: a human at the glass is exactly the manual's third role.
* *Misreads.* The laboratory fiction is right for one game type and wrong for the other three. In Quick and Full Games the manual puts the player among the ants in a backyard, under a foot and a mower, on the way to evicting a family; a specimen case on a table removes that scale joke, and "a shelf of cases" turns the house being conquered into furniture. The fixed split shows surface and nest together, which the original never did (its two windows show the same level at two scales), and drops the overall Patch view where food is found. Stacking invites reading the nest as lying under the surface, which the world geometry contradicts (`player-experience.md`, common ground). Commands as engraved keys on a rail move the ant's menu away from the ant.
* *Changes to the brief.* Keep the frame, lose the laboratory in Quick and Full Games: the frame is a window onto the yard, and the glass-case treatment appears only in the Experimental Game. Let the lower pane be switchable between nest and overall Patch view, or add the overall view as a third small element with the population and health data the Map carried. Mark entrance pairs instead of implying alignment. Put Recruit, Release and Exchange on the ant as well as on the rail. Make the property the House View with the person, dog and cat, not a shelf. Prove the split at 1366x768 as the brief already says.

**Almanac** (full-screen world; a top band with weather and black against red; narrator cards at the left; presets as cards).

* *Supports.* The strongest carrier of the voice. Cards are the original's own form: Info is a card file, and events are small illustrated pop-ups the player can switch off. A black-against-red band is the Map's data section in a better place. Cards that travel to their subject improve on "click to continue". Goals printed on the property suit the Full Game.
* *Misreads.* "The three presets of each triangle are three cards, with the triangle itself on the back" buries the signature control behind a flip and changes what a preset is: in the original the player drags the knob and saves the point; no doctrine is offered. A weather band that shows "the weather to come" adds foresight the original withholds. Cards for standing conditions and a "standing card for the war with recruit on it" make play reactive, where the manual's loop is self-started (look, walk, recruit, release, look again). A narrator is an addition: the original speaks to the player in the second person in notices, and the inhabitants speak for themselves in balloons; a single narrating voice risks paraphrasing both. Four command cards at the bottom centre move the menu off the ant. The Experimental Game is not addressed.
* *Changes to the brief.* Put the triangles face up, always; the three Set slots are small saved points beside them. Remove the forecast; keep the band for black against red and, if wanted, the current weather. Limit cards to what the original itself announces (Events, advice, lessons, Info), obey the Silly, Events and Messages switches, and use the original text unedited; balloons stay in the world over their speakers. Keep the ant's commands at the ant. Add an Experimental layout: the same paper, a tool tray, no objectives, and the manual's suggested experiments as optional cards.

**Across the three.** None is wrong about the look; each is partial about the role. Antennae designs for the Ant, Formicarium for the Human, Almanac for the reader of the manual. The original put all of them on one screen: a close-up, an overall view, two triangles, a message line, and a menu on the ant. Whichever direction is chosen should be judged first on whether those five are simultaneously present at 1920x1080 and whether an Experimental Game looks intended.

---

## 12. Corrections and additions to `player-experience.md`

1. **Role.** It is right that the player is not one ant, and incomplete: the manual names three roles and says the leader manages in three ways [M 22]. Its direction B ("ride the ant") and Antennae lean on only one.
2. **Four windows at start** [M 9] and **Edit and Map linked** [M 43] are not mentioned; they are the strongest evidence for co-present views.
3. **`view.map_traces_toggle` has a stated purpose**: the Map's "Trails" button, for seeing foraging patterns, not pheromone, no game effect [M 52]. The inventory's description (hides spider, foot and mower; vacated cells leave no trace) should be reconciled with this in `simant_recon`.
4. **The behaviour triangle is also the emergency lever** (all ants to dig and nurse when the mower comes) [M 33]; presets are saved by the player "for strategic moves or emergencies" [M 57].
5. **Sound is the warning system** for feet, mower and spray [M 33, 41]; the study's information tiers do not list it.
6. **The Red Terminator** is a named counterpart with a counter-tactic (kill it to disperse a red attack) [M 32, 64]; it is absent from the study.
7. **Gesture grammar.** The study proposes right-click to act; the original is click, double-click, hold. Either is acceptable if "ask" stays universal.
8. **Win and loss wording.** The manual says 70% of house Patches and "all your queens are killed" [M 23]; the study and the game text say more than 24 of 37 house patches and no queens, breeders or eggs. The code decides; player-facing text should state what the code does.
9. **Status in an Experimental Game** rates the ants under the player's interference [M 62]; the study says only "no score".

## 13. Sources, and what was actually read

**Read in full (text).**

* *SimAnt manual*, Maxis. https://www.abandonwaredos.com/public/aban_files_giochi/simantmanual.pdf . The fetch saved the PDF; text was extracted with `pdftotext` and read in full (108 pages, about 4,100 lines): Introduction, Tutorial, Reference, Strategies, Real Ants, Beyond Ants, Glossary, Bibliography. It is an electronic re-issue (a replacementdocs.com stamp, hyperlinked glossary, Windows 3.0 in the requirements), so `[M n]` are PDF pages. **Chapter 4 is truncated in this copy**: its contents list Foraging, Communication, Behavior, Friends and Enemies, History and Types of Ants, but the text ends after Aphids. **Illustrations were not seen**: screenshots, margin cartoons and the pop-up "funny phrases" are images or links that text extraction does not give.
* COMPUTE! 142 (July 1992), review by Clayton Walnum. https://www.atarimagazines.com/compute/issue142/80_SimAnt.php [read through a summarising fetch]
* COMPUTE! 144 (Sept. 1992), Amiga review by David Sears. https://www.atarimagazines.com/compute/issue144/A21_SimAnt.php [read through a summarising fetch]
* Let's Play Archive, SimAnt (SNES, with a PC bonus update). https://lparchive.org/SimAnt/ , Update 01 and Update 16 [read through a summarising fetch; the other 19 updates not read]

**Read in part.**

* *SimAnt* SNES manual (US), OCR text of the scan at https://archive.org/details/sim-ant-usa , contents list at https://sneslab.net/wiki/Manual_Quick_Links/SimAnt . Read as a structured summary produced by the fetch tool, not line by line; page numbers approximate. The page the owner named, https://www.notice-facile.com/en/manual/3159242/maxis%2Bsimant , returned 403.
* SNES controls: https://almarsguides.com/retro/walkthroughs/snes/games/simant/misc/controls/ [read]
* Game text: plain strings of `SHARED.DAT` in `simant_recon/assets` (tutorial lessons, death notices, fight insults, ratings, prompts, win and loss texts) were read; packed strings (advice, several balloons, some lessons) and the Info cards were not decoded here and are cited from the catalogue ids and from `player-experience.md`.
* Local registries: `simant_recon/evidence/semantic/content/cross-edition.json` (Help index: 339 topics, 128 keywords; titles only), `windows/differences.json` and `mac/differences.json` (record summaries only: the editions share the rules and differ in windowing, help delivery, keys and timing), `commands/catalogue.json` (structure only). `simant_definitive`: `player-experience.md` sections 1 to 6, `reference-games.md` in full, `selection.md`, `content.md`, headings and selected rows of `archive/docs/inventory.md`.
* Wikipedia, "SimAnt". https://en.wikipedia.org/wiki/SimAnt [read through a summarising fetch]. Used for development history, sales, awards, and Wright's later remarks (1994 disappointment, 1996 postmortem, 2003 first-person remark, "overreaction" to SimEarth). None of the primaries behind those remarks was read: **unverified**.
* Will Wright interviews: AV Club https://www.avclub.com/will-wright-1798208435 and Game Developer https://www.gamedeveloper.com/business/the-replay-interviews-will-wright [read through a summarising fetch]: Wilson's *The Ants* as source, making research accessible, the pheromone model and the backyard human as the seed of The Sims.

**Not read.**

* The YouTube play-through https://www.youtube.com/watch?v=MQTze0CF6kg : video cannot be watched; only its title ("SimAnt (Full Game Playthrough)") was retrievable, no description, comments or transcript. Nothing here rests on it. No sound of the game was heard and no original screen was viewed in this study.
* GameFAQs guides https://gamefaqs.gamespot.com/snes/588656-simant/faqs (403); StrategyWiki (403); the CheatCodes PC FAQ (timeout).
* Computer Gaming World, March 1992: only the phrases quoted by Wikipedia [snippet].
* Will Wright's 1996 talk as transcribed by Don Hopkins (403; web.archive.org not reachable); Rouse's interview; the NPR conversation with E. O. Wilson (timeout).
* PC Gamer, "In this 1991 sim game, you played as Ant Jesus" (truncated; headline and search summary only) [snippet].
* Windows Help topic bodies: not decoded here; the manual PDF read appears to be the same electronic manual, which was not confirmed topic by topic.
