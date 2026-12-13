# Reassessment of the direction (2026-12-13)

Status: **accepted by the owner on 2026-12-13; the decisions are recorded as D11 to D17 in [decisions.md](decisions.md).** Written as a proposal: It responds to
the owner's request to reassess the project now that the Windows edition is reconstructed
byte-exactly. Decisions D7 and D9 stay in force until the owner replaces them.

How to read it: **Fact** means I or an investigation read it in source at the stated
revisions (`simant_recon` c7c0c211, `simantw_recon` d2bf055d, `simant_definitive` 1e10d51)
or it is a recorded test result. **Inference** and **Recommendation** are marked. Six
investigations produced the detail; their full reports are in
`simant_recon/build/workers/{xv-rules,xv-presentation,xv-timing,xv-robust,xv-content}/REPORT.md`
and `simant_definitive/build/workers/engine-api/REPORT.md` (scratch, not yet published).
They are static source comparisons: nothing new was run on either original. I spot-checked
six of their central claims against the three source trees (listed at the end); the rest
is their reading, cited by function.

## 1. Where we are

Facts:

- The reimplementation plays complete games with no display, sound or interface, and
  agrees with the DOS original step for step: 83 whole-game scenarios (43,427 steps),
  2,593 recorded function calls, 5,015 isolated function comparisons on 400 functions,
  33 save-file cases. Both compilers pass.
- The Windows edition's 1,137 game functions are byte-exact, so its source is its
  behaviour. All 374 DOS simulation functions have a Windows counterpart.
- A product frontend exists (18 views, about 5,400 lines) and has had two independent
  reviews.

## 2. What the Windows reconstruction changes

**Fact: it is one simulation.** Of 374 paired simulation functions, 364 are the same and
10 differ in a rule. The step order, both random generators, ant behaviour, scent, food,
digging, combat tables, red strategy, reproduction, yard takeover, scoring and the
48,386-byte save layout are shared, including the odd rules (a starving red surface ant
is charged to the black colony in DOS, Windows and Macintosh).

**Fact: the real rule differences are few.**

| Difference | DOS | Windows | Recommendation |
|---|---|---|---|
| Queen dispersal in a new game (`NewGame`) | manual; a later game inherits the setting | automatic, set on every new game | owner question 3 |
| Dying player-controlled spider (`SpiderScan`) | can still scan and kill | returns at once | adopt Windows |
| Commands after game over (`YellowCommand`) | accepted | rejected | adopt Windows |
| Targeting or exchange pending at death (`YellowDeath`) | left armed | ended | adopt Windows |
| Entering Experimental from Quick | player fields kept | player reinitialised | adopt Windows |
| Re-selecting the spider already controlled (`DoLifeExchange`) | re-enters the transfer | no-op success | adopt Windows |
| Shift+Alt drop keeps the carried food, pebble or egg | yes | removed | drop (hidden duplication) |
| Experimental tools on the yard view | ignored | work on the surface | moot: the modern game has one surface |
| Tutorial lesson 43 (help exercise) | waits | skipped; Mac waits | keep the exercise, skippable |
| Draw order placing the Full Game player and ant lions | one order | the other (same C, different compiler) | keep DOS order; no design meaning |
| Experimental food removal with a zero surface count | red food untouched | red food decremented | keep DOS (Windows looks like a regression) |
| Free-space check before saving | none | present, defeated by 16-bit wrap | neither; host concern |

**Fact: Windows is not a cleaner definition of time.** Its timer loop can run passes
without a step; an iconised window draws an extra simulation random number per timer call;
an inactive window skips seven of eight redraws and their random draws. **Fact: Windows
does not fix the memory faults.** Most of the faulty code is identical; outcomes differ
only because different data sits next to the affected arrays.

**My assessment (challenging the starting preference).** "Windows as the gameplay
reference" is right in a narrower sense than stated. There is no separate Windows
gameplay to port: there is one simulation, already implemented and verified against DOS,
plus about a dozen individually identifiable differences. The right use of Windows is
(a) the authority for those differences, adopted one by one as in the table, (b) proof of
which behaviours are layout accidents, and (c) a large body of authored content DOS does
not have. It should not replace the DOS schedule, and nothing should be rewritten from
Windows source.

