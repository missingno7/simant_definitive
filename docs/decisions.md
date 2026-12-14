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

## D6. The presentation is designed anew; the original interface is reference (owner, 2026-12-12)

The owner reviewed the application whose windows had been recomposed from the original's
window definitions, control bitmaps and menus, and rejected that direction: it is not a
request to polish that interface. The product is a modern game built on the original
simulation (AGENTS.md, "What we are building").

Consequences:

- The earlier working rule "our own layout, the original's content" for the application,
  and the window recomposition in `app/` that followed it, are superseded. That
  application stays as the working reference frontend, with its tests, until the new one
  replaces it; it gets no further polish.
- `core/` gains a presentation-independent interface and loses what only a DOS-shaped
  frontend needs. Logical view state that the original's gameplay depends on stays in the
  simulation as logical state with semantic commands; physical presentation state (camera,
  zoom, panels, resolution, extra views) lives only in the frontend and cannot reach the
  simulation.
- Menu and dialog text in the original's ROM font (former owner question 4) is moot for
  the product: the new presentation uses modern typography with a font we may ship.
- The presentation technology is chosen by evaluation on its suitability; no engine or
  large framework is added for appearance.

## D7. (Superseded in part by D11 and D12) The view's effects on the simulation stay, as explicit logical state; the renderer is passive (owner, 2026-12-12)

In the original, what is shown feeds the simulation (26 documented effects,
`simant_recon/docs/presentation-effects.md`). The owner's decision:

- The original's presentation-dependent behaviour is retained for now as explicit logical
  state in `core/`, with the deterministic reference scheduling. No separate modern
  gameplay mode is introduced.
- This must not dictate or constrain the interface design. The frontend may show any
  number of views at once (surface, both nests, strategic map, inspectors). Opening an
  inspector, resizing a panel, changing the layout, rendering additional views, zoom,
  resolution and frame rate consume no simulation random numbers and change no game state.
  The renderer is entirely passive.
- A logical primary view is acceptable as an internal compatibility concept if it
  represents the original's scheduling and visibility conditions accurately. The
  original's logical view states can hold at the same time (selected plane, edit origin,
  map mode, yard mode, which views are logically open, options); they are not collapsed
  into one enumeration where that would lose behaviour.
- The implementation keeps three kinds apart, visibly, so that an individual artifact can
  be reconsidered later without restructuring the engine:
  1. **rule**: a genuine gameplay rule that depends on a logical game mode or a player
     action;
  2. **artifact**: a historical presentation side effect, including incidental
     consumption of the simulation's random stream by drawing, sound selection or
     animation;
  3. **physical**: visibility on the real screen, window layout, viewport size, zoom,
     resolution, frame rate. These have no path into `Game`.
  Each of the reconstruction's effects is assigned one of the first two kinds at the place
  where the core implements it.

## D8. Desktop first; ant chatter keeps the original default (owner, 2026-12-12)

- Desktop is the primary target for now. Touch support must not constrain the desktop
  experience or drive interface decisions prematurely; touch compatibility is kept in mind
  where it costs nothing, and tablets are addressed properly once the desktop experience
  is one we are happy with. Prototypes are designed and judged for desktop.
