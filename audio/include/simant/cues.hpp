#pragma once

#include <simant/audio.hpp>
#include <stdexcept>

namespace simant::audio {

// SOUND record numbers are local to the original playback backend.
// recon: include/audio_ids.h, DoDigInB (src/simulation/black_nest.c),
// SimCat, MakeBark, FootFall (src/simulation/yard.c).
inline constexpr int sound_id(AudioCue cue) {
    switch (cue) {
    case AudioCue::silence: return 0;
    case AudioCue::reject: return 1;
    case AudioCue::accept: return 2;
    case AudioCue::experiment_kill: return 9;
    case AudioCue::food_or_wall_action: return 10;
    case AudioCue::meow: return 13;
    case AudioCue::command_ack: return 15;
    case AudioCue::black_dig: return 17;
    case AudioCue::nest_entrance: return 18;
    case AudioCue::dig: return 19;
    case AudioCue::bark_one: return 21;
    case AudioCue::bark_two: return 22;
    case AudioCue::bark_three: return 23;
    case AudioCue::scent_tool: return 27;
    case AudioCue::egg_action: return 28;
    case AudioCue::food_action: return 29;
    case AudioCue::rock_action: return 30;
    case AudioCue::add_food: return 32;
    case AudioCue::footfall: return 35;
    case AudioCue::wall_remove: return 40;
    case AudioCue::rain: return 41;
    case AudioCue::eat: return 44;
    case AudioCue::spider_move: return 47;
    case AudioCue::birth_or_fight: return 49;
    case AudioCue::ant_theme_one: return 10003;
    case AudioCue::ant_theme_two: return 10004;
    case AudioCue::ant_theme_three: return 10005;
    case AudioCue::patch_transfer: return 11002;
    case AudioCue::return_to_ant: return 11003;
    case AudioCue::yellow_birth: return 11005;
    case AudioCue::body_exchange: return 11006;
    case AudioCue::recruit_five: return 11013;
    case AudioCue::recruit_ten: return 11014;
    case AudioCue::recruit_thousand: return 11015;
    case AudioCue::release_recruits: return 11016;
    case AudioCue::release_all_recruits: return 11017;
    case AudioCue::start_attack: return 11018;
    case AudioCue::black_queen_died: return 11020;
    case AudioCue::red_queen_died: return 11021;
    case AudioCue::initial_birth: return 20000;
    case AudioCue::replacement_birth: return 20001;
    case AudioCue::reds_eliminated: return 20002;
    case AudioCue::humans_leave: return 20003;
    case AudioCue::full_game_win: return 20005;
    case AudioCue::death_one: return 20007;
    case AudioCue::death_two: return 20008;
    case AudioCue::death_three: return 20009;
    case AudioCue::death_four: return 20010;
    case AudioCue::death_five: return 20011;
    }
    throw std::invalid_argument("Unknown audio cue");
}

struct PlaybackRequest {
    AudioRequest::Kind kind;
    int id;
    std::uint32_t tick;
};

} // namespace simant::audio