## 3. Is the architecture heading the right way?

**The simulation: yes.** Original arithmetic, iteration order, sentinels, tables, the
binding to canonical names and the comparison tooling are right and should not be touched.

**The layer around it: no, for the product.** Under D7 the core carries a working model
of the original desktop. Facts from the audit:

- At least 36 of 94 command kinds are gated on logical window membership, focus or
  visibility (`core/src/availability.cpp`). Setting caste shares needs the Caste window in
  front; a cell action needs the cell inside a logical 22x21 or 35x27 view.
- The product frontend works around it: it opens a window, issues the command and
  restores focus (`game/play.cpp:173-176`), and scrolls the logical view before acting on
  an off-screen cell (`:189-191`). Two frontends expressing the same intent through
  different sequences run different simulations.
- Logical redraws consume simulation random numbers. `tests/core/test_session.cpp`
  expects 28 draws for opening the Yard in rain one way and 84 another.
- The player's movement completes differently depending on the displayed level
  (`core/src/yellow_ant.cpp:101,112`; the same test is in DOS `DoAntMoveY` and Windows).
- An ant has no stable identity (list slots shift on compaction).
- Notices, fights, deaths and the forced relocation run as loops inside a call with
  synchronous callbacks; the engine cannot stop at a question and resume later.
- The only save format is the DOS one: it omits both random generators, the clocks and
  the schedule phase, and loading regenerates the world first. A test already shows two
  recipients loading identical bytes into different games.

D7 was a sound decision for getting exact agreement with DOS. It is the wrong product
contract, and the owner's concern is justified.

## 4. Separating simulation from presentation

The investigation classified 46 cases (the 27 registered effects and 19 it split out or
found). **Its conclusion, which I accept: after a handful of decisions nothing in gameplay
needs windows, viewports, focus, zoom or redraw.**

| Kind | Count | Examples | Treatment |
|---|---|---|---|
| Cosmetic, consumes shared random numbers | 10 | rain drops, swarm dots, spider palps, chatter, bark and song variants | see below |
| Platform scheduling artifact | 11 | redraw cadence, message expiry on paint, score cached by its dialog | out of game state |
| Real simulation work gated by presentation or the host clock | 3 | terrain kind set when tiles load; cat and bird opportunities | into the step |
| Intentional gameplay | 17 | tutorial observations, pause-walking, body exchange, patch transfer | explicit commands and state |
| Needs a decision | 5 | section 8, question 2 | |

**A refinement of the investigation's proposal (recommendation).** A random draw made
*inside the simulation step* for a sound or speech variant does not couple the engine to
any frontend: it happens identically with no frontend at all. Only draws gated on *view
state, redraw or the host clock* do. So I would not move in-step draws to a cosmetic
stream. Keep them exactly where they are (rain sound, ant lion, spider feeding, human
speech, dog pose). Remove from the engine only what is gated on the view or on redraw:
rain and swarm drawing, palps, chatter selection, bark throttle, modal variant choices.
The frontend animates those with its own randomness from semantic facts the engine
reports. This keeps far more of the verified behaviour and is simpler.

**Cost, stated plainly.** In 55,452 steps of recorded ordinary play, drawing-related sites
consumed about 169,000 of 7.36 million simulation draws, starting with the first rain
redraw. Once they leave the engine, the product's games no longer follow the DOS captures
step for step. That is inherent in the goal "moving a camera does not alter the
simulation"; the editions already disagree with each other in exactly this way.

## 5. Timing and randomness

**Fact.** No timer interrupt advances the game; everything is counted in simulation steps
except a few rules tied to the outer loop: the bird (outer-loop passes), the cat and the
dog's bark (clock ticks), tutorial reminders (clock ticks). These run on while paused.
There is no calendar rule, timed auto-save or idle transition.