- Ant chatter (the original's "Silly" option) remains a supported feature, as part of the
  game's personality. Its default stays the original's (off) until it can be evaluated in
  the modern presentation; it does not need to be a prominent option on the new-game
  screen.

## D9. (Schedule superseded by D11 and D14) One deterministic, sound-independent timeline (owner, 2026-12-12)

The goal is to preserve the original game, not its historical hardware architecture.

- There is a single timeline: the verified sound-off DOS schedule. Enabling or disabling
  music or effects, changing audio devices, replacing assets, changing their duration, or
  running without an audio system never changes simulation results.
- Where an event needs a pause, an animation or a timed transition, that is an explicit
  logical property of the event, independent of physical playback. The game never waits
  for the audio device.
- No separate gameplay mode is introduced for this.

## D10. Audio is a semantic boundary; the historical driver is a backend (owner, 2026-12-12)

- The core expresses audio intentions only: play this effect, play or stop this music,
  start or stop this ambient sound. The audio system decides how they are realised. The
  core does not depend on sound cards, driver modes, IRQs, PIT frequencies, sample rates,
  voice allocation, PCM formats or playback positions, and nothing from playback flows
  back into the game.
- The existing DAC renderer stays as the working original-audio backend and as reference.
  Its architecture does not define the game's audio interface. Whatever of the historical
  driver model the core still carries is removed or reduced to explicit logical
  scheduling.
- Replacing an effect, using another recording or arrangement of the music, or new audio
  assets must not require a change in the core.
- Behaviour is preserved as under D7: the verified random draws and logical side effects
  that the original performs in audio-related code stay, explicitly, tagged as rule or
  artifact. An artifact that can be removed without changing the reference simulation is
  removed; one whose removal changes it is a separate decision, never hidden inside a
  refactoring. The audio backend never draws from the simulation's generators.
- Tests show that different backends, asset durations, mute settings and the absence of
  an audio device give identical simulation results for identical logical inputs.
- A minimal boundary is enough; no framework, no further historical devices now.

The Windows and Macintosh editions are compared (speed tables and pacing, the relation
of simulation steps to window updates, random draws during window updates and audio
operations, music servicing, completion checks and modal waits, behaviour with music and
effects disabled) to learn which mechanisms were platform-specific. The findings inform
our understanding; they do not replace the DOS reference schedule. The Windows edition's
help mode (click anything to learn about it) goes into the Guide of the new interface.

## D11. (Amended by D23) The product engine has no desktop; the DOS schedule is a development-only reference (owner, 2026-12-13)

Supersedes the parts of D7 that kept the original's logical view state in `core/` and the
part of D9 that made the DOS schedule the product's timeline. Evidence and reasoning:
[reassessment.md](reassessment.md).

- **One maintained implementation of the shared simulation.** 364 of 374 paired simulation
  functions are the same in DOS and Windows; nothing is rewritten from Windows source.
- **A development-only reference library** holds the DOS schedule, the logical desktop and
  the redraw-time effects. It drives the same simulation functions; every comparison with
  the DOS original keeps running against the code the product ships.
- **The product engine has no historical desktop, viewport or redraw scheduling,** and the
  product has no selectable legacy gameplay mode.
- Historical differences are expressed by the simplest means that keeps them out of the
  simulation's structure: small explicit policies, compile-time configuration or isolated
  adapters. No pervasive legacy flag, no abstraction framework, no duplicated simulation
  logic.
- The verified state before this change is tagged `dos-reference-2026-12-13` (reconstruction
  tag `definitive-baseline-2026-12-13`).
- Passing the historical reference tests is not product correctness. The product
  configuration is tested directly.

## D12. What may influence the simulation (owner, 2026-12-13)

The distinction is not gameplay randomness against cosmetic randomness, but whether an
external presentation decision can influence the simulation. A random draw made
deterministically inside a simulation operation, independent of presentation and audio
settings, stays where it is. Anything gated on view state, redraw, focus, zoom, the host
clock or audio leaves the engine. Camera, inspectors, additional views, resolution, frame
rate, focus, music and effects never alter the simulation; the whole game runs with no
renderer, audio backend or interface.

Approved individually:

- The walking cat's meow interruption always applies.
- Fight and insanity animations are visual. They no longer modify terrain or unrelated
  ants. All intentional combat, death and other gameplay consequences are preserved.
- A move through a nest entrance completes on crossing, whatever level is displayed.
- The uncalled colony-migration helpers stay documented and are not exposed as mechanics.

## D13. Windows differences are adopted one by one (owner, 2026-12-13)

Windows corrections are adopted; where the Windows difference looks like a regression the
DOS behaviour stays. Each is documented individually with both editions' behaviour and
source reference, and has its own test. Automatic queen dispersal is the default for a new
game (Windows), with the manual choice still available to the player. The DDE link and the
network server/client mode are documented in the reconstruction and not implemented.

## D14. One deterministic simulation clock (owner, 2026-12-13)

A single clock advanced by simulation progress, independent of presentation, hardware and
audio. DOS Normal calibration is the starting point; resulting event frequencies, balance
and progression are verified by controlled comparisons, not assumed. Intentional
pause-walking is preserved. Game speed determines how quickly simulation time passes; it
does not change the rules.

## D15. Historical defects are defined robustly (owner, 2026-12-13)

The robust corrections of [reassessment.md](reassessment.md) section 6 proceed, each
documented with the original behaviour. For the two cases whose intent is not established
(egg payload of a controlled carrier; the tile of a hole dug in the house) the observable
original behaviour is kept where it is safe and well defined; no unsafe memory access is
retained because its meaning is uncertain. Stable entity identities must not change the
original iteration order, compaction or targeting.

## D16. Frontend: working client, technology open (owner, 2026-12-13)

The current frontend stays as a working client and prototype; substantial visual polishing
is paused. SDL3 with a custom painter is not a commitment: SDL3 may stay as the world
renderer while an existing UI technology carries the interface. Decided when the engine
contract is complete. The decision rests on practical prototypes of one representative
screen in each candidate ([rendering.md](rendering.md), "UI technology remains open"), not
on a comparison of feature lists; the current CPU rasteriser is not optimised meanwhile,
and it stays for historical verification and headless rendering (owner, 2026-12-13).

## D17. Reconstruction serves the engine (owner, 2026-12-13)

The DOS whole-image match and the remaining non-exact functions are paused unless a
specific engine question needs them.

## D18. The engine contract (owner, 2026-12-13)

Acceptance criteria for the engine, applied as the migration proceeds, not a reason to
rewrite verified algorithms. The measure: with the product frontend deleted, another
developer builds a completely different SimAnt interface from the public engine API and
the decoded assets alone, without reading the reconstruction, touching simulation
algorithms, interpreting historical draw lists or reproducing hidden presentation state.

1. **Small public API.** One coherent product interface. It exposes no historical window
   state, keyboard flags, reference input samples, sprite indices or DOS memory layout.
   Public commands, coordinates, planes, entities, events and results use domain types;
   the original numeric types stay internal.
2. **Hooks are transitional.** The virtual hooks on `Simulation` (55 at commit `3f4efd5`)
   are replaced by typed events, explicit inputs and pending decisions; what remains is a
   narrow compatibility mechanism for the reference library.
3. **State is separated**: mutable simulation state, immutable tables, presentation
   preferences, historical compatibility data.
4. **Stable entity identities** survive compaction and movement between lists, with
   defined semantics for death, reproduction, body exchange, replacement and patch
   transitions. Iteration order, targeting and the storage model are not changed for it.
5. **No bypass.** A client cannot skip gameplay validation or break invariants through
   the product API. Availability and execution share one validation; a refusal carries a
   reason; a stale or invalid reference is handled safely.
6. **Native persistence** is deterministic and complete: pending decisions and commands,
   identities, clocks, both generator states.
7. **The product does not depend on the reference library**, directly or transitively
   (resources, rendering, audio, frontend). A product-only build configuration proves it.
8. **The product engine is tested directly**: determinism, invalid commands, malformed
   saves, long deterministic runs, sanitizers; not mainly through the historical `Game`.
9. No generic engine framework, no ECS, no speculative abstraction.

A focused maintainability and API review happens once the engine is functional and before
substantial frontend development resumes.

## D19. The engine serves any modern interface (owner, 2026-12-13)

1. **No assumed interface.** No primary or active view, viewport size, active window,
   control arrangement, camera, zoom or render rate; the player may watch every plane,
   the yard and statistics at once. Gameplay context is told apart from presentation
   context.
2. **Semantic observation of everything the simulation represents**: terrain, tunnels,
   entrances and obstacles; food, eggs, stones; each ant with caste, colony, activity,
   direction and load; the controlled ant with orders, movement state and available
   actions; other creatures; weather and events; pheromone fields with their real
   intensities; colony behaviour, production, population and resources; yard and house
   progress; history, statistics, score, tutorial. Nothing is invented to enrich the API.
3. **Transitions are stated, not guessed.** For interpolation at any frame rate the
   engine says what happened between two steps: ordinary movement, relocation, change of
   plane, creation, removal, change of direction or activity, combat, death, change of the
   controlled body, world regeneration and patch transition. No second, continuous
   simulation.
4. **Layers, not draw lists.** Terrain, objects, entities, pheromones, environment and
   overlays are independently available. The original draw lists and renderer are
   historical reference, not the access path.
5. **Semantic events** with entities, places, causes and step: what happened, never which
   dialog, redraw or animation to run. Transient events, persistent state and mandatory
   player decisions are distinct.
6. **Actions are asked for by subject**: what can be done now with this entity, cell,
   colony or patch, by game rules, addressed directly with semantic parameters.
7. **Frontend state stays in the frontend**: tracking, tabs, graph colours, sorting,
   units, layout. Tutorials keep their objectives and progression without requiring a
   particular historical window or button.
8. **Checked by small, deliberately different clients** on the public API only: a
   headless command client, a world inspector over every plane, an entity tracker, a
   statistics/events/actions observer without rendering, and a multi-view client that
   issues commands.
9. The frontend technology stays open (D16) and does not shape the engine.

## D20. (Anchor clause amended by D23) Differences are explained causally (owner, 2026-12-13)

Statistics are a diagnostic and a system-level sanity check, not the method of
establishing correctness, and nothing is tuned to reproduce historical aggregates. An
unchanged algorithm given identical meaningful inputs and random values produces identical
results. For every rule policy and other intentional modernisation: the original behaviour
with its sources; the change enabled in isolation from an exact DOS anchor; the first
divergence (function, condition, state mutation, random draws) shown to be exactly the
intended consequence; a targeted regression test; interactions between policies where
they share code, state or draws. Later divergence after an intended change of the random
sequence is not traced individually. The exact DOS anchor stays reproducible; switches
and diagnostics that existed only to isolate a difference are removed from the product
engine once the difference is understood, documented and tested.

## D21. Subsystems are closed one by one (owner, 2026-12-13)

The product is built from independently understandable and replaceable layers: simulation
and rules; game lifecycle, commands and decisions; entity identities and semantic world
observation; persistence; original asset decoding and semantic artwork definitions;
rendering, animation and cameras; audio; user interface and input; historical reference
and verification. The simulation does not depend on presentation, and presentation does
not reconstruct or duplicate simulation logic. Separation is kept proportionate to the
size of the game.

A layer is **complete** when its original behaviour and the relevant edition differences
are understood and documented, all meaningful functionality and content are accounted
for, modernisation decisions are recorded, remaining uncertainties are resolved or
excluded with a reason, it has clear responsibility and ownership of its state, its
interfaces are explicit and sufficient, its behaviour is independently verified, its
historical compatibility mechanisms are isolated from the product, and work on other
layers does not require reopening it. Researched, documented, implemented, verified and
complete are reported as different states ([STATUS.md](../STATUS.md), "Layers").
Investigations converge on conclusions, contracts and closure criteria in the existing
registries and documents; they do not open an expanding backlog or parallel reports.

## D22. Source-driven engineering (owner, 2026-12-13)

SimAnt is treated as a game whose source we have: a byte-exact Windows reconstruction, a
DOS reconstruction that is byte-exact in nearly every game function, and the registries.
The source is the primary authority. A subsystem is approached as software: its
responsibilities, the state it owns, reads and writes, inputs and outputs, callers,
algorithms, constants and probability distributions, transitions, invariants and
interactions are established by reading the DOS and Windows code together.

* Where the source settles a question, no empirical investigation is launched to
  rediscover it. The original executable is run for a specific question only where the
  implementation is ambiguous, relies on undefined behaviour, depends on machine state or
  cannot be resolved statically. That exception is not the default.
* Tests verify implementation; they do not discover the game. Preferred are directed
  tests derived from the source: identical inputs and initial state, controlled random
  values, named conditions and branches, expected mutations established independently of
  the code under test. Whole-game scenarios are integration and regression tests.
  Statistics are secondary diagnostics. Not observing an event does not prove it
  unreachable; reachability is established from producers and guards in the source.
* The reference library, the exact DOS anchor, the differential tests and the captures
  stay as tools. They are not the product architecture. Historical complexity is not
  kept in the product because an existing test expects it: the historical test stays in
  the reference layer and the intentional change gets its own product test.
* A subsystem is **understood** when its meaningful behaviour is explained from the
  source, its uncertainties are resolved and its contract with the rest of the engine is
  clear; **implemented** when that contract exists in clean, maintainable code;
  **verified** when directed and integration tests establish that the code meets it.
* Native persistence is verified directly at diverse boundaries (pending decisions,
  partly completed operations, lifecycle transitions, patch changes, active environment
  events); identical scenario replays establish correctness within those scenarios, not
  completeness of the state model. Valid native product states are distinguished from
  historical states that an imported save may contain.
* Stable identities do not silently change targeting semantics: intentional targeting is
  told apart from accidental slot reuse after compaction, and the chosen product rule is
  documented with the original behaviour.

## D23. Definitive is the clean implementation; the DOS reference leaves the product tree (owner, 2026-12-13)

Definitive is the game we would write with the original source in hand, not a
reconstruction that is gradually cleaned. Historical accuracy belongs to `simant_recon`
and `simantw_recon`. Continuous whole-step equality with DOS no longer shapes this
repository.

* **Anchor.** The revision at which step-for-step equality with DOS was proven is kept as
  a tag (`dos-anchor`) and stays reproducible there. This amends D11 (the reference
  library is no longer part of the active tree) and D20 (the anchor is reproducible at the
  tag, not on current code).
* **Regression baseline.** State hashes of the product engine, recorded after its
  intended rules were causally verified, protect behaviour-preserving refactoring. They
  never legitimise behaviour that was not verified.
* **One behaviour.** The compatibility switches are resolved to their product values and
  the historical branches deleted; the directed test of each rule stays.
* **Natural interfaces.** Historical hooks are replaced by simulation operations,
  explicit inputs, typed events and pending decisions. The public API replaces the
  obsolete interfaces; it is not a layer above them. Mutable state is encapsulated.
* **No reference in the product.** No product library depends on the reference library;
  superseded frontend prototypes are archived.
* **Original saves** are still imported, through an isolated format conversion that
  produces valid engine state. It is not a reason to keep the historical state model or
  the DOS session.
* **Verification.** Source-derived directed tests and comparisons of single functions
  with the original are kept where they are valuable and do not distort the
  implementation. No replacement compatibility framework is built to preserve every
  historical comparison.
* **Consolidation.** After the cut, and as each subsystem closes, remove obsolete
  fields, adapters, wrappers, diagnostics and historical concepts, and express code more
  directly where gameplay is unchanged. Reports state what was removed and simplified,
  and `STATUS.md` tracks the indicators (hooks, switches, public mutable state,
  dependency boundaries, layers a command passes through). Line count is not a target.
* **Standard.** An experienced C++ developer who does not know the reconstruction
  understands the product code as an ordinary game engine.

## D24. Gameplay fidelity is a product acceptance criterion (owner, 2026-12-13)

D23 removes historical implementation constraints, not gameplay requirements. An
experienced SimAnt player recognises the original in mechanics, behaviour, difficulty,
balance, pacing and the interactions between systems.

* Algorithms, constants, probability distributions, update order, timing relationships,
  state transitions and emergent behaviour are preserved wherever no change was
  explicitly approved. The reconstructed source is the authority.
* Every meaningful player-observable difference from the chosen original behaviour is
  one of: an approved modernisation, an intentional combination of DOS and Windows
  features, or a documented correction of an original defect. Each is listed once, in
  [engine.md](engine.md). Anything else is treated as a potential implementation defect.
* Regression hashes protect refactoring; they do not establish fidelity. Directed tests
  of the original gameplay contracts and their interactions are retained.
* Before release, a gameplay fidelity review from an experienced player's perspective:
  complete Quick and Full games, colony development, strategic behaviour, combat,
  environmental events, pacing and difficulty. It is an acceptance step, not a
  statistical campaign and not a reason to restore the compatibility architecture.

## D25. A caste or behaviour preset takes effect when chosen (owner, 2026-12-14)

In DOS and Windows, choosing a caste preset changes the displayed shares and turns
automatic control off, but the production targets are recomputed only when the player
drags in the triangle (`ProcCasteEvent`, `cvtLevels2IdealCaste`). The owner asked for
whichever serves the architecture better. The product applies a preset immediately: the
settings a player sees and the targets the simulation uses are one state, and the API
does not need to expose two. This is a documented correction (D15, D24), listed in
[engine.md](engine.md); the same rule applies to behaviour presets if the source shows
the same split there.

## D26. The interface is SDL3 with Clay and a small widget set (owner, 2026-12-14)

Decided after the trial recorded in [rendering.md](rendering.md): one screen built four
ways (hand-written painter, painter with Clay, RmlUi, Qt Quick), measured, and judged on
anonymised screenshots by reviewers who built none of them. Clay and Qt Quick reached
the same visible quality; Clay ships almost nothing and has no licence obligations.

* SDL3 for window, input and drawing; Clay for layout; SDL3_ttf (FreeType and HarfBuzz)
  for text. We do not write our own text shaping.
* UTF-8 and Unicode throughout. Accented European languages, Czech included, are
  supported properly from the start. Interface strings are localisable and layouts
  accommodate translations of different lengths.
* The text layer must be able to take additional scripts and font fallback later.
  Right-to-left layout, complex input methods and screen-reader integration are not
  required for the first release.
* Keyboard navigation, scalable interface, high-DPI support and clear visual feedback
  are required.
* Nothing in the architecture may needlessly prevent later touch support or
  accessibility improvements: widgets carry a role, a label and a state, and input
  reaches them as abstract actions, not as mouse coordinates only.
* A small, reusable collection of well-designed widgets. It must not grow into a general
  interface framework: a widget exists because a game screen needs it.
* The interface feels like a polished modern game, not a desktop application or a
  developer tool.

This closes D16's open question. No further technology evaluation.

## D27. The interface is designed as a game, from gameplay situations (owner, 2026-12-14)

The owner rejected the technology trial's screen (inspector, transition log, statistics
dashboard) as any basis for the product: "It looks like an internal simulation debugging
and monitoring tool, not a polished modern game." That screen tested toolkits only; its
layout, components and information hierarchy are not carried forward. The technical
choice of D26 does not constrain the artistic direction.

