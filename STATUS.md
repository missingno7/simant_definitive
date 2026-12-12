# Project status

Covers both repositories: `simant_recon` (reconstruction, specification, oracle) and
`simant_definitive` (this implementation). Updated by the supervising session when
verified work lands. Counts for the reconstruction are not repeated here: its generated
pages are authoritative (`simant_recon/docs/status.md`, `docs/progress.md`).

Last update: 2026-12-12.

## Verified today

| Check | Result |
|---|---|
| `simant_recon` gate (`python tools/validate.py`) at `042a144e` | PASS: 1,639 of 1,644 game functions byte-exact, 53 code generation rules reproduced, reconstruction tests OK (7 skipped: opt-in live DOS runs) |
| Semantic export (`python tools/export.py`) | 14 topics, 1,734 functions, 978 globals |
| `simant_definitive` `python tools/check.py` | 27 of 27 tests pass under GCC 12.2 (with SDL3), 25 of 25 under MSVC 19.50 (application skipped: the SDL3 SDK on this machine is a MinGW package), with the original game files and the vector package |
| Live comparison with the original machine code (`tests/oracle/sim_compare.py`) | 4,744 calls of 395 functions, all 544 bindings, returns, outputs and clock reads equal; three one-constant mutations detected |
| Whole games (`oracle/compare.py`, `test_scenarios`) | all eight `logical-v2` Quick Game scenarios: 3,700 snapshots of the whole semantic state identical to the original after every simulation step (speeds Slow to Ultra, pause, view and tile commands, yard view); a mutated random draw is reported at step 10 with the element |
| Recorded original calls (`test_vectors`, package 1.1) | all 2,593 calls of all 361 functions pass; three one-constant mutations detected |

The verification package is pinned in `recon.lock.json` (reconstruction revision `f3740333`):
`python tools/check.py` refuses a package that is not the pinned one. It is built and
verified in `simant_recon` with `python tools/handoff.py`.

## Implementation (simant_definitive)

577 original functions are implemented, each marked with its canonical name.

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
| Application (`app/`, SDL3): a playable Quick Game. Resizable Edit view with an inset Map, scrolling, surface and both nests, Yard, click to walk, right or double click for the ant's action, pause and speeds, behaviour and caste controls, a player menu. Runs unattended with `--script`, `--frames`, `--cadence`, `--dump-frame`, `--snapshot` | first version; no menus for the other game types, no end-of-game continuation, no sound; yard mode 3 unavailable (open question below) | frame independence: with one pass per frame and with unrelated cadences the snapshots equal the replay's byte for byte, and all eight scenarios (3,700 steps) played through the application equal the original's captures; every run uses the dummy video driver |
| Audio, menus and dialogs of the application | no | - |

Conditions where the code stops with `Fault` because the source does not settle the
original's behaviour are listed under "Questions with the reconstruction".

## Reconstruction (simant_recon)

Published since the reimplementation started, each with a verifier in the gate:

| Artifact | Content |
|---|---|
| Function vectors (`python -m oracle vectors`) | 2,593 single calls of 361 functions recorded from the original, 6,871 of 6,909 basic blocks |
| Coverage matrix (`python tools/coverage.py`) | 2,080 behaviour rows: 581 exact at scenario level, 18 at function level, 1,478 not executed by any game-level scenario |
| Game-level profile `logical-v2` | one logical clock, explicit seeds, commands at pass boundaries; eight scenarios whose 3,700 snapshots are identical on the original, a repeat and the canonical DOS build |
| Command catalogue | 132 operations, 107 parameters with cited bounds |
| Portable state | every snapshot element classified; a checkpoint draft that is deliberately not resumable yet |
| Content catalogue | 552 logical items for all 840 resource records |
| Audio model | 181 request sites, 56 effects, 33 songs; the song state the simulation reads |
| Integer views | 21 of 349 conflicting declaration views carry behaviour, each with a case |
| Event queue, Experimental tools, yard tables, `DoCalcTile`, `DrawBalloons` | closed or classified |

## Work queue

**Running**
1. `recon-scenarios` (reconstruction): directed logical-v2 scenarios for the behaviour rows
   no scenario executes (rain, mower, spider, mating flight, colony loss, house, full game,
   Experimental tools, tutorial, player death and rebirth, save and load).
2. `directed`: the replay extended to the full command vocabulary and compared on all 31
   captured scenarios (every game type, modal dialogs, save and load).

**Next in this repository**
3. Whole-game comparison on the directed scenarios as they arrive (Full Game, Tutorial,
   Experimental, modal transitions, the new commands); the replay program learns the new
   command vocabulary.
4. Replace the `Fault` stops that the reconstruction has settled as reachable (list below)
   by the recorded behaviour, each with a case against the original.
5. A test that accounts for every entry of the command catalogue: a session command or a
   named exclusion.
6. Clock advance in the picture dialogs of `CountAnts` and in the rebirth delays, which
   only the Tutorial path models so far.
7. A resumable save of our own (the original format does not carry the random generators
   or clocks).
8. Audio from the logical audio model; the Yard, panels and menus in the application.

**Next in the reconstruction**
9. The two questions below (`main`'s yard stamp, queen cheats at the nest's right edge).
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

Settled by the reconstruction (`contracts.edge_cases` in the export, `6cd6f911`), each
with a case on the original. The core still stops with `Fault` at the reachable ones until
queue item 4 lands.

* Reachable, with a recorded rule: the simulation generator entering zero by seeding;
  ant modes 226 and 234 written by the QEEN cheat; edge smoothing with a negative row from
  the queen commands; an ant lion pit on the map border; foot rows 64..127; the spider
  leaving the map with the house terrain; an Experimental death with no replacement ant;
  the transfer after the player's death (implemented as a command; no cancel); the eating
  dialog's redraws; slot 1000 of the surface list across loads.
* Excluded for states the game can produce: caterpillar headings outside 0..3, indoor
  nodes without frames, `StartMigrate` (no DOS caller), digging in row zero, invalid food
  kinds, the player's plane outside 0..3, a hidden balloon queue prefix.

Open:

* `main` (`src/startup/main.c`): the value of the automatic yard refresh stamp before its
  first `WaitedEnough` while the Yard is open. Yard modes 0..2 always redraw; in mode 3 it
  selects `UpdateYard` or the message refresh. The session stops there unless the stamp is
  supplied.
* `CheatKeys` cases 7 and 8 (create a queen) with the player at column 62 or 63: which
  writes of `MakeBlkQueen`/`MakeRedQueen` and `DigTileB`/`DigTileR` beyond the 64-column
  nest belong to modelled state.
* `GetSM` and `MagnifyMenu` with values the original reads uninitialized.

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
