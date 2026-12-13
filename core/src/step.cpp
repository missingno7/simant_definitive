#include "simant/step.hpp"
#include "simant/table.hpp"
#include "simant/life_tiles.hpp"
#include "simant/food_water_counts.hpp"

namespace simant {

// recon: myBeginSound, myBeginSoundReverse, myBeginSong (src/sound/game_interface.c)
// Effects use the sample's native pitch and gain in both directions.
void play_sound(Simulation& g, i16 id) {
    if (g.controls.effects) g.audio.push_back({AudioRequest::Kind::effect, id, g.audio_tick()});
}

void play_song(Simulation& g, i16 id) {
    if (g.controls.music) g.audio.push_back({AudioRequest::Kind::music, id, g.audio_tick()});
}

void stop_music(Simulation& g) {
    g.audio.push_back({AudioRequest::Kind::stop_music, 0, g.audio_tick()});
}

// recon: ABS (src/ui/view_dialog_helpers.c)
i16 absolute(i16 value) { return value < 0 ? -value : value; }

// recon: HistUpdate (src/ui/history_window.c)
void history_update(Simulation& g) {
    auto& h = g.history;
    h.black_population[h.start] = g.black.adults;
    h.red_population[h.start] = g.red.adults;
    h.black_food[h.start] = g.black.food;
    h.red_food[h.start] = g.red.food;
    h.black_health[h.start] = g.black.health;
    h.red_health[h.start] = g.red.health;
    h.surface_food[h.start] = g.surface.food;
    h.expired[h.start] = i16(g.black.expired);
    h.eaten[h.start] = i16(g.black.eaten);
    h.killed[h.start] = i16(g.black.killed);
    if (h.count < 0x3f) h.count++;
    h.start = (h.start + 1) & 0x3f;
}

// recon: DoTroph (src/ui/yellow_commands.c)
void do_troph(Simulation& g, i16 x, i16 y, i16 dir) {
    i16 nx = g.tables.dx[dir] + x;
    i16 ny = g.tables.dy[dir] + y;
    move_player_life(g, g.player.plane, nx, ny, g.player.type, get_dir(nx, ny, x, y) - 1);
    eat_player_food(g, 1);
}

// recon: PauseGame (src/ui/game_menu.c)
// recon: SetPause (src/ui/game_menu.c)
void pause_game(Simulation& g, i16 value) {
    if (!value) {
        if (g.controls.tool == game_tool::life_transfer)
            end_life_transfer_mode(g);
        else if (g.controls.tool == game_tool::spider_target)
            end_target_mode(g);
    }
    g.clocks.paused = value;
}

// recon: CalcScore (src/ui/scenario_dialogs.c)
i32 calc_score(const Simulation& g, Array<i16, 8>& scores) {
    constexpr auto weights = table<i8>({13, 17, 19, 23, 29, 31, 37, 41});
    const auto& h = g.history;
    scores.fill(0);
    i16 k = (h.start - h.count) & 63;
    i16 sum = 0;
    for (i16 i = 0; i < h.count; ++i) {
        sum += h.black_health[k];
        k = (k + 1) & 63;
    }
    if (h.count > 0) scores[0] = sum / h.count;
    k = (h.start - h.count) & 63;
    i16 sum2 = 0;
    sum = 0;
    for (i16 i = 0; i < h.count; ++i) {
        sum += h.black_food[k];
        sum2 += h.red_food[k];
        k = (k + 1) & 63;
    }
    i16 n = sum2 + sum;
    if (n > 0) scores[1] = i32(sum) * 100 / n;
    if (h.eggs_laid > 0) scores[2] = (h.eggs_laid - h.eggs_died) * 100 / h.eggs_laid;
    else scores[2] = 100;
    n = g.black.lost + g.red.lost;
    if (n > 0) scores[3] = g.black.lost * 100 / n;
    else scores[3] = 100;
    if (g.type == game_type::full || g.type == game_type::experimental) {
        n = g.red.colonies_started + g.black.colonies_started;
        if (n > 0) scores[4] = i32(g.black.colonies_started) * 100 / n;
        else scores[4] = 100;
        n = g.black.colonies_killed + g.black.colonies_started;
        if (n > 0) scores[5] = i32(g.black.colonies_started) * 100 / n;
        else scores[5] = 100;
        sum = 0;
        for (i16 j = 0; j < 16; ++j)
            for (k = j < 5 ? i16{3} : i16{2}; k < 12; ++k)
                if (g.yard.black[k][j]) ++sum;
        if (sum > 0) scores[6] = i32(sum) * 100 / 155;
        sum = 0;
        for (i16 j = 0; j < 16; ++j)
            for (k = 0; k < 2 || (j < 5 && k < 3); ++k)
                if (g.yard.black[k][j]) ++sum;
        if (sum > 0) scores[7] = i32(sum) * 100 / 37;
    }
    i32 score = g.player.health;
    for (k = 0; k < 8; ++k) score += i32(scores[k]) * weights[k] * 51;
    const i32 time = g.clocks.game_time;
    const bool full = g.type == game_type::full;
    if (!full) score = score * 29 / 10;
    const i16 scale = full ? i16{81} : i16{41};
    if (time < scale * 100) {
        i32 q = time / 100;
        if (q <= 0) q = 1;
        score = q * score / scale;
    }
    if (full) score *= 5;
    return time + score;
}

IndividualId subject(const Simulation& g, i16 row, i16 index) {
    const auto& entries = g.identities.rows[row];
    const auto slot = static_cast<std::size_t>(index.raw());
    if (slot >= entries.size()) return {};
    return entries[slot].body.id;
}

Location cell_at(i16 plane, i16 x, i16 y) {
    return {static_cast<Plane>(plane.raw()), x.raw(), y.raw()};
}

Location patch_at(const Simulation& g) {
    return cell_at(0, g.yard.patch[0], g.yard.patch[1]);
}

Location player_at(const Simulation& g) {
    return cell_at(g.player.plane, g.player.x, g.player.y);
}

void notify(Simulation& g, Event::Kind kind, IndividualId id, Location place,
            i16 number, i16 detail, i16 mode) {
    g.events.push_back({kind, id, place, number, detail, mode, g.clocks.game_time});
}

// recon: TryAntTheme (src/simulation/food_water_counts.c)
void try_theme(Simulation& g) {
    if (i32(g.audio_tick()) < g.theme_time + 0x1c20) return;
    g.theme_time = i32(g.audio_tick());
    if (++g.theme > 2) g.theme = 0;
    play_song(g, g.theme + 10003);
}

}  // namespace simant