* The world is the main attraction. The interface feels like part of a game and gives
  SimAnt its own coherent visual identity, in which the original artwork and the modern
  elements belong together.
* Information is presented by its importance to the player, not by its availability in
  the engine API. Common actions are immediately understandable. Detailed statistics and
  inspectors are contextual or on demand.
* Identities, simulation steps, raw coordinates and transition logs belong to optional
  developer tools only.
* Typography, iconography, colour, spacing, animation and composition are used
  deliberately. No generic dashboard look.
* The design is reconsidered from the ground up, informed by how established games
  organise information, contextual actions, world interaction, hierarchy, overlays,
  progression, feedback and attention (Empires of the Undergrowth, Oxygen Not Included,
  Against the Storm, Factorio and comparable colony and simulation games), without
  reproducing them.
* Several genuinely different directions are developed as interactive prototypes on the
  live simulation and renderer, each shown in the same gameplay situations: starting and
  developing a colony, controlling the yellow ant, exploring the surface, managing the
  nest, observing and influencing colony behaviour, fighting the red colony, expanding
  across the property, responding to threats and events. They are judged on player
  experience, visual coherence, usability and SimAnt's identity.
* No prolonged theoretical exercise. The earlier mock-up rounds
  ([design/selection.md](design/selection.md)), which the owner found considerably
  better than the trial screen, are input to this work, not its conclusion.

