# Game engine

[Engine](../engine/include/simant/engine.hpp) owns one game. Its operations
run synchronously. A client supplies decoded assets, seeds, commands and
elapsed time. The simulation owns both random streams and all clocks.
See the [references](#references) for conversion, guards, identity and
[approved differences](#player-observable-differences).

## Starting and driving a game

Construct `Engine(GameType::quick, seeds, sine)` with three independent
[seed inputs](../engine/include/simant/game.hpp) and the signed 64-sample
table from [decode_sine](../resources/include/simant/decode_content.hpp).
Generation uses the generation input for both samples. Play starts with
the supplied simulation and runtime streams before any command.
`NewGame` replaces the game, including outputs, credit, decisions and
identity namespace. Discard old selections and decision IDs at that point.

```cpp
using namespace simant;
Engine game(GameType::full, {2, 12345, 305419896}, sine);
Command action = QueenDropOrLift{};
if (game.can(action) == Admission::allowed) game.apply(action);
game.step();
```

Issue [commands](../engine/include/simant/commands.hpp) synchronously
between steps. `can` is a pure query. `apply` repeats it and returns the
same typed refusal without consuming draws, posting outputs or modifying
state. Missing observations return an empty optional. An invalid scenario
in the constructor or a zero interval throws `std::invalid_argument`.
Invalid commands including `NewGame` return an `Admission`. A violated
internal invariant raises `std::logic_error`. Allocation failures propagate.
After a move only destroy the source or assign a new engine to it.

For exact replay retain the starting inputs, commands, ordered answers,
direct steps and each `advance(elapsed, interval)` in call order. Even
`advance(8)` at Normal changes credit without completing a step. An
interruption spends its interval and increments game time. Its answer
can finish that step inside `apply` without increasing an advance count.
Command variant indices and IDs from a previous game are not stable keys.

* `default_action(at)` resolves the interaction at a local cell using
  `processEdit` and `processSpider`. Pass `Intent::travel` for ordinary
  movement. Explicit body and prey selection take precedence. Check the
  returned command with `can` or send it to `apply` for the usual refusal.
  `player_at(at)` tests the controlled marks or the spider's picking radius.
* `Walk`, `PickUp`, `Drop` and `Dig` use the controlled ant. `Stop`
  cancels movement of the ant or a destination set for the spider.
  A surface pickup is an attempt, including eating when hungry. A dig at
  the founding queen's feet can open a nest. `QueenDropOrLift` acts
  immediately. `FoundNest` requires the black nest at row 3 or deeper.
* `Attack`, `RequestFood`, `Exchange` and `TargetPrey` require a current
  ID. The body must match the target the simulation can select there.
  Exchange admits eligible black bodies or the spider. It needs room to
  release the old body, including both parts of a queen. An ant order
  remembers its original plane, position in the list and high type nibble.
  Movement cancels on an empty or out-of-count slot or a changed nibble.
  A qualifying replacement in that slot can become the target. Spider
  pursuit keeps its own storage and nibble test. Neither follows an ID
  through compaction. Brood pickup resolves the cell at arrival.
* `Recruit` chooses five, ten or the full quota of 1000. `Release` uses
  half the recruitment count or that count plus 100 for all. `SetAlarm`
  starts deposition on the surface. `SpiderWalk` supports fast movement
  on a clear target. `ToggleSpider` controls hunting and laser use.
  `SelectTarget` saves pause for body or prey selection. Cancel restores
  it. Direct prey selection starts pursuit, while selecting prey during
  explicit targeting also changes the spider command and ends selection.
* `SetAutomatic`, `SetPreset`, `SetBehavior` and `SetCaste` manage black
  allocations. Manual triples sum to 65535. Caste also accepts the rounded
  preset (32767, 16383, 16383) unchanged. `SetWarning` sets health
  thresholds. `SetNotification` controls pictures, advice, chatter,
  music and effects without changing the schedule.
* `Transfer` switches patches in Full. `MatingFlight` needs available
  reproductives. `SetDispersal` controls automatic release. Send
  `BeginPlacement` when starting manual placement. With a stored queen
  this turns automatic release off immediately. Cancellation spends
  nothing and leaves release manual. Without stock the request is refused
  and release is unchanged. `PlaceQueen` spends one queen within three
  patches on each axis and includes entry for direct callers.
  Both editions agree in `PlaceQueenInYard` (DOS `src/ui/view_commands.c`
  532-638, Windows `tu_simant_9D04_AddSomeAnts_18_reviewed` 703-818).
  Each clears the flag before waiting for a patch and exits on lost focus
  without restoring it. The client owns the preview and repeat gestures.
* `EnterExperiment` converts Quick. `LeaveExperiment` returns to Quick.
  `PaintWall`, `Excavate`, `PlaceAnt`, `PaintFood`, `PaintScent` and
  `Kill` each take a nonempty ordered stroke on one plane. Wall and scent
  require the surface. After the first sample, a changed cell triggers
  the tool once. Scent and kill also run once per subsequent sample,
  including duplicates. `Special` exposes the experimental actions by name.
* `LessonAction` reports a requested exercise such as inspecting
  population, navigating or using map help. Input remains available
  through the next tutorial poll. Movement, health, recruitment, exchange
  and other simulation goals use the actual game state.
* `step()` admits at most one step. A completed step returns true,
  including the last step. False can mean pause, an outcome or an
  interruption. Inspect `pending()`, `over()` and `black_won()`.
  `Pause` affects admission and target selection. A paused ant with a
  movement order advances the whole world until movement ends unless
  selecting a target. Idle pause admits no time. Resuming ends selection.
* Speed belongs to the caller. `advance(elapsed, interval)` accepts
  logical ticks and returns completed steps. Use 9 ticks for Normal, 21
  for Slow and a positive shorter interval for faster play. Split time
  at commands. Credit carries between calls and excess credit is lost
  when pause walking ends.

Camera tracking, centering, map and patch cursors, bookmarks, zoom,
windows, tool icons, button holds, key sequences, graph selections,
overlay visibility and percentage display are client choices. They have
no simulation operation. Inspection reads state. Help, file choosers,
quit and confirmation UI belong to clients. See [persistence](#persistence) for saves.
Migration gestures, system diagnostics and Windows network and DDE facilities have no commands.
Neither source establishes a player action that writes `GlobalKey` for
the rain or cat branches in `SimRain` and `SimCat`.

## Clock

For admitted step n the pass counter P is n, the audio tick T is 3n and
Mac time M is 9n. All start at zero. Normal reaches its seven-tick
deadline at the third private tick, about 6.07 steps per second at the
original sound-off rate. Clocks wrap at 32 bits. Deadline comparisons
retain their original signedness ([D14](decisions.md)).

Bird retries and departures use P + 20 and P + 30. The cat uses M + 200
and M + 600. Lessons use M. A human message expires at the first step
boundary strictly past M + 300. Only a bark strictly past its deadline
sets a new deadline of M + S(30) + 60. Theme rotation admits at
T >= stamp + 7200. Audio playback never advances these clocks.

## Events and decisions

Drain [events](../engine/include/simant/events.hpp) with `take_events()`.
Each event records its step, subject when known, place and a typed
payload. For example, `std::get_if<Death>(&event.data)` gives the cause.
For drowning, starvation and spray, `Death::surroundings` records the nine
passage classifications in row order around the victim after cargo release.
This lets a viewer follow `GetBestDir` before replacement and later list edits,
without replaying simulation mutations or consuming simulation randomness.
A fight involving the player includes the opponent at the time of the
encounter, even if it is gone by the end of the step. Equal timestamps
retain emission order. `take_audio()` drains ordered sound and song
requests. Drain each queue independently, including after construction.
The third queue, `take_transitions()`, records individual changes.

Event keys describe meanings. Use [event_content.hpp](../resources/include/simant/event_content.hpp)
for the original records and [cues.hpp](../audio/include/simant/cues.hpp)
for `AudioRequest::cue`. `PictureKey::none` means text only.
[Content references](handover/observations.md#content-references) remain numeric.

| Value | Original content | Lookup in `resources` |
| --- | --- | --- |
| `PictureKey` | Illustration | `illustration_id(key)` |
| `TextKey` | SHARED text list | `text_id(key)` |
| `PromptKey` or `PlayerNotice` | List 1010 | `prompt_index(key)` |
| `AdviceKey` | List 1020 | `advice_index(key)` except `clear`, which ends advice |
| `SpeechKey` | List 1200 | `speech_index(key)` |
| `Statistics::rating_index` | List 1900 | Rating index |

`OrderEnded` reports completion or the reason the active ant order ended,
with the subject and final goal. Match it to the last accepted walk, dig,
pickup, drop, attack or food request. Superseding an order ends the old one
first. An empty surface pickup can still move or find a new item on arrival.
A meal counts as completion. An exchange to the spider cancels movement.
An ant-to-ant exchange preserves the order on the newly controlled body.
`NewGame` discards the entire old stream.

A predator event identifies the encounter. Choosing a presentation
variant consumes no game draws.

`pending()` returns a copy of the outstanding decision. Supply its ID
when answering. Stale answers, invalid patches and answers of the wrong
kind leave the wait intact. While waiting, elapsed input is ignored and
the interrupted step has already spent its interval. Resolving a wait
can produce another decision. Check again before advancing.

* For relocation, call `apply(Relocate{id, {x, y}})` with a populated black
  patch in the 12 by 16 yard. The lost patch has already been cleared.
  The transfer event describes the accepted change. The engine resumes
  the interrupted operation on the replacement patch. It retains the
  caller's cursor, role, feeding coordinates or footprint scan bounds
  as needed. For example, an antlion finishes the original slot even
  if that slot lies outside the new active prefix. Earlier phases and
  clock increments never repeat.
* `apply(Acknowledge{id})` resumes after a payoff. A result belongs to a
  completed terminal step. Acknowledging it clears the decision and
  leaves the game over.

## Persistence

Copy an engine for an in-memory checkpoint. Copies include independent
output queues. For a native save, deliver or retain all three queues
first. `save()` throws `std::logic_error` if any queue is nonempty. This
keeps delivery under the client's control and prevents duplicate messages
and sounds after a reload. A decision remains pending after its event has
been delivered. It can be saved without answering it.

```cpp
auto events = game.take_events();
auto audio = game.take_audio();
auto transitions = game.take_transitions();
auto decision = game.pending();  // retain for presentation, leave unanswered
auto bytes = game.save();
```

`save()` returns bytes. `Engine::load(bytes, sine)` returns a new engine
or a `LoadError`. The client supplies the same 64 sine samples and handles
file I/O. With the same subsequent commands, answers and logical time,
the restored game produces the same state hashes, individuals, events,
audio and transitions. A brush command can also continue a stroke. The
client supplies the previously processed cell followed by new samples
with `continuation = true`. The client owns the held gesture across a load.

### Native version 1

| Byte offset | Encoding | Meaning |
|---|---|---|
| 0 | 4 ASCII bytes | `SANT` |
| 4 | u16 | Version 1 |
| 6 | u32 | Exact payload size |
| 10 | u64 | FNV-1a of the sine table, each sample prefixed with presence byte 1 |
| 18 | u64 | FNV-1a of the payload |
| 26 | Fields below | One game, with no trailing data |

All multibyte values use little-endian order. FNV-1a uses offset
14695981039346656037 and prime 1099511628211 modulo 2^64. The checksum
detects accidental corruption. It provides no authentication.

[One field walk](../engine/src/persistence.cpp) specifies the order for
both directions and `state_hash()`. This keeps a field addition in one
place. The file uses the original 8/16/32-bit simulation words, two's
complement for signed values, i32 for public coordinates and brood phase,
u8 for enumerations, and u64 for IDs, decision sequence and time credit.
Presence and Boolean bytes are 0 or 1. Arrays follow storage order.
Identity rows and the tile list have u16 counts. An absent individual
occupies only its zero ID. An absent optional occupies only its flag.

The payload covers the surface, colonies, both nests, all life grids and
physical list slots including the extra slot, cursors, counts, player,
creatures, yard, history, controls, clocks, scenario, tutorial, both random
streams, theme, identity records and allocator, decisions, credit, wait
operands and lesson input. A fresh Quick game in the tests uses 69,716 bytes.
Immutable tables come from the build. Draw observers and localized content stay outside the file.

The regression digest keeps its existing FNV widths and optional suffixes.
It includes immutable tables and the sine samples. It omits the independent
brood phase projection and uses the low credit word before the decision
suffix. Tests compare re-encoded bytes, individuals and the three streams
in addition to the digest.

### Valid native state

The reader checks lengths before reading or resizing. [Validation](../engine/src/validate.cpp)
runs on a private candidate. The converter also runs its world checks
before indexing a grid and the full checks after reconstruction. Neither
path publishes partial state. Validity means the following structural
conditions hold. It does not prove a particular game history.

* The active and selected patches fit 12 by 16. The surface is 128 by 64,
  the nests 64 by 64. Terrain set, tile ID and barrier agree. Hole columns,
  exits, rain and corpse coordinates fit their maps. The history ring has
  64 slots. Water is in 4..64. Cycle is 0..4096 and yard cycle is -1..1023.
  Scenario, tutorial goal, controls, presets, strategy and production
  choices follow the tables and dispatchers in `world_generation`,
  `lessons`, `strategy`, `controls` and `experiment`.
* The surface and nest counts are in 0..1000 and 0..500 respectively.
  The cursor admits -1 and the exhausted index. All stored coordinates
  fit, including inactive slots. Occupied slots must have a supported
  mode and queen partner probes must fit. Packed types, status bytes,
  terrain, scent, clocks and random words retain their raw values.
  Overlaps, tombstones, stale life, orphan tails and lagging counts are
  intentional possibilities. Stock and census words retain the full signed
  range, including wrapped queen awards and adjustments between counts.
* The player and goal have valid cells. Movement, cargo, command,
  direction, delayed food and target fields follow `DoAntMoveY`,
  `processEdit` and `SetMyLife`. An active ant order requires a physical
  target slot on its target plane. Predator states follow `MoveSpider`,
  `DoAntLions` and `DoPillar`. Direction, mode, frame and segment
  indexes are bounded. Pits use at most nine active slots out of ten.
  Indoor routes have frame data for nodes 0..15, 20 and 21. Exit nodes
  30..35 have nonzero denominators. Node 38 selects the outdoor route.
* Identity records have valid enums and cells, unique nonzero owners
  below the allocator, the current patch, no unfinished handoff, matching
  ant slots, actor counts, the spider cell from its physical sixteenths, and matching carrier ID and cell for brood.
  Tail parents and death subjects can name retired IDs. Zero denotes no
  subject. Sequence and allocator values stay below 2^63 to leave room
  for subsequent allocations.
* The pending ID is current, its patch matches and kind, cause, winner,
  phase and continuation agree. Check ant and pit cursors, saved roles,
  feeding coordinates and the next cell of a 6 by 16 or 16 by 6 footprint.
  Relocation requires a cleared Full-game patch and another black colony. Payoff resumes at water.
  A result belongs to a completed game. Credit must allow another u32 input.

### DOS import

Link [simant_import](../engine/include/simant/import.hpp) and call
`import_dos(bytes, sine)`. The [converter](../import/src/dos.cpp) builds
a fresh game. DOS omitted state needed to reproduce the original future.
Repeated imports of identical bytes with the same tables agree, and
native continuation applies from the converted boundary. Drain the
generated transitions and feedback before saving.

## Observation and inspection

[State queries](../engine/include/simant/state.hpp) return independent
values. They describe the current boundary until the next accepted
command or step. Keep copies for comparison or interpolation. Reading
them neither advances play nor consumes output. No camera, clipping,
visibility or display settings enter these queries.

* `state()` includes the current patch, step, pause, outcome and pending
  decision. Follow `player.body` with `individual(id)` for the controlled
  ant or spider. Zero indicates no body. Player data includes health,
  warning levels, hunger, followers, alarm, destination and current
  target. The two follower counts distinguish live recruits from the
  last tally used by the tutorial.
* `black` and `red` report the census by caste and job, health, stores,
  dug space, reproduction, colonies and losses. Brood stages are live
  counts. The combined brood census can lag them. Settings include
  automatic modes, manual presets, shares, counts, notifications and
  dispersal. When present, `tutorial` gives the card, objective, waits
  and applicable digging threshold or deadline.
* `inspect(location)` samples the surface (128 by 64) or a nest (64 by
  64). Coordinates start at zero. Other locations return no value.
  Read terrain, food units, pebbles, remains, traversal and digging
  rules, live electrical outlets, flooding, passages and nest exit
  strengths independently. `terrain_variant` preserves the stored byte
  including shaped edges, objects and creatures. `WorldPictures::terrain`
  selects the picture for the plane and house setting.
  An entrance links the nest column to the surface row. A missing
  return coordinate means the nest must make an exit. The four colony
  scents and alarm are unscaled intensities shared by each two by two
  block on the surface.
* `plane(which)` returns a complete local plane as an independent
  snapshot with width, height and one contiguous array of the same
  `CellInfo` values. Read cell (x, y) at `cells[y * width + x]`. For
  the yard or an invalid plane it returns no value. A client can keep a
  snapshot across frames or share it between views at the same step.
* A cell can report both an ant and a creature. Ant data includes
  colony, caste, load, part, activity, heading and brood phase where
  represented. A queen tail can point to the head's ID. A marker can
  lack a live owner. `Occupant::mark` distinguishes both unnamed forms.
  A controlled tail can remain after a change of caste. Its `part` and
  `heading` still describe the mark. Use `individuals()` to find overlapping
  bodies, carried brood and actors independent of occupancy. Spider position
  uses sixteenths of a surface cell. Environment data includes rain,
  water table, the human footprint, mower, speech and bird destination.
* `yard()[x][y]` samples one of 12 by 16 patches with independent black
  and red strengths, house and eviction rules, grass, features and
  actors. Yard motion coordinates on individuals are distinct from
  these patch indices. Each `YardPose` reports its origin, family, phase
  and optional facing at the current step. This facing can differ from
  the next direction. Skip the `absent` family.
* `statistics()` gives the ten recorded series together in chronological
  order, up to 63 samples, and the egg totals, score, component
  percentages and rating index. No graph selection is needed.

## Identity

Use `Engine::individuals()` for a value snapshot, `individual(id)` for a
single optional result and `take_transitions()` to drain the ordered facts
since the last call. Drain once after construction to consume generation.
A call to `advance` can include several steps. Each fact carries the game
time at the operation, so commands between steps can share a timestamp
with the preceding step. Preserve emission order, including repeated
dispatch of the same individual. Draining has no effect on continuation.

[IndividualId](../engine/include/simant/individual.hpp) is opaque and local to
a game. Zero means no subject. Allocation increases monotonically, even
across a patch change or an import. A copy of the running engine keeps
the allocator and all tags. Tracking starts before generation.

An individual has a kind, cell and form, plus caste, load, colony,
direction and activity where represented. Surface and nest coordinates
are cells. Use the spider's containing cell and the caterpillar's head.
Yard animals and the boy use yard motion coordinates. A `regenerated`
fact has no subject and gives the old and new patch indices. Interpolate
`moved` within one plane. Cut on `relocated`, `changed_plane` or
`regenerated`. A plane change also identifies a change of ant list.
`changed_form` includes changes of caste, load, colony, carrier or
brood phase. Each transition reports the body's optional brood phase.
A carried egg names its carrier. Control belongs to a body independently
of these attributes.

Individuality is lost at destruction, discarded transfers, stale copies,
unrecoverable fight payloads, lost custody, aggregation, replacement of a
patch and unpaired DOS import. Coordinates, identical bytes, a retained
corpse or a later population count cannot recover it.

## Verification

[Directed cases](../tests/engine/test_identity.cpp) exercise the registry
branches. The [soak](../tests/engine/soak.cpp) reconciles emitted facts
with live columns after each step. The paired test compares visits and
the simulation hash with identity maintenance linked in and compiled
as a no-op. Both builds run two seeds per mode for up to 4096 steps.

The [public client](../tests/engine/client.cpp) builds with only the
engine include directory. It compares Quick and Full runs with zero,
one and two observers by hash and all three output queues. It exercises
refusals for every command and verifies that queries and rejected
commands leave the game and outputs intact. [Command
tests](../tests/engine/test_commands.cpp) check source operations,
including delayed execution, target loss, tool strokes and new games.

The [five D19 clients](../tests/clients) each have a build check for
their include paths and source directives. They exercise the automated
player, two simultaneous text views, identity history, native replay
and four-frame interpolation with colony statistics. The viewer times
whole-plane reads and checks every field against individual inspections.
The timing is diagnostic. There is no machine-dependent pass threshold.

[Rule tests](../tests/engine/test_rules.cpp) cover the gameplay contracts
and their interactions. [Decision tests](../tests/engine/test_decisions.cpp)
exercise interruption, resumption and checkpoint copies. The
[regression suite](../tests/engine/test_regression.cpp) checks 20 Quick
and 20 Full seeds after generation and at steps 1, 128, 1024 and 4096.
An earlier outcome freezes the remaining checkpoints. Constants come
from the product after causal verification. Whenever the continuation
layout changes, compare both walks over the same retained fields in
one build before updating any expected values.

With `SIMANT_ASSETS` set, CTest runs `engine_soak --smoke`. The standalone
`engine_soak` runs 200 seeds per mode to step 4096 or an outcome.
[The script](../tests/engine/script.hpp) starts a nest in Full games,
changes to a worker and periodically seeks food or walks between nest
rows. The [version 1 test](../tests/engine/test_save_v1.cpp) compares
all 69,986 bytes of a scripted game to the [frozen fixture](../tests/engine/save-v1.bin)
and reloads it. Only an explicit `--write` in `tests/engine` regenerates it.

## References

### DOS conversion

Evidence names below refer to `simant_recon`. The field inventory is
`evidence/semantic/state/portable-state.json`. The file operations are in
`src/ui/save_load.c`.

| # | Conversion rule | Evidence |
|---|---|---|
| 1 | Require exactly 48,386 bytes. Read 307 fixed records in order, including the split red population and contiguous options. Reject short or long inputs with `wrong_size`. | `save_record_table`, `LoadGame` |
| 2 | Drop map cursors, camera and window state, graph buttons, automatic tracking, speed, sprite base, display preferences and swarm Y. Keep swarm X. Select the current patch. Preserve levels, saved presets, the first four ideal caste words and gameplay options. Start at preset index zero. | Record widths, `initControls`, `SetCasteProd` |
| 3 | Hash every input byte with FNV-1a-64. Seed S from bits 0..15, replacing zero with one. Seed R from bits 16..47. R advances from zero. These are starting states before recount. | Both seeds absent, `simulation/random.c` |
| 4 | Start iteration, audio and Mac clocks, theme stamp, lesson threshold, decision counter and step credit at zero. Restore saved game time, cycles, deadlines and theme. Use fresh yard defaults for omitted state, including previous colony counts of one and drop direction zero. | `DoPreLoadInits`, `RandYard`, `InitSimYard` |
| 5 | Pause on load. Derive terrain ID and barrier from terrain set 0 or 1. Reject invalid world, control or tutorial selectors with `invalid_world`. | `LoadGame`, `DoLoadInitializations`, `OverlayTileSet` |
| 6 | Keep every saved list column, including unused entries. Zero the unsaved extra slot. Reject invalid counts, coordinates and off-grid queen partner probes with `invalid_list`. | `SaveGame`, `LostHeadA/B/R`, `LostTailB/R` |
| 7 | Keep all packed castes including 10, 11 and 15 and water mode 17. Reject modes 12, 18 and 20..255 on nonzero types, including the 226/234 overwrite. A zero type has no dispatch. | `docs/ant-modes.md`, reachability contract |
| 8 | Refuse red player control, editor mode outside Experimental and invalid player or target fields with `invalid_order`. Reset a stale editor move at the current cell. | `DoLifeExchange`, `ResetYellowVars`, D13 |
| 9 | Preserve stale in-range ant targets, including empty slots. At dispatch cancel on a missing entry, zero type or changed high nibble. A failed lookup (-1) is legal without an active target order. | `lifecycle.json` references.persistence, `DoAntMoveY`, D15 |
| 10 | Preserve spider target -2 for none, -1 for the player, or physical surface slots 0..999. Pursuit tests the saved high nibble even past the live prefix. Reject invalid targets, actor indexes and unsupported routes with `invalid_actor`. | `MoveSpider`, `SimKidInside`, `DoPillar` |
| 11 | Start with empty life grids. Write surface, black, then red, each from its count **inclusive** down through zero. Lower slots win even when empty. Stamp the mode-zero player last, including the queen tail. | `DoLoadInitializations`, `SetMyLife` |
| 12 | Start IDs at one. Visit active slots in ascending order for surface, black, red and pits, then spider, caterpillar, sowbugs 0..2, human, dog, cat, bird and player. Skip absent bodies and tails. Infer no lineage or carrier links. Run `FullCount` including feedback, then require native validation. | `identity::import_world`, `DoLoadInitializations`, `FullCount` |

The Win16 reconstruction's reviewed `tu_antedit_8E56_9248_UpdateListBox_12`
unit uses the same record widths and inclusive rebuild with `_lread`
and `_lwrite`. The 20 bytes at offset 47,942 target `HistButtStates`
instead of the DOS graph table interior. Both are presentation data.
Windows support would need a Windows fixture and verification of the
packed options and flags. No separate Windows loader is exposed.

### Core fault inventory

The three columns cover admitted play, continuation from an accepted
native save, and continuation from an accepted DOS import. "No" means
no identified path through the supported engine operations. Direct
low-level calls, deliberately damaged test worlds and missing resources
can still exercise the guards. The generic checked operations remain
the last line of defense against programming errors.

| Core function | Play | Native | DOS | Guard |
|---|---|---|---|---|
| `Array::checked`, `Num::divide`, `Num::shift` | No | No | No | Table index, zero divisor, division overflow, invalid shift. `detail::fault` throws for these four checks. |
| `nest_life_byte`, `surface_life_byte`, `surface_map_byte` | No | No | No | Nest and surface life and map spill beyond the documented queen ranges. |
| `remove_surface_ant` | No | No | No | Removal callers search the live prefix. A spider clears its physical slot directly. |
| `set_automatic`, `set_preset` | No | No | No | Invalid automatic flag or preset. Command admission and load validate selectors. |
| `init_sow` | No | No | No | Repeated placement stream on a blocked map. See below. |
| `dig_terrain`, `dig_exit`, `dig_tile_them` | No | No | No | Terrain, exit and row-zero probes outside the nest helper ranges. Queen creation checks space. |
| `inspect`, `get_sm`, `validate_subtype` | No | No | No | Invalid inspection plane, scent lookup, scent choice or submenu. |
| `identity::update` | Theoretical | Theoretical | Theoretical | After all nonzero u64 IDs have been issued. A file cannot install an exhausted allocator. |
| `select_terrain`, `fill_map` | No | No | No | Unknown terrain or row below -1 in generated furniture. |
| `cell_state` | No | No | No | Inspection validates cells. |
| `order_recruit` | No | No | No | Recruitment maps the admitted choice to 5, 10 or 1000. |
| `visit_scent` | No | No | No | Invalid coordinate, two alignment bytes, a gap, missing adjacent bytes or invalid scent. Only displaced DOS records need those bytes. |
| `special_command` | No | No | No | Unknown side or special action. |
| `do_ant_sim` | No | No | No | Double admission or resuming a terminal wait. Acknowledging a result only clears it. |
| `frac_sin`, `generate_game` | No | No | No | Engine supplies every sine word and checks the scenario. |
| `set_queen_mode` | No | No | No | Invalid queen setting. |

For `InitSow`, yard generation replaces a zero seed with one. Enumerating
the nonzero 16-bit recurrence from `rng.hpp` gives cycles of lengths
57,337, 8,191 and 7 (representatives 1, 13 and 14,425). Stepping two
draws at a time visits every state of each odd cycle. On either long
cycle there are 256 distinct (S(128), S(64)) pairs. A 5 by 5 square
covers at most three pairs and a 3 by 3 square at most two. At most
24 large rocks, 48 small rocks and four pits block 176 candidates in
total. On the short cycle, trying every starting position for both
rock draws and the four pit draws leaves six of seven candidates
outside all possible footprints. The first sowbug blocks at most
one more. Both placements therefore finish on generated maps.

### Identity registry

See also `ant-model/fields.json` for packed fields. The keys below refer to `operations` in
`simant_recon/evidence/semantic/ant-model/lifecycle.json`. Its
`references` section governs targeting. The original slot, position,
type and search order still determine which record an operation affects.
At issue, an ID must match the selected body. Once admitted, the
simulation follows its own reference rules. Tags record the result.

| Operation | Registry source | Identity outcome | Facts |
| --- | --- | --- | --- |
| Append, edit and reuse | AddAntToAList:268-282, AddAntToBList:286-300, AddAntToRList:304-318, SetAntIndex:189-217, ExpAddAnt:367-405 | A new live record gets a fresh ID. A zero or a tail owns none. Rewriting an existing body preserves it. Reviving a hole starts a new owner. | created, changed_form, removed |
| Tombstone, shift and pack | RemoveFromAList:117-132, CompactListA:42-63, CompactListB:67-88, CompactListR:92-113 | Retire at the actual clear. Shift surviving owners and cargo together. Excluded suffix bytes have no owner. | removed once, none for packing |
| Generation and tile custody | RandWorld:221-379, AddBlackAnts:763-797, AddRedAnts:802-836, BuildAntListA:347-368, SetLife:361-386 | A seed placed on a tile binds once on insertion. A tile-only owner ends on overwrite, even with an identical byte. A normal list owner's occupancy marker is only a projection. | created, changed_form, removed |
| Motion and behaviour | DoAntSimA:311-398, DoAntSimB:40-55, DoAntSimR:115-130, DoAntMoveY:104-271 | Keep the dispatched body through turns, movement, mode and load changes. | moved, relocated, turned, changed_activity, changed_form |
| Laying and development | PlaceEggB:474-481, PlaceEggR:486-493, SimQueenB:513-525, SimQueenR:524-535, SimEggB:423-456, SimEggR:460-485 | A committed egg is new. The developing egg and its adult share an ID. | created, changed_form |
| Death, hazards and corpses | DeadAntHere:1242-1278, DoDrownB:290-307, DoDrownR:352-368, MoveSpider:160-176, FootFall:1059-1092, ExpKillAnts:482-541 | Retire the affected body at destruction, including unreleased cargo. A dying phase can still be live. A corpse is terrain and never inherits an ID. | changed_activity, removed |
| Nest entry and exit | GoInNest:1125-1146, GetOutB:1068-1097, GetOutR:951-980, LeaveNestB:1045-1061, ExitHole:225-264, EnterNest:553-576, ExitNest:583-637 | Transfer the same owner on success. A capacity discard ends it. A promoted stale nonzero record is fresh. | changed_plane, removed, created |
| Raid tunnel | DoDigInR:887-893 | Keep the invading red ant on entry to the black nest. A failed append can leave it on the destination tile alone. | changed_plane, changed_form |
| Combat and restoration | StartFightA:1151-1169, GetWinner:1181-1214, DoNestAntB:178-195, DoNestAntR:226-241, DoFightA:1219-1236, DoNestFightB:347-362, DoNestFightR:391-405, YellowFight:489-529 | Follow the winning branch even when bytes coincide. The target fight represents the surviving winner through restoration. A lost or zero payload cannot recover an earlier body. | removed, changed_form, changed_activity |
| Attacker still present | CheckNestFightB:367-387, CheckNestFightR:410-432 | Keep the defender if it wins. If the attacker wins and stays in its own record, retire the defender and create a distinct derived proxy. Biological continuity is unknown. | removed, created or changed_form |
| Egg custody | PickupMyEgg:1211-1233, DropMyEgg:984-1035, DoNestingB:748-765 and 776-782, DoNestingR:685-695 and 696-704 | Transfer the witnessed egg under its carrier and back to the deposited record. The red nurse loses age. Raw status and phase bits do not establish custody. Failed release or overwritten cargo ends it. | changed_form, relocated, removed |
| Queen parts | MakeBlkQueen:624-635, MakeRedQueen:666-677, QueenMoveB:581-612, QueenMoveR:540-571, MakeNewTailB:618-631, MakeNewTailR:575-588 | The head owns one body. A linked, replaced or orphaned tail is a part with no separate lifetime. | created or moved for head only |
| Founding and control | InitYelloAnt:543-589, YellowBirth:392-480 | The founder becomes the committed queen head. Her new child goes from tile to control. Selecting existing brood preserves it. | created, changed_form, released_control, took_control |
| Body exchange | DoLifeExchange:678-715 and 716-815 | Bodies keep their IDs. Control can move to the existing spider. An extra live copy from a partial failure is fresh. An unbound selection ends. | released_control, took_control, changed_form, created, removed |
| Player death | YellowDeath:535-624 and 625-710 | Retire the dead ant. A selected live replacement keeps its own ID. An inclusive stale selection has no owner and starts fresh. Spider lifetime follows spider state. | removed, created if needed, released_control, took_control |
| Red initiator | MakeRedInitiator:23-43 | Conversion preserves the selected body. | changed_form, turned, changed_activity |
| Flight and yard counts | DoRepoFly:517-541, MaintainSwarm:1125-1154, SimColonies:1180-1310, PlaceQueenInYard:532-638 | Flight ends the individual. Full games can increment a swarm count. Yard populations and mates have no individual records. | removed, none for counts |
| Creatures | AddAntLion:179-198, KillAntLion:336-351, InitSpider:36-56, KillSpider:443-448, MoveSpider:108-414, InitPillar:356-369, DoPillar:375-494, InitSow:85-104, DoSow:109-137 | Pits shift with their occupants. The spider survives its dying interval until disabled. One caterpillar owns its segments. Each sowbug has its own ID. | created, moved, turned, changed_activity, removed |
| Yard actors | InitSimYard:180-222, SimKidOutside:291-466, SimKidInside:562-768, SimBird:786-848, SimCat:863-938, SimDog:951-991 | Boy and dog belong to the yard. Bird and cat follow presence intervals. Foot and mower are projections. | created, moved, turned, changed_activity, removed |
| Patch replacement | XferPatch:469-506, RandWorld:221-379, InitSow:85-104 | Retire local ants including the player, tile owners and regenerated creatures. Preserve yard actors and the implicit sowbug the original leaves alone. House sowbugs are dormant. | removed, regenerated, created |
| DOS import | SaveGame:170-229, DoPreLoadInits:573-580, LoadGame:113-162 | Ignore the temporary preload generation. An unpaired stream starts fresh owners for the restored records. | removed, regenerated, created |

### Player-observable differences

[D11, D12 and D14](decisions.md) approve changes to presentation,
admission and timing. D13 selects Windows behaviour for specific rules.
D15 corrects defects. D25 aligns caste controls. Source locations are DOS / Win16 under
`simant_recon/src` and `simantw_recon/src/recovered` (d2bf055d).
F and Q denote Full and Quick on seed 2654435761 unless specified.
Counts give S/R for the step or fixture, DOS first. S16 denotes a mask,
S(n) a remainder. The evidence column includes the names used in the
`dos-anchor` study.

| Decision | Original sites or behaviour | Product behaviour and first divergence | Evidence |
|---|---|---|---|
| D15 Relocation | SimColonies 1185-1225 counts before clearing. YellowDeath 680-692 can enter SpecialXfer 730-772 with no destination. | With no other black patch, take the existing loss branch and report no black breeders. | No extra draws, `no_destination`, `exhausted` |
| D25 Caste | ProcCasteEvent 164-216 / 272-324 changes levels on preset selection but converts targets only on drag. SetModeProd 199-212 reads modeLevels directly. | SetPreset immediately runs the drag conversion for caste. Behaviour already uses live levels directly. | No draws, `controls` |
| D14 Play seeds | main 121–136 / NewGame 145 | DOS waits for admission, Engine installs after generation. Initial orders use neither stream. | None, `admission` |
| D14 Pause | main 134–141 and SimBird 786 / W1:261E–2648 and SimBird 788 | One DOS idle pass increments P. Bird retry after resume is 22 versus 21. Both admit walking. | None while idle, `admission`, `pause_walk` |
| D14 Pace | main 138–172 / W1:25A6,265F–2688 | DOS changes delay and skips Ultra redraws, Win16 uses callback credit. Only step cost changes here. | None directly, `replay` |
| D14 Clock | SimCat 863 / 865, RunTutor 78 / 199, TryAntTheme 702 / 695 | Every step advances P by 1, T by 3 and M by 9. Audio service and song completion have no effect. F1 cat deadline 3386 to 209. F7 omits retry. | F1 32/1, F7 26/1 to 25/1, `inspect`, `clock_and_hash` |
| D12 Redraw | DoEditUpdateDraw 733 / 608, DrawPalps 1486 / 1265 | Camera changes, ant chatter, speech balloons, rain and swarm painting consume no simulation draws. Full 3859429410 step 106 omits visible spider jitter S(4) = 0. S ends 4 instead of 8. | 21/1 to 20/1, `witnesses` |
| D11/D12 Tracking | GotoMyAnt 388 / 546, DoAntMoveY 104 / 86 | Tracking and window changes no longer set lesson latches. F1 and Q9 omit lesson_temp = 1 and camera movement affecting palps. | F 32/1, Q 30/1, `inspect` |
| D12/D14 Dialogs | YellowDialog 855 / 954, YellowDeath 526 / 607 | Dialogs consume no simulation time or random draws. Removing the founding notice alone avoids F7 cat retry. Q663 rearm 9786 to 9744. | F 26/1 to 25/1, Q 83/1, `inspect` |
| D12/D14 Birth waits | YellowBirth 392 / 471 | Removing only frame and song waits keeps F7 retry but changes rearm 3857 to 3740. | 26/1, `inspect` |
| D12/D14 Message expiry | SendBoyMsg 250 / 252, DrawAnimYardMessage 666 / 711 | F57 and Q114 clear boy_message on expiry without a Yard draw. | F 32/1, Q 36/1, `inspect` |
| D12 `always_try_meow` | SimCat 892 / 895, both gate on graphical yard | F146 after 2/0, S64 = 37 replaces sit S16 = 5, then roll sit anew. 36/1 to 39/1. Seed 16 interrupts before chase. | `meow` |
| D12 `finish_crossing` | DoAntMoveY 205,218 / 187,200, both compare the new plane | An order to the entrance on the old plane completes in either direction, even when the destination is displayed. Beyond it, keep walking. 0/0. | `crossing` |
| D12 `omit_fight_frames` | AnimYellowFight 348 / 330, both write the world | Full 4203543429 step 43 after 18/2, omit six S2/S8 pairs. 37/2 to 25/2. Predator kind 2 preserves 0x50. | `fight`, `predator_frames` |
| D12 `omit_insanity_frames` | AnimYellowInsane 423 / 405, both walk temporary bodies | Quick 3950853277 step 3951 after 560/1, omit R(7) offset pairs and frame S draws. 571/41 to 561/1. Bystander survives. | `insanity`, `bystander` |
| D12/D14 `emit_bark_request` | MakeBark 1031 / 1037, both gate and throttle | F91 after 3/0 insert S(30) = 26 before rain. M = 4413 sets 4499 instead of 0. 40/1 to 37/1. Equality stays silent. | `bark`, `theme_and_bark` |
| D12 `omit_tool_pitch` | DropWall and ExpKillAnts 209,499 / 224,517, both randomize pitch | Wall and eight scatter attempts keep placement, omit one S(10000) and eight S(1000). 26/0 to 17/0. | `tool_sounds` |
| D12 `omit_chatter_roll` | MoveSpider 360 / 375, both test Silly | Silly on, countdown 1. Omit burp S2 but still reset to 10 and feed. 2/0 to 1/0. | `chatter` |
| D13 Populated practice colonies | Windows SpecialTutorialInit, GenerateTutorial, InitSimVars | `Engine::practice_colonies` seeds generation, builds Quick, adds 32 per side, recounts and installs 30 Full Game sites. Reset warnings and stores and reseed S from the supplied tick. Ordinary lessons are a distinct scenario. | `tutorial_boundaries` |
| D13 Lesson 43 | GiveLesson 255 / 376. DOS gives the Map Help exercise. | Windows advances to 44 and gives the Help explanation in the same poll. No extra wait or action. | `tutorial_boundaries` before and after reload |
| D13 `automatic_queens` | NewGame 295–343 / 196, DOS inherits manual initially, Win16 sets 1 | F0 lay_down_queen 0 to 1, same draws. F1 after 3/1 insert black S8 = 3 before red, delay 0 to 1. 32/1 to 30/1. Later player choice persists. | `queens`, `yard_sequence` |
| D13 `skip_dying_scan` | SpiderScan 513 / 542, DOS sweeps, Win16 returns | Dying state 5 returns −1 before radius, laser or kill. Preserve prey and omit S(12), S4 and corpse work. 3/0 to 0/0. | `dying_scan` |
| D13 `reject_finished_orders` | YellowCommand 1041 / 1172, Win16 adds game over | Finished game blocks recruit, release, spider and transfer before sound or writes. Quiet alarm cleanup remains. 0/0. | `finished` |
| D13 `cancel_tools_on_death` | YellowDeath 526 / 617–620, DOS leaves tools armed | Death while targeting or transferring restores normal tool and saved pause before cargo release. Cause 3 takes 0/0. | `death_tools` |
| D13 `reset_experiment_body` | EditToolsMenu 86 / 157 and MapToolsMenu 131 / 125–137, DOS leaves stale body state | Experimental entry clears the old marker then runs InitYelloAnt. Health 42 to 100, move, alarm and cargo reset. 0/0. | `experiment_entry` |
| D13 `keep_controlled_spider` | DoLifeExchange 660 / 711, DOS reinserts the body | Reselecting spider succeeds without reinsertion. Command stays 7. 0/0. | `reselect` |
| D13 `restrict_exchange` | DoLifeExchange 660–816 / 778–821, Win16 OptionDown is false | Special Shift+Alt no longer admits red 0x90 or caste 0x50. Worker 0x10 succeeds. 0/0. | `exchange_guards` |
| D13 `consume_drop` | DropMyFood, DropMyRock, DropMyEgg 874,969,1023 / 903,1004,1058, DOS permits retention | With flags 9, food, rock and egg placements consume the load. The carrier reverts to 0x10 or 0x30 according to caste. 0/0. | `drop` |
| D15 `nonzero_yard_seed` | RandWorld 221 / 224, MakeMap 52 / 47, InitSow 85 / 85, both can stall on zero | R seed 30069 stores zero at [8][11]. For 16x + y > 37 use S = 1 on zero to finish the absorbing search. Stored seed, houses and R unchanged. | `zero_seed` |
| D15 `stop_zero_retry` | GetOutB and GetOutR 1068,951 / 1078,966, both recurse | Zero S, no hole, exit 4. Decay to 3, side dig, S2 then S8 per colour. Return failure at the recursive edge instead of fault. 4/0. | `retry` |
| D15 `require_queen_space` | CheatKeys 115,118 / 107,110, unchecked x + 2 | Reject either queen before any dig or list write at x = 62, saving one S per rejection. x = 61 succeeds. | `queen_edge` |
| D15 `skip_negative_row` | SmoothEdgesB/R 389,447 / 406,464, row zero aliases the previous column | Smoothing (20,−1) leaves [19][63] at 32 instead of 42 in either nest. 0/0. | `negative_row` |
| D15 `clip_footprint` | FootFall 1059 / 1065, both admit rows through 127 | Clip occupancy to rows 0–63. (127,63) misses LifeB[0][0], avoiding false death song. 1/0 to 0/0. Spider hit remains. | `footprint` |
| D15 `bound_lion_probes` | DoAntLions 205 / 205, unchecked neighbors | At (10,0) use empty outside for prey and encirclement. Ignore [9][63]. Different target, 2/0 each. | `lion` |
| D15 `bound_player_probe` | IsItYellow 1426 / 1465, both can read past a nest | Surface order (64,1) from either nest ignores an aliased yellow marker. Move becomes pending. 0/0. | `cross_plane` |
| D15 Empty ant target | DoAntMoveY and GetAntIndex, a cleared slot and a black egg carrier share a high nibble | Cancel attack or food exchange when the slot is empty or outside the live count. No food transfer or extra draw. | [Command tests](../tests/engine/test_commands.cpp) |
| D15 `allow_empty_experiment` | YellowDeath 526 / 607, missing replacement leaves an unset life byte | Experimental death cause 3 without replacement stays mode 2, resets movement and leaves [0][0] empty instead of creating type 40. 0/0. | `empty_experiment` |
| D15 Stale pit graphic | ExpKillAnts passes a failed FindInLionList result to KillAntLion | Ignore the pit graphic when no active pit owns the cell. No extra draws. | `tool_sounds` |
| D15 Invalid lesson position | LessonDone 13 reads the surface at the player location | An off-map fixture cannot complete the food objective. Player coordinates are checked on load. | `test_engine_rules` |
| D15 Displaced red mode 226 | DoAntSimA tallies a hidden queen overwrite outside the counter table | Skip the undefined counter write and preserve the record and draws. Engine admission and file validation exclude this constructed case. | `test_surface_ants` |