**Recommendation.** One logical clock owned by the engine, advanced only by completed
steps: bird cooldowns in steps (keeping the +30/+20 constants), cat and tutorial deadlines
in ticks at the DOS Normal calibration (nine tick units per step). Pause stops everything
except the original's deliberate pause-walk, which becomes "advance whole steps until the
move ends". Speed is then purely how fast the host asks for steps. This changes how often
the cat and bird appear at Slow, Fast and Ultra relative to DOS (at Normal it is the same
by construction), and removes extra opportunities gained by pausing or by slow hardware.
Seeds are explicit inputs; the engine never reads a clock.

## 6. Historical defects

157 cases reviewed: 43 are real rules to keep exactly, 86 can be defined robustly with no
effect on valid games, 28 were marked for decision. The owner's stated preference (robust
and meaningful over accidental) settles almost all of the 28, so I intend to decide and
document them, each with the evidence of the original behaviour kept in the reconstruction:

- Zero seed: seed 1 when entering a zero-seeded yard (houses unchanged); end the endless
  exit retry in both nests.
- Special-key queen at the nest edge and everything downstream (displaced surface ants,
  out-of-range activity values, damaged save descriptors): reject the placement before
  anything changes. This removes the cause of all 24 stops in 2,000 random games.
- Ordinary-play border cases (footprint across the bottom row, ant lion on the map edge,
  surface click while underground, inspecting from the yard view): defined results.
- Experimental death with no replacement: continue without a controlled body.
- Left exactly as they are, because the intended rule is not established: the egg-age
  value carried by a controlled ant; the tile of a hole dug inside the house.

## 7. Content

The 589-item inventory was compared across editions: 429 preserved as is, 111 adapted,
10 replaced, 32 excluded, 7 open; 356 proposed additions, of which 339 are Windows Help
topics. Notable facts: Windows Help adds a 58-term glossary, 29 strategy articles, score
explanations and per-command help that DOS lacks; DOS has one information card (169) with
648 more bytes of text than Windows; 14 of 57 tutorial texts differ, mostly because
controls moved; all 36 notification lists match. Windows also adds seven view bookmarks,
configurable toolbar buttons and persistent preferences. Recommendation: fold the
extension into `docs/inventory.json` (no second system), take the union of the authored
text, and bring the Windows Help text into the resources (it is not extracted yet).
Macintosh interface and text coverage is thin and stays so unless the owner wants it.

## 8. What I would do

**Keep:** all of `core/`'s simulation code, the numeric types, the binding table, every
comparison with DOS, the audio boundary, the resource loaders, the passive scene queries.

**Replace (the contract, not the simulation):** the window-shaped session interface, with
a product interface of semantic commands (level, cell, entity, patch, shares), full
observation with stable entity identities, ordered output values (notices, animation
facts, audio requests), explicit pending decisions that suspend and resume, and a native
checkpoint that continues exactly.

**Keep the verification by moving it, not freezing it (recommendation, question 1).** The
DOS schedule, logical desktop and redraw-time draws move out of `core/` into a
development-only reference library used by the tests and the reference app. It drives the
*same* simulation functions. The historical behaviours the product drops become a short
explicit list of named switches (about ten: view-gated cat branch, clock-based animal
timers, level-dependent crossing, animation world writes, the yard redraw stamp, and so
on), off in the product and on only in the reference library. All 83 scenarios and every
function comparison then keep running against the code the product ships, on every
change. This is one engine with a test harness, not a second gameplay mode: the switches
are not reachable from the product interface.

Verification then has distinct, separately reported claims:

1. **Exact:** function comparisons and whole-game scenarios through the reference library.
2. **Adopted from Windows:** each row of the table in section 2 gets a directed test that
   states the DOS behaviour, the Windows behaviour and which one we take, with the
   source reference. (There are no Windows captures; the byte-exact source is the
   authority. A Windows run under an emulator can be added if a case is contested.)
3. **Modernisation:** each dropped switch gets a test showing the product differs from the
   reference in exactly that respect and nothing else at the point of divergence.
4. **Independence:** one command log through a minimal client, the product client and
   randomised camera, view, frame-rate and audio variations gives identical state and
   both random streams, pass by pass.
5. **Continuation:** save at many points, resume, compare with the uninterrupted run to
   the end.
