# Game engine

[Engine](../engine/include/simant/engine.hpp) owns one game. Its operations
run synchronously. A client supplies decoded assets, seeds, commands and
elapsed time. The simulation owns both random streams and all clocks.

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
state. An accepted order can still fail when the body arrives. To replay,
retain the starting inputs and commands in issue order at each logical
step, including answers to interrupted steps.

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
  allocations. Manual triples sum to 65535. `SetWarning` sets health
  thresholds. `SetNotification` controls pictures, advice, chatter,
  music and effects without changing the schedule.
* `Transfer` switches patches in Full. `MatingFlight` needs available
  reproductives. `SetDispersal` controls automatic release. `PlaceQueen`
  spends one stored queen within three patches on each axis and turns
  automatic release off. A series is a sequence of placements.
* `EnterExperiment` converts Quick. `LeaveExperiment` returns to Quick.
  `PaintWall`, `Excavate`, `PlaceAnt`, `PaintFood`, `PaintScent` and
  `Kill` each take a nonempty ordered stroke on one plane. Wall and scent
  require the surface. After the first sample, a changed cell triggers
  the tool once. Scent and kill also run once per subsequent sample,
  including duplicates. `Special` exposes the shipped cheats by name.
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
quit and confirmation UI belong to clients. Save import and native disk
persistence remain separate work. The uncalled migration helpers, system
diagnostics and Windows network and DDE facilities have no commands.
Neither source establishes a player action that writes `GlobalKey` for
the rain or cat branches in `SimRain` and `SimCat`.

## Clock and operation order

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

[do_ant_sim](../core/src/surface_ants.cpp) advances the cycle and game
time once. Feeding and scent work run at their scheduled intervals.
Yard, water, pits, spider and the alternating caterpillar update precede
strategy and the population reset. Surface, black and red lists run in
order. Player health, population tally, movement, feedback and outcome
finish the step. The shared list cursor and order of compaction matter
when a handler moves a body to a different list.

## Events and decisions

Drain [events](../engine/include/simant/events.hpp) with `take_events()`.
Each event records its step, subject when known, place and a typed
payload. For example, `std::get_if<Death>(&event.data)` gives the cause.
A fight involving the player includes the opponent at the time of the
encounter, even if it is gone by the end of the step. Equal timestamps
retain emission order. `take_audio()` drains ordered sound and song
requests. Drain each queue independently, including after construction.

`TextKey` and `PictureKey` identify decoded text blocks and illustrations,
including lesson resources. `PictureKey::none` means text only.
Use the following decoded string lists. Index from zero.

| Value | List | Index |
| --- | --- | --- |
| `PromptKey` | 1010 | Key |
| `PlayerNotice` | 1010 | 23 plus key |
| `AdviceKey` | 1020 | Key, except `clear` which ends advice |
| `SpeechKey` | 1200 | Key |
| `Statistics::rating_index` | 1900 | Rating index |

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

## Checkpoints

Copy the engine to retain a checkpoint in memory. A copy includes the
ordered undrained events, audio requests and transitions, pending
decision and its continuation, allocator, clocks and unspent credit.
Draining one copy leaves the other's output intact.

`state_hash()` is a continuation check. [The field walk](../engine/src/hash.cpp)
feeds logical values to 64-bit FNV-1a in little-endian order, including
inactive list entries, both generators, identity links, decision sequence
and pending operands. Queued outputs, instrumentation, addresses, padding
and immutable localized content do not affect future steps and are
excluded. Compare output queues separately when testing delivery.
There is no native disk checkpoint format yet.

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
  strengths independently.
  An entrance links the nest column to the surface row. A missing
  return coordinate means the nest must make an exit. The four colony
  scents and alarm are unscaled intensities shared by each two by two
  block on the surface.
* A cell can report both an ant and a creature. Ant data includes
  colony, caste, load, part, activity, heading and brood phase where
  represented. A queen tail can point to the head's ID. A marker can
  lack a live owner. Use `individuals()` to find overlapping bodies,
  carried brood and actors independent of occupancy. Spider position
  uses sixteenths of a surface cell. Environment data includes rain,
  water table, the human footprint, mower, speech and bird destination.
* `yard()[x][y]` samples one of 12 by 16 patches with independent black
  and red strengths, house and eviction rules, grass, features and
  actors. Yard motion coordinates on individuals are distinct from
  these patch indices.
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
Direct writes to test
fixtures bypass lifecycle operations.

An individual has a kind, cell and form, plus caste, load, colony,
direction and activity where represented. Surface and nest coordinates
are cells. Use the spider's containing cell and the caterpillar's head.
Yard animals and the boy use yard motion coordinates. A `regenerated`
fact has no subject and gives the old and new patch indices. Interpolate
`moved` within one plane. Cut on `relocated`, `changed_plane` or
`regenerated`. A plane change also identifies a change of ant list.
`changed_form` includes changes of caste, load, colony or carrier.
A carried egg names its carrier. Control belongs to a body independently
of these attributes.

The keys below refer to `operations` in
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
| Import fixture | SaveGame:170-229, DoPreLoadInits:573-580, LoadGame:113-162 | Ignore the temporary preload generation. An unpaired stream starts fresh owners for the restored records. | removed, regenerated, created |

Individuality is lost at destruction, discarded transfers, stale copies,
unrecoverable fight payloads, lost custody, aggregation, replacement of a
patch and unpaired DOS import. Coordinates, identical bytes, a retained
corpse or a later population count cannot recover it.

[Directed cases](../tests/engine/test_identity.cpp) exercise the registry
branches. The [soak](../tests/engine/soak.cpp) reconciles emitted facts
with live columns after each step. The paired test compares visits and
the simulation hash with identity maintenance linked in and compiled
as a no-op. Both builds run two seeds per mode for up to 4096 steps.

