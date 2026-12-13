# Architecture

SimAnt Definitive is a native implementation of the 1991 game: the original algorithms,
content and behaviour, without the original machine. The reconstructed DOS source in
`simant_recon` is the description of the algorithms. The original `SIMANT.EXE` is the
development oracle. At runtime the resource reader can also take a small block
of data from that file for red trail accesses beyond the grid (see [random play](#random-play)).
The game never runs DOS code.

This page fixes the boundaries. Decisions and their reasons are in
[decisions.md](decisions.md); verified progress is in [../STATUS.md](../STATUS.md).

## Layers

```
app/         SDL3: window, presentation, input, UI layout
   |  reads state and logical events, sends commands
audio/       logical requests and decoded SOUND data -> caller-owned mono PCM
render/      scene lists and decoded resources -> caller-owned RGBA pixels
resources/   original data files -> logical resources (tiles, sprites, sounds, text)
oracle/      headless runner: vectors, replays, snapshots, checkpoints, first divergence
   |
core/        deterministic game: state, RNG, simulation, schedule, commands,
             logical presentation and audio operations
```

C++20 libraries `simant_core`, `simant_resources`, `simant_audio`, `simant_render` and `simant_oracle`,
with executables `simant` and `replay`. Dependencies point downward only. `simant_core` has no dependencies beyond
the standard library, performs no I/O, reads no clock and holds no global state. Everything above it can be replaced without
changing a game result.

## core

One `Game` value owns the complete state needed to continue a game deterministically:

| Part | Contents |
|---|---|
| gameplay state | maps, ant lists, colonies, player, creatures, yard, history, score, options |
| logical presentation state | view and window facts that game rules read (map mode, yard mode, viewed plane, viewport predicates), balloon and speech timers, animation phases |
| pending operations | queued commands and events, deferred transitions, modal sequences in progress |
| RNG | the S LFSR and the R LCG, exactly as in the original |
| schedule | simulation counters, logical clocks, outer-pass phase, deadlines |

The core advances only when told to:

* `apply(command)`: a semantic command (dig here, set speed, select tool, open the yard
  view). Commands are game operations, not screen coordinates or key presses.
* `advance(schedule input)`: one logical pass of the outer schedule. The schedule decides
  whether a simulation step is admitted, which logical presentation operations run and in
  which order. The reference profile reproduces the original outer loop
  (`simant_recon/docs/scheduling.md`) so that runs can be compared with the original
  step for step.
* It emits logical events (sound requested, message posted, animation started, game
  over). The frontend submits commands and declared logical inputs. Audio is output only.

### Playing through the public interface

Link `simant_resources` (includes `simant_core`). The small driver in
`tests/headless.cpp` uses these libraries alone. No display, oracle data, mixer or
application initialization is needed.

1. Construct a fresh `Game` and call `resources::prepare_session(game, directory)`
   from `simant/session_resources.hpp`. The loader reads SHARED and HCEGANT,
   including the lessons that only exist in the graphics database. The game
   shares immutable content across copies. The host owns files and save buffers.
2. Read `pending_request(game)` from `simant/session.hpp`. Choose a response and
   supply `SessionSeeds` on the first choice, including the startup tick inputs.
   Supply a `SaveBytes` buffer for save or load. Use `confirm_changes` for the
   original dirty-game prompt. Use the meaning and command on each response.
3. Look up commands in `simant/catalogue.hpp`. Each mapping gives a stable ID,
   purpose, command template, parameter domains and native argument usage.
   `availability(game, command)` checks the current boundary and returns a reason
   on refusal. For explicit scheduling, call `submit` for checked execution.
   A refusal with `feedback` runs the original handler before `submit` throws.
   For example, focusing the player in Experimental marks the lesson and sounds
   a warning. Only `availability` is a preview. Interactive `dispatch` also
   handles focus and reveals cells by scrolling. Modified orders on the front
   Map bypass the local viewport and do not scroll it. These are logical inputs. A
   physical camera move by itself must never dispatch a command. An admitted
   attempt can still fail, for example when exchanging lives.
4. Drive `begin_pass` and `finish_pass` as described below. `SessionInput` receives
   synchronous notices and decisions, including their logical time limits.
   `pending_request` describes decisions outstanding between calls. Resolved
   text is in the original game encoding. Treat content references as opaque.
   `SessionInput::posted` reports nonblocking speech, advice and prompts with
   their anchors and logical posting ticks. Copy these values for a log.
   `notifications` reads the channels currently in use without consuming them.
5. Read `simant/observe.hpp` and `logical_view` on a const game. The latter borrows
   the front-first order of logical views until the next mutation. `Window`
   values identify these views. Ordinary and enlarged local extents are fixed at
   22 by 21 and 35 by 27 tiles. The scene queries in `simant/scene.hpp` accept
   independent physical view rectangles. `scene::world` supplies actor identities
   even before the next logical redraw. `scene::edit` additionally reconstructs
   the original spider strokes and requires their logical draw history. Use
   `inspect_cell` and `overview` for cell features and patch strengths. The local
   scene keeps ground features and terrain-dwelling creatures separate from
   overlaid scent art. `information` supplies encyclopedia text, illustrations,
   glossary definitions and ready-to-use link commands. `scene::yard_overview`
   returns weather even before the first logical rain positions are available.
   Read `MapSource` and intensity before palette conversion. Use `resolve` on
   scene message references. See [logical view effects](view-effects.md) for
   the schedule sites, their classification and the original evidence.

`cell_actions` returns the pointer verbs and matching commands at the current
logical boundary. Use the supplied command even when its name differs from the
verb. Eating uses a pickup, entering a nest uses a walk, and digging a new
surface hole uses an interaction. Occupancy, load and hunger can change before
arrival. Yard plane zero uses surface cells, with no activity label on inspection.

`standing` calculates score and resolves the rating without storing anything.
The score command still records the result. `player_status` distinguishes live
followers from the last count used by the tutorial. `tutorial` reports the
lesson goal. Several actions satisfy the same tutorial latch. The food lesson
accepts a broader set of surface cells than edible food, exposed separately
by `inspect_cell`. Its passage data distinguishes where the ant enters a nest
from where that nest column would return it to the surface. An absent return
column means ExitNest would first have to make a hole.

The simulation's date is elapsed `GameTime` in calls to `DoAntSim`, including
the step that ends the game. Logical ticks can advance while that count is
stationary. Player `health` is the original nutrition reserve (`MeHealth`).
`hungry` is the feeding latch. Feedback checks for player health below
`critical_warning` or `warning` in ant control, then black colony health below
its own `warning`. The red colony has no warning setting.
The starvation counter counts consecutive active
passes at zero health. These differ from the colony nutrition series. Population
by caste comes from the last census. Live brood counts separate eggs, larvae
and pupae by maturation stage and colony membership across all three planes.
For history, the valid samples are right-aligned, oldest to newest.

The catalogue includes logical equivalents of the recorded window operations.
`test_catalogue` checks the mappings and explicit exclusions against
`SIMANT_HANDOFF/export/commands.json`.

### Presentation-coupled behaviour

The original draws, plays sound and simulates in the same routines: some drawing code
consumes simulation random numbers, changes saved state or gates a rule on what is on
screen (`simant_recon/docs/presentation-effects.md`, 27 effect families). Here each such
routine is split. Its logical part (RNG draws in the original order, state changes,
admission condition) is an explicit operation in `core/`, run by the schedule. Its
pixels belong to `render/`, which only reads scene lists. A headless run and a rendered run
produce the same game.

View-dependent rules stay rules: the condition is expressed over logical view state held
in `Game` (for example `map_mode == 0 && yard_mode < 2`), never over what a renderer
actually painted.

### Audio

The only audio output is the ordered list in `Game::audio`. Drain it with
`take_audio_requests(game)` after a pass, or discard it. Each `AudioRequest`
carries an intention, the effect or song ID from the reconstruction's audio
model and a logical tick. Preserve insertion order at equal ticks. A host
needs no sound resources to start a game. No audio backend attaches to
`Game` or supplies inputs. See the [D9/D10 audit](audio.md).

The session uses the one verified logical-v2 schedule. The music and effects
options gate output after the original caller's random draws. A result poll
chooses one follow-up theme. The payoff offers two cues on successive
eligible polls. A sequence ends with the dialog, withdrawing any cues that
have yet to start. Only the backend decides when it can play a follow-up.
Explicit logical waits and redraws run identically with no consumer.

For original sound, the host owns an `audio::Bank` and an `audio::Mixer`.
Start at the first request tick. Call `render_tick()` until each request's
tick, dispatch it, advance to the pass boundary and call `finish_pass()`
even on zero-tick Ultra passes. Discard output during unattended startup.
The DAC backend owns all four voices, the note sequencer, sample lengths
and conversion from logical ticks to frames. It holds the previous output
on sample exhaustion and uses PIT divisor 214 (5576 Hz rounded for SDL).

The app submits outstanding intentions before a blocking dialog.
`SessionInput` reports cumulative elapsed polls during live animation.
The session finishes the remaining polls on dismissal. For waits returning
a single elapsed count, the mixer credits frames played during the wait
against logical catch-up. Untimed menus can play audio without advancing the
session. Scripted WAV output uses the same mixer and logical request times.

### Clocks

Physical time, frame rate and device timing never enter the core. The core knows
simulation steps and logical ticks supplied by the schedule. `app/` converts real time into
schedule inputs; `oracle/` supplies them from a script.

The application and replay share startup data, the scenario parser,
pass driver and snapshot writer. In live play, elapsed time earns BIOS ticks at
the IBM PIT rate. The app subtracts the actual tick delta across commands and a
whole pass, carrying the balance into the next frame. This includes zero-cost
Ultra passes and waits inside commands. A modal interaction resets the wall-clock
baseline when it returns, so elapsed time spent in a dialog is never charged twice.
The session requests timed picture input and mandatory relocation choices through
a borrowed `SessionInput`. Without a provider it uses the logical timeouts and
scripted choices. The app supplies elapsed ticks or a selected patch. It renders
the last logical redraw between Ultra passes, including the actor frames admitted
by that draw. The resizable camera expands around the
logical Edit origin without changing the session's viewport. User selections
outside that viewport issue scroll commands at the same pass head.

## Integer and ordering discipline

The original is 16-bit C. Results depend on integer width, signedness, wrap-around,
truncating division, evaluation order, list order and sentinel values.

* The simulation computes with the integer types of `simant/num.hpp` (`i8`, `u8`, `i16`,
  `u16`, `i32`, `u32`), which reproduce the arithmetic of the original 16-bit compiler:
  promotion of `char` operands to a 16-bit `int`, the usual arithmetic conversions,
  wrap-around, truncating division, arithmetic right shift. An expression taken from the
  reconstructed source therefore keeps its meaning; with built-in C++ integers it would
  be computed in 32 bits and differ wherever the original overflowed. Every stored
  quantity has the width and signedness the original has, including the differing views
  some call sites use (`simant_recon/evidence/semantic/declarations/`).
* Built-in integers (`int`, `std::size_t`) are for things the original has no opinion
  about: loop bookkeeping of our own, container sizes, I/O. They enter simulation
  arithmetic only through `wrap`.
* What the original does not survive or does not define is never guessed: a divide
  error, a shift count outside the operand width and an index outside a table raise
  `simant::Fault`. A `Fault` in a test is a finding to investigate.
* Iteration order, tombstones, exclusive bounds and RNG draw order are preserved. A
  modern data structure is allowed only when its observable behaviour is identical.
* An original algorithm is not replaced because another one looks cleaner.

## Traceability

* Each simulation function names the reconstructed function it implements in a comment:
  `// recon: GetWinner (src/simulation/surface_ants.c)`.
* State fields are bound to the canonical global names of `simant_recon` in one table
  (`simant/binding.hpp`). Vectors, snapshots and checkpoints all go through that table,
  so there is one mapping, not three.
* `recon.lock.json` pins the `simant_recon` revision and the handoff package the
  current code was verified against.

## Verification

Built in from the first commit, strongest method first (the ladder is defined in
`simant_recon/oracle/README.md`):

1. **Function vectors.** `simant_recon` runs the original machine code of one function
   from a recorded state and seeds and publishes the state it read, the state it wrote, the
   return value, the RNG draws and the logical effects, keyed by canonical names. The
   vector runner sets that state through the binding table, runs our function and compares.
2. **Subsystem vectors.** The same for a whole step phase.
3. **Scenario replays.** The headless runner executes a command script under the reference
   schedule and writes semantic snapshots; they are compared with snapshots captured from
   the original.
4. **Conditional decisions, statistics, invariants** where exact comparison does not apply.

The implementation under test never receives the original's decisions, random outcomes or
outputs. It receives initial state, seeds and commands. A failing comparison is reported
as the first differing step, subsystem and field, and is investigated; comparators are not
weakened. An unbound name in a vector is an error, not a skip.

The C++ `test_vectors` executable runs portable cases from a handoff package using
`simant_oracle`. Pass the package directory followed by optional function names, or
set `SIMANT_VECTORS` and select names with `--function NAME`. The default is the sibling
`simant_recon/build/current/handoff/vectors`. Use `--summary FILE` for JSON counts.
CTest skips the package test when the package is absent.

Each case starts with a fresh `Game`, the recorded inputs and both seeds. Per-game
hooks check external calls and supply only declared replies. The runner compares
draws, effects, returns, outputs, all listed writes and both final seeds. A snapshot
of every binding catches extra changes. Write-only destinations may be absent from
`pre`, so their recorded final values are checked even in `unchanged_writes`.

### Scenario replays

`simant/session.hpp` implements the sound-off `logical-v2` profile for Tutorial,
Quick, Full and Experimental games. The core sets the reference geometry.
The replay independently validates it against the original resources before
applying `new_game` with startup seeds. At each pass head, call `submit` in file
order. A true return from `begin_pass` means a step completed and the game can be
observed before redraw. Call `finish_pass` even for idle passes, except at the terminal
observation. The first step installs the scenario seeds after generation and setup.
An end-game choice is armed at the final pass head and consumed after the timed
dialog, before that step's snapshot. It does not reseed the session. The replay's
single save slot lives in memory. Selecting a file redraws exposed windows, and
the save confirmation advances the logical clock.

The `test_headless` harness translates recorded inputs for the public driver,
compares both RNG streams, every semantic audio request and the optional
DOS call trace at each pass against a separate replay, and checks the output
against the pinned snapshots. Five
scenarios also interleave const observations and scene queries across planes
and compare snapshot bytes with the plain run.

The `replay` executable reads the scenario and original resources and writes one
`simant-snapshot-v1` JSON line per step to standard output. The Python comparator
launches it and reads the reference snapshots separately. For example, in PowerShell
from the repository root after building with the MinGW generator, run

```powershell
$env:SIMANT_ASSETS = "D:/Prog/simant_recon/assets"
$env:SIMANT_SCENARIOS = "D:/Prog/simant_recon/build/current/handoff/scenarios-v2"
python oracle/compare.py build/check/oracle/replay.exe quick-normal
```

Omit the name to check every case in the capture directory's `results.json`.
To emit observations directly, run
`build/check/oracle/replay.exe "$env:SIMANT_SCENARIOS/quick-normal/scenario.json"`.
CTest's `test_scenarios` uses the sibling reconstruction's `scenarios-v2` directory by
default and skips with code 77 if that default directory is absent. An explicitly
configured directory, the case list and all listed inputs and snapshots must exist.
The comparator checks each step count against both the scenario and the case list.
The Yard refresh stamp belongs to the session across new games and loads.
Its initial value follows the reference launch (decision D5).
The application test runs the same package with and without sound at two
frame cadences and checks both the captured state and the replay output.
The catalogue test matches control
bindings against the exported command list and records the DOS-only exclusions.

### Random play

CTest runs 224 sessions of 48 outer passes with the original assets. For longer runs,
`python tests/soak.py --games 1000 --seed 30000` uses 1,000 passes per session by
default. Pass the built executable as the first argument to use another build.

```powershell
python tests/soak.py --games 1000 --seed 30000 --write build/gcc.txt
python tests/soak.py build/msvc/oracle/soak.exe --games 1000 --seed 30000 --compare build/gcc.txt
```

Each seed starts an independent session. SplitMix64 generates inputs, including
occasional new games and modal replies. The runner tries commands on a copy because
the scenario dispatcher checks the result as well as the preconditions. Counters
cover the 122 session operations. Refusals include unavailable commands and cancelled
prompts. The runner reports zero-seed stops and named machine-byte exclusions separately. The generator submits queen
cheats at the right edge and surface walk clicks with the player in a nest.

`CheatKeys.queen-right-edge` and `processEdit.cross-plane-walk` share the named
neighbours in `nest_life_byte`. At column 64 black occupancy continues into red
occupancy. Red continues into the surface X, Y, mode, type and status lists, each
with 1,001 entries. Queen creation, movement, partner checks, takeover in
`YellowDeath` and reload use those same bytes. Reload deposits surface, black and red lists in that order,
descending from each inclusive end. A walk probes the player's plane with the
clicked coordinates. Both 254 and 255 centre the view because the subsequent
bounds-checked `GetLife` returns -1 for a nest column beyond 63.

Under `DoAntSimA.queen-live-slot` a red queen can change a live surface
coordinate without clearing the old marker. A turn uses the stored unsigned
bytes. Current and proposed tiles use `64*x+y` in the terrain or life arrays,
continuing through the black and red nests into black exits or surface X.
Movement narrows the new coordinates only on storing them. Scent reads and
deposits use `32*(x>>1)+(y>>1)` with the actual arguments, including the
already halved arguments of a failed forage. Only the eight direction-search
neighbours mask the axes. Writes change the named destination, including
the reserved scent grid and individual bytes of yard seeds.

The live-position check allows a displaced axis only for the matching byte
of a live queen stamp or its continuation. The diagnostic follows movement,
shifts and compaction and ends on replacement, clearing or return to range.
For reload the runner keeps that history alongside each save, outside the
original file format.

`DoAntSimA.queen-machine-bytes` excludes the alignment byte at BT+4096
or RN+2048 and the gap at RT+2610 through RT+2623. For the other red trail
neighbours the resource reader verifies the S27 data in `SIMANT.EXE` and
loads the header, shortage format and reachable save descriptors. It applies
the reference launch paragraph `0824h` to the segment words. These bytes are
mutable. Access without the resource and save or load after a descriptor
changes raise a `Fault` naming the same record. The headless test checks the
descriptor bytes against original memory samples in `queen-live-homing`
because the logical captures omit them.

After each pass, including idle passes, the runner checks the non-hypothesis rules
from `oracle/invariants.py` in the reconstruction. It loads a save into a fresh
recipient, checks the preserved fields and verifies the rebuilt life grids. It hashes
the complete snapshot JSON with FNV-1a 64, one LF per pass, using the pass number
as the snapshot index. Each digest record gives the seed, passes, simulation steps,
digest and stop status. To isolate a discrepancy, run each build with
`--games 1 --seed S --passes N --trace` and compare the per-pass digests on stderr.

## What is not here

No DOS memory model, segments, heap handles, VGA registers, interrupt timing, overlay
manager or original window manager. Information those structures carried (which windows
are open, which animation is running, what is queued) is kept as logical state. The
original save format is read and written by a persistence module as a file format, not as
a memory image.
