#pragma once

#include <simant/events.hpp>
#include <stdexcept>

namespace simant::resources {

// recon: include/game_ids.h, PROMPT_* (EatMyFood and EnterNest)
inline constexpr int prompt_index(PromptKey key) {
    switch (key) {
    case PromptKey::entered_red_nest: return 4;
    case PromptKey::fed: return 11;
    case PromptKey::food_donation: return 12;
    case PromptKey::ate_brood: return 13;
    }
    throw std::invalid_argument("No content for PromptKey");
}

// recon: include/pictures_ids.h, PIC_* (YellowBirth, YellowDeath and GiveLesson)
inline constexpr int illustration_id(PictureKey key) {
    switch (key) {
    case PictureKey::none: return 0;
    case PictureKey::yellow_death: return 9100;
    case PictureKey::yellow_birth: return 9101;
    case PictureKey::death_drowned: return 9150;
    case PictureKey::death_insecticide: return 9151;
    case PictureKey::death_mower: return 9152;
    case PictureKey::death_starved: return 9154;
    case PictureKey::death_foot: return 9155;
    case PictureKey::death_fight_or_electrocution: return 9156;
    case PictureKey::lesson_yellow_ant: return 17000;
    case PictureKey::lesson_go_outside: return 17001;
    case PictureKey::lesson_food: return 17002;
    case PictureKey::lesson_return_to_nest: return 17003;
    case PictureKey::lesson_pick_up_rock: return 17004;
    case PictureKey::lesson_open_yard: return 17005;
    case PictureKey::lesson_open_house: return 17006;
    case PictureKey::lesson_return_to_patch: return 17007;
    case PictureKey::lesson_behavior: return 17008;
    case PictureKey::lesson_help: return 17009;
    case PictureKey::lesson_colony_bars: return 17010;
    case PictureKey::lesson_caste: return 17011;
    case PictureKey::lesson_center_on_ant: return 17012;
    case PictureKey::lesson_health_setpoint: return 17013;
    case PictureKey::lesson_map_overview: return 17014;
    }
    throw std::invalid_argument("No content for PictureKey");
}

// recon: include/strings_ids.h, STR_* (SHARED messages)
inline constexpr int text_id(TextKey key) {
    switch (key) {
    case TextKey::transfer_full_game_only: return 10000;
    case TextKey::transfer_population_too_low: return 10002;
    case TextKey::no_black_colony: return 10004;
    case TextKey::transfer_to_yard: return 10006;
    case TextKey::transfer_to_house: return 10007;
    case TextKey::black_queen_died: return 10010;
    case TextKey::defeated_by_reds: return 10011;
    case TextKey::red_queen_died: return 10012;
    case TextKey::defeated_reds: return 10013;
    case TextKey::black_queen_starved: return 10015;
    case TextKey::red_queen_starved: return 10016;
    case TextKey::money_is_worthless: return 10020;
    case TextKey::glen_campbell_riddle: return 10022;
    case TextKey::elvis_minus_two: return 10024;
    case TextKey::death_ants: return 10026;
    case TextKey::death_madness: return 10028;
    case TextKey::death_attack_failed: return 10030;
    case TextKey::death_enemy_attack: return 10032;
    case TextKey::death_foot: return 10034;
    case TextKey::death_mower: return 10036;
    case TextKey::death_drowned: return 10038;
    case TextKey::death_starved: return 10040;
    case TextKey::death_insecticide: return 10042;
    case TextKey::death_ant_lion: return 10044;
    case TextKey::death_electrocuted: return 10045;
    case TextKey::spider_killed: return 10046;
    case TextKey::death_spider_drained: return 10047;
    case TextKey::death_spider_venom: return 10048;
    case TextKey::ant_lion_killed: return 10050;
    case TextKey::reds_eliminated_from_yard: return 10052;
    case TextKey::eliminate_reds_to_win: return 10053;
    case TextKey::humans_driven_out: return 10054;
    case TextKey::take_house_to_win: return 10055;
    case TextKey::no_black_breeders: return 10056;
    case TextKey::full_game_won: return 10057;
    case TextKey::select_another_colony: return 10058;
    case TextKey::transferred_to_existing_ant: return 10059;
    }
    throw std::invalid_argument("No content for TextKey");
}

// recon: include/strings_ids.h, STR_HUMAN_BALLOONS, SHARED list 1200 in SendBoyMsg order
inline constexpr int speech_index(SpeechKey key) {
    switch (key) {
    case SpeechKey::rain: return 0;
    case SpeechKey::needs_mowing: return 1;
    case SpeechKey::hungry_from_walking: return 2;
    case SpeechKey::lawn_care: return 3;
    case SpeechKey::accident: return 4;
    case SpeechKey::riding_mower: return 5;
    case SpeechKey::had_enough: return 6;
    case SpeechKey::hexapod: return 7;
    case SpeechKey::call_spot: return 8;
    case SpeechKey::call_rover: return 9;
    case SpeechKey::llama: return 10;
    case SpeechKey::suburbia: return 11;
    case SpeechKey::homework: return 12;
    case SpeechKey::pacing: return 13;
    case SpeechKey::time: return 14;
    case SpeechKey::groceries: return 15;
    case SpeechKey::eating: return 16;
    case SpeechKey::starving: return 17;
    case SpeechKey::outdoors: return 18;
    case SpeechKey::nice_day: return 19;
    case SpeechKey::dirty_hands: return 20;
    case SpeechKey::watch_tv: return 21;
    case SpeechKey::hate_tv: return 22;
    }
    throw std::invalid_argument("No content for SpeechKey");
}

// recon: include/game_ids.h, PROMPT_ANT_*
inline constexpr int prompt_index(PlayerNotice key) {
    switch (key) {
    case PlayerNotice::predation: return 23;
    case PlayerNotice::replacement: return 24;
    case PlayerNotice::founding: return 25;
    }
    throw std::invalid_argument("No content for PlayerNotice");
}

// recon: include/strings_ids.h, Feedback (src/simulation/tutorial.c)
inline constexpr int advice_index(AdviceKey key) {
    switch (key) {
    case AdviceKey::starving: return 0;
    case AdviceKey::hungry: return 1;
    case AdviceKey::low_colony_health: return 2;
    case AdviceKey::start_nest: return 3;
    case AdviceKey::enlarge_nest: return 4;
    case AdviceKey::clear: break;
    }
    throw std::invalid_argument("No content for AdviceKey");
}

} // namespace simant::resources
