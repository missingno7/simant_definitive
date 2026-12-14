#include "simant/import.hpp"
#include "save.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/map_patches.hpp"
#include "simant/world_generation.hpp"

namespace simant {
namespace {

// recon: save_record_table (src/ui/save_load.c). Fixed byte ranges, no header.
struct Dos {
    std::span<const std::byte> bytes;

    void skip(std::size_t count) {
        if (count > bytes.size()) throw LoadError::wrong_size;
        bytes = bytes.subspan(count);
    }
    template<detail::Rep T>
    void read(Num<T>& value) {
        if (bytes.size() < sizeof(T)) throw LoadError::wrong_size;
        std::uint32_t bits = 0;
        for (std::size_t i = 0; i < sizeof(T); ++i)
            bits |= std::to_integer<std::uint32_t>(bytes[i]) << (8 * i);
        value = Num<T>::wrap(bits);
        skip(sizeof(T));
    }
    template<class T, std::size_t N>
    void read(Array<T, N>& a) {
        for (auto& item : a) read(item);
    }
    void fields(auto&... items) { (read(items), ...); }
    void ants(auto& a) {
        // The extra physical entry is never in the file.
        for (auto* col : {&a.x, &a.y, &a.mode, &a.type, &a.status})
            for (std::size_t i = 0; i + 1 < col->size(); ++i) read((*col)[i]);
    }