## D28. The engine stands without our frontend; SimAnt itself is the design reference (owner, 2026-12-14)

**Independence and handover.** Definitive must remain valuable if our own frontend does
not meet expectations. Others may build their own interface, replace the renderer or
take a different artistic direction, without reconstructing the game or learning our
history.

* The SDL3 and Clay frontend is one consumer of the engine, not part of the simulation.
  Replacing the whole frontend requires no change to the simulation.
* The engine exposes all meaningful gameplay functionality and observable state through
  a clean, documented interface.
* Camera, selection, layout, overlays, interpolation and presentation state live outside
  the simulation. No frontend-specific assumption migrates into the engine.
* The renderer is replaceable on its own. Semantic artwork selection (which original
  picture stands for what the engine reports) and the decoded assets are usable without
  our drawing backend.
* No plugin framework and no abstraction added for hypothetical extensions.
* Before handover, concise documentation explains: how the simulation is organised and
  how its subsystems interact; how to create a frontend on the public API; how to consume
  commands, events, snapshots and identity transitions; how to load and use the original
  assets; how to replace renderer, artwork or audio presentation; how to build and test
  an engine-only application.
* The test: another developer takes the engine and builds their own SimAnt around it
  without our frontend.

**SimAnt as the primary design reference.** Understanding the source is not the same as
understanding the game. Before a direction is chosen, the design work studies the
original as players and its designers saw it: the Maxis manual in full, the in-game
tutorial, the Windows Help, cards, messages and advice, the DOS, Windows and Macintosh
interfaces, the SNES adaptation and its manual, developer interviews, contemporary
reviews, player guides and recorded play. It separates design intent from player
interpretation and from technical limits of the time. The manual's terms are the starting
point: the player is the intelligence of the colony, and SimAnt is a Software Toy. It is
not assumed to be a conventional real-time strategy game, colony manager or dashboard.
Modern games are references for interface quality only.

