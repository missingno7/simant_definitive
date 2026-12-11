# SimAnt Definitive

A native implementation of the 1991 game SimAnt: the original algorithms, content and
behaviour, on a modern portable foundation. It is not an emulator and not a translation
of the DOS program. It is written from the reconstructed source in
[simant_recon](https://github.com/missingno7/simant_recon) and verified against the
original executable, which is a development oracle only.

* [Status](STATUS.md): what is implemented, what is verified, what is open.
* [Architecture](docs/architecture.md): boundaries, determinism, verification.
* [Decisions](docs/decisions.md): engineering decisions and their reasons.
* [Working rules](AGENTS.md).

## Build and test

Rust 1.85 or newer.

```
cargo test --workspace
```

The original game files are required to play and are not part of this repository.
