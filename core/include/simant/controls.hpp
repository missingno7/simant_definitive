#pragma once

#include "simant/step.hpp"

namespace simant {

namespace option {
inline constexpr i16 autotrack = 0, music = 1, sound_effects = 2, events = 3, messages = 4, silly = 5;
}

void toggle_option(Simulation& g, i16 option);
void set_speed(Simulation&, i16 speed);
enum class AllocationKind { behavior, caste };
void set_automatic(Simulation&, AllocationKind, i16 value);
void set_preset(Simulation&, AllocationKind, i16 value);
void set_weights(Simulation&, AllocationKind, Array<u16, 3> shares);

enum class Cheat {
    red_queen_stock, restore_player_health, reduce_player_health, money_message, riddle_messages,
    open_black_nest, open_red_nest, create_black_queen, create_red_queen, black_eggs, red_eggs,
    restore_black_health, restore_red_health, kill_red_colony, kill_black_colony, black_queen_stock,
    invincible_toggle, reverse_spider_toggle, black_yard_population, mixed_yard_population,
    payoff_animation, hunger_toggle, colony_health_toggle,
    add_ants, remove_ants, add_food, remove_food, mystery
};

// Returns true for presentation-only specials, including a mystery riddle.
bool special_command(Simulation&, Cheat, i16 side, StepInput);

}  // namespace simant
