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
| `simant_definitive` `python tools/check.py` | integer model and RNG tests pass under GCC 12.2 and MSVC |

## Implementation (simant_definitive)

| Subsystem | Implemented | Verified against the original |
|---|---|---|
| 16-bit integer model (`simant/num.hpp`) | yes | against the C rules of the 16-bit target; not yet against the original compiler |
| S and R random generators | yes | cycle structure and published MSC sequence only; original vectors pending |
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
   (`recon-commands`).
5. Remaining semantic uncertainty: event queue fields, Experimental tool selection, yard
   animation table bounds, `DoCalcTile`, `DrawBalloons`, 18 unresolved adjacency findings
   (`recon-uncertainty`).

**Missing modern abstractions**
6. Portable checkpoint: logical content of window, animation, control, text and event
   objects; pending operations (`recon-state`).
7. Logical resource catalogue: identities and relationships of tiles, sprites,
   animations, sounds, texts (`recon-resources`, wave 2).

**Missing implementation**
8. State model and world generation (`definitive-worldgen`).
9. Resource loading from the original files (`definitive-resources`).
10. Vector runner, snapshot export, first-divergence report (`definitive-oracle`, after 1
    fixes the vector format).
11. Simulation step by subsystem, commands, schedule, persistence, presentation, audio, UI.

**Historical debt not needed here**
Five non-exact functions as byte matches, 11 steering constructs, storage owners, layout,
the linker. Only the behaviour of `DoCalcTile` and `DrawBalloons` matters (item 5).

## Worker environment

GPT-6.3 Astra takes the hardest investigations and architecture (function vectors,
portable state, the game-level schedule profile, world generation), GPT-6.1 Sol the other
reasoning work, GPT-6 Luna mechanical work. Astra needs the current Codex binary: the
worker launcher found a stale one, so workers are started with `CODEX_BIN` pointing at the
installed app's `codex.exe`.

## Open questions for the owner

None yet.
