#pragma once

#include "simant/step.hpp"
#include "simant/commands.hpp"

namespace simant {

void do_sim_yard(Simulation& g, StepInput input, const Pending* resume = nullptr);
SpeechKey human_speech(i16 stored);
void send_boy_msg(Simulation& g, StepInput input, i16 message);
void sim_rain(Simulation& g, StepInput input);
void sim_kid_outside(Simulation& g, StepInput input);
i16 get_mow_dir(Simulation& g, StepInput input, i16 x, i16 y);
i16 not_mowed(Simulation& g, i16 x, i16 y);
i16 is_valid_yard(i16 x, i16 y);
void init_grass_map(Simulation& g);
void sim_kid_inside(Simulation& g, StepInput input);
void sim_bird(Simulation& g);
void sim_cat(Simulation& g, StepInput input);
void sim_dog(Simulation& g, StepInput input);
i16 follow_boy_dir(Simulation& g, StepInput input);
i16 follow_cat_dir(const Simulation& g);
void make_bark(Simulation& g, StepInput input, i16 kind);
void foot_fall(Simulation& g, i16 x, i16 y);
void mower_fall(Simulation& g);
void maintain_swarm(Simulation& g);
void sim_colonies(Simulation& g);
i16 get_nearby_patches(const Simulation& g, i16 x, i16 y);
void reproduce(Simulation& g, i16 x, i16 y, i16 colony);
bool select_patch(Simulation&, i16 x, i16 y);
Admission transfer_eligibility(const Simulation&, i16 x, i16 y);
Admission flight_eligibility(const Simulation&);
void transfer_patch(Simulation&, i16 x, i16 y);
i16 mating_flight(Simulation&); // prompt index
void set_queen_mode(Simulation&, i16 mode);
bool begin_placement(Simulation&);
bool within_queen_range(const Simulation&, i16 x, i16 y);
bool place_queen(Simulation&, i16 x, i16 y);
bool can_relocate(const Yard&);
void begin_relocation(Simulation&);
i16 relocate(Simulation&, i16 x, i16 y); // zero on selection, otherwise prompt

}  // namespace simant
