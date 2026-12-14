# Project status

Covers `simant_definitive` (this implementation) and what it needs from `simant_recon`
(reconstruction, specification, evidence). Updated by the supervising session when
verified work lands. The reconstruction's own counts are in its generated pages
(`simant_recon/docs/status.md`, `docs/progress.md`).

Last update: 2026-12-14.

## Where we are

Definitive is the clean implementation written from the understood source (D23), with
gameplay fidelity as an acceptance criterion (D24). The DOS reference library, the
comparison harness and the prototype frontend were cut from the product tree on
2026-12-14 and sit in `archive/`, which no configuration builds. The last revision where
the engine equals DOS step for step is the tag `dos-anchor`.

The product is `core/` (simulation), `engine/` (step clock, commands, events, decisions,
identities), `import/`, `resources/`, `render/`, `audio/`. `python tools/check.py` builds with
warnings as errors and runs 38 tests, 41 with the frontend when SDL3 and SDL3_ttf are found. GCC and MSVC both pass.

## Convergence (D23)

| Indicator | Before the cut | Now | Target |
|---|---|---|---|
| Virtual hooks on the simulation | 56 (143 call sites) | 0 | 0 |
| Compatibility switches | 23 (30 sites) | 0 | 0 |
| Product libraries linking the reference | 3 | 0 | 0 |
| Test targets linking reference or harness | 26 of 36 | 0 of 37 tests | isolated save import only |
| Public mutable simulation state | whole `Simulation`, `Engine::simulation()` | none through `Engine`; fixtures link a separate test engine | none |
| Layers a gameplay command passes through | client, reference handler, operation | client, engine command | same |

The public interface is seven headers in `engine/include/simant/`: 41 commands with one
validation shared by `can` and `apply` (31 typed reasons), 25 typed events, pending
decisions, read-only state, statistics, yard map, plane snapshots and cell inspection, individuals and
transitions. No original integer type appears in it.

Consolidation after an independent maintainer review (2026-12-14) removed the second
observation interface inside the simulation, menu-index toggling, uncalled gestures,
diagnostic-only state, the draw-trace interface and test access from public headers:
577 net product lines, 12 state fields, 51 function bodies, both remaining virtual
functions. Product code is 89 files, 18,321 lines.

Still showing historical structure, deferred with estimates until after the fidelity
review: whole-`Simulation` parameters on 384 functions (3 to 5 weeks to narrow), five
files over 800 lines (4 to 7 days), 16 `goto` in original control flow (3 to 5 days,
touches algorithms), and arming a target selection pauses play.

## What protects behaviour

| Guard | What it establishes |
|---|---|
| Directed rule and contract tests (`tests/engine/test_rules.cpp`, `tests/core/`) | each approved difference and the gameplay contracts around it, derived from the source |
| Identity tests and tracked-versus-untracked equivalence | identity maintenance cannot influence the simulation |
| Regression hashes (`tests/engine/test_regression.cpp`, 200 checkpoints, 20 Quick and 20 Full games) | refactoring did not change behaviour since the causally verified rules; not fidelity by itself (D24) |
| Decision fixtures (`tests/engine/test_decisions.cpp`) | six representative continuations after relocation, victory and result; not all 52 source paths |
| Last comparison with the original (`archive/README.md`) | 2,509 of 2,593 recorded function calls equal; the 84 others listed by case and approved rule |
| `docs/engine.md`, "Player-observable differences" | the complete list of intended differences from the original |

## Layers (D21)

R researched, D documented, I implemented, V verified, C complete.

| Layer | State | Open before closure |
|---|---|---|
| Simulation and rules | R D I V | Robust outcome instead of the remaining faults on states only an imported save can hold; fidelity review (D24) |
| Lifecycle, commands and decisions | R D I; V by a client on the public headers only (every command, every refusal reason, stale identities) | Relocation continuation beyond six fixtures; review |
| Identities and semantic observation | R D I V; observation per cell | Bulk layer access if the five clients need it |
| Persistence | R D I V for the native format (56 named boundaries, 1,280 reloads in sweeps, every truncation and single-byte mutation of a save, frozen version-1 fixture). Import of original saves I V: of eleven distinct saves written by the original game, eight import and continue exactly, three are refused as designed (each holds a queen placed by the hidden key outside its map) | Windows save import if wanted |
| Asset decoding and semantic artwork | Decoding I V; catalogue in the reconstruction | Catalogue consumed here; fifteen unassigned pictures resolved |
| Rendering, animation, cameras | Evaluated ([docs/rendering.md](docs/rendering.md)); software drawing kept | Deferred until the engine contract is complete (D16) |
| Audio | Semantic requests I V | Native backend with the frontend |
| User interface and input | Prototype archived | Technology trial on practical prototypes (D16) |
| Historical reference | Archived, reproducible at `dos-anchor` | Nothing; not part of the product |

## Work queue

| # | Step | State |
|---|---|---|
| 1 | Public API: commands by subject with shared query and execution, reasons on refusal, typed events, domain types throughout | Done |
| 2 | Semantic world observation at a common step | Done: per cell and whole plane; terrain picture, tile family and spider stride added for drawing (hash-neutral) |
| 3 | Native persistence with exact continuation, verified at diverse boundaries; isolated import of original saves producing valid engine state | Done |
| 4 | Five small clients on the public API only (D19) | Done (`tests/clients/`); independent review done, its fixes and simplifications are the consolidation pass |
| 5 | Quality gate: sanitizers, malformed saves, invalid commands, long runs | Done: all tests and the 400-game soak pass under address and undefined-behaviour sanitizers (`tools/sanitize.cmd`) |
| 6 | Consolidation and maintainability review; report removals | Done once (review, 8 correctness fixes, 17 simplifications); repeated after each later step |
| 7 | Frontend technology | Done (D26): SDL3, Clay, SDL3_ttf with HarfBuzz, bundled Noto Sans; foundation in `app/` with English and Czech, script mode and `play.cmd`; world drawn from the original DOS artwork in `render/` |
| 8 | Faithful interface (D29, D30): Windows edition's organisation, DOS artwork preferred, judgement per element; integer scaling, resizable, smooth scroll and zoom | Product frontend in `app/`. `docs/frontend-checklist.md`: 371 of 379 done, 1 partial, 7 retired. Artwork by semantic identity in `resources/` (185 identities still need Windows files; assessed at the end). Open: owner's play testing in a real window, Windows-authored save fixture, real sound output |
| 9 | Independence and handover (D28) | Done: `docs/handover/` (six pages, audit), `tests/example/` engine-only application, audit findings fixed (domain observations, named cues, default interaction in the engine, frontend on public headers) |
| 10 | Modern interface | Only after 8 is complete and the owner starts it. Inputs kept: `docs/design/simant-identity.md`, `reference-games.md`, `original-art.md`, the December mock-up |
| 11 | Gameplay fidelity review from an experienced player's perspective (D24) | Before release, on the faithful interface |

## Reconstruction

Pinned revision in `archive/recon.lock.json` is `c7c0c211`. Published since and not yet
consumed here: cross-edition findings, lifecycle operations with identity rules,
artwork catalogue, portable-state classification, death continuation, reference
validation, red initiator contract, producers of unusual castes and modes
(`simant_recon` `af2d2934`). The recapture of the 83 scenarios is postponed (an
infrastructure timeout, not a defect); capacity-boundary investigations wait for a
concrete implementation question.
