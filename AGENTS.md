# Working in this repository

SimAnt Definitive is a native reimplementation of the 1991 game SimAnt. Read
[docs/architecture.md](docs/architecture.md) and [docs/decisions.md](docs/decisions.md)
before changing code.

The knowledge about the original game lives in the sibling repository `simant_recon`
(`D:/Prog/simant_recon` on the development machine): reconstructed source in `src/`,
semantic registries in `evidence/semantic/`, the oracle in `oracle/`, the generated
semantic export (`python tools/export.py`) and the documents its README lists. That
repository and the Windows reconstruction in `D:/Prog/simantw_recon` are read-only
from here. The DOS comparison is reproducible at the `dos-anchor` tag. The active
build excludes `archive/` (D23).

## What we are building (owner, 2026-12-12)

SimAnt as its original developers would make it today for modern desktop computers: a
professionally designed contemporary simulation game that keeps the original's mechanics,
personality, depth, educational value and identity. Not an emulator, not a DOS
application in a window, not reconstructed legacy dialogs.

* **The simulation is the foundation and is preserved exactly.** Everything in "Rules"
  below applies to it without exception.
* **The original interface is historical reference, not a specification.** Every item of
  the original belongs to a class in the [inventory](archive/docs/inventory.md).
  Preserve (1) simulation behaviour and (2) semantic player-facing functionality.
  Redesign (3) presentation freely. Remove (4) historical platform limitations
  and implementation artifacts where that does not change meaningful game
  behaviour. A class 4 removal that does change game behaviour is an owner decision.
* **The game does not know its frontend.** [The engine](docs/engine.md) exposes commands,
  availability, read-only observations, statistics, tutorial objectives, notifications
  and decisions through `engine/include/simant/`. Keep the simulation private to the
  engine. Checkpoints are in-memory copies. Disk persistence is future work. No frontend
  needs DOS windows, UI object indices, bitmap coordinates or dialog geometry. The same
  semantic inputs and logical schedule give identical results for any frontend, frame
  cadence, resolution or layout; tests establish it.
* **Visual quality is a requirement.** It is judged on rendered screenshots at several
  resolutions by reviewers who did not build the design, not by a successful build.

## Rules

1. **The original decides.** Behaviour is taken from the reconstructed source and
   verified against the original executable through `simant_recon`. Nothing is implemented
   from memory of how the game seemed to play.
2. **No speculation in code.** When the source, registries and tests do not settle a
   behaviour, stop that piece and report the exact question (function, field, condition).
   It becomes an investigation in `simant_recon`. Do not guess, and do not leave a
   placeholder that looks finished.
3. **Preserve algorithms.** Integer widths, signedness, wrap-around, truncation,
   iteration order, sentinels and RNG draw order are kept as the architecture page
   requires. Do not substitute a different algorithm.
4. **Trace every function.** A simulation function starts with
   `// recon: NAME (path in simant_recon)`. Use game domain names in public headers.
5. **Core stays pure.** `core/` uses only the C++ standard library, does no I/O, reads no
   clock and has no global, static or thread-local state. Rendering and audio never
   change game state.
5a. **Original arithmetic.** Simulation code computes with the types of
   `core/include/simant/num.hpp` and indexes tables through `simant/array.hpp`. Do not
   replace them with built-in integers to make something compile; a `Fault` or a compile
   error there is information about the original.
6. **Tests come with the code.** A subsystem is not done until the strongest available
   comparison with the original passes. Keep directed rule tests and regression hashes
   under D22 through D24. Record approved differences in `docs/engine.md`. Never feed
   the original's outputs or random outcomes into the code under test. Never weaken
   a comparator, skip a failing case or hard-code an expected gameplay value to make
   a test pass.
7. **No silent fallbacks.** A missing resource, an unbound name or an unsupported case is
   an error with a message that says what is missing.
8. **Game files are not ours.** Original resources and anything containing them stay out
   of git (`assets/` is ignored).
9. **Keep it small.** No framework, layer or option the game does not need now. Remove
   what a change supersedes in the same change.
10. **One publisher.** The supervising session commits to `main`. Workers leave their
    changes uncommitted in their own worktree and report the files they changed.

## Commands

```
python tools/check.py
```

It configures, builds with warnings as errors and runs every test. It must pass before
work is reported as done. C++20; no third-party library is added without the
supervisor's agreement.

## Reports

A worker's final answer starts with `STATUS: done | partial | blocked | failed`, then at
most 15 lines: what was implemented, what was verified and how (command and result), open
questions for `simant_recon`, and the files changed.