**The original's visual vocabulary is used.** A visual catalogue of the original reusable
artwork (interface bitmaps, buttons, icons, cursors, illustrations, cards, animations,
fonts) is prepared and reviewed as images. Elements are reused, adapted, redrawn or taken
as inspiration before generic icons and widgets are invented.

These findings go into the running design round ([design/simant-identity.md](design/simant-identity.md))
and the prototypes; they are not a separate documentation project.

## D29. The interface follows the Windows edition, with original graphics and DOS colours (owner, 2026-12-14)

The design round of D27 is closed without building the alternative directions. The owner
chose one: rebuild the layout of the Windows edition of SimAnt exactly (its menu bar with
ordinary drop-down menus, its view windows, its separate control panels), using the
original button and panel graphics as they are, in the DOS edition's artwork and
16-colour palette where both editions have the same element. Original pictures are the
controls themselves: they are not wrapped in new buttons, labelled, restyled or redrawn.

Removed limitations, and nothing else: the interface scales by a whole factor, the
window is freely resizable and the views use the space, scrolling and zooming are smooth
with crisp pixels. The requirements of D26 (Unicode, Czech, localisable text, keyboard
use) and D28 (engine independence) stand. D6's freedom to redesign the presentation is
narrowed accordingly; the December mock-up and the baseline frame built from it are
reference only.

