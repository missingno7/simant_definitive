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
Windows files (SHARED, WINGANT and SIMANT.HLP) for the asset-dependent tests.
The game looks for Windows data under `simantw_recon/assets` beside
`simant_recon` when the second variable is unset.

## Play

On Windows run `.\play.cmd` to build and start **simant**, or `.\play.cmd build`
to build only. The launcher lists the default MinGW, CMake and SDL SDK paths.
For other builds make SDL3 and SDL3_ttf discoverable through `CMAKE_PREFIX_PATH`.
Without the SDKs the engine and non-desktop tests still build.

The [desktop frontend](docs/frontend.md) in `app/` follows the Windows edition
with DOS graphics and colours (D29). See the [layout evidence](docs/windows-interface.md)
and [completion checklist](docs/frontend-checklist.md) for what still differs.

## Engine

To build a new frontend, start with the [developer handover](docs/handover/README.md)
and its [engine-only example](tests/example/main.cpp).

The build produces the [engine](docs/engine.md), core simulation,
DOS save converter, resource decoders, drawing and audio libraries, tests and a headless
soak executable. The [archive](archive/README.md) preserves the
superseded frontend prototypes and DOS comparison code.