    void decode(Simulation& g) {
        auto& a = g.surface;
        auto& b = g.black;
        auto& r = g.red;
        auto& y = g.yard;
        auto& h = g.history;
        auto& c = g.creatures;
        auto& s = c.spider;
        auto& p = g.player;
        auto& o = g.controls;
        fields(a.terrain, b.nest.terrain, r.nest.terrain, b.nest.exits, r.nest.exits);
        ants(a.ants);
        ants(b.nest.ants);
        ants(r.nest.ants);
        fields(a.alarm, b.home_scent, b.trail_scent, r.home_scent, r.trail_scent,
               b.nest.holes, r.nest.holes, y.black, y.red, y.seeds);
        fields(b.eaten, b.expired, b.killed, y.bird_delay, y.boy_message_count, y.cat_delay,
               y.dog_bark_delay, g.clocks.game_time, h.score, r.eaten, r.expired, r.killed,
               b.nest.total_x, r.nest.total_x, b.nest.total_y, r.nest.total_y, h.eggs_died, h.eggs_laid);
        skip(8); // AMapPnt, BMapPnt
        fields(y.patch, b.last_egg, a.last_food_drop, b.nest.last_exit, r.nest.last_exit,
               b.nest.last_hole, r.nest.last_hole, r.last_egg);
        skip(12); // MapPnt, RMapPnt, YMapPnt (view cursors)
        fields(b.swarm_x, r.swarm_x);
        skip(100); // swarm drawing ordinates
        fields(a.dead_x, a.dead_y, c.lions.mode, c.lions.hold, c.lions.frame, c.lions.x,
               c.lions.y, a.rain_x, a.rain_y, o.caste.levels, o.caste.presets, o.activity.levels,
               o.activity.presets, b.castes, r.castes, y.grass);
        fields(h.expired, h.black_food, h.black_health, h.black_population, h.killed,
               h.surface_food, h.eaten, h.red_food, h.red_health, h.red_population);
        for (i16 i = 0; i < 4; ++i) read(o.ideal_caste[i]);
        fields(b.activity_counts, r.activity_counts, c.pillar_map, c.sow_direction,
               c.sow_underneath, c.sow_x, c.sow_y);
        skip(22); // graph buttons and auto-tracking
        fields(o.music, o.effects, o.picture_dialogs, o.messages, o.silly);
        fields(c.lions.eaten, b.colonies_killed, b.colonies_started);
        skip(2); // Barrier
        fields(y.bird_frame, y.bird_goal_x, y.bird_goal_y, y.bird_on, y.bird_x, y.bird_y, b.lost,
               b.queens, g.warn_black_health, y.boy_direction, y.boy_frame, y.boy_here);
        fields(y.boy_message, y.boy_message_offset, y.boy_patch_x, y.boy_patch_y, y.boy_stand_count,
               y.boy_turn_count, y.boy_wait, y.boy_x, y.boy_y, b.adults, y.cat_cycle, y.cat_direction);
        fields(y.cat_frame, y.cat_on, y.cat_x, y.cat_y, s.chased, a.clear_rain, y.black_colonies,
               y.red_colonies, y.colony_update);
        skip(2); // CurEditMode
        fields(o.experimental_tool, o.tool, g.type, g.clocks.cycle, a.dead_index, s.death_count,
               y.dog_direction, y.dog_frame, y.dog_patch_x, y.dog_patch_y, y.dog_turn_count, y.dog_x);
        fields(y.dog_y, s.eat_count, b.eat_count, r.eat_count, b.fly_away, r.fly_away, a.food, b.food,
               r.food, y.foot_here, y.foot_x, y.foot_y);
        fields(p.fuzzy_x, p.fuzzy_y);
        skip(2); // GamePaused
        skip(2); // GameSpeed
        fields(b.health, r.health, h.count, h.start, y.house_colonies, c.lions.initial,
               g.forced_attacks, y.last_mow_x, y.last_mow_y, g.theme, o.lay_down_queen);
        fields(g.lesson_temp, c.lions.end, a.ants.end, b.nest.ants.end, r.nest.ants.end,
               g.next_black_caste);
        skip(2); // MapMode
        skip(2); // MapPlane
        skip(2); // Player sprite base
        fields(p.command, p.color, p.crazy_count, p.crazy_direction, p.crazy_rotation,
               p.direction, p.distance, p.egg, p.egg_carried, p.food_kind, p.goal_plane);
        fields(p.goal_x, p.goal_y, p.health, p.health_countdown, p.last_x, p.last_y, p.x, p.y, p.mode,
               p.move, p.nest_started, p.plane);
        fields(p.previous_distance, s.command, p.scent, p.steps, p.target_index, p.target_life,
               p.target_plane, p.target_x, p.target_y, p.type, p.warn_health, o.make_mode);
        fields(y.mow_x, y.mow_y, a.next_feed, y.node_count, y.node_number);
        skip(2); // OldMapPlane
        fields(c.pillar_direction, c.pillar_segment, c.pillar_state, c.pillar_x, c.pillar_y,
               b.stored_queens, r.stored_queens, r.colonies_killed, r.colonies_started, y.rain_count,
               y.rain, p.reborn_x);
        fields(p.reborn_y, g.initiator.dest_x, g.initiator.dest_y, g.initiator.x, g.initiator.y, r.lost,
               g.initiator.plane, r.queens, g.initiator.task, r.adults, s.corpse_base, s.mode);
        fields(s.cycle2, s.cycle, s.burp_count, s.direction, s.enabled, s.revenge, s.x, s.y, s.target,
               s.target_life, b.strategy, r.strategy);
        fields(s.user_x, s.user_y);
        skip(2); // SwarmCentX
        skip(2); // SwarmCentY
        fields(b.swarm_count, r.swarm_count, b.swarm_delay, r.swarm_delay, a.terrain_set,
               b.nest.center_x, r.nest.center_x, b.nest.center_y, r.nest.center_y, b.nest.dug,
               r.nest.dug, g.lesson_given);
        fields(g.lesson_wait, g.lesson, g.tutor_count, g.water_table, g.clocks.yard_cycle);
        skip(2); // YardMode
        fields(p.died);
        skip(2); // casteButtonState
        skip(2); // modeButtonState
        fields(o.always_healthy, y.mowing, g.black_won, o.caste.automatic, y.foot_toggle, y.for_sale,
               g.over, o.invincible, g.just_transferred, p.drop_alarm, p.started_fight, p.wants_food);
        fields(o.activity.automatic, o.never_hungry, g.initiator.active, s.reverse);
        skip(2); // ShowPercentCaste
        skip(2); // ShowPercentMode
        if (!bytes.empty()) throw LoadError::wrong_size;
    }
};

// recon: DoLoadInitializations (src/ui/save_load.c)
void rebuild(auto& life, const auto& a) {
    for (i16 i = a.end; i >= 0; --i) life[a.x[i]][a.y[i]] = a.type[i];
}

}  // namespace

// recon: LoadGame, DoPreLoadInits, DoLoadInitializations (src/ui/save_load.c)
std::variant<Engine, LoadError> import_dos(std::span<const std::byte> bytes, const SineTable& sine) {
    if (bytes.size() != 48386) return LoadError::wrong_size;
    auto world = std::make_unique<Simulation>();
    auto& g = *world;
    for (std::size_t i = 0; i < sine.size(); ++i) g.sine[i] = i16::wrap(sine[i]);
    std::uint64_t seed = 14695981039346656037ull;
    for (auto b : bytes) seed = (seed ^ std::to_integer<unsigned>(b)) * 1099511628211ull;
    const auto simulation = static_cast<std::uint16_t>(seed);
    g.sim.seed(u16::wrap(simulation ? simulation : 1));
    g.runtime = RuntimeRng(u32::wrap(static_cast<std::uint32_t>(seed >> 16)));
    try {
        init_sim_yard(g);
        Dos{bytes}.decode(g);
        g.yard.selected = g.yard.patch;
        g.surface.tileset_id = 1000 + g.surface.terrain_set;
        if (g.surface.terrain_set != 0 && g.surface.terrain_set != 1) return LoadError::invalid_world;
        select_terrain(g, g.surface.tileset_id);
        pause_game(g, 1);
        // No grid writes or lookups through file coordinates until validated.
        if (auto error = validate_world(g)) return *error;
        auto& p = g.player;
        if (p.mode == 2 && p.move) reset_yellow_vars(g, p.plane, p.x, p.y);
        rebuild(g.surface.life, g.surface.ants);
        rebuild(g.black.nest.life, g.black.nest.ants);
        rebuild(g.red.nest.life, g.red.nest.ants);
        if (!p.mode) set_player_life(g, p.plane, p.x, p.y, p.type, p.direction, 255);
        identity::begin(g);
        identity::import_world(g);
        full_count(g, {g.mac_time(), {}});
        return finish_load(std::move(world));
    } catch (LoadError error) {
        return error;
    } catch (const Fault&) {
        return LoadError::invalid_encoding;
    }
}
}  // namespace simant
