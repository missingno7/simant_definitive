#pragma once

#include "simant/step.hpp"

namespace simant {

// The yard shares the step's clock and encounter inputs with the ants.
struct YardInput {
    StepInput action;
    const YardViewInput* samples{};
};

void do_sim_yard(Simulation& g, YardInput& input);
void send_boy_msg(Simulation& g, YardInput& input, i16 message);
void sim_rain(Simulation& g, YardInput& input);
void sim_kid_outside(Simulation& g, YardInput& input);
i16 get_mow_dir(Simulation& g, YardInput& input, i16 x, i16 y);
i16 not_mowed(Simulation& g, i16 x, i16 y);
i16 is_valid_yard(i16 x, i16 y);
void init_grass_map(Simulation& g);
void sim_kid_inside(Simulation& g, YardInput& input);
void sim_bird(Simulation& g);
void sim_cat(Simulation& g, YardInput& input);
void sim_dog(Simulation& g, YardInput& input);
i16 follow_boy_dir(Simulation& g, YardInput& input);
i16 follow_cat_dir(const Simulation& g);
void make_bark(Simulation& g, YardInput& input, i16 kind, i16 level);
void foot_fall(Simulation& g, i16 x, i16 y, StepInput action);
void mower_fall(Simulation& g, i16 x, i16 y, StepInput action);
void maintain_swarm(Simulation& g);
void sim_colonies(Simulation& g, const YardViewInput* payoff = nullptr);
i16 get_nearby_patches(const Simulation& g, i16 x, i16 y);
void reproduce(Simulation& g, i16 x, i16 y, i16 colony);
void start_migrate(Simulation& g, i16 x, i16 y);
void end_migrate(Simulation& g, i16 x, i16 y);

bool select_patch(Simulation&, i16 x, i16 y);
void transfer_patch(Simulation&, i16 x, i16 y, YardInput = {});
i16 mating_flight(Simulation&); // prompt index
void set_queen_mode(Simulation&, i16 mode);
bool begin_placement(Simulation&);
bool within_queen_range(const Simulation&, i16 x, i16 y);
bool place_queen(Simulation&, i16 x, i16 y);
void begin_relocation(Simulation&, YardViewInput* samples = nullptr);
i16 relocate(Simulation&, i16 x, i16 y, YardInput = {}); // zero on selection, otherwise prompt

}  // namespace simant
