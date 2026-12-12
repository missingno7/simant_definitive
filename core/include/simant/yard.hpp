#pragma once

#include "simant/presentation.hpp"

namespace simant {

// The yard shares the step's clock and encounter inputs with the ants.
struct YardInput {
    ActionInput& action;
    const YardViewInput* payoff{};
};

void do_sim_yard(Game& g, YardInput& input);
void send_boy_msg(Game& g, YardInput& input, i16 message);
void sim_rain(Game& g, YardInput& input);
void sim_kid_outside(Game& g, YardInput& input);
i16 get_mow_dir(Game& g, YardInput& input, i16 x, i16 y);
i16 not_mowed(Game& g, i16 x, i16 y);
i16 is_valid_yard(i16 x, i16 y);
void init_grass_map(Game& g);
void sim_kid_inside(Game& g, YardInput& input);
void sim_bird(Game& g);
void sim_cat(Game& g, YardInput& input);
void sim_dog(Game& g, YardInput& input);
i16 follow_boy_dir(Game& g, YardInput& input);
i16 follow_cat_dir(const Game& g);
void make_bark(Game& g, YardInput& input, i16 kind, i16 level);
void foot_fall(Game& g, i16 x, i16 y, ActionInput& action);
void mower_fall(Game& g, i16 x, i16 y, ActionInput& action);
void maintain_swarm(Game& g);
void sim_colonies(Game& g, const YardViewInput* payoff = nullptr);
i16 get_nearby_patches(const Game& g, i16 x, i16 y);
void reproduce(Game& g, i16 x, i16 y, i16 colony);
void start_migrate(Game& g, i16 x, i16 y);
void end_migrate(Game& g, i16 x, i16 y);

}  // namespace simant
