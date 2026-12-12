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
| `simant_definitive` `python tools/check.py` | 22 of 22 tests pass under GCC 12.2 and MSVC 19.50, with the original game files and the vector package |
| Live comparison with the original machine code (`tests/oracle/sim_compare.py`) | 4,133 calls of 340 functions, all 532 bindings, returns, outputs and clock reads equal; three one-constant mutations detected |
| Whole games (`oracle/compare.py`, `test_scenarios`) | all eight `logical-v2` Quick Game scenarios: 3,700 snapshots of the whole semantic state identical to the original after every simulation step (speeds Slow to Ultra, pause, view and tile commands, yard view); a mutated random draw is reported at step 10 with the element |
| Recorded original calls (`test_vectors`, package 1.1) | all 2,593 calls of all 361 functions pass; three one-constant mutations detected |

The verification package is pinned in `recon.lock.json` (reconstruction revision `f3740333`):
`python tools/check.py` refuses a package that is not the pinned one. It is built and
verified in `simant_recon` with `python tools/handoff.py`.

## Implementation (simant_definitive)

515 original functions are implemented, each marked with its canonical name.

| Subsystem | Implemented | Verified against the original |
|---|---|---|
| 16-bit integer model (`simant/num.hpp`) | yes | 89,217 results of 1,134 probes compiled by the original compiler agree; 18,608 excluded inputs raise `Fault` (`tests/core/num_compiler.md`) |
| S and R random generators | yes | every recorded draw of the function vectors (request and result) through the functions that draw |
| Resource reader (`resources/`) | yes | all 840 records of the three databases, the four fonts and the configuration file equal the reconstruction's independent decoder (decoded form, digest per record); three records without a known schema are kept opaque |
| State model and binding table (`simant/game.hpp`, `simant/binding.hpp`) | 532 canonical names bound | every element readable and writable through its binding (`test_binding`) |
| World generation: `NewGame` for the four game types, `RandYard`, `RandWorld` and their call trees | yes | 61 calls executed side by side with the original machine code from the same state: all 270 bindings and both generator states equal afterwards (`tests/oracle/worldgen_compare.py`; a one-constant mutation is detected) |
| Simulation functions: life tiles, ant lists, digging, counts, pheromones, both nests, surface ants and the red initiator, strategy, yard, yard creatures, the player ant, spider, tutorial, and the logical side of the presentation calls they make (pause, messages, dialogs with waits, redraw draws) | every function of the 17 simulation files, with real callees throughout; presentation and platform services are inputs supplied by the caller | side by side with the original machine code from the same state: 3,392 calls of 296 functions, 6,236 of 6,275 original basic blocks executed; the 39 not executed are listed per function with the condition that excludes them |
| Vector runner (`oracle/`) | adapters for all 361 functions of the package | 2,593 recorded calls pass. The recorded calls found defects the live comparison had missed: `StartMigrate` and `FootFall` reading past a table into its neighbour, an unbound table in the red nest fight, three startup functions that were missing (`AddRedAnts`, `GrabMap`, `GenerateTutorial`), and presentation calls dropped or nested wrongly in some thirty places; earlier, its first run found two defects the live comparison had missed (calls with y = -1 that address the preceding column), fixed with regression tests |
| Session and game loop (`simant/session.hpp`): Quick Game startup, the outer pass in the original's order under the `logical-v2` clock, the commands the eight scenarios use (new game, speed, pause, view plane, tile and yard commands), window visibility as explicit state | for a fresh Quick Game without sound; other game types, modal transitions and yard modes other than 0 stop with an error | 3,700 whole-state snapshots identical to the original; the replay program reads only the scenario's inputs, the comparator alone opens the capture |
| Save and load in the original format (`simant/persistence.hpp`): all 307 records (48,386 bytes) as byte buffers, the pre-load and post-load initialisation, `session.save` and `session.load` | yes; unchecked fields that would index outside a table raise a named `Fault` | side by side with the original's `SaveGame` and `LoadGame`: 28 cases (all four game types, fresh and advanced worlds, a full surface list, short reads, trailing bytes), identical bytes written and all 530 bindings and draws equal after loading; four save files written by the original in real sessions load and re-save with only the fields the loader recomputes changed; a Quick Game saved before its first step and loaded into a fresh game continues identically for 400 steps; a one-byte offset mutation is detected by all three checks |
| Player commands as semantic inputs to the session (38 of the catalogue's 132): the player ant (walk, dig, pick up, drop, attack, request food, stop, centre, recruit, release, alarm, exchange, queen actions, health warnings), the spider, the yard (select and transfer patch, relocation after death, mating flight, queen placement) and the Experimental tools | yes; logical parameters only (tiles, patches, counts), pixel hit tests are left to the presentation layer | each handler side by side with the original machine code in available and unavailable states (723 further calls of 41 handler functions; per-command block coverage in the worker report); the relocation after death takes the selected patch as an input and has no cancel, as in the original |
| Scenes (`simant/scene.hpp`): what the Edit, Map and Yard views show for a game state, as ordered draw lists of resource identities, colours and logical positions; ribbon texts and speech balloons. The application draws from these; it does not replay the DOS program's blits or windows | Edit (terrain, scents, every life value, player, spider), Map modes 1..8, Yard modes 0..3, for the colour VGA profile | side by side with the original's drawing routines, their pixel services intercepted: 676 cases, 315,077 ordered draw entries equal; `DoCalcTile` 50 of 52 blocks (the other two need an invalid plane); a wrong colour table entry is detected at the first draw |
| Game types other than Quick Game in the session, the remaining commands, renderer, audio, UI, the application | no | - |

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
1. `recon-edges`: settle the `Fault` conditions below on the original (excluded,
   reachable with defined behaviour, or unresolved), and every way the simulation
   generator can become zero.
2. `recon-scenarios`: directed logical-v2 scenarios for the 1,478 behaviour rows no
   scenario executes (rain, mower, spider, mating flight, colony loss, house, full game,
   Experimental tools, tutorial, player death and rebirth, save and load).
**Next in this repository**
5. Whole-game comparison on the directed scenarios from `recon-scenarios` as they arrive
   (Full Game, Tutorial, Experimental, rain, mower, spider, death and rebirth), which
   needs the remaining game types, modal transitions and commands in the session.
6. The remaining commands of the catalogue as semantic inputs.
7. A resumable save of our own (the original format does not carry the random generators
   or clocks, so a game loaded from it does not continue as the uninterrupted game would;
   that is original behaviour and is kept for the original format).
8. Presentation operations, renderer, audio, UI and the SDL3 application.

**Next in the reconstruction**
9. Resumable portable checkpoint: independent reconstruction of the non-portable objects
   and a clock restart at an arbitrary phase.
10. Format reference discrepancies found by the resource reader (font height limit,
    zero-length compressed records, signedness of counts).
11. A canonical name for the C runtime generator state (`DGROUP:7BBE`).
12. Adjacency findings E01-E04 and whether ordinary input can store an invalid tool.

**Historical debt not needed here**
Five non-exact functions as byte matches, 11 steering constructs, storage owners, layout,
the linker.

## Questions with the reconstruction

Conditions where the core raises `Fault`; `recon-edges` is settling them.

* Table accesses outside the object: `StartMigrate` with an invalid projection
  (`YMapPopB[-1][..]`), `FootFall` rows 64..127, `DoAntLions` with a pit on the map
  border, `MoveSpider` leaving the map with the house terrain, `DoAntSimA` with a mode
  above 19, `SimKidInside` nodes without frame entries, `DoPillar` with a heading outside
  0..3.
* Uninitialized locals: `IsItYellow` with the player's plane outside 0..3; `YellowDeath`
  in an Experimental game with no replacement ant.
* Modal presentation: the eating dialog with picture dialogs enabled; the transfer to
  another colony after the player's death (`SpecialXfer`), which needs a logical
  "selected patch" input; `DrawBalloons` with a hidden queue prefix.
* The simulation generator at zero (see the owner question below).
* Loading: what the unsaved slot 1000 of the surface ant list holds after a load.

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
