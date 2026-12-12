#pragma once

#include "simant/presentation.hpp"

namespace simant {

void get_strategy(Game& g, EditInput& edit);
i16 gstr_b(const Game& g);
void set_caste_prod(Game& g);
void set_mode_prod(Game& g);
i16 gstr_r(Game& g, EditInput& edit);
void start_attack(Game& g, EditInput& edit);
void force_mode_a(Game& g, i16 index, i16 caste, i16 mode);
void force_mode_b(Game& g, i16 index, i16 caste, i16 mode);
void recruit(Game& g, i16 count);
void unrecruit(Game& g, i16 all);
void recruit_red(Game& g, i16 count);
void unrecruit_red(Game& g);
i16 get_new_mode(Game& g, i16 caste, i16 type);
i16 get_new_mode_b(Game& g, i16 caste);
i16 get_new_mode_r(Game& g, i16 caste);
i16 get_forage_dir(Game& g, i16 x, i16 y, i16 dir, i16 attribute);
i16 get_nest_dir(Game& g, i16 x, i16 y, i16 dir, i16 type);
i16 get_alarm_dir(Game& g, i16 x, i16 y, i16 dir);
i16 get_rand_dir(Game& g, i16 x, i16 y, i16 dir);
i16 get_defend_dir(Game& g, i16 x, i16 y, i16 dir);
i16 get_red_defend_dir(Game& g, i16 x, i16 y, i16 dir);
i16 bounce(Game& g, i16 x, i16 y);

}  // namespace simant
