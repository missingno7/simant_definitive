#pragma once

#include "simant/step.hpp"

namespace simant {

void get_strategy(Simulation& g, StepTime edit);
i16 gstr_b(const Simulation& g);
void set_caste_prod(Simulation& g);
void set_mode_prod(Simulation& g);
i16 gstr_r(Simulation& g, StepTime edit);
void start_attack(Simulation& g, StepTime edit);
void force_mode_a(Simulation& g, i16 index, i16 caste, i16 mode);
void force_mode_b(Simulation& g, i16 index, i16 caste, i16 mode);
void recruit(Simulation& g, i16 count);
void unrecruit(Simulation& g, i16 all);
void recruit_red(Simulation& g, i16 count);
void unrecruit_red(Simulation& g);
i16 get_new_mode(Simulation& g, i16 caste, i16 type);
i16 get_new_mode_b(Simulation& g, i16 caste);
i16 get_new_mode_r(Simulation& g, i16 caste);
i16 get_forage_dir(Simulation& g, i16 x, i16 y, i16 dir, i16 attribute);
i16 get_nest_dir(Simulation& g, i16 x, i16 y, i16 dir, i16 type);
i16 get_alarm_dir(Simulation& g, i16 x, i16 y, i16 dir);
i16 get_rand_dir(Simulation& g, i16 x, i16 y, i16 dir);
i16 get_defend_dir(Simulation& g, i16 x, i16 y, i16 dir);
i16 get_red_defend_dir(Simulation& g, i16 x, i16 y, i16 dir);
i16 bounce(Simulation& g, i16 x, i16 y);

}  // namespace simant
