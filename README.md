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

C++20 (GCC 12 or newer, or MSVC 2022 or newer), CMake 3.24 or newer and Ninja.

```
python tools/check.py
```

The original game files are required to play and are not part of this repository.

## Play a Quick Game

The application builds with GCC and an SDL3 CMake package. On the development
machine the check script locates the MinGW SDK. Use `--no-sdl` to test just the
libraries and oracle. From PowerShell, with the original files installed locally,

```powershell
python tools/check.py --generator "MinGW Makefiles"
build/check/app/simant.exe --assets D:/Prog/simant_recon/assets
```

You can set `SIMANT_ASSETS` instead. Music and effects use the original SOUND
files and the four-voice LPT sample bank. Pass `--no-audio` to skip loading
SOUND and opening a playback device. The game starts in the black nest.
Click to walk, or right-click or double-click for the tile's action. Scroll with
the arrow keys, window edges or a middle-button drag. Click the corner Map to recenter.
Press Home to find your ant, 1/2/3 for surface/black/red, Space to pause or
resume, F1 through F4 for slow through ultra, S for speech and Esc to quit.
The session can still move a walking ant during pause.

* Y switches between Edit and Yard. The Yard toolbar also offers House and
  colony presence. The population view needs an initial timer sample that
  the session currently leaves unresolved.
* B and C bring up behaviour and caste. Choose automatic, a preset or a
  position in the triangle. Click X to return to Edit.
* Shift-right-click a tile for player commands, including recruitment,
  release, exchange and warnings. Esc dismisses the menu. The session
  determines which commands apply in the current situation.
* Larger windows expose extra terrain and Life tiles. The surface spider
  overlay and speech follow the original logical viewport, where their
  animation and random choices are available.

### Unattended runs

Set `SDL_VIDEO_DRIVER` and `SDL_AUDIO_DRIVER` to `dummy` for headless use.
With `SIMANT_ASSETS` set, a short run that writes a binary PPM and JSON lines is

```powershell
build/check/app/simant.exe --seeds 12345,305419896 --frames 60 --dump-frame build/frame.ppm --snapshot build/steps.jsonl
```

* `--script FILE` accepts a complete logical-v2 `scenario.json` including
  `after_step` and `idle_passes`. It stops at the last observation just like replay.
  For absolute pass timing use a JSON array such as
  `[{"command":"pause","after_pass":0},{"command":"pause","after_pass":5}]`.
  Pass zero means before the first pass. An array runs through its last command
  unless you give a frame count.
* `--seeds S,R` overrides the scenario's first-step seeds. The default game uses
  the pinned Quick Game inputs shown above and startup samples 2, 3 and 4.
* `--frames N` limits the number of frames. A frame limit or script selects
  unpaced execution with one pass per frame. `--cadence 0,0,5,0,2` repeats
  that sequence of pass counts per frame. Each completed step writes one
  observation to `--snapshot FILE`, including steps between frames.
