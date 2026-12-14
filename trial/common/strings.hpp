#pragma once

#include <simant/state.hpp>
#include <string_view>

namespace trial {

enum class Label {
    title, world, inspector, statistics, overview, history, series, range, all, last32, last16,
    step, identity, kind, colony, caste, activity, load, heading, cell, plane, controlled,
    yes, no, none, gone, last_seen, cause, transitions, commands, unpin, select_hint,
    attack, request_food, exchange, target_prey, ally,
    adults, workers, soldiers, males, young_queens, queens, brood, eggs, larvae, pupae,
    food, health, expand, collapse, zoom_in, zoom_out, reset, follow, paused,
    attack_tip, food_tip, exchange_tip, prey_tip
};

enum class Series {
    black_population, red_population, black_food, red_food, black_health, red_health,
    surface_food, black_eaten, black_expired, black_killed
};
inline constexpr Series series[]{Series::black_population, Series::red_population,
    Series::black_food, Series::red_food, Series::black_health, Series::red_health,
    Series::surface_food, Series::black_eaten, Series::black_expired, Series::black_killed};
int value(const simant::HistoryPoint&, Series);

// UTF-8 views with static lifetime. No default for missing keys.
struct Strings {
    bool long_text = false;
    std::string_view operator()(Label) const;
    std::string_view operator()(Series) const;
    std::string_view operator()(simant::Side) const;
    std::string_view operator()(simant::Species) const;
    std::string_view operator()(simant::Caste) const;
    std::string_view operator()(simant::Activity) const;
    std::string_view operator()(simant::Load) const;
    std::string_view operator()(simant::Heading) const;
    std::string_view operator()(simant::Plane) const;
    std::string_view operator()(simant::Change) const;
    std::string_view operator()(simant::Cause) const;
    std::string_view operator()(simant::DeathCause) const;
    std::string_view operator()(simant::Admission) const;
};

} // namespace trial
