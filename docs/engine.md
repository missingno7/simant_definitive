# Product engine and DOS reference

[Decisions D11–D17](decisions.md#d11-the-product-engine-has-no-desktop-the-dos-schedule-is-a-development-only-reference-owner-2026-12-13)
give the two clients of `simant_core` different jobs. `simant_engine` runs
the product. `simant_reference` reproduces DOS logical-v2 for verification
and the existing prototype. The libraries share the compiled simulation.
`test_core_dependencies` checks the links and relative includes.

## Driving a game

Include [simant/engine.hpp](../engine/include/simant/engine.hpp) and link
`simant_engine`. Construct one `Engine(type, seeds, sine)` per game. Supply
64 decoded signed sine words from object 1000, kind 9. `EngineSeeds` holds
a 32-bit generation input and explicit 16-bit S and 32-bit R states for
play. Generation uses the same generation input for both `seed_runtime`
samples. `generate_game` draws the patch seeds and builds the starting
world. The explicit play states are installed immediately afterwards so
the first command and the first step use known streams. No clock is read.

* `simulation()` exposes the owned simulation for the admitted operations
  below. Pass its const overload to observations. This low-level access
  is temporary. The engine fixes its rules at construction and exposes
  them read-only. Keep the clock and generator state intact.
* `step()` returns true after one complete `do_ant_sim`, including the
  terminal step. It returns false on game over or an idle pause. Read
  `over` and `black_won` at the boundary.
* `advance(elapsed, interval = Engine::normal)` takes integer logical Mac
  ticks and a positive cost per step, and returns the steps completed.
  It carries unspent ticks. A change of interval applies to the next
  admission. Idle pause earns no credit. When walking ends while paused,
  discard excess credit. Split elapsed time at command boundaries.
  Interval 21 gives Slow, 9 Normal. Fast and Ultra had open gates so the
  caller chooses a positive interval for faster play. The historical
  `set_speed` menu value has no scheduling role here.
* `state_hash()` is FNV-1a 64 over [explicit fields](../engine/src/state_fields.hpp)
  in little-endian order, with presence bytes for optionals. It includes
  both generators, all list slots, grids, tables, sine, rules, clocks,
  deadlines, theme state, history, controls, diagnostics and the elapsed
  remainder. It also covers the identity allocator, owners, part and cargo
  links, tile proxies and pending transfers. Emitted audio and transitions,
  borrowed probes, addresses,
  padding and immutable localized content are outside the continuation.
  Draining audio leaves the hash unchanged. Keep this field list in sync
  with the simulation as the checkpoint format develops.

### D14 clock

`simant_recon/docs/cross-version-timing.md` (Pacing and Which clock admits
the work), `evidence/semantic/scheduling/clocks.json` (`samples`, `pacing`,
`bird`, `cat`, `dog`, `speech`, `tutorial`, `theme`) and DOS
`startup/main.c:126–172` give Normal a delay of 7 Mac ticks. One private
tick T advances M by 3. The first reachable deadline is therefore
`ceil(7 / 3) = 3` private ticks, exactly **9 M per admitted step**. At the
sound-off PIT rate this is `(14318180 / 786432) / 3` steps per second,
about 6.07. Before the first step all samples are zero. Inside step n
every read sees P = n, T = 3n and M = 9n, using the original 32-bit
wrap and signed deadline comparisons. Changing pace changes admission only.

Bird retries and departures keep P + 20 and P + 30. The cat keeps M + 200
and M + 600. Lessons use M even for nested feedback. Human speech sets
M + 300 and expires at the first step boundary strictly past it.
Audio requests carry T. MakeBark accepts only M strictly greater than
the last deadline, then takes a fresh M sample and sets the deadline to
M + S(30) + 60. The two samples agree inside a product step. A rejected
request leaves S and the deadline alone. No camera or audio option
participates. Entrance theme rotation uses the shared
`rotate_theme` test at T ≥ stamp + 7200, with no wait for completion.
A pause admits a **whole world step** exactly while `player.move` is set
and `controls.tool < 10`. The pause remains set after arrival. There are
no idle iterations.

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
the allocator and all tags. A future native checkpoint must do likewise.
The engine starts tracking before generation. Low-level reference clients
can opt in with `identity::begin` before startup. Direct writes to test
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
| DOS load | SaveGame:170-229, DoPreLoadInits:573-580, LoadGame:113-162 | Ignore the temporary preload generation. An unpaired stream starts fresh owners for the restored records. | removed, regenerated, created |

Individuality is lost at destruction, discarded transfers, stale copies,
unrecoverable fight payloads, lost custody, aggregation, replacement of a
patch and unpaired DOS import. Coordinates, identical bytes, a retained
corpse or a later population count cannot recover it.

[Directed cases](../tests/engine/test_identity.cpp) exercise the registry
branches. The anchor and soak independently reconcile the emitted facts
with live columns after each step. The paired test compares visits and
the simulation hash with identity maintenance linked in and compiled
as a no-op. Both builds run the two smoke seeds per mode for up to 4096
steps, including the exact DOS Normal anchor trajectory.

## Causal verification

### DOS Normal anchor

[test_engine_causal](../tests/engine/test_causal.cpp) independently generates
both games with the same resources (including the optional trail neighbours),
seeds and [orders](../tests/engine/script.hpp). With DOS defaults, hooks,
samples and redraw, direct DoAntSim agrees with begin_pass and finish_pass
after every step. The test checks the first reseed against untouched DOS.
With product scheduling it also matches a bare DOS-policy simulation and,
with product rules, the real Engine. `--survey` covers 200 Quick and 200 Full
games through outcome or 4096. The [finder](../tests/engine/compare.hpp)
compares continuation fields including both generators, ordered primitives,
arguments and results. It reports the first unequal field, draw prefix and
S/R counts. All schedule substitutions are confined to tests.

**Clock alone breaks equality.** For Full seed 2654435761 DOS starts at
T = 1062. Step 1 sets the absent cat deadline to 3186 + 200 versus 9 + 200,
with identical draws. After founding, step 7 sees M = 3657 versus 63.
Only DOS rearms to 3857 and rolls S16 = 9 before rain R(32) = 26.
Quick first substitutes S(10) for S16 on step 1926 despite equal final seeds.
The first changed draw in the survey came from the cat in 200 Quick and
154 Full games, palps in 13 Full and fight frames in 7 Full. The other
26 Full traces agreed through termination.

In both tables, locations are DOS / Win16 under `simant_recon/src` and
`simantw_recon/src/recovered` (d2bf055d). F and Q denote Full and Quick
on that seed unless specified. Counts give S/R for the step or fixture,
DOS first. S16 denotes a mask, S(n) a remainder.

| Schedule and original sites | First divergence | Draws and test |
|---|---|---|
| Play seeds, main 121–136 / NewGame 145 | DOS waits for admission, Engine installs after generation. Initial orders use neither stream. | None, `admission` |
| Pause, main 134–141 and SimBird 786 / W1:261E–2648 and SimBird 788 | One DOS idle pass increments P. Bird retry after resume is 22 versus 21. Both admit walking. | None while idle, `admission`, `pause_walk` |
| Pace, main 138–172 / W1:25A6,265F–2688 | DOS changes delay and skips Ultra redraws, Win16 uses callback credit. Only step cost changes here. | None directly, `replay` |
| Clock, SimCat 863 / 865, RunTutor 78 / 199, TryAntTheme 702 / 695 | F1 cat deadline 3386 to 209. F7 omits retry. | F1 32/1, F7 26/1 to 25/1, `inspect`, `clock_and_hash` |
| Redraw, DoEditUpdateDraw 733 / 608, DrawPalps 1486 / 1265 | Full 3859429410 step 106 omits visible spider jitter S(4) = 0. S ends 4 instead of 8. | 21/1 to 20/1, `witnesses` |
| Tracking, GotoMyAnt 388 / 546, DoAntMoveY 104 / 86 | F1 and Q9 omit lesson_temp = 1 and camera movement affecting palps. | F 32/1, Q 30/1, `inspect` |
| Body hooks, AnimYellowFight 348 / 330, AnimYellowInsane 423 / 405 | Absent hooks and the corresponding D12 guards diverge at the same steps below. | Same omitted draws, `witnesses` |
| Dialogs, YellowDialog 855 / 954, YellowDeath 526 / 607 | Removing the founding notice alone avoids F7 cat retry. Q663 rearm 9786 to 9744. | F 26/1 to 25/1, Q 83/1, `inspect` |
| Birth waits, YellowBirth 392 / 471 | Removing only frame and song waits keeps F7 retry but changes rearm 3857 to 3740. | 26/1, `inspect` |
| Message expiry, SendBoyMsg 250 / 252, DrawAnimYardMessage 666 / 711 | F57 and Q114 clear boy_message on expiry without a Yard draw. | F 32/1, Q 36/1, `inspect` |
| Plane query, DoAntMoveY 205,218 / 187,200 | DOS may report the destination visible and leave move set. Engine has no displayed plane. | None, `crossing` |

### Product rules

[Rules](../core/include/simant/simulation.hpp) default to DOS. The private
[product simulation](../engine/src/engine.cpp) fixes them before generation.
The protected assignment prevents a base reference from replacing those
rules. Shared command guards apply the same admission test across orders.
Each row isolates one decision on the anchor. `--isolate` finds generated
witnesses for meow, fight, insanity, bark and queens. The other conditions
require [directed fixtures](../tests/engine/test_rules.cpp) with this script.

| Decision and member | Original behaviour and sites (DOS / Win16) | First divergence and draws | Test |
|---|---|---|---|
| D12 `always_try_meow` | SimCat 892 / 895, both gate on graphical yard | F146 after 2/0, S64 = 37 replaces sit S16 = 5, then roll sit anew. 36/1 to 39/1. Seed 16 interrupts before chase. | `meow` |
| D12 `finish_crossing` | DoAntMoveY 205,218 / 187,200, both compare the new plane | Goal at the entrance on the old plane completes both ways even when destination is displayed. Beyond it, keep walking. 0/0. | `crossing` |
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
| D13 `consume_drop` | DropMyFood, DropMyRock, DropMyEgg 874,969,1023 / 903,1004,1058, DOS permits retention | With flags 9, food, rock and egg placements consume the load and revert to 0x10. 0/0. | `drop` |
| D15 `nonzero_yard_seed` | RandWorld 221 / 224, MakeMap 52 / 47, InitSow 85 / 85, both can stall on zero | R seed 30069 stores zero at [8][11]. For 16x + y > 37 use S = 1 on zero to finish the absorbing search. Stored seed, houses and R unchanged. | `zero_seed` |
| D15 `stop_zero_retry` | GetOutB and GetOutR 1068,951 / 1078,966, both recurse | Zero S, no hole, exit 4. Decay to 3, side dig, S2 then S8 per colour. Return failure at the recursive edge instead of fault. 4/0. | `retry` |
| D15 `require_queen_space` | CheatKeys 115,118 / 107,110, unchecked x + 2 | Reject either queen before any dig or list write at x = 62, saving one S per rejection. x = 61 succeeds. | `queen_edge` |
| D15 `skip_negative_row` | SmoothEdgesB/R 389,447 / 406,464, row zero aliases the previous column | Smoothing (20,−1) leaves [19][63] at 32 instead of 42 in either nest. 0/0. | `negative_row` |
| D15 `clip_footprint` | FootFall 1059 / 1065, both admit rows through 127 | Clip occupancy to rows 0–63. (127,63) misses LifeB[0][0], avoiding false death song. 1/0 to 0/0. Spider hit remains. | `footprint` |
| D15 `bound_lion_probes` | DoAntLions 205 / 205, unchecked neighbors | At (10,0) use empty outside for prey and encirclement. Ignore [9][63]. Different target, 2/0 each. | `lion` |
| D15 `bound_player_probe` | IsItYellow 1426 / 1465, both can read past a nest | Surface order (64,1) from either nest ignores an aliased yellow marker. Move becomes pending. 0/0. | `cross_plane` |
| D15 `allow_empty_experiment` | YellowDeath 526 / 607, missing replacement leaves an unset life byte | Experimental death cause 3 without replacement stays mode 2, resets movement and leaves [0][0] empty instead of creating type 40. 0/0. | `empty_experiment` |

D13 retains DOS zero-food removal (IncFoodHere 557–598 / 576–617, Win16
decrements red food), operand order (InitYelloAnt 543 / 545, AddRandAntLion
158 / 158) and lesson 43 with its latch (GiveLesson 255 / 376). None needs
a policy. Plane-zero inspection already returns life without inventing
activity (MagnifyMenu 166 / 247).

### Interactions and unchanged algorithms

`exercise` checks all sites with DOS defaults, each singleton, all 253 pairs
and the product. `death_and_control` combines transfer cancellation, an empty
editor and subsequent orders. Exchange guards share DoLifeExchange.
`yard_sequence` checks meow, bark, both swarm checks and red strategy on
one S stream. A shifted draw can change every later decision on that stream.
Cat movement, dispersal and occupancy can also change meaningful inputs.

* Fight and insanity omit temporary Life writes, queen-tail rotation,
  incidental digging, smoothing and bystander erasure, kind-2 stamps
  0x3B–0x3D and kind-10 MapA flicker. Frame S8 directions, S2 sound and
  flicker coins and insanity R(7) offsets disappear. Combat keeps real
  occupancy, casualties, cargo, alarm, replacement, birth and outcomes.
  Death keeps S(5) for causes 0, 1, 2 and 5–9.
* `strategy` holds bodies, food, colonies and both streams fixed. GetWinner
  (1181 / 1201) still uses caste thresholds and one R(10) unless invincible.
  PickupFoodA (337 / 334) still draws S16 only on the last outdoor unit
  (0x48). Movement and attack mode change encounters. Swarm stock affects
  bird visits, earlier combat can shift rain's R draws, and the resulting
  live lists and health govern capture, deaths, hatching and outcomes.

### Red attacks in Full games

DoAntSim (179 / 197) evaluates [GetStrategy and GstrR](../core/src/strategy.cpp)
(101,229 / 98,226) **once per admitted step**, after yard and creature work
and before ant movement. Only a successful branch calls StartAttack
(262 / 259). Product Normal gives one
evaluation per 9 M. DOS waits can spend more ticks without an evaluation.
No attack condition reads a clock. A surface yellow consumes two S(5)
position draws before GstrR. Let A and B be the red and black adult counts.
GstrR applies the following tests in order.

1. Red castes 3 + 4 above 20 set a zero fly-away timer to 200. A forced
   attack decrements its counter and continues without a draw or new start.
2. Health below 10, (A >> 1) > B > 0 and a black queen start an attack.
   Otherwise health below 30 or 50 selects strategy 5 or 4.
3. Dug tiles below A or 2A select 3 or 2. A > 100, a black queen and
   truncated A / 3 > B > 0 start an attack.
4. Draw S32 **before** testing A > 20 and A > B. Only zero and both
   comparisons admit S128. Zero starts an attack, otherwise return 1.
   The masks are correlated. After S32 the state must be divisible by 64
   with its high bit clear for both to pass (odd feedback 0x1BF5).
5. Each start sets the forced counter to S(100) + 30 and requests song
   and advice. No R draw participates.

[DoSimYard and SimColonies](../core/src/yard.cpp) (229,1180 / 231,1186)
visit colonies on steps 1 + 32k. Automatic black dispersal tests
`delay > 10 + S8` before red even with empty storage (1258 / 1264).
When due, each stored queen costs six more S draws per attempt. This
changes the random inputs and can change colonies and time to outcome.
The attack algorithm, probabilities for fixed inputs and evaluation
frequency per step are unchanged.

On Full indices 1–200, isolated changes yielded 244 starts for clock,
257 for redraw removal, 264 for fight removal, 281 for meow, 220 for
automatic queens and 211 for bark, against 259 on DOS. Effects depend
on order. The earlier **0.2719 vs 0.4014** came entirely from 167 of 617
versus 259 of 918 second-mask successes in 614105 versus 645295 steps.
Restoring the bark gap inserts S(30) and gives 252 of 1061 in 641594 steps.
No low-health or superiority starts occurred in these three runs.

`engine_soak --spread` uses five further disjoint blocks of 200 Full seeds
with the same script and cutoff as the [paired soak](#paired-soak). All
finished without faults. Cells show starts (per 1,000 steps). Summary
rows use the five blocks only, with equal weight and sample SD.

| Seed indices | DOS Normal | Product | Product minus DOS |
|---|---:|---:|---:|
| 201–400 | 247 (0.3703) | 219 (0.3237) | −28 (−0.0466) |
| 401–600 | 262 (0.3912) | 285 (0.4132) | +23 (+0.0220) |
| 601–800 | 247 (0.3684) | 306 (0.4459) | +59 (+0.0775) |
| 801–1000 | 243 (0.3788) | 256 (0.3857) | +13 (+0.0069) |
| 1001–1200 | 212 (0.3123) | 266 (0.3872) | +54 (+0.0749) |
| Mean | 242.2 (0.3642) | 266.4 (0.3911) | +24.2 (+0.0269) |
| Sample SD | 18.4 (0.0304) | 32.7 (0.0450) | 35.2 (0.0517) |

**These sets do not distinguish a consistent product shift from variation
between seed sets.** The paired differences change sign. Treating the five
blocks as independent replicates gives an approximate 95% paired t interval
of −19.5 to +67.9 starts (−0.0372 to +0.0911 per 1,000 steps). Five
deterministic blocks cannot establish equal long-run rates.

## The 27 registered presentation families

The IDs follow `simant_recon/evidence/semantic/presentation/effects.json`.
The classification describes what remains in the product. Output is
one-way. No consumer supplies timing, random numbers or completion.

| Family | Product disposition |
|---|---|
| `spider-palps` | Gone. No jitter draw. |
| `spider-speech` | Gone. No speech deadline rolls. |
| `ant-speech` | Gone. No candidate adoption or balloon draws. |
| `balloon-composite` | Gone. No transient queue. |
| `yard-rain` | Gone. No 28-draw rain painting. Weather remains observable. |
| `yard-swarms` | Gone. No particle offsets or random walks. Stock and predation remain. |
| `yard-human-message` | In step. Post offset and expire at M deadline. |
| `ribbons-and-colony-redraw` | Gone. No ribbon expiration or paint-time colony flag reset. |
| `view-commands` | Gone. Patch selection and transfer are explicit operations. |
| `tutorial-observations` | In step. Gameplay tests, lesson effects and latch survive. Interface goals await semantic commands. |
| `terrain-resource-setup` | Deterministic generation or patch transfer. Terrain and barrier writes require no painter. |
| `cat-view-branch` | In step. Always roll for interruption and emit meow on success. |
| `cat-clock` | In step. Strict M deadlines. |
| `bird-and-dog-audio` | In step. Keep dog pose S(6), conditional S4 and admitted bark S(30). Emit timestamped barks. Omit the feeding bird sound S2. |
| `bird-clock` | In step. Strict P test, eligibility coin, flight height and predation. |
| `human-text-and-audio` | In step. Keep human decisions and line choices. No display-dependent footsteps or mower painting. |
| `in-step-sound-rng` | In step. Keep rain S(50), feeding S2 and conditional S256, antlion S8. No chatter-gated or tool pitch draws. |
| `yellow-fight-animation` | Gone. Combat remains as above. |
| `yellow-insane-animation` | Gone. Death remains as above. |
| `birth-animation` | In step or founding operation. Keep egg progression, occupancy, population and health. No waits. |
| `modal-rng` | In step. Death song draw only. No modal draws. |
| `full-game-payoff-view` | Gone. Victory remains in the yard update. |
| `music-service-and-irq` | Output. Theme requests timestamped at T. No driver service or completion input. |
| `input-and-controls` | Deterministic operations. Keep pause-walking and control writes. No drag cadence. |
| `redraw-clock` | Gone. Only admitted steps advance time. |
| `score-dialog` | Gone. Compute the score on demand without caching. |
| `outcome-commands` | Gone. The terminal state is readable. Another game is a caller choice. |

## Product verification

[test_engine](../tests/engine/test_engine.cpp) compares hashes at identical
command boundaries across repeats and chunks of 1, 7 and 60 steps at
multiple costs. It also checks before and after const queries, drains
audio, perturbs S and R separately and exercises the paused movement gate.
[test_engine_rules](../tests/engine/test_rules.cpp) includes the occupied
neighbor from `presentation/animation_probe.py`. The DOS comparisons still
run through the reference library.

### Paired soak

With `SIMANT_ASSETS` pointing to the original files, run
`build/check/tests/engine_soak.exe`. CTest runs the short `--smoke` case.
The [full run](../tests/engine/soak.cpp) prints each seed with outcome and
step side by side, followed by totals and rates. There are 200 Quick and
200 Full games **per client**, each through step 4096 or the first outcome.
Seed i is `2654435761 * i` modulo 2³² for i = 1 through 200 in each mode.
Both clients use the same decoded sine and generation input, low word for
the play S and full seed for play R. The reference uses the Normal pass
driver including startup, scheduled drawing and waits, stopping after the
terminal step. No client receives another client's choices or outcomes.

The script digs under the founding reproductive, digs toward row 5,
then becomes a worker at depth 4 or more. Every 128 steps an idle worker
with health below 70 requests food from a black nestmate if possible.
Otherwise the worker alternates walks between nest rows 6 and 10. Normal admission and
movement failures stand. No parameter was adjusted to match frequencies.

Each event cell gives the count and rate per 1,000 executed steps.
All measurements live in the test. Visits and rain use rising edges.
On this single patch only StartAttack can raise a zero forced counter.
The script never uses the laser or invincibility, so entry to feeding
with 49 ticks left identifies a capture and both colonies' losses count
fights. Deaths sum eaten, expired and killed. Births follow ripe egg
slots across compaction, including shared cells. Food counts stock
decreases sampled at S draws and step end to separate pickups from
refills. When stock stays zero the test checks the carrier write.
These observations reproduce the original instrumented totals for this
script. Outcome rows give counts and mean terminal step.

| Measurement | Quick product | Quick DOS Normal | Full product | Full DOS Normal |
|---|---:|---:|---:|---:|
| Steps | 759616 | 760171 | 641594 | 645295 |
| Bird visits | 0 (0.0000) | 0 (0.0000) | 155 (0.2416) | 88 (0.1364) |
| Cat appearances | 1536 (2.0221) | 1522 (2.0022) | 1267 (1.9748) | 1288 (1.9960) |
| Rain starts | 202 (0.2659) | 196 (0.2578) | 162 (0.2525) | 171 (0.2650) |
| Spider kills | 2818 (3.7098) | 2637 (3.4690) | 1889 (2.9442) | 1700 (2.6345) |
| Fights | 6248 (8.2252) | 6329 (8.3258) | 3596 (5.6048) | 3926 (6.0840) |
| Deaths | 14807 (19.4927) | 15009 (19.7442) | 9542 (14.8723) | 9708 (15.0443) |
| Births | 33043 (43.4996) | 32916 (43.3008) | 22417 (34.9395) | 22074 (34.2076) |
| Food found | 37390 (49.2222) | 37051 (48.7403) | 26819 (41.8006) | 23894 (37.0280) |
| Red attacks | 331 (0.4357) | 375 (0.4933) | 252 (0.3928) | 259 (0.4014) |
| Wins (mean step) | 24 (3288.0) | 28 (3302.9) | 0 | 0 |
| Losses (mean step) | 41 (3115.7) | 45 (3277.8) | 87 (2054.6) | 86 (2073.8) |
| Still playing at 4096 | 135 | 127 | 113 | 114 |
| Faults | 0 | 0 | 0 | 0 |

These are the results with the bark gap restored. The previous Full
result and the controlled interventions appear in Causal verification
above. Open games are censored at the cutoff.

## Frontend work still open

* Command values and shared availability for both execution and queries,
  including lesson navigation, help and skip actions.
* Ordered notices, animation facts and pending decisions that suspend the
  step. In particular, Full relocation still raises the missing-choice
  fault described below. An automatic patch choice would change gameplay.
* Stable entity identities across deletion, transfer and compaction.
  Preserve slot order and targeting. Import needs explicit handling of
  unsaved nest slots, adjacent storage and damaged historical records.
* A versioned checkpoint including both generators, elapsed credit, rule
  version, outstanding work and decisions. The hash alone cannot resume.
  Preserve the observed controlled-carrier egg payload and house-hole tile
  until their meaning is established.

## Shared simulation and reference ownership

* `simant_core` builds the algorithms once. `Simulation` owns the world, ordered
  lists, player, creatures, colonies, yard, history, controls, tables, S and R,
  counters, decoded text and audio intentions. `generate_game` sets up the world.
  `do_ant_sim` executes one admitted step, including census, feedback and outcome sites.
  The caller supplies iteration, tick samples and action inputs.
* `simant_reference` links core. Its `Game : Simulation` adds `View`,
  `Schedule` and the borrowed input provider. Copies own their desktop and
  clock. The binding table retains the original names and widths. `YMapPnt`
  now addresses `yard.selected` and `TimeTemp` addresses `lesson_threshold`.
  `prepare_session`, `start_quick`, `submit`, `dispatch`, availability and the
  catalogue live here. Handlers admit commands by focus and visibility and
  interleave historical redraws, polls and prompts with the core operations.
* `begin_pass` increments iteration even on idle passes, samples the deadline,
  admits running or pause-walking steps and installs first-step seeds once.
  `finish_pass` applies Ultra phase, Map blocking and alternation, Yard's
  session-wide refresh stamp and Edit admission, in that order. Admitted
  redraws charge at least one poll. The final pump is free. `LogicalClock`
  owns software ticks, BIOS projection, countdown, dialog waits and charges.
* `raise_window`, `close_window`, `window_draw` and `redraw_windows` maintain
  front-first order and back-to-front exposure. `edit_changed`, `scroll_view`,
  `center_view`, `goto_point` and `set_view_plane` own the 22×21 or 35×27
  logical extent, clipping and fractional scroll. `edit_update_draw` selects
  chatter and palps. `redraw_yard` expires human speech, updates ribbons,
  swarm offsets and colony flags and draws rain. Modal polls, payoff, music
  completion and reentrant redraws all run here, including their S/R draws.
* Reference `save` and `load` transfer DOS records including host fields.
  `pre_load` regenerates, `post_load` rebuilds occupancy and honours the
  terrain cache, and `finish_load` restores the desktop, recounts and pauses.
  A native checkpoint will need both streams and all pending simulation work.

## Calling gameplay operations

The caller submits admitted operations using valid game coordinates. The
reference handles availability and the choice of tool or command.
The tables name files under [core/src](../core/src). Declarations are in
[core/include/simant](../core/include/simant). The first argument is a
`Simulation&` unless the operation takes a subrecord. Read-only calls take
`const Simulation&`. A cell is `(plane, x, y)`, with surface 1, black nest 2
and red nest 3. A patch is `(x, y)` in the 12 by 16 yard. List operations use
the original list number and slot, including tombstones. An order stores its
target's life byte as well as the slot.

`input` denotes `StepInput`, `time` its `StepTime` and `yard` a `YardInput`
containing the same action. Supply `input.time.mac` and the modifier byte
at the point of use. Zero is ordinary play. The reference supplies 9 for
special exchange or retaining a load and remembers the latter until arrival.
The product ignores these modifier overrides. A missing sample faults if
a DOS operation reads it. Leave borrowed sample
pointers null for bare play. The hooks column includes calls via the named
operations in other rows. Sound and song requests also use `audio_tick`.
These calls are synchronous, including the hooks between world writes.

### Startup, controls and special commands

| Implementation | Operation and inputs | Hooks and nested operations |
|---|---|---|
| `world_generation.cpp` | `seed_sim(tick)`, `warm_runtime(tick)`, `seed_runtime(sim_tick, runtime_tick)` | Supply both clock samples for the two streams. Only an isolated probe can omit the warm-up sample and answer `TickCount`. |
| `world_generation.cpp` | `generate_game(type)` with Tutorial 0, Quick 1, Full 2 or Experimental 3 | Ends active transfer or targeting, `on_default_prompt`, `rand_yard`, `on_new_player(true)`, then resets the tutorial lesson where applicable. |
| `world_generation.cpp` | `rand_yard()`, `rand_world(seed, black_size, red_size, patch_x, patch_y)`, `init_controls()`, `init_yellow_ant()` | `reset_yard`, `init_control_geometry`, `on_controls_ready`, `clear_scent_layer`, `clear_message_delay`, census, `reset_patch`, `locate_player`. Generation needs the supplied sine table for food. |
| `world_generation.cpp` | `generate_tutorial(input)` is the separate GenerateTutorial routine | Quick yard, extra ants, `full_count`, `on_new_player(false)` and the scripted patch populations. Use `generate_game(0)` to start lessons. |
| `controls.cpp` | `set_automatic(group, 0/1)`, `set_preset(group, 0..2)`, `set_weights(group, shares)` | No hooks. `AllocationKind` selects behavior or caste. Presets save the departing triple. Setting three unsigned weights updates the current preset and converts caste targets for caste writes. |
| `controls.cpp`, `step.cpp` | `set_speed(0..3)`, `toggle_option(index)` for autotrack, music, sound effects, events, messages or silly, `pause_game(value)` | Music issues StopSong. Unpausing ends incompatible tools. Pause calls `on_default_prompt`. The caller admits steps. |
| `special.cpp` | `special_command(Cheat, side, input)` uses side 0 red or 1 black for adding and removing ants | Queen stock can call `on_queen_stock`. Adding or removing ants reaches `full_count`. Mystery draws R and selects its effect here. A true return asks the caller to present money, riddles or payoff. |

[Cheat](../core/include/simant/controls.hpp) also selects opening either nest,
creating queens or eggs, changing player or colony health, killing a colony,
invincibility, reversing the spider, hunger, colony health protection, black
or mixed yard population and adding or removing food. The reference owns
key recognition and presentation of the returned choice.

### Player, spider and encounters

| Implementation | Operation and inputs | Hooks and nested operations |
|---|---|---|
| `orders.cpp` | `order_player(cell, action, input)` and `tile_action(cell)` | False action walks. True resolves lift/drop, dig, attack or request food. Armed exchange and spider tools divert to the operations below. A true order return requests centering. Normal movement is deferred. |
| `yellow_ant.cpp`, `life_tiles.cpp` | `do_ant_move_y(input)`, `try_player_drop_or_lift(cell, input)`, nest entry and exit | `showing_plane`, `on_edit`, `on_track`, `on_theme`, `on_prompt`, alarm, eating, fight and death paths. Object operations use the current load, terrain, occupants and modifier on arrival. |
| `orders.cpp` | `stop_player()`, `set_health_warning(colony, percent)`, `order_recruit(count)`, `order_release(all)` | Stop returns whether to center. Warning selects black colony or player. Recruit takes 5, 10 or 1000. Release takes the original all flag. No presentation calls beyond sound. |
| `yellow_ant.cpp` | `set_alarm_drop_state(state, quiet)` | `on_alarm` at the state change and `alarm_changed` after the attempt. |
| `life_tiles.cpp` | `start_life_transfer()`, `end_life_transfer_mode()`, `exchange_lives(cell, input)`, `do_life_exchange(cell, modifiers)` | Pause and restore via `pause_game`, record the lesson action, `on_edit` for a queen. |
| `orders.cpp` | `queen_drop_or_lift(input)`, `queen_become_worker(input)` | Try the current surface cell or call `on_body_transition` and `yellow_birth` in the black nest. |
| `life_tiles.cpp`, `orders.cpp`, `spider.cpp` | `target_ant()`, `end_target_mode()`, `process_spider(x, y, mode)`, `toggle_spider(hunt)`, `move_spider(input)` | Pause and restore for armed targeting. Mode 0 walks, 1 tries a target. Toggle hunt or laser. Movement can reach `on_track`, `on_laser`, `on_picture` and death. |
| `step.cpp`, `life_tiles.cpp` | `do_troph(x, y, dir, input)`, `eat_player_food(kind, input)` | `on_edit` before feeding. Kinds 0 through 3 select `on_default_prompt`, `on_eating`, `clear_message_delay` and `on_prompt` before the health changes. |
| `yellow_ant.cpp`, `surface_ants.cpp` | `yellow_fight(list, index, input)`, `get_winner(a, b)` with the two type bytes | Resolve the winner in core. `on_track` and `on_fight` precede casualty handling, which can enter `yellow_death`. |
| `yellow_ant.cpp` | `yellow_death(cause, input)` for causes 0 through 10, `release_cargo(modifiers)`, `find_replacement(life_out)` | `on_body_transition`, `on_default_prompt`, `on_track`, `on_edit`, `on_insanity`, `on_picture`, `on_predator`, `on_fight`, `on_yellow_notice`, `death_exposure`, alarm reset. Search consumes its chosen slot. Branches include takeover, birth, loss and `on_relocation`. |
| `yellow_ant.cpp` | `yellow_birth(cell, type, mode, input)`, `finish_birth(x, y, type, mode)` for replacement 0 or worker 1 | `on_track`, `on_edit`, `birth_song`, `birth_flush`, `birth_delay`, `animal_time`, `birth_frame`, `on_body_transition` and `on_yellow_notice` surround the occupancy, health and caste writes. |

### Yard and Experimental mode

| Implementation | Operation and inputs | Hooks and nested operations |
|---|---|---|
| `yard.cpp` | `select_patch(x, y)`, `transfer_patch(x, y, yard)` | Selection is independent of the current patch. Transfer may reject with `on_picture`. `on_transfer` follows the patch write and precedes the transfer flag. Then `on_queen_stock`, `rand_world` and `on_picture`. |
| `yard.cpp` | `mating_flight()`, `set_queen_mode(0/1)`, `begin_placement()`, `within_queen_range(x, y)`, `place_queen(x, y)` | No hooks beyond audio. Flight returns a prompt index. Starting with stock disables automatic release even on a failed placement. Success within three patches on both axes selects the patch and spends one queen. |
| `yard.cpp` | `begin_relocation(samples = nullptr)`, `relocate(x, y, yard)` | Clear local black population, call `on_patch_lost`, then request a colony update. Relocation returns a prompt for an invalid or empty choice and calls `transfer_patch` for a populated one. |
| `experiment.cpp` | `experiment::enter()`, `leave(plane)`, `set_tool(tool)`, `set_subtype(tool, subtype)` | `on_experiment` for both transitions, `init_yellow_ant` on leaving. `on_tool_choice` before a subtype write. Scent accepts 0 through 4, the other submenus 0 or 1. |
| `experiment.cpp` | `process(cell, held, reverse, input)`, `do_tool(cell, reverse, input)` in `experiment` | A span of held cells preserves order, including repeated scent and kill applications. `on_tool_sample` and `on_tool_applied` bracket samples. Tool 0 can call `on_inspect`. |
| `experiment.cpp` | Tools 1 and 2 use `wall(x, y, tx, ty, remove)` and `dig(cell, tx, ty, reverse, time)` | Use the previous and current cells. Dig can call `on_dig_refused`. |
| `experiment.cpp` | Tools 3 through 6 use `add_ant(cell)`, `add_food(cell, remove)`, `scent(cell, decrease)`, `kill(cell)` | Read the tool subtype from controls. No presentation hooks beyond audio. |

### Steps, census, lessons and outcomes

| Implementation | Operation and inputs | Hooks and nested operations |
|---|---|---|
| `surface_ants.cpp` | `do_ant_sim(yard, end = nullptr)` | Runs the yard, creatures, strategy, ordered ant lists and player operations, then `feedback`. Calls `on_result` if over. Speech, tracking, combat, colony and animal sites are detailed below. |
| `yard.cpp` | `do_sim_yard(yard)`, `sim_colonies(payoff = nullptr)` | `graphical_yard`, `animal_time`, `human_message`, impact deaths, `on_queen_stock`, `on_forced_picture` and `on_payoff`. The hook handles the presentation of eviction. |
| `ant_lists.cpp`, `food_water_counts.cpp` | `count_ants()`, `full_count(input)`, `count_update(input)` | Census can reach `on_forced_picture`. Full count also runs the update, which calls `feedback`. |
| `lessons.cpp` | `feedback(input)`, `run_tutor(input)` | Tutorial cadence and retries use `lesson_time`, `give_lesson` and `lesson_done`. Advice uses `on_advice`. |
| `lessons.cpp` | `give_lesson(number, input)`, `lesson_done(number, input)`, `record_lesson_action()` | `on_lesson` between the lesson 23 ant addition and the remaining effects. `lesson_navigation`, `lesson_time`, `lesson_action` and the alarm operation. Completion can change state. Exchange, centering, map help and population share the original latch. |
| `step.cpp`, `world_generation.cpp` | `history_update()`, `clear_history(new_game)`, `calc_score(components_out)` | No hooks. Ten series share the history cursor. Score returns the weighted total with eight component percentages. The reference caches it on opening Score. |

### Observing a simulation

The following queries have no hooks, time advancement, random draws or audio
requests. The caller supplies immutable decoded `Content` for localized text.
Missing text is an error. `cell_state` works without text. The reference
retains command links, selected windows, notifications, plot heights, scene
assembly and draw lists.

| Implementation | Queries and parameters |
|---|---|
| `observations.cpp` | `progress()`, `player_status()`, `colony_status(side)`, `tools()`, `overview()`. Patch strengths, features, selection and current location are independent facts. |
| `observations.cpp`, `world.cpp`, `experiment.cpp` | `cell_state(cell)`, `inspect_cell(cell)`, `interaction_at(cell)`, `describe(list, index, mode, load)`, `scene::ant(life, mode)`, `scene::ground_at(cell)`, `scene::creature_at(cell)`, `experiment::inspect(x, y, plane)`. |
| `observations.cpp` | `allocation(group)`, `allocation_details(group)`, `control_labels(group)`, `score_dialog()`, `standing()`, `history_samples(index)`, `history_series(Series)`, `history_revision()`. Raw samples are oldest first with the newest at the end. |
| `lessons.cpp`, `observations.cpp` | `lesson_goal(number)`, `lesson_content(number)`, `lesson_food_target(x, y)`, `tutorial()`, `tutorial_card(number)`. Browsing a lesson never evaluates its completion effects. |
| `observations.cpp`, `text.cpp` | `information_card(id)`, `glossary_id(word)`, `content_lines(list)`, `content_block(topic, list)`, `content_text(topic, list, index)`. Article targets identify back, another article or a definition. |

## Where a step meets the reference

Existing fields suffice for counters, options, thresholds and bound bytes.
A separate settings struct would duplicate those values. Copying the view
into it at step entry would miss changes during nested draws and modal waits.
For live reads and synchronous calls, [the adapter](../reference/src/adapter.cpp)
overrides named operations on `Simulation`. `StepInput` and `StepTime` borrow
the original action and tick samples during a call so nested operations consume
the same sequence. There is no global registration, runtime mode switch or
second compile of the simulation. Compile-time variants would make the
reference exercise different object code. The cost of the hooks is visible
in [simulation.hpp](../core/include/simant/simulation.hpp). Most are forwards
to existing routines and can shrink as ordered outputs replace callbacks.

| Site | Current mechanism and reason | Product direction |
|---|---|---|
| `init_controls`, `init_yellow_ant`, `rand_world`, `rand_yard`, `generate_game` | Hooks set knob geometry, scent, message delay, origins, remembered player position, theme and prompt. Generation reads the patch directly. | Generate without view writes. Keep the simulation resets and set automatic queen dispersal under D13. |
| `select_terrain`, `make_house_patch`, `make_yard_patch`, `post_load` | Direct terrain and barrier stores, including the historical tile selector and load cache exception. No renderer needed. | Derive terrain and barrier during generation or restoration. |
| `sim_cat`, `sim_bird`, `make_bark`, `sim_kid_inside` | Live `graphical_yard()` tests map mode zero and Yard mode below two. Cat S64 can return before sit or chase. Bird feeding, bark and footsteps share the gate. | Always admit the walking meow roll. Use the original bark gap on the step clock. Omit the feeding bird audio coin. |
| `sim_bird`, `sim_cat`, `make_bark`, `send_boy_msg` | Bird uses pass iteration directly. `animal_time` samples Mac ticks at each strict deadline test and rearm. The adapter posts human messages. Yard draws expire them. | Step-based bird opportunities and one simulation clock for cat and lessons. Expire the human message on the step clock. |
| `sim_dog`, `follow_boy_dir`, `sim_kid_inside`, `sim_kid_outside`, `do_water`, `do_ant_lions`, `move_spider`, Experimental `wall` and `kill` | Keep deterministic in-operation draws at the caller, including those before sound gates. `effect` and `trace_audio` use the reference tick for output. | Keep ungated draws in order. Audio consumption never drives time. |
| `do_ant_move_y`, `move_spider`, `try_player_drop_or_lift`, `yellow_fight` | `showing_plane` reads the displayed level after crossing. Tracking calls `goto_my_ant` at the original sites, including the lesson latch. | Complete on crossing. Tracking is local to the client. Lesson actions become explicit. |
| `edit_and_map_update_draw`, `do_ant_move_y`, `exchange_lives`, `do_troph`, `try_player_drop_or_lift`, `spider_scan`, `enter_nest`, `exit_nest` | Hooks admit immediate Edit updates, laser invalidation, alarm changes and theme rotation between world writes. | Keep exchange, feeding, casualties, movement and alarm state. Emit facts for presentation. |
| `do_ant_sim`, `do_rest_ant`, `do_rest_b`, `do_rest_r`, `do_fight_a`, `do_nest_fight_b`, `do_nest_fight_r`, `sim_egg_b`, `sim_egg_r`, `sim_queen_b`, `sim_queen_r` | Begin and report speech candidates in list order. Visibility and selection need the live reference view. | Chatter and redraw randomness stay with the client. |
| `count_update`, `do_ant_sim`, `feedback`, `run_tutor`, `give_lesson`, `lesson_done` | Core runs the world tests and lesson effects. The adapter supplies the foreground, plane, Yard mode, origin sum, deadlines and lesson waits. | Retain world tests, changes and lesson order. Use declared lesson actions for focus, navigation, help and population. |
| `pause_game`, `eat_player_food`, `start_attack`, `do_ant_move_y`, `count_ants`, `sim_queen_b`, `sim_queen_r`, `do_ant_lions`, `move_spider`, `sim_colonies` | Prompt, message delay, advice, eating and picture hooks preserve poll and exposure order. Payoff and result hooks handle victory and the next choice. | Keep pause-walking and gameplay consequences. Post notices and suspend for decisions. |
| `yellow_fight`, `do_ant_move_y`, `do_ant_sim_y`, `do_ant_lions`, `move_spider`, `sim_kid_inside`, `foot_fall`, `mower_fall` | Core resolves combat, releases cargo, searches replacements and runs death and birth. Reference hooks enter `anim_yellow_fight` and `anim_yellow_insane` and preserve temporary animation writes, waits, song completion and relocation prompts. | Keep intentional combat, death, relocation and birth. Animation cannot write the world. |
| `history_update`, `clear_history`, `calc_score`, `view_command` | Sample and compute in core. Only opening Score stores the result after reset. | Read the score on demand. |
| `fill_map`, `smooth_edges`, `dig_terrain`, `dig_exit`, `probe_surface_life`, `nest_life_byte`, `surface_life_byte`, `surface_map_byte`, `visit_scent`, `do_ant_sim_a` | Keep named neighbours, displacement tracking and faults in one place per access family. Only the high-mode scroll write needs a hook. These are storage effects independent of scheduling. | Apply D15 case by case. Reject invalid placement before mutation and define border results without stray writes. Preserve valid order and safe ambiguous outcomes. |

## Bare play and remaining boundaries

A bare `Simulation` has no graphical yard and reports no displayed plane.
`animal_time` and `lesson_time` use the supplied Mac ticks. Audio timestamps
default to zero. Presentation, waits, tracking, advice, payoff and result
callbacks do nothing by default. A caller can stop when `over` is set and
read `black_won`. Starting another game after the result is a caller choice.

* Full Game death with no local replacement and at least two black colonies
  requires a patch choice. Override `on_relocation(input)` to call
  `begin_relocation` once and `relocate` until it accepts a populated patch.
  The step needs that answer before returning. Without it the default throws
  `SpecialXfer: missing replacement patch choice`.
* Interface lessons wait for the caller. `lesson_action` defaults to false
  for Map, local, behavior, caste, Yard, house and surface goals.
  `lesson_navigation` returns zero, so lesson 9 can still time out.
  Report the shared latch actions with `record_lesson_action`.
* The historical displaced red ant high-mode write can reach
  `high_mode_spill`. Only the reference has the adjacent scroll word.
  Bare play faults there. The product prevents the special placement that
  could start this chain.
  The [stop list](stops.md) also records resource and input requirements
  and existing limits on historical cases. The three
  [pre-existing retry guards](stops.md#not-implemented) cover zero S
  without an exit hole in `get_out_b` or `get_out_r` and a repeated
  `init_sow` search with no placement. The DOS reference retains those
  stops. The product guards are listed above.

[The bare test](../tests/core/test_simulation.cpp) links the whole core archive.
It retains the 128-step smoke test and runs a generated Quick game with
runtime seed 424242, controlled sine words `i * 512`, nine Mac ticks per
iteration and zero modifiers. It asks a nestmate for food and challenges
red soldiers, then any opponent after a death. Its only overrides count
`on_eating`, cause-zero `on_fight`, `death_exposure`, the replacement
`on_yellow_notice` and `on_result`. It requires all five and a game outcome
within 10,000 steps. No override supplies an outcome. Further cases cover
allocation, Experimental scent, lessons, placement, relocation and queries.

`test_core_dependencies` checks links and relative includes. The oracle and
`app/` still use the reference. Live comparison scripts take the core archive
path and link the sibling reference archive before it. Bound preferences,
score cache, deadlines, swarm offsets and neighbour data stay in shared
records. The [effect sites](view-effects.md) document the DOS paths.
