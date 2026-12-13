#pragma once

#include "simant/simulation.hpp"

namespace simant::detail {
// One field order for the checkpoint hash and exact paired diagnostics.
// Keep names available without storing metadata in the simulation.
#define FIELD(name) f(#name, a.name, b.name)
template<class F>
void state_fields(const Surface::Displacement& a, const Surface::Displacement& b, F f) {
    FIELD(x); FIELD(y);
}
template<class F, std::size_t N>
void state_fields(const AntList<N>& a, const AntList<N>& b, F f) {
    FIELD(x); FIELD(y); FIELD(type); FIELD(mode); FIELD(status); FIELD(end);
}
template<class F>
void state_fields(const TrailNeighbours& a, const TrailNeighbours& b, F f) {
    FIELD(header); FIELD(shortage_format); FIELD(descriptors); FIELD(changed);
}
template<class F>
void state_fields(const Surface& a, const Surface& b, F f) {
    FIELD(displaced); FIELD(terrain); FIELD(life); FIELD(ants); FIELD(alarm); FIELD(reserved_scent);
    FIELD(alarm_snapshot); FIELD(rain_x); FIELD(rain_y); FIELD(clear_rain); FIELD(terrain_set);
    FIELD(tileset_id); FIELD(barrier); FIELD(drop_direction); FIELD(food); FIELD(last_food_drop);
    FIELD(next_feed); FIELD(dead_index); FIELD(dead_x); FIELD(dead_y);
}
template<class F>
void state_fields(const Nest& a, const Nest& b, F f) {
    FIELD(terrain); FIELD(life); FIELD(exits); FIELD(holes); FIELD(last_hole); FIELD(last_exit);
    FIELD(total_x); FIELD(total_y); FIELD(dug); FIELD(center_x); FIELD(center_y); FIELD(ants);
}
template<class F>
void state_fields(const Colony& a, const Colony& b, F f) {
    FIELD(nest); FIELD(home_scent); FIELD(trail_scent); FIELD(food); FIELD(health); FIELD(queens);
    FIELD(lost); FIELD(eat_count); FIELD(fly_away); FIELD(mode_counts); FIELD(last_egg);
    FIELD(castes); FIELD(strategy); FIELD(swarm_x); FIELD(swarm_y); FIELD(adults); FIELD(swarm_count);
    FIELD(stored_queens); FIELD(activity_counts); FIELD(swarm_delay); FIELD(previous_colonies);
    FIELD(colonies_started); FIELD(colonies_killed); FIELD(eaten); FIELD(expired); FIELD(killed);
}
template<class F>
void state_fields(const RedInitiator& a, const RedInitiator& b, F f) {
    FIELD(active); FIELD(task); FIELD(plane); FIELD(x); FIELD(y); FIELD(dest_x); FIELD(dest_y);
}
template<class F>
void state_fields(const Player& a, const Player& b, F f) {
    FIELD(plane); FIELD(x); FIELD(y); FIELD(direction); FIELD(type); FIELD(color); FIELD(mode);
    FIELD(sprite_base); FIELD(egg_carried); FIELD(drop_alarm); FIELD(nest_started); FIELD(reborn_x);
    FIELD(reborn_y); FIELD(health); FIELD(health_countdown); FIELD(warn_health); FIELD(wants_food);
    FIELD(egg); FIELD(scent); FIELD(food_kind); FIELD(fuzzy_x); FIELD(fuzzy_y); FIELD(goal_plane);
    FIELD(goal_x); FIELD(goal_y); FIELD(last_x); FIELD(last_y); FIELD(command); FIELD(move);
    FIELD(distance); FIELD(previous_distance); FIELD(steps); FIELD(crazy_count);
    FIELD(crazy_direction); FIELD(crazy_rotation); FIELD(died); FIELD(target_index);
    FIELD(target_life); FIELD(target_plane); FIELD(target_x); FIELD(target_y); FIELD(started_fight);
}
template<class F>
void state_fields(const Spider& a, const Spider& b, F f) {
    FIELD(enabled); FIELD(x); FIELD(y); FIELD(direction); FIELD(reverse); FIELD(mode); FIELD(command);
    FIELD(chased); FIELD(target); FIELD(target_life); FIELD(user_x); FIELD(user_y); FIELD(burp_count);
    FIELD(eat_count); FIELD(corpse_base); FIELD(cycle); FIELD(cycle2); FIELD(revenge);
    FIELD(death_count);
}
template<class F>
void state_fields(const AntLions& a, const AntLions& b, F f) {
    FIELD(x); FIELD(y); FIELD(mode); FIELD(hold); FIELD(frame); FIELD(end); FIELD(initial);
    FIELD(eaten);
}
template<class F>
void state_fields(const Creatures& a, const Creatures& b, F f) {
    FIELD(spider); FIELD(lions); FIELD(sow_x); FIELD(sow_y); FIELD(sow_direction);
    FIELD(sow_underneath); FIELD(pillar_state); FIELD(pillar_x); FIELD(pillar_y);
    FIELD(pillar_segment); FIELD(pillar_direction); FIELD(pillar_map);
}
template<class F>
void state_fields(const Yard& a, const Yard& b, F f) {
    FIELD(patch); FIELD(selected); FIELD(seeds); FIELD(black); FIELD(red); FIELD(black_colonies);
    FIELD(colony_update); FIELD(rain_count); FIELD(migrate_x); FIELD(migrate_y);
    FIELD(swarm_center_x); FIELD(swarm_center_y); FIELD(grass); FIELD(last_mow_x); FIELD(last_mow_y);
    FIELD(bird_x); FIELD(bird_y); FIELD(bird_goal_x); FIELD(bird_goal_y); FIELD(cat_x); FIELD(cat_y);
    FIELD(cat_direction); FIELD(dog_patch_x); FIELD(dog_patch_y); FIELD(dog_bark_delay);
    FIELD(red_colonies); FIELD(house_colonies); FIELD(for_sale); FIELD(rain); FIELD(boy_x);
    FIELD(boy_y); FIELD(boy_direction); FIELD(boy_turn_count); FIELD(boy_wait); FIELD(boy_here);
    FIELD(boy_patch_x); FIELD(boy_patch_y); FIELD(boy_frame); FIELD(boy_stand_count);
    FIELD(boy_message); FIELD(boy_message_offset); FIELD(boy_message_count); FIELD(node_count);
    FIELD(node_number); FIELD(mowing); FIELD(mow_x); FIELD(mow_y); FIELD(bird_delay);
    FIELD(cat_delay); FIELD(bird_on); FIELD(bird_frame); FIELD(cat_on); FIELD(cat_cycle);
    FIELD(cat_frame); FIELD(dog_x); FIELD(dog_y); FIELD(dog_frame); FIELD(dog_direction);
    FIELD(dog_turn_count); FIELD(foot_here); FIELD(foot_toggle); FIELD(foot_x); FIELD(foot_y);
}
template<class F>
void state_fields(const History& a, const History& b, F f) {
    FIELD(graph_colors); FIELD(graphs); FIELD(free_colors); FIELD(colors); FIELD(shown);
    FIELD(black_population); FIELD(red_population); FIELD(black_food); FIELD(red_food);
    FIELD(black_health); FIELD(red_health); FIELD(surface_food); FIELD(expired); FIELD(eaten);
    FIELD(killed); FIELD(start); FIELD(count); FIELD(eggs_laid); FIELD(eggs_died); FIELD(score);
}
template<class F>
void state_fields(const Allocation& a, const Allocation& b, F f) {
    FIELD(preset); FIELD(display_percent); FIELD(automatic); FIELD(show_percent); FIELD(button);
    FIELD(defaults); FIELD(levels); FIELD(presets);
}
template<class F>
void state_fields(const Controls& a, const Controls& b, F f) {
    FIELD(global_key); FIELD(lay_down_queen); FIELD(make_mode); FIELD(activity); FIELD(caste);
    FIELD(ideal_caste); FIELD(tool); FIELD(experimental_tool); FIELD(saved_pause);
    FIELD(always_healthy); FIELD(never_hungry); FIELD(invincible); FIELD(experiment_subtypes);
    FIELD(experiment_last); FIELD(experiment_repeat); FIELD(special_actions); FIELD(special_tail);
    FIELD(autotrack); FIELD(music); FIELD(effects); FIELD(messages); FIELD(picture_dialogs);
    FIELD(silly); FIELD(silly_tail);
}
template<class F>
void state_fields(const Clocks& a, const Clocks& b, F f) {
    FIELD(game_time); FIELD(iteration); FIELD(cycle); FIELD(yard_cycle); FIELD(speed); FIELD(paused);
}
template<class F>
void state_fields(const Tables& a, const Tables& b, F f) {
    FIELD(dx); FIELD(dy); FIELD(boy_dx); FIELD(boy_dy); FIELD(caste_modes); FIELD(soldier_modes);
    FIELD(worker_modes); FIELD(turn); FIELD(caste_choices); FIELD(mode_choices); FIELD(dog_a);
    FIELD(dog_b); FIELD(dog_c); FIELD(dog_d); FIELD(node_len); FIELD(kid_f0); FIELD(kid_x0);
    FIELD(kid_y0); FIELD(kid_f1); FIELD(kid_x1); FIELD(kid_y1); FIELD(kid_f2); FIELD(kid_x2);
    FIELD(kid_y2); FIELD(kid_f3); FIELD(kid_x3); FIELD(kid_y3); FIELD(kid_f4); FIELD(kid_x4);
    FIELD(kid_y4); FIELD(kid_f5); FIELD(kid_x5); FIELD(kid_y5); FIELD(kid_f6); FIELD(kid_x6);
    FIELD(kid_y6); FIELD(kid_f7); FIELD(kid_x7); FIELD(kid_y7); FIELD(kid_f8); FIELD(kid_x8);
    FIELD(kid_y8); FIELD(kid_f9); FIELD(kid_x9); FIELD(kid_y9); FIELD(kid_f10); FIELD(kid_x10);
    FIELD(kid_y10); FIELD(kid_f11); FIELD(kid_x11); FIELD(kid_y11); FIELD(kid_f12); FIELD(kid_x12);
    FIELD(kid_y12); FIELD(kid_f13); FIELD(kid_x13); FIELD(kid_y13); FIELD(kid_f14); FIELD(kid_x14);
    FIELD(kid_y14); FIELD(kid_f15); FIELD(kid_x15); FIELD(kid_y15); FIELD(kid_f20); FIELD(kid_x20);
    FIELD(kid_y20); FIELD(kid_f21); FIELD(kid_x21); FIELD(kid_y21); FIELD(node_next0);
    FIELD(node_next1); FIELD(node_next2); FIELD(out_f); FIELD(out_x); FIELD(out_y); FIELD(out_chance);
    FIELD(out_next); FIELD(frame_dir); FIELD(step_anim); FIELD(dir_frame); FIELD(foot_dx);
    FIELD(foot_dy); FIELD(kid_dx); FIELD(kid_dy); FIELD(patch_x); FIELD(patch_y); FIELD(dx9);
    FIELD(dy9); FIELD(spider_x); FIELD(spider_y); FIELD(seat_x); FIELD(seat_y); FIELD(search_dirs);
    FIELD(uncarry); FIELD(red_hatch_castes); FIELD(carrying); FIELD(combat_level); FIELD(combat_odds);
    FIELD(food_dx); FIELD(food_dy); FIELD(hole_border); FIELD(sow); FIELD(nest_fight_mode);
    FIELD(tutorial_x); FIELD(tutorial_y); FIELD(tutorial_black); FIELD(tutorial_red);
    FIELD(lion_ring); FIELD(knob); FIELD(penny); FIELD(clip); FIELD(plug_v); FIELD(plug_h);
    FIELD(rocks5); FIELD(rocks3); FIELD(edit_modes); FIELD(speed_tail); FIELD(map_mode_tail);
    FIELD(dirty_tail);
}
template<class F>
void state_fields(const Rules& a, const Rules& b, F f) {
    FIELD(always_try_meow); FIELD(finish_crossing); FIELD(omit_fight_frames);
    FIELD(omit_insanity_frames); FIELD(emit_bark_request); FIELD(omit_tool_pitch);
    FIELD(omit_chatter_roll); FIELD(automatic_queens); FIELD(skip_dying_scan);
    FIELD(reject_finished_orders); FIELD(cancel_tools_on_death); FIELD(reset_experiment_body);
    FIELD(keep_controlled_spider); FIELD(restrict_exchange); FIELD(consume_drop);
    FIELD(nonzero_yard_seed); FIELD(stop_zero_retry); FIELD(require_queen_space);
    FIELD(skip_negative_row); FIELD(clip_footprint); FIELD(bound_lion_probes);
    FIELD(bound_player_probe); FIELD(allow_empty_experiment);
}
template<class F>
void state_fields(const Simulation& a, const Simulation& b, F f) {
    f("rules", a.rules(), b.rules()); FIELD(surface); FIELD(trail_neighbours); FIELD(black); FIELD(red);
    FIELD(black_mode_residue); FIELD(ant_index); FIELD(next_black_caste); FIELD(initiator);
    FIELD(census); FIELD(water_table); FIELD(warn_black_health); FIELD(player); FIELD(creatures);
    FIELD(yard); FIELD(history); FIELD(controls); FIELD(clocks); FIELD(type); FIELD(just_transferred);
    FIELD(dirty); FIELD(over); FIELD(black_won); FIELD(forced_attacks); FIELD(lesson);
    FIELD(lesson_given); FIELD(lesson_threshold); FIELD(lesson_temp); FIELD(tutor_count);
    FIELD(lesson_wait); FIELD(sim); FIELD(runtime); FIELD(tables); FIELD(sine);
}
#undef FIELD

std::uint64_t continuation_hash(const Simulation&, i32 theme_time, i16 theme, u32 remainder);
}  // namespace simant::detail
