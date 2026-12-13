# Simulation and DOS reference

This is the gameplay extraction step of [D11–D17](decisions.md#d11-the-product-engine-has-no-desktop-the-dos-schedule-is-a-development-only-reference-owner-2026-12-13).
A bare simulation can play a generated Quick game to an outcome. The reference
still runs DOS logical-v2. No product rule has changed.

## Ownership

* `simant_core` builds the algorithms once. `Simulation` owns the world, ordered
  lists, player, creatures, colonies, yard, history, controls, tables, S and R,
  counters, decoded text and audio intentions. `generate_game` sets up the world.
  `do_ant_sim` executes one admitted step, including census, feedback and outcome sites.
  The caller supplies iteration, tick samples and action inputs.
* `simant_reference` links core. Its `Game final : Simulation` adds `View`,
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
A missing sample faults if the operation reads it. Leave borrowed sample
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
  Bare play faults there pending the D15 rule for this storage artifact.
  The [stop list](stops.md) also records resource and input requirements
  and existing limits on historical cases. The three
  [pre-existing retry guards](stops.md#not-implemented) cover zero S
  without an exit hole in `get_out_b` or `get_out_r` and a repeated
  `init_sow` search with no placement. No continuation is known there.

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
records. The [effect sites](view-effects.md) cover both libraries. The
product schedule, native checkpoint and frontend remain separate work.
