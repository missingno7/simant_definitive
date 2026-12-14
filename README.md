# SimAnt Definitive

A native implementation of the 1991 game SimAnt: the original algorithms, content and
behaviour, on a modern portable foundation. It is not an emulator and not a translation
of the DOS program. It is written from the reconstructed source in
[simant_recon](https://github.com/missingno7/simant_recon) and verified against the
original executable, which is a development oracle only.

* [Status](STATUS.md): what is implemented, what is verified, what is open.
* [Architecture](docs/architecture.md): dependencies, execution order and determinism.
* [Decisions](docs/decisions.md): engineering decisions and their reasons.
* [Working rules](AGENTS.md).

## Build and test

C++20 (GCC 12 or newer, or MSVC 2022 or newer), CMake 3.24 or newer and Ninja.

```
python tools/check.py
```

The script checks integer expressions, configures CMake, builds with
warnings as errors and runs CTest. Set `CXX` to choose a compiler and
use a separate `--build-dir DIR` per compiler. On Windows with MinGW,
`--generator "MinGW Makefiles"` uses mingw32-make instead of Ninja.

`tools\sanitize.cmd` builds the same targets with Clang under the address and
undefined-behaviour sanitizers and runs the tests (`tools\sanitize.cmd soak` adds the
long soak). It needs a Visual Studio command prompt and `SIMANT_LLVM` set to an LLVM
installation.

The original game files are required to play and are not part of this repository.

Set `SIMANT_ASSETS` to the DOS files and `SIMANT_WINDOWS_ASSETS` to the
folder containing SIMANT.HLP to run the asset-dependent tests.

## Engine

The build produces the [engine](docs/engine.md), core simulation,
DOS save converter, resource decoders, drawing and audio libraries, tests and a headless
soak executable. The [archive](archive/README.md) preserves the
superseded frontend prototypes and DOS comparison code.
