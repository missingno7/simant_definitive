#pragma once

#include <array>
#include "simant/individual.hpp"

namespace simant {

enum class GameType { tutorial, quick, full, experimental };
struct EngineSeeds {
    std::uint32_t generation;
    std::uint16_t simulation;
    std::uint32_t runtime;
};
using SineTable = std::array<std::int16_t, 64>;

enum class AllocationKind { behavior, caste };
enum class Scent { alarm, black_home, black_trail, red_home, red_trail };

// These name the action requested by the lesson. Center, exchange, map help
// and population all set the same completion latch in the original.
enum class LessonGoal {
    none, advance, dig_and_stop, reach_surface, move_and_wait, scroll_or_wait,
    focus_map, focus_local, reach_food, health_above_90,
    carry_food, enter_black_nest, empty_worker, carry_pebble, two_followers,
    move_leaving_alarm, exchange_lives, center_player, map_help, inspect_population, view_yard, view_house,
    view_surface, focus_behavior, change_behavior, focus_caste, forty_one_followers,
    enter_either_nest
};

enum class SpecialAction {
    red_queen_stock, restore_player_health, reduce_player_health, money_message, riddle_messages,
    open_black_nest, open_red_nest, create_black_queen, create_red_queen, black_eggs, red_eggs,
    restore_black_health, restore_red_health, kill_red_colony, kill_black_colony, black_queen_stock,
    invincible_toggle, reverse_spider_toggle, black_yard_population, mixed_yard_population,
    payoff_animation, hunger_toggle, colony_health_toggle,
    add_ants, remove_ants, add_food, remove_food, mystery
};

}  // namespace simant
