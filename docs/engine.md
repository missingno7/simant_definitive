# Game engine

[Engine](../engine/include/simant/engine.hpp) owns one game. Its operations
run synchronously. A client supplies decoded assets, seeds, orders and
elapsed time. The simulation owns both random streams and all clocks.

## Starting and driving a game

Construct `Engine(type, seeds, sine)` with a `game_type`, an `EngineSeeds`
and 64 signed words from SHARED object 1000, kind 9. Use
[decode_sine](../resources/include/simant/decode_content.hpp) to decode them.
Generation uses the 32-bit generation input for both seed samples. After
building the world the engine installs the supplied 16-bit simulation
state S and 32-bit runtime state R. This fixes both streams before the
first command.

* `order(cell, interact)` sends a walk or the contextual action to the
  surface or either nest. A true return asks the caller to center on the
  controlled body. A walk can be underway after a false return.
  Out-of-range cells and commands during a decision leave the game alone.
  The simulation resolves the target and executes a deferred action when
  the player reaches it.
* `step(lesson)` admits at most one step. The optional `LessonInput`
  supplies a lesson action and navigation. A completed step returns true,
  including the last step. False can mean a pause, a finished game or
  interrupted work. Inspect `pending()`, `over()` and `black_won()`.
* `advance(elapsed, interval)` accepts integer logical Mac ticks and
  returns the number of steps completed by the call. Split time at
  commands. Use 9 ticks for Normal, 21 for Slow, and a positive shorter
  interval for faster play. Changing pace changes admission only.
  Remainders carry between calls. An idle pause admits no time. A paused
  player with a movement order and tool below 10 advances the whole
  world until movement ends, then loses excess credit.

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

Read [events](../core/include/simant/events.hpp) with `take_events()`.
Each records its kind, subject when known, place, game time and the
operation's message, cause or other numeric details. Equal timestamps
retain emission order. `take_audio()` drains ordered sound and song
requests. Drain each queue independently, including after construction.

`pending()` returns a copy of the outstanding decision. Supply its ID
when answering. Stale answers, invalid patches and answers of the wrong
kind leave the wait intact. While waiting, elapsed input is ignored and
the interrupted step has already spent its interval. Resolving a wait
can produce another decision. Check again before advancing.

* For relocation, call `choose_patch(id, x, y)` with a populated black
  patch in the 12 by 16 yard. The lost patch has already been cleared.
  The transfer event describes the accepted change. The engine resumes
  the interrupted operation on the replacement patch. It retains the
  caller's cursor, role, feeding coordinates or footprint scan bounds
  as needed. For example, an antlion finishes the original slot even
  if that slot lies outside the new active prefix. Earlier phases and
  clock increments never repeat.
* `acknowledge(id)` resumes after a payoff. A result belongs to a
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

## Identity

Use `Engine::individuals()` for a value snapshot, `individual(id)` for a
single optional result and `take_transitions()` to drain the ordered facts
since the last call. Drain once after construction to consume generation.
A call to `advance` can include several steps. Each fact carries the game
time at the operation, so commands between steps can share a timestamp
with the preceding step. Preserve emission order, including repeated
dispatch of the same individual. Draining has no effect on continuation.

[IndividualId](../core/include/simant/individual.hpp) is opaque and local to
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
Tags follow that result. Neither movement nor selection consults them.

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

## Scope of the interface

The engine exposes local orders, timing, outcomes, individuals, events
and decisions. Colony controls, Experimental tools, further player
commands and detailed observations still operate on core state inside
the implementation. Completing the public command and observation
surface, native persistence and isolated DOS save import remain separate
work under [D18, D19 and D23](decisions.md).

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
| D15 `allow_empty_experiment` | YellowDeath 526 / 607, missing replacement leaves an unset life byte | Experimental death cause 3 without replacement stays mode 2, resets movement and leaves [0][0] empty instead of creating type 40. 0/0. | `empty_experiment` |
