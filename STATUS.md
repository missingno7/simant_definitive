# Project status

Covers both repositories: `simant_recon` (reconstruction, specification, oracle) and
`simant_definitive` (this implementation). Updated by the supervising session when
verified work lands. Counts for the reconstruction are not repeated here: its generated
pages are authoritative (`simant_recon/docs/status.md`, `docs/progress.md`).

Last update: 2026-12-13.

## Verified today

| Check | Result |
|---|---|
| `simant_recon` gate (`python tools/validate.py`) at `533ee404` | PASS as reported by the reconstruction supervisor |
| Semantic export (`python tools/export.py`) | 14 topics, 1,734 functions, 1,345 globals |
| `simant_definitive` `python tools/check.py` | All 46 tests pass under GCC 12.2 with SDL3, original game files and the pinned package. The check validates the stops page, the inventory and the effect tags. MSVC 19.50 Release passed the focused surface and persistence tests and all three new headless scenarios. |
| The game without a frontend (`test_headless`, `tests/headless.cpp`) | a driver that uses only the public interface (catalogue, availability, requests, observation) replays all 83 scenarios, 43,427 steps, identically to the original's captures |
| Passive observation (`tests/core/test_observe.cpp`) | every query, scene and inspection, in any order and number, leaves the snapshot bytes, both generators and the logical audio state unchanged |
| Random play (`tests/soak.py`) | GCC 12.2 and MSVC 19.50 matched all 2,000 game digests from seed 41. Of those games, 1,976 completed 1,000 passes. All 24 stops were `DoAntSimA.queen-machine-bytes` when the round-trip check tried to save through a changed descriptor. See [random play](docs/architecture.md#random-play). |
| Audio boundary (`test_audio_boundary`, `docs/audio.md`, decisions D9, D10) | digest, logical time and both generators identical after every pass with no backend, the DAC backend, zero-length and very long assets, music and effects off or toggled, and a backend with its own random source; the core cannot include the backend |
| Native frontend (`game/`, `tools/game_shots.py`) | 14 of 18 designed views on a live game, 100 screenshots at five sizes; independent review of the real screenshots: ready after fixes (text baseline defect, placeholder glyphs, crowding at 1280x720); third run in progress |
| Scene and persistence comparisons with the original (`scene_compare.py`, `persistence_compare.py`) | 523 Edit, 45 Map and 113 Yard cases pass, including detection of a deliberate palette mutation. All 33 persistence comparisons pass |
| Live comparison with the original machine code (`tests/oracle/sim_compare.py`) | 5,015 cases across 400 functions, including 19 new displaced-coordinate cases. All bindings, returns, outputs and clock reads equal |
| Whole games (`oracle/compare.py`, `test_scenarios`) | all eight `logical-v2` Quick Game scenarios: 3,700 snapshots of the whole semantic state identical to the original after every simulation step (speeds Slow to Ultra, pause, view and tile commands, yard view); a mutated random draw is reported at step 10 with the element |
| Whole games against the original's captures (`oracle/compare.py` in `tools/check.py`, the 83 scenarios of the pinned package) | all 43,427 steps identical, including the three live queen cases and a Full Game won without cheats in 8,385 steps (red eliminated, 25 house colonies, payoff, score 3,712,990, chooser), the player's transfer to another colony when the queen dies, spider control, the Experimental submenus, Yard queen placement, weights, health warnings and all 28 cheats; also Tutorial, Quick, Full and Experimental games, rain, mower, spider, ant lions, caterpillar, raids, mating flight, founding, the house, colony loss, death and rebirth, victory and the end-of-game chooser, ten cases that save and reload; a changed swarm limit is reported at step 2,154 of the Full House game, and a house eviction threshold lowered by one at step 8,097 of the Full Game victory |
| Recorded original calls (`test_vectors`, package 1.1) | all 2,593 calls of all 361 functions pass; three one-constant mutations detected |

The verification package is pinned in `recon.lock.json` (reconstruction revision `c7c0c211`: 14 export topics, 2,593 function vectors, 83 scenarios with 43,427 steps):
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
| Save and load in the original format (`simant/persistence.hpp`): all 307 records (48,386 bytes) as byte buffers, the pre-load and post-load initialisation, `session.save` and `session.load` | yes for intact record descriptors. A transfer through a changed descriptor raises `DoAntSimA.queen-machine-bytes` | side by side with the original's `SaveGame` and `LoadGame`: 33 cases (all four game types, fresh and advanced worlds, a full surface list, displaced coordinates, short reads, trailing bytes), identical bytes written and all 545 bindings and draws equal after loading; four save files written by the original in real sessions load and re-save with only the fields the loader recomputes changed; a Quick Game saved before its first step and loaded into a fresh game continues identically for 400 steps; a one-byte offset mutation is detected by all three checks |
| Player commands as semantic inputs to the session (38 of the catalogue's 132): the player ant (walk, dig, pick up, drop, attack, request food, stop, centre, recruit, release, alarm, exchange, queen actions, health warnings), the spider, the yard (select and transfer patch, relocation after death, mating flight, queen placement) and the Experimental tools | yes; logical parameters only (tiles, patches, counts), pixel hit tests are left to the presentation layer | each handler side by side with the original machine code in available and unavailable states (723 further calls of 41 handler functions; per-command block coverage in the worker report); the relocation after death takes the selected patch as an input and has no cancel, as in the original |
| Scenes (`simant/scene.hpp`): what the Edit, Map and Yard views show for a game state, as ordered draw lists of resource identities, colours and logical positions; ribbon texts and speech balloons. The application draws from these; it does not replay the DOS program's blits or windows | Edit (terrain, scents, every life value, player, spider), Map modes 1..8, Yard modes 0..3, for the colour VGA profile | side by side with the original's drawing routines, their pixel services intercepted: 676 cases, 315,077 ordered draw entries equal; `DoCalcTile` 50 of 52 blocks (the other two need an invalid plane); a wrong colour table entry is detected at the first draw |
| The four game types and the rest of the command surface (82 further catalogue entries): new game and cancel from the chooser, at the end of a game and during one; speed, pause and options; behaviour and caste controls with presets; opening, closing, ordering and zooming the logical windows; planes, scents, yard modes, centring, scrolling and the focus commands; score, population, help, history and information cards; 23 cheat sequences and the Map's add and remove icons; the end-of-game, choice and save-decision dialogs | yes; the four `debug.*` commands (DOS memory statistics) are machine artifacts and are not implemented; About and help page contents are presentation | each handler side by side with the original machine code; startup of every game type from the chooser through its first passes with the original running its own chooser, generation, draw hooks and outer loop (Tutorial through pass 10 with its first timed picture); a wrong Map width is detected |
| Renderer (`render/`, no SDL): draws a scene list with the decoded original artwork, palette and font into an RGBA buffer, integer-scaled | Edit, Map and Yard lists, ribbons, balloons | headless tests against pixels decoded at test time; two renders identical |
| Application (`app/`, SDL3): the whole game. A chooser for Tutorial, Quick, Full and Experimental games and Load; resizable Edit view with an inset Map, the Yard, both nests; menus for player, Yard, Experimental, colony, history, information, help, options and cheat commands; timed picture dialogs and the 56 tutorial lessons; end-of-game score and return to the chooser; eight save slots in the original format; sound. Runs unattended with `--script`, `--frames`, `--cadence`, `--dump-frame`, `--snapshot`, `--saves`, `--no-audio`, `--dump-audio` (the mixed sound as a WAV file); `python tools/screens.py DIR` writes 55 screens for review | the Edit, Map, Yard, House, History, Behavior and Caste windows are composed from the original's window definitions and control bitmaps, placed by our own layout; help callouts sit over the window they explain; the pull-down menus (File, Window, View, Options, Speed), information cards, pop-up definitions, inspection, population, status, messages, the Experimental and scent menus, the player's context menu and the file dialogs come from the original's menu and window resources, with application-only shortcuts grouped apart under More; the chooser and end screens are the original pictures in our own frame; menu and dialog text uses the PC's 8x14 ROM font, read from a file outside the game data (owner question 4); no text field (the save slots have fixed names, so the original's file name entry and its five warning sounds are excluded); nobody has played it or listened to it yet | all 83 scenarios (43,427 steps) played through the application at two frame cadences equal the replay and the original's captures; the four game types start from the chooser; a Quick Game won and lost restarts; save, load and continue from disk; all 56 tutorial lessons in sequence in one scripted game (1,288 passes); sound while a dialog waits is played once and the audio dump is identical at different cadences, with two dispatch-order mutations detected by the worker; 125 of the 132 catalogue commands are bound to a control, 7 DOS-only ones excluded by a test; every run uses the dummy video and audio drivers |
| Sound: the core emits the original's sound and song requests in order (176 of the audio model's 181 request sites; the other five are in the text field editor, which has no native input path) and keeps the logical playback state; `audio/` (no SDL) mixes the recorded samples into PCM deterministically; the application plays it through SDL3 (`--no-audio` to disable) | the parallel-port DAC mode only, which plays recorded samples for every instrument; PC speaker, Tandy, AdLib and MT-32 modes are not rendered (they need synthesis or chip emulation) | request order against the recorded function vectors; first sound hits of all 83 scenarios (458) against the original's hit logs; mixer determinism across buffer sizes; all 83 scenarios unchanged with sound on. Nobody has listened to it yet |

Conditions where the code stops with `Fault` because the source does not settle the
original's behaviour are listed under "Questions with the reconstruction".

## Reconstruction (simant_recon)

Published since the reimplementation started, each with a verifier in the gate:

| Artifact | Content |
|---|---|
| Function vectors (`python -m oracle vectors`) | 2,593 single calls of 361 functions recorded from the original, 6,871 of 6,909 basic blocks |
| Coverage matrix (`python tools/coverage.py`) | 2,080 behaviour rows: 1,732 executed exactly by a scenario, 300 not executed and 48 excluded (`tools/scenario_gaps.py` ranks them) |
| Game-level profile `logical-v2` | one logical clock, explicit seeds, commands at pass boundaries; 83 scenarios whose 43,427 snapshots are identical on the original, a repeat and the canonical DOS build, including a Full Game won |
| Command catalogue | 132 operations, 107 parameters with cited bounds |
| Edge cases and host-dependent values (`contracts.edge_cases`) | 22 records, each reachable with a rule or excluded, with a case on the original |
| Globals | 1,345, including 367 file-level objects the symbol registry does not hold |
| Portable state | every snapshot element classified; a checkpoint draft that is deliberately not resumable yet |
| Content catalogue | 552 logical items for all 840 resource records |
| Audio model | 181 request sites, 56 effects, 33 songs; the song state the simulation reads |
| Integer views | 21 of 349 conflicting declaration views carry behaviour, each with a case |
| Event queue, Experimental tools, yard tables, `DoCalcTile`, `DrawBalloons` | closed or classified |

## Layers

State of each layer against decision D21. R researched, D documented, I implemented,
V independently verified, C complete (every D21 criterion met). A letter appears only
when it holds for the whole layer; the last column is what closure still needs.

| Layer | State | Open before it can be closed |
|---|---|---|
| Simulation and rules | R D I V for the DOS rules (5,015 function cases, 43,427 scenario steps identical). Product rules: implemented as 23 named policies, causal verification in progress (D20) | Each policy's first divergence and test; the exact DOS anchor as a permanent test; isolation-only switches removed; rule interactions |
| Game lifecycle, commands and decisions | R D for the original (catalogue, admission, inventory). Implemented only inside the DOS reference library, gated on windows | Semantic commands by subject with shared validation and reasons; pending decisions as values; tutorial lessons without historical windows (work queue step 4) |
| Entity identities and semantic world observation | Lifecycle evidence being researched in the reconstruction; partial observation implemented with original integer types | Identity rules per operation from the evidence; transition records; layered observation; typed events (steps 4 and 5) |
| Persistence | R D I V for the DOS format (33 comparison cases). No native format | Portable-state classification (in research); native format with exact continuation; legacy import; malformed-save tests (step 6) |
| Asset decoding and semantic artwork | Decoding R D I V (resources, Windows Help). Semantic artwork catalogue being researched in the reconstruction | Catalogue landed and verified pixel for pixel; asset layer free of the reference library (step 7) |
| Rendering, animation and cameras | Software renderer I V against the original's scenes; tied to DOS draw lists. Architecture evaluation in progress ([docs/rendering.md](docs/rendering.md) when it lands) | Deferred until the engine contract is complete (D16, D19) |
| Audio | R D I V (semantic boundary, D10; backend cannot change results) | Off the reference library (step 7); bark rhythm on the simulation clock |
| User interface and input | Working prototype (`game/`), paused (D16) | Engine contract complete, API review, technology reassessment (step 10) |
| Historical reference and verification | R D I V; DOS session isolated in `simant_reference` and `oracle/` | Product no longer links it (step 7); pin moved to the reconstruction revision that carries the cross-edition findings |

## Convergence (D23)

The DOS reference is cut from the product tree after the identity step. Indicators,
updated at each closure:

| Indicator | 2026-12-13, before the cut | Target |
|---|---|---|
| Virtual hooks on the simulation | 56 (143 call sites) | 0 |
| Compatibility switches | 23 (30 sites) | 0 |
| Product libraries linking the reference | 3 (resources, render, prototype frontend) | 0 |
| Test targets linking reference or harness | 26 of 36 | only the isolated save import and function comparisons |
| Public mutable simulation state | whole `Simulation` struct, `Engine::simulation()` | none |
| Layers a gameplay command passes through | client, reference command handler, operation | client, engine command |

## Work queue

Direction since 2026-12-13: engine first (decisions D11 to D19). The primary deliverable is
a complete, deterministic, presentation-independent SimAnt engine; the DOS session is a
development-only reference library; frontend polish, the frontend technology choice and
DOS whole-image matching are paused. The six design phases of 2026-12-12 are done as far as
the working frontend prototype (`game/`), which stays a client, not the product.

| Step | Content | State |
|---|---|---|
| 1 | Simulation separated from the DOS session (`simant_core`, `simant_reference`), no behaviour change | Done, `a6495ff` |
| 2 | Gameplay operations, tutorial logic, combat, death, birth and state observation in `simant_core` | Done, `3f4efd5`; a bare simulation plays a Quick game to an outcome |
| 3 | Product engine (`engine/`): one step-derived clock, 23 named rule policies each verified causally from an exact DOS anchor (D20), direct determinism and soak tests | Done; see [docs/engine.md](docs/engine.md), "Causal verification" |
| 4 | Public API (D18.1, D19.1/2/5/6): domain types, actions by subject with shared validation and reasons, typed events, pending decisions as values; hooks reduced to a narrow compatibility mechanism (D18.2); state separated (D18.3) | Next |
| 5 | Stable entity identities and transition records for interpolation (D18.4, D19.3); layered world observation with real pheromone intensities (D19.4) | After 4 |
| 6 | Native persistence with exact continuation; legacy import with derived generator states (D18.6) | After 5 |
| 7 | Product-only build: resources, rendering, audio and the frontend off `simant_reference`; a configuration without reference and oracle (D18.7) | Can start after 4 |
| 8 | Five small clients on the public API only (D19.8) | After 5 |
| 9 | Quality gate: sanitizers, malformed saves, invalid commands, long deterministic runs (D18.8) | Alongside 6 to 8 |
| 10 | Focused maintainability and API review; then the frontend technology reassessment (D16) | Before frontend work resumes |
| 11 | Gameplay fidelity review from an experienced player's perspective (D24) | Before release, on the finished client |

Measured against D18 and D19 at `3f4efd5`: `Simulation` has 55 virtual hooks and all state
public; observation is by list number and slot with original integer types; there is no
entity identity, no transition record, no typed event stream; `simant_resources`,
`simant_render` and the `game/` frontend link `simant_reference`, and `app/` links the
oracle; almost every test of gameplay runs through the reference `Game`.

**Next in the reconstruction**

10. File-static state missing from the export's globals (history graph slots and colours,
    control display flags, information card history, `combatLevel`, `combatOdds`); the
    core binds them by source-qualified names with addresses kept in a test driver.
11. Resumable portable checkpoint; format reference discrepancies found by the resource
    reader; a canonical name for the C runtime generator state (`DGROUP:7BBE`); adjacency
    findings E01-E04; the 20 saved bytes of `HistGraphColors` that no known code reads.

**Historical debt not needed here** (paused, D17)
Five non-exact functions as byte matches, 11 steering constructs, storage owners, layout,
the linker.

## Questions with the reconstruction

- **Answered (`simant_recon` `533ee404`, `DoAntSimA.queen-live-slot`):** a red queen
  can change either coordinate of a live surface ant. Turns use the unsigned bytes
  and follow the named terrain, life and scent neighbours. The three new scenarios
  cover 1,644 steps. The [machine-byte exclusions](docs/architecture.md#random-play)
  apply to unmapped gaps, missing data and transfers through changed save descriptors.
- **Answered (`simant_recon` `8c8d1bd6`, `docs/cross-version-timing.md`):** pacing, window
  updates, random draws and sound compared across DOS, Windows and Macintosh. Pace,
  focus handling and audio waits are platform-specific; step order and the game's own
  rolls are shared; on Windows skipped window updates skip their draws.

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
  record): 179 sites, of which 152 guard invalid input, 20 belong to ten records the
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

2. *(Decided, decision D9.)* One deterministic, sound-independent timeline: the verified
   sound-off DOS schedule. Pauses an event needs are logical properties of the event; the
   game never waits for the audio device.

3. *(Decided, decision D10.)* Audio is a semantic boundary: the core expresses intentions,
   the DAC renderer stays as the original-audio backend, the historical driver model in
   the core is removed or reduced to logical scheduling, and tests show that backends,
   asset durations, mute and a missing device cannot change results.

4. *(Decided, decision D7.)* The view's effects on the simulation stay as explicit logical
   state with the reference scheduling; the renderer is passive; rules and historical
   artifacts are kept apart in the implementation; the interface design is not
   constrained by it.

5. *(Decided, decision D8.)* Desktop is the primary target; touch does not constrain it.
6. *(Decided, decision D8.)* Ant chatter stays supported with the original default (off);
   the default is revisited once it can be judged in the new presentation.

Product choices from the research taken as ordinary design decisions (say if you disagree):
the 56 tutorial lessons keep their sequence, goals and completion conditions, and their
wording is adapted to the new controls in the original's voice; eating, the spider's and
ant lion's defeat, transfers and notices become ambient and logged, while the player's
death, a forced colony choice and the end of a game stay short interruptions (the
original's "Events" option keeps every picture for players who want it); the typed cheats
stay typed secrets and are listed on one page of the encyclopedia that also triggers them;
saves are named, unlimited and resumable in our own format, with original `.ANT` files
still loadable.
