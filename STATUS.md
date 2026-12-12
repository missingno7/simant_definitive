# Project status

Covers both repositories: `simant_recon` (reconstruction, specification, oracle) and
`simant_definitive` (this implementation). Updated by the supervising session when
verified work lands. Counts for the reconstruction are not repeated here: its generated
pages are authoritative (`simant_recon/docs/status.md`, `docs/progress.md`).

Last update: 2026-12-12.

## Verified today

| Check | Result |
|---|---|
| `simant_recon` gate (`python tools/validate.py`) at `39789da2` | PASS: 1,639 of 1,644 game functions byte-exact, 53 code generation rules reproduced, reconstruction tests OK (13 skipped: opt-in live DOS runs) |
| Semantic export (`python tools/export.py`) | 14 topics, 1,734 functions, 978 globals |
| `simant_definitive` `python tools/check.py` | 37 of 37 tests pass under GCC 12.2 (with SDL3), 34 of 34 under MSVC 19.50 (application skipped: the SDL3 SDK on this machine is a MinGW package), with the original game files and the vector package |
| Live comparison with the original machine code (`tests/oracle/sim_compare.py`) | 4,980 calls of 400 functions, all bindings, returns, outputs and clock reads equal; three one-constant mutations detected |
| Whole games (`oracle/compare.py`, `test_scenarios`) | all eight `logical-v2` Quick Game scenarios: 3,700 snapshots of the whole semantic state identical to the original after every simulation step (speeds Slow to Ultra, pause, view and tile commands, yard view); a mutated random draw is reported at step 10 with the element |
| Whole games against the original's captures (`oracle/compare.py` in `tools/check.py`, the 41 scenarios of the pinned package) | all 31,008 steps identical, among them a Full Game won without cheats in 8,385 steps (red eliminated, 25 house colonies, payoff, score 3,712,990, chooser), the player's transfer to another colony when the queen dies, spider control, the Experimental submenus, Yard queen placement, weights, health warnings and all 28 cheats; also Tutorial, Quick, Full and Experimental games, rain, mower, spider, ant lions, caterpillar, raids, mating flight, founding, the house, colony loss, death and rebirth, victory and the end-of-game chooser, six cases that save and reload; a changed swarm limit is reported at step 2,154 of the Full House game, and a house eviction threshold lowered by one at step 8,097 of the Full Game victory |
| Recorded original calls (`test_vectors`, package 1.1) | all 2,593 calls of all 361 functions pass; three one-constant mutations detected |

The verification package is pinned in `recon.lock.json` (reconstruction revision `39789da2`: 14 export topics, 2,593 function vectors, 41 scenarios with 31,008 steps):
`python tools/check.py` refuses a package that is not the pinned one. It is built and
verified in `simant_recon` with `python tools/handoff.py`.

## Implementation (simant_definitive)

581 distinct original functions are marked as implemented by their canonical names.

