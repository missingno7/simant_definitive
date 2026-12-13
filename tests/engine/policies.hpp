#pragma once
#include "simant/simulation.hpp"

namespace simant_test {
// Tests can construct their own simulations with a single policy. Engine's
// owned Product is final and its rules are read-only to callers.
template<class Base>
struct Fixture : Base {
    explicit Fixture(simant::Rules chosen) { this->rules_ = chosen; }
};

struct Policy {
    const char* name;
    bool simant::Rules::*member;
};
inline constexpr Policy policies[] = {
    {"always_try_meow", &simant::Rules::always_try_meow},
    {"finish_crossing", &simant::Rules::finish_crossing},
    {"omit_fight_frames", &simant::Rules::omit_fight_frames},
    {"omit_insanity_frames", &simant::Rules::omit_insanity_frames},
    {"emit_bark_request", &simant::Rules::emit_bark_request},
    {"omit_tool_pitch", &simant::Rules::omit_tool_pitch},
    {"omit_chatter_roll", &simant::Rules::omit_chatter_roll},
    {"automatic_queens", &simant::Rules::automatic_queens},
    {"skip_dying_scan", &simant::Rules::skip_dying_scan},
    {"reject_finished_orders", &simant::Rules::reject_finished_orders},
    {"cancel_tools_on_death", &simant::Rules::cancel_tools_on_death},
    {"reset_experiment_body", &simant::Rules::reset_experiment_body},
    {"keep_controlled_spider", &simant::Rules::keep_controlled_spider},
    {"restrict_exchange", &simant::Rules::restrict_exchange},
    {"consume_drop", &simant::Rules::consume_drop},
    {"nonzero_yard_seed", &simant::Rules::nonzero_yard_seed},
    {"stop_zero_retry", &simant::Rules::stop_zero_retry},
    {"require_queen_space", &simant::Rules::require_queen_space},
    {"skip_negative_row", &simant::Rules::skip_negative_row},
    {"clip_footprint", &simant::Rules::clip_footprint},
    {"bound_lion_probes", &simant::Rules::bound_lion_probes},
    {"bound_player_probe", &simant::Rules::bound_player_probe},
    {"allow_empty_experiment", &simant::Rules::allow_empty_experiment},
};
}  // namespace simant_test