### D29 clarified (owner, 2026-12-14)

* **The Windows edition is the single reference** for the interface, the interaction
  model, window organisation, menus, controls, dialogs and player workflows.
* **The DOS edition is the preferred source of artwork and colours** wherever
  equivalent artwork exists. An element that exists only in Windows uses the Windows
  artwork and behaviour; no DOS equivalent is forced.
* Interaction patterns of the two editions are not mixed, and no layout or control is
  invented where the Windows edition has a suitable one.
* We reproduce the Windows edition's user experience, not its software architecture or
  its technical limits: the Definitive engine, native rendering, any resolution,
  resizing, high-DPI scaling, smooth scrolling and zooming stay.
* The objective is a coherent, complete and playable native SimAnt. Individual aspects
  are modernised afterwards, deliberately, from actual play.

### D29: judgement per element (owner, 2026-12-14, refines the clarification above)

Neither edition is followed blindly. The DOS edition is largely a port of the Macintosh
design; the Windows edition adapted parts of it to Windows. For each feature, look at
how both editions did it and why, and choose what makes most sense for Definitive,
weighing fidelity to the game, usability, visual coherence and what feels natural on a
modern computer:

* preserve the original approach where it works well;
* take the better solution where one edition has it; combine both where they
  complement each other naturally;