| Subsystem | Implemented | Verified against the original |
|---|---|---|
| 16-bit integer model (`simant/num.hpp`) | yes | 89,217 results of 1,134 probes compiled by the original compiler agree; 18,608 excluded inputs raise `Fault` (`tests/core/num_compiler.md`) |
| S and R random generators | yes | every recorded draw of the function vectors (request and result) through the functions that draw |
| Resource reader (`resources/`) | yes | all 840 records of the three databases, the four fonts and the configuration file equal the reconstruction's independent decoder (decoded form, digest per record); three records without a known schema are kept opaque |
| State model and binding table (`simant/game.hpp`, `simant/binding.hpp`) | 544 canonical names bound | every element readable and writable through its binding (`test_binding`) |
| World generation: `NewGame` for the four game types, `RandYard`, `RandWorld` and their call trees | yes | 61 calls executed side by side with the original machine code from the same state: all 270 bindings and both generator states equal afterwards (`tests/oracle/worldgen_compare.py`; a one-constant mutation is detected) |
| Simulation functions: life tiles, ant lists, digging, counts, pheromones, both nests, surface ants and the red initiator, strategy, yard, yard creatures, the player ant, spider, tutorial, and the logical side of the presentation calls they make (pause, messages, dialogs with waits, redraw draws) | every function of the 17 simulation files, with real callees throughout; presentation and platform services are inputs supplied by the caller | side by side with the original machine code from the same state: 3,392 calls of 296 functions, 6,236 of 6,275 original basic blocks executed; the 39 not executed are listed per function with the condition that excludes them |
| Vector runner (`oracle/`) | adapters for all 361 functions of the package | 2,593 recorded calls pass. The recorded calls found defects the live comparison had missed: `StartMigrate` and `FootFall` reading past a table into its neighbour, an unbound table in the red nest fight, three startup functions that were missing (`AddRedAnts`, `GrabMap`, `GenerateTutorial`), and presentation calls dropped or nested wrongly in some thirty places; earlier, its first run found two defects the live comparison had missed (calls with y = -1 that address the preceding column), fixed with regression tests |
| Session and game loop (`simant/session.hpp`): Quick Game startup, the outer pass in the original's order under the `logical-v2` clock, the commands the eight scenarios use (new game, speed, pause, view plane, tile and yard commands), window visibility as explicit state | for a fresh Quick Game without sound; other game types, modal transitions and yard modes other than 0 stop with an error | 3,700 whole-state snapshots identical to the original; the replay program reads only the scenario's inputs, the comparator alone opens the capture |
| Save and load in the original format (`simant/persistence.hpp`): all 307 records (48,386 bytes) as byte buffers, the pre-load and post-load initialisation, `session.save` and `session.load` | yes; unchecked fields that would index outside a table raise a named `Fault` | side by side with the original's `SaveGame` and `LoadGame`: 28 cases (all four game types, fresh and advanced worlds, a full surface list, short reads, trailing bytes), identical bytes written and all 530 bindings and draws equal after loading; four save files written by the original in real sessions load and re-save with only the fields the loader recomputes changed; a Quick Game saved before its first step and loaded into a fresh game continues identically for 400 steps; a one-byte offset mutation is detected by all three checks |
| Player commands as semantic inputs to the session (38 of the catalogue's 132): the player ant (walk, dig, pick up, drop, attack, request food, stop, centre, recruit, release, alarm, exchange, queen actions, health warnings), the spider, the yard (select and transfer patch, relocation after death, mating flight, queen placement) and the Experimental tools | yes; logical parameters only (tiles, patches, counts), pixel hit tests are left to the presentation layer | each handler side by side with the original machine code in available and unavailable states (723 further calls of 41 handler functions; per-command block coverage in the worker report); the relocation after death takes the selected patch as an input and has no cancel, as in the original |
| Scenes (`simant/scene.hpp`): what the Edit, Map and Yard views show for a game state, as ordered draw lists of resource identities, colours and logical positions; ribbon texts and speech balloons. The application draws from these; it does not replay the DOS program's blits or windows | Edit (terrain, scents, every life value, player, spider), Map modes 1..8, Yard modes 0..3, for the colour VGA profile | side by side with the original's drawing routines, their pixel services intercepted: 676 cases, 315,077 ordered draw entries equal; `DoCalcTile` 50 of 52 blocks (the other two need an invalid plane); a wrong colour table entry is detected at the first draw |
| The four game types and the rest of the command surface (82 further catalogue entries): new game and cancel from the chooser, at the end of a game and during one; speed, pause and options; behaviour and caste controls with presets; opening, closing, ordering and zooming the logical windows; planes, scents, yard modes, centring, scrolling and the focus commands; score, population, help, history and information cards; 23 cheat sequences and the Map's add and remove icons; the end-of-game, choice and save-decision dialogs | yes; the four `debug.*` commands (DOS memory statistics) are machine artifacts and are not implemented; About and help page contents are presentation | each handler side by side with the original machine code; startup of every game type from the chooser through its first passes with the original running its own chooser, generation, draw hooks and outer loop (Tutorial through pass 10 with its first timed picture); a wrong Map width is detected |
| Renderer (`render/`, no SDL): draws a scene list with the decoded original artwork, palette and font into an RGBA buffer, integer-scaled | Edit, Map and Yard lists, ribbons, balloons | headless tests against pixels decoded at test time; two renders identical |
| Application (`app/`, SDL3): the whole game. A chooser for Tutorial, Quick, Full and Experimental games and Load; resizable Edit view with an inset Map, the Yard, both nests; menus for player, Yard, Experimental, colony, history, information, help, options and cheat commands; timed picture dialogs and the 56 tutorial lessons; end-of-game score and return to the chooser; eight save slots in the original format; sound. Runs unattended with `--script`, `--frames`, `--cadence`, `--dump-frame`, `--snapshot`, `--saves`, `--no-audio`, `--dump-audio` (the mixed sound as a WAV file); `python tools/screens.py DIR` writes 55 screens for review | the Edit, Map, Yard, House, History, Behavior and Caste windows are composed from the original's window definitions and control bitmaps, placed by our own layout; help callouts sit over the window they explain; the pull-down menus (File, Window, View, Options, Speed), information cards, pop-up definitions, inspection, population, status, messages, the Experimental and scent menus, the player's context menu and the file dialogs come from the original's menu and window resources, with application-only shortcuts grouped apart under More; the chooser and end screens are the original pictures in our own frame; menu and dialog text uses the PC's 8x14 ROM font, read from a file outside the game data (owner question 4); no text field (the save slots have fixed names, so the original's file name entry and its five warning sounds are excluded); nobody has played it or listened to it yet | all 41 scenarios (31,008 steps) played through the application at two frame cadences equal the replay and the original's captures; the four game types start from the chooser; a Quick Game won and lost restarts; save, load and continue from disk; all 56 tutorial lessons in sequence in one scripted game (1,288 passes); sound while a dialog waits is played once and the audio dump is identical at different cadences, with two dispatch-order mutations detected by the worker; 125 of the 132 catalogue commands are bound to a control, 7 DOS-only ones excluded by a test; every run uses the dummy video and audio drivers |
| Sound: the core emits the original's sound and song requests in order (176 of the audio model's 181 request sites; the other five are in the text field editor, which has no native input path) and keeps the logical playback state; `audio/` (no SDL) mixes the recorded samples into PCM deterministically; the application plays it through SDL3 (`--no-audio` to disable) | the parallel-port DAC mode only, which plays recorded samples for every instrument; PC speaker, Tandy, AdLib and MT-32 modes are not rendered (they need synthesis or chip emulation) | request order against the recorded function vectors; first sound hits of all 31 scenarios (193) against the original's hit logs; mixer determinism across buffer sizes; all 31 scenarios unchanged with sound on. Nobody has listened to it yet |

Conditions where the code stops with `Fault` because the source does not settle the
original's behaviour are listed under "Questions with the reconstruction".

## Reconstruction (simant_recon)

Published since the reimplementation started, each with a verifier in the gate:

| Artifact | Content |
|---|---|
| Function vectors (`python -m oracle vectors`) | 2,593 single calls of 361 functions recorded from the original, 6,871 of 6,909 basic blocks |
| Coverage matrix (`python tools/coverage.py`) | 2,080 behaviour rows: 1,554 executed exactly by a scenario, 521 not executed by any, each with a reason (`tools/scenario_gaps.py` ranks them) |
| Game-level profile `logical-v2` | one logical clock, explicit seeds, commands at pass boundaries; 41 scenarios whose 31,008 snapshots are identical on the original, a repeat and the canonical DOS build, including a Full Game won |
| Command catalogue | 132 operations, 107 parameters with cited bounds |
| Edge cases and host-dependent values (`contracts.edge_cases`) | 22 records, each reachable with a rule or excluded, with a case on the original |
| Globals | 1,345, including 367 file-level objects the symbol registry does not hold |
| Portable state | every snapshot element classified; a checkpoint draft that is deliberately not resumable yet |
| Content catalogue | 552 logical items for all 840 resource records |
| Audio model | 181 request sites, 56 effects, 33 songs; the song state the simulation reads |
| Integer views | 21 of 349 conflicting declaration views carry behaviour, each with a case |
| Event queue, Experimental tools, yard tables, `DoCalcTile`, `DrawBalloons` | closed or classified |

## Work queue

The owner's direction of 2026-12-12 (AGENTS.md "What we are building", decision D6) sets six
phases. The simulation foundation is verified as the tables above say; the application of
the rows above is the working reference frontend, not the product.

| Phase | Content | State |
|---|---|---|
| 1 | Audit against the reconstruction: a generated inventory of mechanics, player actions, modes, inspection, statistics, tutorial and educational content, notifications and decisions, persistence, Experimental tools and presentation-dependent simulation behaviour, each classed 1-4 with its implementation and verification state; gaps resolved | `audit` running |
| 2 | Presentation-independent interface of `core/`; the whole game playable without SDL; tests that frontend, cadence, resolution and layout cannot change results | `semantic-api` running |
| 3 | The player's tasks, information needs and decisions, studied independently of the original's windows | Done: [docs/design/player-experience.md](docs/design/player-experience.md), written by an independent agent: tasks mapped to all 132 commands, ten principles checkable on a screenshot, four directions (Ant Farm, Six Legs, Backyard, Observatory) each for mouse and touch, 31 screens as moments of real play |
| 4 | Several substantially different design directions as functional prototypes with real data and assets; presentation technology evaluated | prototype kit (`design-kit`) running; directions follow phase 3 |
| 5 | Screenshots of every state at several resolutions; independent visual review; iteration; selection on results | after the prototypes |
| 6 | The selected design implemented (high-DPI, resizable, fullscreen, world zoom and UI scale independent), all functionality verified through it | after selection |

**Also running**
- `soak`: random play with admitted commands, invariants after every pass, GCC against MSVC.
- `recon-scenarios-3` (reconstruction): the 521 behaviour rows no scenario executes,
  starting with the 48 that have no known path.

**Next in this repository**
- A resumable save of our own (the original format does not carry the random generators
  or clocks); whether players need it is part of phase 3.

**Next in the reconstruction**
10. File-static state missing from the export's globals (history graph slots and colours,
    control display flags, information card history, `combatLevel`, `combatOdds`); the
    core binds them by source-qualified names with addresses kept in a test driver.
