# Decisions

Engineering decisions with their reasons, newest last. Product decisions that change
original gameplay are the owner's and are listed separately at the end.

## D1. Modern C++ (C++20), CMake (owner, 2026-12-11)

The first scaffold was Rust, chosen for one reason: the original is 16-bit C whose
results depend on 16-bit intermediate values, and Rust has no implicit integer promotion.
The owner asked for modern C++ instead, and on examination it is the better fit:

* The 16-bit arithmetic problem is solved more completely by a small set of integer types
  (`simant/num.hpp`) that reproduce the original compiler's promotion, conversion and
  wrap-around rules. Expressions carry over from the reconstructed C source with their
  meaning intact, instead of being re-derived one by one. A literal that does not fit and
  a runtime built-in integer entering the arithmetic are compile errors.
* The reconstructed source is C. Re-expressing it in C++ keeps functions recognisable
  next to their originals, which makes review against the source cheap.
* SDL3 is a C library with first-class C++ use on every target platform, including the
  mobile ones, and the toolchains are already installed.

Built with GCC and MSVC; warnings are errors.

## D2. Four libraries, dependencies pointing down (2026-12-11)

`core/` (standard library only), `resources/`, `oracle/`, `app/`, one CMake target each.
See [architecture.md](architecture.md). No engine framework: the game needs a simulation, a
resource loader and a presentation layer, nothing more general.

## D3. Both original random generators are reproduced exactly (2026-12-11)

Owner direction of 2026-12-04, recorded in `simant_recon/docs/semantic-closure.md`:
replacing them would change correlations, periods and modulo distributions.

## D4. Verification data comes from `simant_recon` as a generated package (2026-12-11)

Vectors, reference snapshots and the semantic export are generated in `simant_recon` from
the original executable and its registries. This repository pins a revision and a package
hash and reads the package; it does not keep its own copy of the knowledge. Small
original-derived fixtures may be committed under `tests/` with their provenance. Game
resources never are.

The pin is `recon.lock.json` (revision, package format, SHA-256 of the package manifest),
printed by `python tools/handoff.py pin` in `simant_recon`. `tools/check.py` compares the
package it finds with the pin and stops on a mismatch. The package itself contains state
recorded from the original and stays out of git.

## Owner decisions

None yet. Candidates are raised in [../STATUS.md](../STATUS.md) with the original behaviour,
evidence, alternatives and a recommendation.

## D5. Values the original takes from the DOS host come from the reference launch (2026-12-12)

A few values the original reads were never written by the game: they are whatever the C
runtime startup or DOS left in memory, and differ between hosts and environments. The
first is `main`'s yard refresh stamp (`simant_recon` record `main.yard-stamp`): on the
launch the captures come from it is `0x7FE20000`, so the first refresh test is due.

Such a value is neither randomised nor "fixed": the session starts with the value of the
reference launch (the DOSBox-X configuration recorded with the handoff package), because
that is the machine every comparison is made against. It is state like any other, named
after its record, and a test shows the consequence. A value that would change what the
player can see or do is an owner decision instead.

