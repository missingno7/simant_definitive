# Decisions

Engineering decisions with their reasons, newest last. Product decisions that change
original gameplay are the owner's and are listed separately at the end.

## D1. Rust for the whole project (2026-12-11)

The original is 16-bit C whose results depend on 16-bit intermediate values. In modern C
or C++ every `int16_t` operand is promoted to a 32-bit `int`, so a hand translation
silently computes different intermediates wherever the original overflowed; the SDL3
reference port needed a mechanical projection and dedicated tests to avoid exactly that.
Rust has no implicit promotion: `i16` arithmetic stays 16-bit, wrap-around must be written
down, and a debug build stops on an overflow nobody declared. That turns the most likely
class of fidelity bug into a compile-time choice or an immediate test failure.

Also: one build and test tool on every platform (`cargo`), no undefined behaviour in the
simulation, and SDL3 is available through its C API on desktop and mobile.

Cost accepted: the reconstructed source is C, so code is re-expressed, not pasted. Global
state becomes one owned `Game` value and pointer walks become index loops.

## D2. Four crates, dependencies pointing down (2026-12-11)

`simant-core` (no dependencies), `simant-resources`, `simant-oracle`, `simant-app`. See
[architecture.md](architecture.md). No engine framework: the game needs a simulation, a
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

## Owner decisions

None yet. Candidates are raised in [../STATUS.md](../STATUS.md) with the original behaviour,
evidence, alternatives and a recommendation.