11. Resumable portable checkpoint; format reference discrepancies found by the resource
    reader; a canonical name for the C runtime generator state (`DGROUP:7BBE`); adjacency
    findings E01-E04; the 20 saved bytes of `HistGraphColors` that no known code reads.

**Historical debt not needed here**
Five non-exact functions as byte matches, 11 steering constructs, storage owners, layout,
the linker.

## Questions with the reconstruction

Settled by the reconstruction (`contracts.edge_cases` in the export, `6cd6f911`) and
implemented here, each with cases against the original machine code (67 in all): ant modes
226 and 234 written by the QEEN cheat; edge smoothing with a negative row; an ant lion pit
on the map border; foot rows 64..127, which read the neighbouring tables; the spider
leaving the map with the house terrain; an Experimental death with no replacement ant; the
eating dialog's redraws; slot 1000 of the surface list across loads; the transfer after
the player's death. The simulation generator at zero still stops (owner question below).
The eight conditions the game cannot produce keep their stop, named by record id.

Open:

* Implemented from the reconstruction's records, each with cases against the original:
  `main`'s yard refresh stamp (decision D5; compared with the original's `main` in yard
  mode 3 across a due and a not-due pass, and kept across new games and loads); the queen
  cheats at the nest's right edge, whose writes land in the neighbouring tables; inspection
  with the Yard selected, where the activity label is unavailable because the original
  reads memory the game does not own. `GetSM` with an invalid scent keeps its stop.
