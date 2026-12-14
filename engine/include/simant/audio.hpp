#pragma once

#include <cstddef>
#include <cstdint>

namespace simant {

// recon: SND_* and SONG_* (include/audio_ids.h), including TryAntTheme
// and YellowDeath variations. Additional effects from DoDigInB
// (src/simulation/black_nest.c), SimCat, MakeBark and FootFall (src/simulation/yard.c).
enum class AudioCue {
    silence,
    reject, accept, experiment_kill, food_or_wall_action, meow, command_ack, black_dig, nest_entrance,
    dig, bark_one, bark_two, bark_three, scent_tool, egg_action, food_action, rock_action, add_food,
    footfall, wall_remove, rain, eat, spider_move, birth_or_fight,
    ant_theme_one, ant_theme_two, ant_theme_three, patch_transfer, return_to_ant, yellow_birth,
    body_exchange, recruit_five, recruit_ten, recruit_thousand, release_recruits,
    release_all_recruits, start_attack, black_queen_died, red_queen_died, initial_birth,
    replacement_birth, reds_eliminated, humans_leave, full_game_win, death_one, death_two,
    death_three, death_four, death_five
};

// Equal ticks retain insertion order.
struct AudioRequest {
    enum class Kind { effect, music, stop_music };
    Kind kind;
    AudioCue cue;
    std::uint32_t tick;
    // Lengths of the pending output queues at emission. Clients draining all
    // three together can interleave requests with events and activity changes.
    std::size_t events_before{}, transitions_before{};

    friend bool operator==(const AudioRequest&, const AudioRequest&) = default;
};

}  // namespace simant