6. **Statistical:** long unattended games in both configurations compared on outcome,
   duration, population curves and event rates, to show the product schedule did not
   shift balance beyond the changes listed.
7. **Coverage:** every inventory item has a disposition and, where preserved, a test.

Expected results are never regenerated from the new implementation.

**Stop or pause:** further interface polish (until section 9 is met); the DOS whole-image
match and the five non-exact functions (no product value; the owner's call, question 4);
DOS window-system residues; deeper Macintosh interface research.

**Frontend technology (not to be decided yet).** The evaluation recommends keeping SDL3
and our own painter, replacing hand-computed layout with a small layout library, and
writing a small rich-text block for the Guide; RmlUi is the alternative if styling and
rich documents matter more than accessibility; Qt only if screen readers and full
international text become requirements. The choice depends on the engine's final
observation interface, so it waits.

**Order of work and why:**

1. Publish the cross-edition findings into the reconstruction's registries and the
   inventory (they are scratch today).
2. Split `core/` into simulation and reference library, with the named switches; all
   existing comparisons must still pass unchanged. This is the step that proves nothing
   was lost, so it comes before any behaviour change.
3. Product schedule and the decided behaviour changes, each with its test (claims 2, 3).
4. Semantic commands without window gates; the frontend's workarounds are deleted.
5. Complete observation and entity identity.
6. Output values and suspendable decisions.
7. Native checkpoint.
8. The independence and continuation tests (claims 4, 5), then statistical runs (6).

## 9. When the engine is ready for unrestricted frontend work

- The product interface contains no window, focus, viewport, scroll, zoom, object index,
  sprite index or key code, and a client compiles against it alone.
- Every command is a semantic value; `availability` and execution use the same rules; no
  command needs another command first to set up a view.
- A complete game, including the tutorial, forced relocation and victory, runs from a
  command log with no callbacks.
- Claims 1 to 7 above pass, on both compilers.
- Every inventory item has a disposition; no item is "awaiting a decision".
- The product frontend contains no draw-list inference and no focus workarounds.

## 10. Questions for the owner

1. **How to keep the DOS baseline.** (a) Reference library plus named switches, as
   recommended: every DOS comparison keeps running against shipped code. Cost: about ten
   historical conditionals stay in the engine, unreachable from the product. (b) Freeze
   the current revision as the reference and let the engine diverge freely: simpler code,
   but whole-game agreement with DOS is then only a property of an old revision.
2. **Five behaviours tied to the view.** Recommended as a set: the walking cat's meow
   interruption always applies (it is in all three editions; the alternative is never);
   fight and insanity animations are visual only and no longer dig tiles, flicker terrain
   or erase a bystander; a move to a nest entrance completes on crossing regardless of
   what is displayed; the uncalled colony-migration helpers stay out.
3. **Queen dispersal default.** Windows starts every game with automatic dispersal of new
   queens; DOS starts manual. Recommended: the Windows default, with the choice still the
   player's. This is the one adopted difference a player will notice.
4. **Reconstruction effort.** Pause the DOS whole-image match and the remaining non-exact
   functions while the engine work runs, or keep a worker on them.
5. **Windows-only hidden features.** A DDE data link and a network server/client mode are
   reachable only through hidden codes. Recommended: record them, do not build them.

## Spot checks I made myself

- Windows `NewGame` sets `LayDownQueenMode = 1`; DOS initialises it to 0 in `tables.c:90`.
- Windows `SpiderScan` begins `if (SMode == SPIDER_STATE_DYING) return -1;`; DOS
  `spider.c` has no such test.
- DOS `yellow_ant.c:205,218` compare `MePlane == MapPlane`; so does
  `core/src/yellow_ant.cpp:101,112`.
- DOS `yard.c` `SimCat`: `if (MapMode == 0 && YardMode < 2 && SRand64() == 0) { ...; return; }`
  ahead of the sit and chase tests.
- `core/src/availability.cpp` refers to window state in 43 places.
- `tests/core/test_session.cpp:103-118` encodes the 14-pair rain draws per logical redraw.
