# Working in this repository

SimAnt Definitive is a native reimplementation of the 1991 game SimAnt. Read
[docs/architecture.md](docs/architecture.md) and [docs/decisions.md](docs/decisions.md)
before changing code.

The knowledge about the original game lives in the sibling repository `simant_recon`
(`D:/Prog/simant_recon` on the development machine): reconstructed source in `src/`,
semantic registries in `evidence/semantic/`, the oracle in `oracle/`, the generated
semantic export (`python tools/export.py`) and the documents its README lists. That
repository is read-only from here.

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
   `// recon: NAME (path in simant_recon)`. State is bound to canonical names only in the
   binding table.
5. **Core stays pure.** `core/` uses only the C++ standard library, does no I/O, reads no
   clock and has no global, static or thread-local state. Rendering and audio never
   change game state.
5a. **Original arithmetic.** Simulation code computes with the types of
   `core/include/simant/num.hpp` and indexes tables through `simant/array.hpp`. Do not
   replace them with built-in integers to make something compile; a `Fault` or a compile
   error there is information about the original.
6. **Tests come with the code.** A subsystem is not done until the strongest available
   comparison with the original passes. Never feed the original's outputs or random
   outcomes into the code under test. Never weaken a comparator, skip a failing case or
   hard-code an expected gameplay value to make a test pass.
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