* improve what was clearly shaped by historical technical limits;
* the test is what the original developers would have done with today's technology,
  keeping the game's identity and interaction philosophy.

The result must be coherent and recognisably SimAnt, not an arbitrary mixture. The
Windows edition's organisation with DOS artwork remains the starting point. The
supervisor decides individual elements without asking, and records each choice that
departs from both editions, or picks one over the other for a reason, in
`docs/windows-interface.md`.

## D30. Artwork from both editions, chosen per element behind semantic identities (owner, 2026-12-14)

Every element of the Windows interface is mapped against the DOS artwork and function:
whether both editions have it, how they differ (appearance, colours, dimensions,
function, interaction), which has states or art the other lacks, and which serves
Definitive better. The images are compared visually and decided one by one, keeping a
coherent whole. The richer, more colourful DOS artwork is generally preferred where it
fits; Windows artwork is used where it is better or has what DOS lacks, and no DOS
replacement is forced on a Windows-specific control. Definitive may require the data
files of both editions.

The choice lives in a shared resource layer: the frontend asks for a button, icon,
illustration or animation by semantic identity and does not know which edition supplies
it. The existing catalogue (`tools/art_catalogue.py`) and `docs/windows-interface.md`
are extended; no second inventory is made.

## Owner decisions

D1 (language), D6 (presentation), D7 (logical view), D8 (desktop first, chatter default), D9 (one sound-independent timeline), D10 (audio boundary) and D11 to D22 (engine-first direction, engine contract, causal verification, layer closure and source-driven method, 2026-12-13) above. Open candidates are raised in [../STATUS.md](../STATUS.md) with the original behaviour,
evidence, alternatives and a recommendation.
