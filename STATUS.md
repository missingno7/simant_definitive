# Project status

Covers both repositories: `simant_recon` (reconstruction, specification, oracle) and
`simant_definitive` (this implementation). Updated by the supervising session when
verified work lands. Counts for the reconstruction are not repeated here: its generated
pages are authoritative (`simant_recon/docs/status.md`, `docs/progress.md`).

Last update: 2026-12-11.

## Verified today

| Check | Result |
|---|---|
| `simant_recon` gate (`python tools/validate.py`) at `d886f4d2` | PASS: 1,639 of 1,644 game functions byte-exact, 53 code generation rules reproduced, reconstruction tests OK (7 skipped: opt-in live DOS runs) |
| Semantic export (`python tools/export.py`) | 10 topics, 1,734 functions, 978 globals; 129 missing facts (110 function purposes: 90 runtime library members and 20 empty entries; 12 global meanings; 7 global types) |
| `simant_definitive` `python tools/check.py` | 12 of 12 tests pass under GCC 12.2 and MSVC 19.50, with the original game files |

## Implementation (simant_definitive)

| Subsystem | Implemented | Verified against the original |
|---|---|---|
| 16-bit integer model (`simant/num.hpp`) | yes | 89,217 results of 1,134 probes compiled by the original compiler agree; 18,608 excluded inputs raise `Fault` (`tests/core/num_compiler.md`) |
| S and R random generators | yes | cycle structure and published MSC sequence only; original vectors pending |
| Resource reader (`resources/`) | yes | all 840 records of the three databases, the four fonts and the configuration file equal the reconstruction's independent decoder (decoded form, digest per record); three records without a known schema are kept opaque |
| State model and binding table (`simant/game.hpp`, `simant/binding.hpp`) | 270 canonical names bound | every element readable and writable through its binding (`test_binding`) |
| World generation: `NewGame` for the four game types, `RandYard`, `RandWorld` and their call trees | yes | 61 calls executed side by side with the original machine code from the same state: all 270 bindings and both generator states equal afterwards (`tests/oracle/worldgen_compare.py`; a one-constant mutation is detected) |
| Simulation base layer: life tiles, ant lists, digging, food and water counts, pheromones, random helpers, and the logical side of the presentation calls they make (224 original functions implemented in total) | yes, except four calls into files not written yet (`IsItFood`, `IsItHole`, `EnterNest`, `Feedback`) | 739 calls of 94 functions side by side with the original machine code, 347 bindings equal, 97.4% of those functions' original basic blocks executed (`tests/oracle/sim_compare.py`; a one-constant mutation is detected). `CountUpdate` and `FullCount` are unverified until `Feedback` exists |
| Nest behaviour of both colonies (`black_nest.c`, `red_nest.c`: 58 functions; 286 original functions implemented in total) | yes; calls into surface ants, strategy and the player ant are declared and undefined until those land | 479 calls side by side with the original machine code, 357 bindings equal, 1,078 of 1,082 original basic blocks executed (the four missing are bounds checks their callers exclude); the whole comparison now stands at 1,262 calls of 156 functions with no difference |
| Vector runner (`oracle/`, `tests/oracle/vectors.cpp`): runs the recorded single calls of the original from the handoff package against the core, comparing draws, external calls, returns, every listed write, all other bindings and both final seeds | yes for 193 functions; the nest functions and everything later still need adapters | 1,227 recorded calls pass, 32 non-portable ones are skipped, 167 functions of the package are not implemented or not adapted yet; a one-constant mutation fails 5 cases. The first run found two defects the live comparison had missed (`SmoothEdgesB/R` and `FillMap` with y = -1 address the preceding column in the original), now fixed with regression tests |
| everything else | no | - |

## Reconstruction (simant_recon), as audited

Established and not repeated: 1,639 of 1,644 game functions byte-exact; every function
classified with a reimplementation disposition; data model registries for ants, world,
yard and game; execution model; 27 presentation effect families specified as logical
operations; reference scheduling profile matching the original on 3,200-step runs;
DOS/Win16/Macintosh rule comparison; file formats with an independent decoder.

What the audit found thin for an independent implementation:

* Exact function-level comparison exists for six decisions (27 cases) and the 27
  presentation families (256 cases). Most of the roughly 420 simulation functions have no
  original-derived vector.
* No coverage matrix: nothing states which rules, branches and transitions any test
  exercises.
* The checkpoint is exact only as a machine transfer into the original. A portable
  checkpoint (logical window, animation, event and input state) is not defined.
* Commands: the schema covers what the replays needed, not everything a player can do.
* Scenarios cover Quick Game and parts of Full Game. Tutorial, Experimental tools,
  victory, defeat, scoring and most rare situations have no directed scenario.

## Work queue

Ordered within each group. Owner names are worker streams.

**Missing behavioural verification**
1. Function vectors from the original for every simulation function, with original
   basic-block coverage per function (`recon-vectors`).
2. Coverage matrix derived from registries and executed evidence (`recon-coverage`).
3. Directed scenarios: game modes, tools, victory and defeat, rare states
   (`recon-scenarios`, after 2).

**Missing knowledge about the original game**
4. Player command catalogue: every action, preconditions, effects, RNG, admission
   (`recon-commands`). First delivery reviewed: 132 operations with a verifier; returned
   to the worker because parameter domains contradicted the source on eight commands.
5. Remaining semantic uncertainty: event queue fields, Experimental tool selection, yard
   animation table bounds, `DoCalcTile`, `DrawBalloons`, 18 unresolved adjacency findings
   (`recon-uncertainty`).
5a. Format reference: where the resource reader had to choose between `docs/formats.md`,
   `tools/formats.py` and the game's own readers (font height limit, zero-length
   compressed records, signedness of counts, records without a schema: SHARED kind 9
   id 1001 and kind 11 ids 0 and 1). None affects a shipped record; to be settled in the
   reconstruction's format reference.

5b. Integer and representation views that carry behaviour among the 390 incompatible
   declaration views; one logical type per object (`recon-intviews`).
5c. Logical audio model: requests, arbitration, effects of audio on state, RNG and timing
   (`recon-audio`).

5e. Three conditions the base layer stops at with `Fault` because the source does not
   settle them: `IsItYellow` with the player on a plane outside 0..3 reads an
   uninitialized local; `YellowDialog` for eating with picture dialogs enabled (which
   events and redraws are admitted during its waits, and in which RNG order);
   `DrawBalloons` with a hidden queue prefix (the stale-queue condition recorded as an
   original bug in the reconstruction).
5d. A canonical name for the C runtime generator state (`DGROUP:7BBE`), which the
   semantic export's globals do not carry; the snapshot schema calls it `runtime_lcg`.

**Missing modern abstractions**
6. Portable checkpoint: logical content of window, animation, control, text and event
   objects; pending operations (`recon-state`).
7. Logical content catalogue: what each resource record is in the game, value-to-tile
   mappings, text and window roles (`recon-content`).

**Missing implementation**
8. State model and world generation: done. The comparison harness is interim and is
   replaced by the vector runner (10).
9. Resource loading from the original files: done.
10. Vector runner, snapshot export, first-divergence report (`definitive-oracle`, after 1
    fixes the vector format).
11. Simulation step by subsystem, commands, schedule, persistence, presentation, audio, UI.

**Historical debt not needed here**
Five non-exact functions as byte matches, 11 steering constructs, storage owners, layout,
the linker. Only the behaviour of `DoCalcTile` and `DrawBalloons` matters (item 5).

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