* The command catalogue is accounted for by a test: 122 of 132 commands map to a session
  command, 10 are excluded with a reason (quit, the five file-picker steps, four DOS
  diagnostics). The table is `oracle/catalogue.cpp`.

* Every stop in the core is inventoried in `docs/stops.md` (generated by `tools/stops.py`
  from tags beside each stop; `tools/check.py` fails on an untagged stop or an unknown
  record): 154 sites, of which 133 guard invalid input, 14 belong to nine records the
  reconstruction excluded, 4 are missing host inputs and 3 are not implemented. All three
  are the zero-seed case of owner question 1 (`InitSow`, `GetOutB`, `GetOutR`).

* **A compiler defect to know about.** MSVC 19.50 (Debug and Release) can skip storing the
  result of a conditional expression when one arm constructs one of our integer types from
  a literal and the other arm is selected at run time; the standard defines the value and
  GCC is right. It gave the Yard toggle an uninitialised value and made the map's scent
  colours wrong under MSVC (204 instead of 17 or 23), which no test covered. No simulation
  value differed: both compilers agree on the function vectors, the 41 scenarios and the
  live comparisons before and after. `tools/check.py` and a test now reject the shape in
  source (22 sites rewritten; conditionals with two literal arms are unaffected), and the
  scene tests cover the scent map modes.

## Worker environment

GPT-6.3 Astra is the default worker model; GPT-6.1 Sol is the fallback and GPT-6 Luna
takes mechanical work. Every worker runs in its own Codex worktree and leaves its changes
uncommitted; the supervising session reviews, verifies and publishes.