## Verification

The [public client](../tests/engine/client.cpp) builds with only the
engine include directory. It compares Quick and Full runs with zero,
one and two observers by hash and all three output queues. It exercises
refusals for every command and verifies that queries and rejected
commands leave the game and outputs intact. [Command
tests](../tests/engine/test_commands.cpp) check source operations,
including delayed execution, target loss, tool strokes and new games.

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
rows. A separate paired run compares every list visit, step hash without
identity ownership, and aggregate outcome with tracking enabled and
disabled.

## Player-observable differences

[D11, D12 and D14](decisions.md) approve changes to presentation,
admission and timing. D13 selects Windows behaviour for specific rules.
D15 corrects defects. Source locations are DOS / Win16 under
`simant_recon/src` and `simantw_recon/src/recovered` (d2bf055d).
F and Q denote Full and Quick on seed 2654435761 unless specified.
Counts give S/R for the step or fixture, DOS first. S16 denotes a mask,
S(n) a remainder. The evidence column includes the names used in the
`dos-anchor` study.

| Decision | Original sites or behaviour | Product behaviour and first divergence | Evidence |
|---|---|---|---|
| D14 Play seeds | main 121–136 / NewGame 145 | DOS waits for admission, Engine installs after generation. Initial orders use neither stream. | None, `admission` |
| D14 Pause | main 134–141 and SimBird 786 / W1:261E–2648 and SimBird 788 | One DOS idle pass increments P. Bird retry after resume is 22 versus 21. Both admit walking. | None while idle, `admission`, `pause_walk` |
| D14 Pace | main 138–172 / W1:25A6,265F–2688 | DOS changes delay and skips Ultra redraws, Win16 uses callback credit. Only step cost changes here. | None directly, `replay` |
| D14 Clock | SimCat 863 / 865, RunTutor 78 / 199, TryAntTheme 702 / 695 | Every step advances P by 1, T by 3 and M by 9. Audio service and song completion have no effect. F1 cat deadline 3386 to 209. F7 omits retry. | F1 32/1, F7 26/1 to 25/1, `inspect`, `clock_and_hash` |
| D12 Redraw | DoEditUpdateDraw 733 / 608, DrawPalps 1486 / 1265 | Camera changes, ant chatter, speech balloons, rain and swarm painting consume no simulation draws. Full 3859429410 step 106 omits visible spider jitter S(4) = 0. S ends 4 instead of 8. | 21/1 to 20/1, `witnesses` |
| D11/D12 Tracking | GotoMyAnt 388 / 546, DoAntMoveY 104 / 86 | Tracking and window changes no longer set lesson latches. F1 and Q9 omit lesson_temp = 1 and camera movement affecting palps. | F 32/1, Q 30/1, `inspect` |
| D12 Combat animation | AnimYellowFight 348 / 330, AnimYellowInsane 423 / 405 | Combat and death resolve without temporary animation writes. See fight and insanity below. | Same omitted draws, `witnesses` |
| D12/D14 Dialogs | YellowDialog 855 / 954, YellowDeath 526 / 607 | Dialogs consume no simulation time or random draws. Removing the founding notice alone avoids F7 cat retry. Q663 rearm 9786 to 9744. | F 26/1 to 25/1, Q 83/1, `inspect` |
| D12/D14 Birth waits | YellowBirth 392 / 471 | Removing only frame and song waits keeps F7 retry but changes rearm 3857 to 3740. | 26/1, `inspect` |
| D12/D14 Message expiry | SendBoyMsg 250 / 252, DrawAnimYardMessage 666 / 711 | F57 and Q114 clear boy_message on expiry without a Yard draw. | F 32/1, Q 36/1, `inspect` |
| D12 Plane query | DoAntMoveY 205,218 / 187,200 | DOS can leave move set if the destination is visible. The engine completes the entrance order regardless of view. | None, `crossing` |
| D12 `always_try_meow` | SimCat 892 / 895, both gate on graphical yard | F146 after 2/0, S64 = 37 replaces sit S16 = 5, then roll sit anew. 36/1 to 39/1. Seed 16 interrupts before chase. | `meow` |
| D12 `finish_crossing` | DoAntMoveY 205,218 / 187,200, both compare the new plane | An order to the entrance on the old plane completes in either direction, even when the destination is displayed. Beyond it, keep walking. 0/0. | `crossing` |
| D12 `omit_fight_frames` | AnimYellowFight 348 / 330, both write the world | Full 4203543429 step 43 after 18/2, omit six S2/S8 pairs. 37/2 to 25/2. Predator kind 2 preserves 0x50. | `fight`, `predator_frames` |
| D12 `omit_insanity_frames` | AnimYellowInsane 423 / 405, both walk temporary bodies | Quick 3950853277 step 3951 after 560/1, omit R(7) offset pairs and frame S draws. 571/41 to 561/1. Bystander survives. | `insanity`, `bystander` |
| D12/D14 `emit_bark_request` | MakeBark 1031 / 1037, both gate and throttle | F91 after 3/0 insert S(30) = 26 before rain. M = 4413 sets 4499 instead of 0. 40/1 to 37/1. Equality stays silent. | `bark`, `theme_and_bark` |
| D12 `omit_tool_pitch` | DropWall and ExpKillAnts 209,499 / 224,517, both randomize pitch | Wall and eight scatter attempts keep placement, omit one S(10000) and eight S(1000). 26/0 to 17/0. | `tool_sounds` |
| D12 `omit_chatter_roll` | MoveSpider 360 / 375, both test Silly | Silly on, countdown 1. Omit burp S2 but still reset to 10 and feed. 2/0 to 1/0. | `chatter` |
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
