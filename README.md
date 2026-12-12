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

## Play

The application builds with GCC and an SDL3 CMake package. On the development
machine the check script locates the MinGW SDK. Use `--no-sdl` to test just the
libraries and oracle. From PowerShell, with the original files installed locally,

```powershell
python tools/check.py --generator "MinGW Makefiles"
build/check/app/simant.exe --assets D:/Prog/simant_recon/assets
```

The VGA menus and dialogs use the US BIOS font from the reference launch.
When using the reconstruction's assets, the loader reads its adjacent
`portable/runtime/bios-reference/font-8x14.bin`. For standalone use put
the 3584-byte `font-8x14.bin` beside FONT1 through FONT4. This separate
DOSBox-X resource is described in the reference directory's manifest.

You can set `SIMANT_ASSETS` instead. Click the chooser artwork or press 1 through 4
for Tutorial, Quick, Full or Experimental. The chooser also offers Load. The end
dialog shows your score and rating and leads back to the chooser. Music and effects
use the original SOUND files and the four-voice LPT sample bank. Pass `--no-audio`
to skip loading SOUND and opening a playback device.

* Click **Menu** or press **M** to start a new game, save, load or quit, and to
  reach options, help, scores, population, history, information cards and tools.
  Move across titles with the mouse or Left and Right. Use Up, Down,
  Enter and Esc to choose or dismiss. **More** holds the application's
  shortcuts, including Cheats, Edit scents, tools and focus commands. In History, select up to four
  series and click the graph to read a sample. In Info, click a picture link or
  highlighted word. Click to dismiss timed lessons and notices.
* Saves use the original format in slots `A.ANT` through `H.ANT` under `saves`.
  Use `--saves DIR` to choose another folder. Click a slot or type its letter and
  press Enter. Replacing a save requires confirmation. You can save, discard
  changes or cancel before leaving a changed game.
* Click to walk. Right-click or double-click for the tile's action. Shift-right-click
  for the ant, queen or spider menu. Hold Shift when selecting Recruit 10
  to recruit all, or Alt when selecting Hunt for the laser command.
  Ctrl-right-click for separate tile and player shortcuts. Set warning levels
  on the Edit health bars. Esc dismisses the menu. In Experimental choose a tool from Menu and click a tile.
  Right-click reverses tools that support it. The window title shows the
  active tool or player health, along with both colonies' health.
* Scroll with arrows, the window edges or a middle-button drag. Use Home to find
  your ant, 1/2/3 for surface/black/red, Tab to swap Edit and Map, and click the
  Map to recenter. Menu offers focus commands, scents and traces.
* Space pauses or resumes. A walking ant can still move during pause. F1 through
  F4 select slow through ultra. S toggles speech and Esc requests quit.
* Y switches between Edit and Yard. Choose Yard, House, Colonies or Graph.
  Click a patch to select it or right-click to transfer. Use Flight for mating
  flight and Queen for placement. If your ant needs a new patch after death,
  click a populated black colony.
* B and C bring up behaviour and caste. Choose automatic, a preset or a
  position in the triangle. Click the count or percentage to switch units
  and X to return to Edit.
* Larger windows expose extra terrain and Life tiles. The surface spider
  overlay and speech follow the original logical viewport, where their
  animation and random choices are available.

### Unattended runs

Use `--help` for all options. For headless runs set `SDL_VIDEODRIVER`,
`SDL_AUDIODRIVER`, `SDL_VIDEO_DRIVER` and `SDL_AUDIO_DRIVER` to `dummy`.
With `SIMANT_ASSETS` set, a short run that writes a binary PPM and JSON lines is

```powershell
build/check/app/simant.exe --seeds 12345,305419896 --frames 60 --dump-frame build/frame.ppm --snapshot build/steps.jsonl
```

* `--script FILE` accepts a complete logical-v2 `scenario.json` including
  `after_step` and `idle_passes`. It stops at the last observation just like replay.
  For absolute pass timing use a JSON array such as
  `[{"command":"pause","after_pass":0},{"command":"pause","after_pass":5}]`.
  Pass zero means before the first pass. An array runs through its last command
  unless you give a frame count. To choose another game or load a slot,
  start the array with e.g. `{"command":"new_game","game":"full","after_pass":0}`
  or `{"command":"load","path":"B.ANT","after_pass":0}`. Use `"command":"save"`
  with a slot path to write it. Pass scripts accept the next Quick Game at
  the end dialog. Packaged scenarios supply their own chooser answers.
* `--seeds S,R` overrides the scenario's first-step seeds. The default game uses
  the pinned Quick Game inputs shown above and startup samples 2, 3 and 4.
* `--frames N` alone displays the chooser. With seeds or a script it limits play. A frame limit or script selects
  unpaced execution with one pass per frame. `--cadence 0,0,5,0,2` repeats
  that sequence of pass counts per frame. Each completed step writes one
  observation to `--snapshot FILE`, including steps between frames.
* `--dump-audio FILE.wav` sends the script's mixed samples to a WAV file without
  opening an audio device. The format is unsigned 8-bit mono at 5576 Hz. Audio
  starts after startup and ends at the final logical tick. Keep the pass count
  fixed when comparing cadences. Leave `--no-audio` off when recording.

To record a victory and run all 56 tutorial cards in order, use the headless
settings above and set `SIMANT_SCENARIOS` to the handoff's `scenarios-v2` folder.
The tutorial script walks to the red nest. Allow 1288 passes for the final
lesson to finish after the last movement command.

```powershell
build/check/app/simant.exe --script "$env:SIMANT_SCENARIOS/player-queen-victory/scenario.json" --dump-audio build/victory.wav
build/check/app/simant.exe --script tests/tutorial.json --frames 1 --cadence 1288 --dump-audio build/tutorial.wav
```

For review, `python tools/screens.py build/screens` writes individual PNGs of
the chooser, each game on the surface and in both nests after 200 steps, the
Yard views, map, controls, menus, panels and dialogs. The script sets the SDL
dummy drivers itself. Use `--app PATH` or `--assets DIR` to override the defaults.
It uses `--dump-panel NAME` with `--dump-frame` to capture a timed dialog during
play or draw a panel sample on the last display copy.
