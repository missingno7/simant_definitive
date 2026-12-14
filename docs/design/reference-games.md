# Reference games: how polished colony and simulation games build their interface

Research for the player interface of SimAnt Definitive, written 2026-12-14 after the owner rejected a dashboard-like interface. It studies eight games, draws out what transfers to SimAnt's eight gameplay situations, and proposes four interface directions. It prescribes no code and changes no simulation rule: every direction only presents commands and observations the engine already has (`docs/engine.md`). The earlier study of SimAnt itself, with directions A to D, is `player-experience.md`; section 5 says how the new directions relate to those.

**How to read the evidence.** Each fact carries one of three marks.

* **[read]** taken from a page fetched and read in this study (URL in the game's source list).
* **[snippet]** taken from a search-result summary of the page; the page itself was not readable (blocked or truncated).
* **[memory]** general knowledge of the game, not confirmed from any page in this study. Treat as **unverified** until checked against the running game or a screenshot.

No text is quoted; everything is paraphrased. Nothing was downloaded.

---

## 1. The games

### 1.1 Empires of the Undergrowth (Slug Disco, 2024 release)

The closest living relative of SimAnt, and the one whose answers matter most.

1. **Composition.** Full-screen world with a control panel that holds one nest group and five pheromone groups numbered I to V, and minimaps for the surface and the underground [snippet, official wiki]. Corner placement of each element: **unverified** [memory: panel along the bottom, minimaps in a lower corner, food and population counters at the top].
2. **World interaction.** The player never clicks a unit to move it. Orders are given by dropping a pheromone marker for a group; markers can also be set by right-clicking a minimap, and are placed or removed from icons in the group panel [read, Steam; snippet, wiki]. The nest is built by designating hexagonal tiles of soil for workers to dig and fill with storage, nursery and tunnel tiles [read, Steam].
3. **Information layers.** Little layered information by design: counts and group membership. Detail of tooltips and statistics screens: **unverified**.
4. **Attention.** **Unverified** beyond minimap pings [memory].
5. **Policy.** Each nursery tile is assigned to a pheromone group, so "how many ants in which job" is answered by where brood chambers are painted, not by a table. A group can be switched on the fly between gathering only, fighting only, or both, and soldiers can be detached as worker escorts [read, Steam]. A PC Gamer early-access piece singles out the switch that stops food collection during a battle as a relief of frustration [snippet].
6. **Identity.** Framed twice: a laboratory formicarium whose colony persists between missions, and a nature documentary with a narrator for each species [read, Steam]. The fiction, not the chrome, carries the identity. Typography and chrome materials: **unverified**.
7. **Onboarding.** Documentary missions teach one species and one idea each and pay out resources that upgrade the persistent formicarium colony [read, Steam].
8. **Criticism.** An aggregate of player reviews lists a clunky interface, a difficulty spike after the tutorial, unclear mission hints and a steep learning curve; the site is automated, so this is a weak signal [snippet]. Players advise against the beginner habit of putting every ant in one group, which shows the group system is not self-explaining [snippet]. Steam Deck menu navigation problems are reported [snippet].

Sources: https://store.steampowered.com/app/463530/Empires_of_the_Undergrowth/ (read) · https://wiki.hoodedhorse.com/Empires_of_the_Undergrowth/User_Interface (blocked, snippet only) · https://www.pcgamer.com/is-empires-of-the-undergrowth-a-worthy-successor-to-simant (truncated, snippet only) · https://vaporlens.app/app/463530/empires_of_the_undergrowth (snippet) · https://pcgamesn.com/empires-of-the-undergrowth/post-launch-patch (snippet)

### 1.2 Oxygen Not Included (Klei, 2019)

1. **Composition.** The world fills the screen; everything else is small clusters in the corners. A round cycle clock with four tiny vitals beside it (colonist count, worst stress, sick count, food) [read, gamepressure]. Management screens (consumables, priorities, skills, research, vitals) and the overlay list are buttons, not open panels; orders such as dig, deconstruct, mop and disinfect sit in the bottom-right; the build menu is a row of categories [read, gamepressure]. Which corner holds the management buttons and overlays differs between the two guides read (top-left in one, top-right in the other), which probably reflects different builds; current layout **unverified** [memory: resources top-left, management and overlays top-right, build bottom-left, tools bottom-right].
2. **World interaction.** Cursor tools: pick a tool, drag over tiles, colonists do it later. Clicking a tile or object opens one details panel; hovering shows material, amount and temperature in a tooltip [read, gamepressure].
3. **Information layers.** The signature idea: sixteen overlays, each one question asked of the same world (oxygen, power, temperature, materials, light, plumbing, ventilation, decor, germs, farming, rooms, suits, automation, conveyors, radiation, priority), each on a function key and unlocked only when research makes it relevant [read, wiki]. The world is recoloured in place; no separate chart is opened. Some tools switch to the matching overlay by themselves (disinfect opens germs, harvest opens farming) [read, wiki].
4. **Attention.** Colonists show their state as icon bubbles above their heads (hungry, stressed, hot, cannot breathe) [read, gamepressure]. A notification list whose entries move the camera to the problem, with red and yellow alert states: **unverified** [memory].
5. **Policy.** A per-colonist job priority grid, plus a 1 to 9 priority painted on any task with a tool and shown in its own overlay [read, wiki]. The grid is the spreadsheet part of the game; the painted priority is the game part.
6. **Identity.** Hand-drawn, lumpy, slightly wobbly cartoon line that reviewers and fans describe as a style rule (few true circles or straight lines) [snippet]. Chrome is flat and coloured by function, and takes its warmth from portraits and icons, not from frames [memory, **unverified**].
7. **Onboarding.** Overlays, buildings and screens appear as research unlocks them, so the interface grows with the colony [read, wiki].
8. **Criticism.** Players ask to see and set priorities from inside other overlays, and to restrict priority painting to one building type; the priority widget once ignored interface scale [snippet, Klei forums]. A Steam thread calls the interface sloppily implemented and says long-standing irritations survived several updates [snippet].

Sources: https://oxygennotincluded.wiki.gg/wiki/Overlays (read) · https://www.gamepressure.com/oxygen-not-included/main-screen/z39cfa (read) · https://www.gamepressure.com/oxygen-not-included/communicates-from-duplicates/z2c780 (read) · https://www.ludo.guide/guide/oxygen-not-included/understanding-the-ui (read) · https://oxygennotincluded.wiki.gg/wiki/Priority_Overlay (snippet) · https://kleiforums.com/forums/topic/88446-overlay-and-interface-feedback/ (blocked, snippet only) · https://steamcommunity.com/app/457140/discussions/2/1742267854809779347 (snippet)

### 1.3 Against the Storm (Eremite Games, 2023 release)

The most useful case study, because the developers redesigned the interface twice in public and said why.

1. **Composition.** World in the middle; a calendar at the top centre showing season and year; a bottom construction bar; species panels with portraits showing each species' current and target resolve; a strip of "forest mystery" effect icons with season markers; goods by category [read, Eremite]. Large windows (orders, recipes, trade) are tabbed and opened on demand [read, Eremite]. Two opposed bars, reputation and the queen's impatience, as the top-of-screen win/lose race: **unverified** in the pages read [memory].
2. **World interaction.** Place buildings; assign workers through a small radial menu of worker slots on the building [read, Eremite devlog]. While placing, dotted lines show which buildings the new one will draw from [read, Hon].
3. **Information layers.** Supply icons carry a trend mark and a special mark when falling fast; production shows timers and per-minute output; holding a key overlays worker and species information on the world [read, Hon; Eremite hotfix notes].
4. **Attention.** Orders and glade events arrive every few minutes as a choice among two or three options, some with deadlines; seasons turn every few minutes and change the rules [read, Hon]. HUD notifications can be dismissed with a right-click, except "state alerts" for conditions that can ruin the settlement, which stay until fixed [snippet, player.one]. Pausing is free.
5. **Policy.** A consumption grid (goods against species) to forbid eating what is needed elsewhere, and per-building recipe limits [read, Hon]. Policy feels like play because most of it arrives as a pick-one-of-three decision with an illustrated card, not as a setting.
6. **Identity.** April 2022: the old ornate interface was replaced by a minimal, bluish one with dark panel backgrounds and new fonts, for readability, consistency and performance [read, Eremite]. Players accepted the readability and rejected the loss of character; the studio answered the same week that it would keep the new structure and bring back the old feel [read, Eremite hotfix]. The next pass added an earthy green textured background, leatherwork accents, wider decorated frames and muted the brightest colours, on top of the clean layout [read, Eremite devlog]. The studio's own summary was that the clean-up had removed something unique [snippet].
7. **Onboarding.** Meta-progression between settlements unlocks mechanics; a player a dozen hours in had still not met several systems [read, Hon]. An in-world character explains rules in the hub.
8. **Criticism.** Systems pile up quickly; the first seal mission floods the player with requirements; text is hard to read on a handheld; the fastest speed is not fast enough [read, Hon].

Sources: https://eremitegames.com/interface-update/ (read) · https://eremitegames.com/interface-hotfix-we-hear-you/ (read) · https://eremitegames.com/?p=236833 (read) · https://adrianhon.substack.com/p/against-the-storm (read) · https://www.indiedb.com/news/rationing-update-is-here (blocked, snippet only) · https://player.one/against-storm-latest-update-adds-ui-changes-make-your-life-easier-156946 (snippet)

### 1.4 Factorio (Wube, 2020; 2.0 in 2024)

1. **Composition.** World full screen. A quickbar of shortcuts, a minimap, and alert slots are the persistent elements; everything else is a window opened on an entity [read, FFF-191, FFF-400]. Exact positions: **unverified** [memory: quickbar bottom centre, minimap top-right, alerts beside the quickbar].
2. **World interaction.** The player is a character in the world: walk, hold an item, click to place, click a machine to open it. The quickbar holds shortcuts to things, not the things themselves, so slots never shift; a shortcut for something not carried still lets the player place a ghost of it [read, FFF-191].
3. **Information layers.** Structured tooltips, standardised across the game; players praised the standard and warned that dense tooltips can repel newcomers [snippet, FFF-318 thread]. An "alt mode" that overlays recipe icons on machines in the world: **unverified** [memory].
4. **Attention.** Alerts are icons by type (damage, missing material). Clicking one used to jump the map to the single most important alert; in 2.0 it opens an overview grouped by place, each entry jumps there and can be pinned [read, FFF-400]. Pins are personal markers on any spot or entity; when off screen, an arrow at the screen edge shows direction and distance, and a list under the minimap manages them [read, FFF-400]. The stated reason is that players kept losing their place.
5. **Policy.** None by slider; policy is what the player builds. Not transferable.
6. **Identity.** One designer and one artist reworked about 120 windows over four years; the last pass covered some 800 styles, added high-resolution rendering so the interface stays sharp at 200 percent, and added sounds for most interactions [read, FFF-212, FFF-348]. The team admits it underestimated the job and stopped at "consistent" rather than at its first ambition [read, FFF-348]. Material look (dark metal panels, inset slots, orange highlights): **unverified** [memory].
7. **Onboarding.** A small help button intended to explain any interface element in place [read, FFF-212].
8. **Criticism.** The designer's own: familiarity hides interface flaws from veterans and developers alike, so new players are the ones to design for, at the price of annoying veterans [read, FFF-191].

Sources: https://factorio.com/blog/post/fff-191 (read) · https://factorio.com/blog/post/fff-212 (read) · https://factorio.com/blog/post/fff-348 (read) · https://factorio.com/blog/post/fff-400 (read) · https://factorio.com/blog/post/fff-423 (snippet) · https://forums.factorio.com/viewtopic.php?p=463201 (snippet)

### 1.5 Timberborn (Mechanistry, early access)

* **Composition** [read, wiki]: resource counts in one row; a calendar with a colour-coded weekly weather forecast (temperate, drought, badtide); time and working hours; average well-being as a single number that opens a needs panel; a district focus control; view-layer toggles; a bottom toolbar of tool groups whose sub-tools open above it; one object-detail panel for the selection.
* **Attention** [read, wiki]: an alerts list where each line is a problem with a count, and selecting the line cycles the camera through every affected object. Not every problem gets an alert, only those judged important. A journal records births, deaths and breakdowns for later reading.
* **Policy**: a priority per building and per construction site; players ask for an overview because priorities must be set one building at a time [snippet, feature tracker].
* Wooden, carved chrome matching the beaver theme: **unverified** [memory].

Sources: https://timberborn.wiki.gg/wiki/User_Interface/Main_Screen (read) · https://timberborn.wiki.gg/wiki/User_Interface (read) · https://timberborn.featureupvote.com/suggestions/453488/comment/656606 (snippet) · https://unity.com/case-study/timberborn (snippet)

### 1.6 RimWorld (Ludeon, 2018)

* Alerts sit at the right edge of the screen; letters and messages are dismissed with a right-click; the work tab has a simple on/off mode and a manual mode with priorities 1 to 4 [snippet, wiki]. Letters as coloured envelopes that jump to the event, and a row of colonist portraits at the top: **unverified** [memory].
* **Criticism**: the developer's stated stance is function over looks; reviewers call the interface clunky and layered, say newcomers spend their first hours reading pop-ups, and the most popular mods are interface repairs [snippet, several reviews]. RimWorld is the example of an interface that works and still reads as a tool. It is the nearest relative of our rejected design and is cited here as a warning, not a model.

Sources: https://rimworldwiki.com/wiki/Work (snippet) · https://rimworldwiki.com/wiki/Learning_helper (snippet) · https://www.gamegrin.com/reviews/rimworld-review/ (snippet) · https://game-wisdom.com/?p=17590 (snippet)

### 1.7 Dwarf Fortress, Steam edition (Bay 12 / Kitfox, 2022)

* Mouse designation and inspection, roll-over tooltips, tabbed menus and alert notifications were added to a game that had none [snippet, reviews].
* **Criticism** [snippet, PC Gamer review]: the old keyboard layout kept the playfield cleanly apart from menu information; the new one makes more things clickable but scatters them without an evident logic of place. Lesson: adding mouse access and pixel art to a deep simulation does not by itself give it a composition.

Sources: https://www.pcgamer.com/dwarf-fortress-review/ (truncated, snippet only) · https://www.pcgamer.com/the-new-dwarf-fortress-ui-looks-so-much-better (snippet)

### 1.8 Dorfromantik (Toukana, 2022) and Empire of the Ants (Tower Five, 2024)

* **Dorfromantik** [read, 80.lv and Game Developer interviews]: minimalism was a design pillar used to test every feature; goals are printed on the board itself as a countable demand on a tile, because countable goals were the easiest to communicate; the most repeated action got the most polish, with small animations and sounds tuned never to break the calm; palettes are checked in greyscale for readability before colour adds mood; the painted look deliberately evokes a board game.
* **Empire of the Ants** [snippet, several reviews]: the player is one ant in third person. Orders are given by pointing at flag markers that float over objectives and enemies; nest construction is a radial menu projected on the ground around the nest and confirmed by walking onto an option. Reviewers credit this with a clean, unobtrusive screen and fault it for overlapping markers that are hard to pick, ground menus hidden under friendly ants, missing direction and target indicators, having to leave the front to manage a nest, and a poorly judged pheromone-sensing display.

Sources: https://80.lv/articles/how-dorfromantik-expands-its-cozy-world-through-minimalist-design (read) · https://www.gamedeveloper.com/disciplines/sparking-joy-through-tile-placement-in-idyllic-village-builder-i-dorfromantik-i- (read) · https://www.pcgamer.com/games/rts/empire-of-the-ants-review/ (truncated, snippet only) · https://www.yardbarker.com/video_games/articles/empire_of_the_ants_review_a_unique_mix_of_strategy_and_platforming/s1_17144_41175274 (snippet)

---

## 2. What transfers

Twelve lessons, each tied to the evidence above.

1. **The world is the screen; the interface is corners and edges.** Every studied game gives the centre and most of the area to the world and keeps persistent elements to small clusters. Panels that stay open are what makes a dashboard.
2. **Ask questions of the world in place.** ONI's overlays recolour the world instead of opening a chart. SimAnt has natural lenses: scent trails, alarm scent, who is doing which job, food, danger.
3. **Few vitals, each with a trend.** ONI shows four small numbers; Against the Storm adds a direction mark and a falling-fast mark. SimAnt needs the yellow ant's health, colony food or health, black against red, and nothing else all the time.
4. **Every alert is a way to get there.** Timberborn cycles the camera through affected objects; Factorio jumps to the place and points to off-screen pins with an edge arrow. An alert with no "take me there" is a log line.
5. **Two classes of interruption.** Dismissible news, and conditions that stay until fixed (Against the Storm's state alerts). Free pause.
6. **Policy as one tactile object, not a table.** Empires of the Undergrowth sets job split by painting nurseries and flipping a three-way group stance. SimAnt already owns the better object: two triangles, one dragged point each. They should be handled as objects with immediate visible consequence, never as three percentages.
7. **Verbs follow the target.** Factorio's character acts on what it touches; SimAnt's original already picks the verb from the target. Keep one gesture, show the verb before the click.
8. **Stable slots.** Factorio's shortcut bar never rearranges. Recruit, release, alarm and exchange must always be in the same place and on the same key.
9. **Readable structure and warm material are both required.** Against the Storm proved in public that players will not trade character for cleanliness, nor readability for ornament. Design the clean layout first, then dress it in material that belongs to the fiction.
10. **Chrome has a fiction.** Formicarium and documentary (EotU), leather and moss (AtS), board game (Dorfromantik). SimAnt's fiction is a suburban backyard, a natural-history book and a deadpan narrator.
11. **Goals live on the thing they concern.** Dorfromantik prints the demand on the tile. A tutorial lesson or a "red queen is here" objective belongs on the world, with a pointer, not in a checklist window.
12. **The interface grows with the game.** ONI and Against the Storm reveal controls as they become relevant. A new queen on bare ground needs two verbs; the caste triangle can arrive with the first brood, the property map with the first breeders.

Known failure modes to avoid: RimWorld's function-only chrome and layered menus; Dwarf Fortress's scattered placement; ONI's per-colonist grid; Empire of the Ants' markers and ground menus hidden by the crowd; EotU's unexplained group system; Factorio's dense tooltips for newcomers.

---

## 3. SimAnt's eight situations

For each: what applies, what would be a mistake, and what the interface owes the player. "Glance" is always visible, "demand" is one step away, "one gesture" is a single click or key with no menu.

| Situation | Applies | Would be a mistake | Glance | On demand | One gesture |
|---|---|---|---|---|---|
| **Starting and developing a colony** | Growing interface (12); goal on the world (11); EotU's small first nest and Dorfromantik's polish of the first repeated action (digging, placing the queen) | Showing both triangles, population history and the property map to a queen on bare ground; a build menu (SimAnt has none: the ant digs) | Where the queen is, the yellow ant's health, the current lesson or aim pointed at in the world | Why the colony grows (the food, health, eggs loop), caste and egg stages | Dig, put down or lift the queen, become a worker |
| **Controlling the yellow ant** | Verb from target (7); stable slots (8); Factorio's character-in-world model | A third-person radial that the crowd can cover (Empire of the Ants); selection panels for an avatar; modal tool palettes for basic verbs | The yellow ant unmistakably marked in a crowd, its health, what it carries, how many follow it | Its caste and what a different body would offer | Walk, act on target, drop, recruit, release, alarm scent, change body |
| **Exploring the surface** | Edge arrows and pins (4); lens for scent and food (2); minimap as a place to click to travel | A permanent large minimap panel; fog-of-war bookkeeping the original does not have; coordinates | Nest entrances, nearest food, hazards in view, direction home when it is off screen | The whole patch at once with food, both colonies and hazards | Go home, go to marked food, toggle the scent lens |
| **Managing the underground nest** | Cutaway as the one true view (EotU formicarium); icon bubbles over ants and brood (ONI); job-colour lens | ONI-style room designation or EotU tile building, which SimAnt's simulation does not contain; per-ant tables | Queen, brood, food stores, flooding, intruders | Counts by caste and job, egg stages, the red nest once entered | Switch between surface and nest, find the queen, dig |
| **Observing and influencing colony behaviour** | Policy as tactile object (6); trend marks (3); consequence shown in the world (ants visibly change job after a drag) | Three sliders or percentages; a statistics screen as the home of the triangles; graphs open by default | Whether the colony is fed and growing, and whether control is automatic or manual | Both triangles, presets, the history curves, black against red | Open the triangles where the eye already is; pick a preset |
| **Fighting the red colony** | EotU's group stance reduced to SimAnt's recruit and release; Against the Storm's opposed bars as black against red; Factorio's jump to the fight | RTS box selection or unit orders SimAnt does not have; health bars on every ant; a combat log | Size of the following, the fight's balance where it happens, own health, the way to the red queen once known | Soldier share, the caste triangle, losses over time | Recruit 5, 10 or all; release; alarm scent; swap into a soldier |
| **Expanding across the property** | Dorfromantik's board for the yard-and-house map; goals on tiles; Against the Storm's world map as a calm space between settlements; growing interface | A table of 192 patches; a strategy-game ledger; hiding the house and the humans, which are the game's signature image | Which patches are black, red or empty, where the player is, the front line, progress toward eviction | A patch's strength, stored queens, where a queen may be placed | Launch the mating flight, place a queen, move to another colony |
| **Threats and environmental events** | Two classes of interruption (5); alert as travel (4); Timberborn's forecast for rain; in-world telegraphing (shadow of a foot, sound of the mower) before any icon | Modal dialogs in the middle of play; a notification feed; the same weight for a death notice and a rumour | The threat itself in the world, an edge pointer when it is off screen, rain coming | What the hazard does (the natural-history card) | Jump to the threatened place, call followers away, flee into the nest |

What every situation demands in common: the yellow ant findable in under a second; black, red and yellow keeping the meanings the original gave them; the original's deadpan text delivered as voice (a balloon, a caption) rather than as a dialog.

---

## 4. Four interface directions

They differ in composition, interaction model and visual identity. All four keep the original art at integer scale, the three-colour code, the two triangles as triangles, and show no entity IDs, step counters, coordinates or logs.

### 4.1 Antennae

**Concept.** The screen is what the yellow ant senses. One full-bleed view follows the ant across the surface and down through the entrance without a cut; nothing is persistent except a small organic cluster by the ant's corner of the screen (health, load, followers). Holding a key or the right button opens a ring around the ant with its four standing commands always in the same sectors (recruit, release, alarm, change body). The colony is felt, not read: screen-edge wisps of scent point to food, fights and danger, and a single "colony pulse" emblem made of the two triangles breathes in a corner, turns amber when the colony is hungry, and unfolds in place when touched.

* Starting: bare ground, queen, two verbs; the emblem does not exist until the first brood.
* Yellow ant: click to walk and act, ring for the four commands, verb shown at the cursor before the click.
* Surface: edge wisps for off-screen food and home; a held key pulls the camera up to the whole patch and releases back.
* Nest: the same view scrolls underground; thought bubbles over queen and brood carry state.
* Behaviour: the emblem unfolds into the two triangles over the world, which keeps running behind them.
* Fighting: the ring's recruit sector, follower count on the cluster, a red wisp toward the red queen once found.
* Property: the pull-up continues one more step from patch to yard, like climbing out of the grass.
* Threats: the threat's shadow and sound first, then one edge wisp; no pop-up.

**Visual language.** Dark soil and leaf-litter tones at the edges, amber chitin for the active element; rounded, segmented shapes; icons drawn as pixel art on the game's own grid; a rounded humanist type for the few words. The palette is sampled from the original tiles so chrome and world read as one image.

**Main risk.** Hidden depth: a player may never find the triangles or the property step, and edge wisps can be missed. Empire of the Ants shows how a near-empty screen turns into missing indicators.

### 4.2 Formicarium

**Concept.** The game is a glass ant farm on a table, as Empires of the Undergrowth frames its laboratory colony. The composition is fixed: the surface seen from above in the upper part, the nest in cross-section below it, both always live, joined at the entrance, inside one wooden frame. The frame is the interface. Its lower rail carries a short row of physical things: a set of lenses that slide over the glass (scent, jobs, food, danger), and two triangular brass dials for behaviour and caste. The player acts with the yellow ant in whichever pane it is in, and looks with lenses.

* Starting: an almost empty case; rail fittings are added as the colony earns them.
* Yellow ant: direct click in either pane; its four commands are four keys engraved on the rail.
* Surface: the upper pane pans; a lens shows scent trails and food.
* Nest: always visible below, so brood, stores and flooding are seen without switching.
* Behaviour: drag the brass point of a dial; the jobs lens shows ants changing colour by task.
* Fighting: the lower pane can be turned to the red nest; a black-against-red balance is inlaid in the frame top.
* Property: step back from the table to a shelf of cases laid out as the yard and house.
* Threats: a small flag clipped to the frame at the edge nearest the event; clicking it slides the pane there.

**Visual language.** Varnished wood, glass reflections kept faint, brass plates with engraved labels, museum specimen typography (a condensed serif for labels, small capitals). Pixel art sits behind the "glass" untouched; the frame is rendered at high resolution in a restrained palette so it frames rather than competes.

**Main risk.** Two half-height views give each world less room than one, and skeuomorphic wood and brass around low-resolution pixel art can look like a 2010 tablet game. The split must be proven on a 1366 by 768 screen.

### 4.3 Almanac

**Concept.** A backyard year told by a dry narrator. The world is full screen and the interface is paper laid on it at two places only. At the top centre, a slim illustrated band shows the weather to come and the contest of black against red as two opposed growing lines, in the way Against the Storm sets reputation against impatience. At the left edge, events arrive as small illustrated cards in the narrator's voice (rain, the mower, the spider, a death notice, a lesson); a card either expires or, when it is a condition that must be fixed, stays. Clicking a card travels to its subject. Decisions arrive as a choice of cards too: the three presets of each triangle are three cards, with the triangle itself on the back for those who want to drag the point.

* Starting: the first cards are the tutorial lessons, each pointing into the world.
* Yellow ant: direct click; a strip of four command cards at the bottom centre, fixed order.
* Surface: food and hazard cards carry a "go there"; the top band forecasts rain.
* Nest: a card for each standing condition (queen hungry, nest flooding); none when all is well.
* Behaviour: preset cards for one-click policy; flip for the triangle.
* Fighting: the top band's two lines; a standing card for the war with recruit on it.
* Property: the yard and house as a painted board of patches, with goals printed on tiles as in Dorfromantik.
* Threats: one card, one sound, free pause; never a dialog over the centre.

**Visual language.** Seed-packet and garden-almanac paper: cream stock, two-colour print with misregistration, woodcut-style spot illustrations, a slab serif for titles and a typewriter face for the narrator. The pixel world is the "photograph"; the paper never imitates pixels.

**Main risk.** The card column is one bad afternoon away from being a notification feed, and paper beside pixel art may read as two games. Strict caps (three cards at most, one voice) are part of the design, not a detail.

### 4.4 Cartridge

**Concept.** The interface Maxis would have drawn with today's screens and the same pixels. All chrome is pixel art on the world's own grid and scale, so the interface and the game are visibly the same object. The model is Factorio's: a character in the world, a fixed shortcut bar at the bottom centre whose slots never move, a small minimap with alert pips that jump the view, pins with edge arrows, and one held key that overlays labels on the world. The two triangles are two chunky pixel widgets that pop up from their slots and are driven by mouse or by keys.

* Starting: a bar with two slots; slots appear as lessons unlock them.
* Yellow ant: keyboard and mouse equal; every command has a slot, a key and a pixel icon.
* Surface: minimap click to travel; pins for food with edge arrows.
* Nest: a slot toggles surface and nest; a second, small live inset of the other world can be pinned.
* Behaviour: triangle widgets from the bar; presets on number keys while a widget is open.
* Fighting: recruit sizes on adjacent slots; a two-colour pixel bar over the minimap for black against red.
* Property: the yard map in the original's pixel style, full screen, patch by patch.
* Threats: a pip on the minimap, a blinking slot, a jingle; the pip is the way there.

**Visual language.** The original palette extended with a few darker frame tones; bevelled pixel frames; a purpose-drawn bitmap type in two sizes that is legible at every integer scale; chunky icons redrawn from the original's own. Animation is frame-stepped like the game's.

**Main risk.** It can read as nostalgic rather than modern, and a bar plus a minimap plus widgets is the nearest of the four to the rejected interface. It needs the strictest budget of persistent elements, and bitmap text must be proven legible at 1080p and 4K.

### 4.5 Side by side

| | Antennae | Formicarium | Almanac | Cartridge |
|---|---|---|---|---|
| Composition | One following view, near-empty screen | Fixed two-pane case in a frame | Full world, paper at top band and left edge | Full world, bottom bar and minimap |
| Interaction | Ring at the ant, edge wisps | Lenses and dials on a rail | Cards that inform, travel and decide | Slots, keys, pins |
| Identity | Organic, soil and chitin | Museum wood, glass, brass | Printed garden almanac, narrator | Pixel chrome on the game's grid |
| Colony policy | Emblem unfolds in place | Brass dials always in reach | Preset cards, triangle on the back | Pop-up pixel widgets |
| Best at | Feel of being the ant | Understanding the colony | Events, humour, the Full Game | Speed and precision |
| Borrowed mostly from | Empire of the Ants, Dorfromantik | Empires of the Undergrowth, ONI | Against the Storm, Timberborn | Factorio |

---

## 5. Relation to the earlier directions

`player-experience.md` section 7 briefed Ant Farm, Six Legs, Backyard and Observatory before this study. Antennae shares Six Legs' following view but replaces verb chips with a fixed ring and scent wisps. Formicarium shares Ant Farm's cutaway but moves management out of permanent margins into a frame rail and lenses. Almanac and Cartridge have no predecessor there. Observatory, with every view and instrument open at once, is the pattern this study argues against (lessons 1 and 9).

## 6. Not verified

* **Game UI Database.** No entry for any studied game could be found or read through search; nothing here rests on it.
* **Exact screen positions** for Empires of the Undergrowth, Factorio and current Oxygen Not Included; the two ONI guides read disagree on corners.
* **ONI's notification list and red/yellow alert**, **Factorio's alt mode and material look**, **RimWorld's envelopes and colonist bar**, **Against the Storm's reputation and impatience bars**, **Timberborn's wooden chrome**: from memory only.
* **Typography** of every game: no source read names a typeface or type rule.
* **PC Gamer reviews** (Empires of the Undergrowth, Empire of the Ants, Dwarf Fortress), **the Hooded Horse wiki**, **the Klei forum threads** and **the IndieDB mirrors** could not be read in full; their content is cited from search summaries only.
* **Empires of the Undergrowth criticism** rests on an automated review aggregate and one forum thread; no professional critique of its interface was found.
* **SimAnt lenses.** Whether the engine's observations expose scent, job and danger per tile in the form the lens ideas need has not been checked against `docs/engine.md`.
