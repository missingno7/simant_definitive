# Simulation and DOS reference

This is the structural step of [D11–D17](decisions.md#d11-the-product-engine-has-no-desktop-the-dos-schedule-is-a-development-only-reference-owner-2026-12-13).
The only complete session still runs DOS logical-v2. No product rule has changed.

## Ownership

* `simant_core` builds the algorithms once. `Simulation` owns the world, ordered
  lists, player, creatures, colonies, yard, history, controls, tables, S and R,
  counters and audio intentions. `generate_game` sets up the world. `do_ant_sim`
  executes one admitted step, including census, feedback and outcome sites.
  The caller supplies iteration, tick samples and action inputs.
* `simant_reference` links core. Its `Game final : Simulation` adds `View`,
  `Schedule`, decoded text and the borrowed input provider. Copies own their
  desktop and clock. The unchanged binding table addresses both parts.
  `prepare_session`, `start_quick`, `prepare_new_game`, `submit`, `dispatch`,
  availability, the catalogue, command handlers and current scene and observation
  APIs live here. They still use logical selection, exposure or draw history.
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

| Site | Current mechanism and reason | Later product rule |
|---|---|---|
| `init_controls`, `init_yellow_ant`, `rand_world`, `rand_yard`, `generate_game` | Hooks set knob geometry, scent, message delay, origins, remembered player position, theme and prompt. Generation reads the patch directly. | Generate without view writes. Keep the simulation resets and adopt automatic queen dispersal separately under D13. |
| `select_terrain`, `make_house_patch`, `make_yard_patch`, `post_load` | Direct terrain and barrier stores, including the historical tile selector and load cache exception. No renderer needed. | Derive terrain and barrier during generation or restoration. |
| `sim_cat`, `sim_bird`, `make_bark`, `sim_kid_inside` | Live `graphical_yard()` tests map mode zero and Yard mode below two. Cat S64 can return before sit or chase. Bird feeding, bark and footsteps share the gate. | Always admit the walking meow roll. Remove view-gated audio draws and bark throttling from simulation. |
| `sim_bird`, `sim_cat`, `make_bark`, `send_boy_msg` | Bird uses pass iteration directly. `animal_time` samples Mac ticks at each strict deadline test and rearm. The adapter posts human messages. Yard draws expire them. | Step-based bird opportunities and one simulation clock for cat and lessons. Speech lifetime belongs to presentation. |
| `sim_dog`, `follow_boy_dir`, `sim_kid_inside`, `sim_kid_outside`, `do_water`, `do_ant_lions`, `move_spider`, Experimental `wall` and `kill` | Keep deterministic in-operation draws at the caller, including those before sound gates. `effect` and `trace_audio` use the reference tick for output. | Keep ungated draws in order. Audio consumption never drives time. |
| `do_ant_move_y`, `move_spider`, `try_player_drop_or_lift`, `yellow_fight` | `showing_plane` reads the displayed level after crossing. Tracking calls `goto_my_ant` at the original sites, including the lesson latch. | Complete on crossing. Tracking is local to the client. Lesson actions become explicit. |
| `edit_and_map_update_draw`, `do_ant_move_y`, `exchange_lives`, `do_troph`, `try_player_drop_or_lift`, `spider_scan`, `enter_nest`, `exit_nest` | Hooks admit immediate Edit updates, laser invalidation, alarm changes and theme rotation between world writes. | Keep exchange, feeding, casualties, movement and alarm state. Emit facts for presentation. |
| `do_ant_sim`, `do_rest_ant`, `do_rest_b`, `do_rest_r`, `do_fight_a`, `do_nest_fight_b`, `do_nest_fight_r`, `sim_egg_b`, `sim_egg_r`, `sim_queen_b`, `sim_queen_r` | Begin and report speech candidates in list order. Visibility and selection need the live reference view. | Chatter and redraw randomness stay with the client. |
| `count_update`, `do_ant_sim`, `feedback`, `run_tutor`, `give_lesson`, `lesson_done` | Feedback hook enters the tutorial at its original polling sites. It observes foreground, plane, Yard mode, origin sum, deadlines and command latches. | Retain world tests, changes and lesson order. Use declared lesson actions for focus, navigation, help and population. |
| `pause_game`, `eat_player_food`, `start_attack`, `do_ant_move_y`, `count_ants`, `sim_queen_b`, `sim_queen_r`, `do_ant_lions`, `move_spider`, `sim_colonies` | Prompt, message delay, advice, eating and picture hooks preserve poll and exposure order. Payoff and result hooks handle victory and the next choice. | Keep pause-walking and gameplay consequences. Post notices and suspend for decisions. |
| `yellow_fight`, `do_ant_move_y`, `do_ant_sim_y`, `do_ant_lions`, `move_spider`, `sim_kid_inside`, `foot_fall`, `mower_fall` | Fight and death hooks enter `anim_yellow_fight`, `anim_yellow_insane`, `yellow_death` and `yellow_birth`. Reference retains temporary occupancy, terrain writes, waits, songs and decisions. Core resolves combat, releases cargo, searches replacements and finishes birth. | Keep intentional combat, death, relocation and birth. Animation cannot write the world. |
| `history_update`, `clear_history`, `calc_score`, `view_command` | Sample and compute in core. Only opening Score stores the result after reset. | Read the score on demand. |
| `fill_map`, `smooth_edges`, `dig_terrain`, `dig_exit`, `probe_surface_life`, `nest_life_byte`, `surface_life_byte`, `surface_map_byte`, `visit_scent`, `do_ant_sim_a` | Keep named neighbours, displacement tracking and faults in one place per access family. Only the high-mode scroll write needs a hook. These are storage effects independent of scheduling. | Apply D15 case by case. Reject invalid placement before mutation and define border results without stray writes. Preserve valid order and safe ambiguous outcomes. |

## Scope and next work

`test_simulation` links the whole core archive and runs 128 generated Quick steps
with explicit time and a synthetic lookup table. `test_core_dependencies` checks
links and relative includes. This proves an ordinary simulation path. A bare
simulation has no graphical Yard or presentation consumer. It raises a named
fault for a required displayed plane, alarm change, scroll neighbour, tutorial
observation, eating or picture wait, fight, death, payoff or outcome choice.
The [stop list](stops.md) and [effect sites](view-effects.md) cover both libraries.

The oracle and `app/` use the reference. The live comparison scripts
take the core archive path and link the sibling reference archive before it.
**Temporary debt** includes `game/`,
session resource preparation and rendering through the old query types.
Command algorithms interleaved with focus or tools, tutorial and death/birth
orchestration are still reference-owned. Reuse them as each semantic path is
extracted. Bound graph preferences, control and speed bytes, score cache,
animal deadlines, swarm offsets, probe and neighbour data remain in shared
records for the unchanged bindings. No new product schedule is selected here.