## Open questions for the owner

1. **A patch seed of zero hangs the original.** `RandYard` draws 192 patch seeds from the
   C runtime generator; a seed of 0 leaves the simulation generator at 0 for good (it only
   ever returns 0), and `InitSow` then searches for a free tile forever. Observed on the
   original with runtime seed 30069, where the start patch gets seed 0. About 0.6% of
   yards contain such a patch (192 patches, 1 in 32,768 each). The implementation
   currently raises `Fault` when the search state repeats. Options: (a) keep the hang's
   equivalent, an error (not acceptable in a product); (b) replace a zero patch seed by a
   fixed non-zero one at generation; (c) redraw the seed. The same zero state also makes
   a nest ant looking for an exit recurse without end in the original (`GetOutB`/`GetOutR`
   with no hole in its column), which a non-zero seed avoids as well. Recommendation: (b), with seed
   1: it changes nothing the original could play, costs no extra random draw, and so keeps
   every other patch identical to the original. Not blocking; nothing depends on it yet.

2. **Game timing with sound on.** In the original a few waits depend on the sound driver:
   with sound enabled the end-of-game dialog and the payoff animation wait for a song to
   finish before the next step, and fights and births can wait for an effect, so the same
   game takes different random draws at different moments with sound on and off (the
   reconstruction keeps separate reference captures for both). The reimplementation has
   one timeline, the sound-off one that every comparison uses, and sound never changes
   game state: the song still plays, but the game does not wait for it. Options: (a) keep
   one timeline, sound-off (current); (b) one timeline, sound-on, which needs the logical
   audio model to drive waits and a second set of captures to verify against; (c) both,
   selected by the sound option as in the original, which makes turning sound off change
   the course of a game. Recommendation: (a). It is deterministic, verified on 31 whole
   games, and the differences in (b) are the lengths of a few pauses, not rules. Not
   blocking.

3. **Which sound hardware the game should sound like.** The original plays through one of
   several devices chosen at setup: PC speaker, Tandy, AdLib, Sound Blaster, Roland MT-32
   and a parallel-port DAC, and its music sounds different on each. The reimplementation
   renders the parallel-port DAC mode, because that mode plays the game's recorded samples
   for every instrument and needs nothing but the original data; the result is exact and
   deterministic. Most players of 1991 heard AdLib or Sound Blaster. Rendering those needs
   an FM synthesis (OPL2) emulator, a third-party component or a substantial one of our
   own, and MT-32 needs the Roland ROMs or a stand-in. Options: (a) the DAC mode only
   (current); (b) add AdLib/Sound Blaster through an OPL2 emulator as a second selectable
   device; (c) also MT-32. Recommendation: (a) now, (b) once you have listened to the two
   recordings (`--dump-audio`) and can say whether the DAC rendering is the sound you
   want; (c) not planned. Not blocking.

4. *(Decided, decision D7.)* The view's effects on the simulation stay as explicit logical
   state with the reference scheduling; the renderer is passive; rules and historical
   artifacts are kept apart in the implementation; the interface design is not
   constrained by it.

5. **Is a touch tablet a release target, or only a design constraint?** Every direction is
   specified for touch. If a tablet release is intended, the directions that put controls
   on the world (Six Legs, Backyard) are the stronger bases and the instrument desk
   (Observatory) the weakest. Recommendation: judge the prototypes on desktop first and
   treat touch as pass or fail. Not blocking.
6. **Ant chatter on by default?** The speech balloons carry much of the game's humour; the
   original ships with the "Silly" option off, and the option changes which random draws
   a game takes (original behaviour either way). Recommendation: offer it on the new-game
   screen, default on. Not blocking.

Product choices from the research taken as ordinary design decisions (say if you disagree):
the 56 tutorial lessons keep their sequence, goals and completion conditions, and their
wording is adapted to the new controls in the original's voice; eating, the spider's and
ant lion's defeat, transfers and notices become ambient and logged, while the player's
death, a forced colony choice and the end of a game stay short interruptions (the
original's "Events" option keeps every picture for players who want it); the typed cheats
stay typed secrets and are listed on one page of the encyclopedia that also triggers them;
saves are named, unlimited and resumable in our own format, with original `.ANT` files
still loadable.
