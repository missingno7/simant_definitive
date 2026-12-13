#include "hash.hpp"
#include "simant/engine.hpp"

namespace simant {
namespace {

// FNV-1a over logical values, little endian. Avoid object padding, pointers,
// optional storage, allocator state and already emitted audio.
struct Hash {
    std::uint64_t value = 14695981039346656037ull;

    void byte(std::uint8_t b) {
        value ^= b;
        value *= 1099511628211ull;
    }
    void add(bool b) { byte(b); }
    void add(std::uint64_t v) {
        for (unsigned i = 0; i < 8; ++i, v >>= 8) byte(static_cast<std::uint8_t>(v));
    }
    template<class T> requires std::is_enum_v<T>
    void add(const T& v) { add(static_cast<std::uint64_t>(v)); }
    void add(const Location& p) { fields(p.plane, i32::wrap(p.x), i32::wrap(p.y)); }
    void add(const Individual& a) {
        add(a.id);
        if (a.id != IndividualId{})
            fields(a.kind, a.colony, a.caste, a.cell, a.direction, a.load, a.activity,
                   a.form, a.carrier, a.controlled);
    }
    void add(const identity::Tag& tag) { fields(tag.body, tag.brood, tag.parent); }
    void add(const identity::Table& ids) {
        fields(ids.enabled, ids.next, ids.patch, ids.pending, ids.reason);
        for (const auto& row : ids.rows) {
            add(static_cast<std::uint64_t>(row.size()));
            for (const auto& tag : row) add(tag);
        }
        add(static_cast<std::uint64_t>(ids.tiles.size()));
        for (const auto& tile : ids.tiles) fields(tile.tag, tile.stamp);
    }
    template<detail::Rep T>
    void add(Num<T> n) {
        auto bits = static_cast<std::uint32_t>(n.raw());
        for (std::size_t i = 0; i < sizeof(T); ++i) {
            byte(static_cast<std::uint8_t>(bits));
            bits >>= 8;
        }
    }
    template<class T, std::size_t N>
    void add(const Array<T, N>& a) {
        for (const auto& item : a) add(item);
    }
    template<class T>
    void add(const std::optional<T>& item) {
        add(item.has_value());
        if (item) add(*item);
    }
    void add(const SimRng& s) { add(s.state()); }
    void add(const RuntimeRng& r) { add(r.state()); }
    template<class... T>
    void fields(const T&... items) { (add(items), ...); }

    void add(const Surface::Displacement& a) {
        fields(a.x, a.y);
    }
    template<std::size_t N>
    void add(const AntList<N>& a) {
        fields(a.x, a.y, a.type, a.mode, a.status, a.end);
    }
    void add(const TrailNeighbours& a) {
        fields(a.header, a.shortage_format, a.descriptors, a.changed);
    }
    void add(const Surface& a) {
        fields(a.displaced, a.terrain, a.life, a.ants, a.alarm, a.reserved_scent, a.alarm_snapshot,
               a.rain_x, a.rain_y, a.clear_rain, a.terrain_set, a.tileset_id, a.barrier, a.drop_direction,
               a.food, a.last_food_drop, a.next_feed, a.dead_index, a.dead_x, a.dead_y);
    }
    void add(const Nest& a) {
        fields(a.terrain, a.life, a.exits, a.holes, a.last_hole, a.last_exit, a.total_x, a.total_y, a.dug,
               a.center_x, a.center_y, a.ants);
    }
    void add(const Colony& a) {
        fields(a.nest, a.home_scent, a.trail_scent, a.food, a.health, a.queens, a.lost, a.eat_count,
               a.fly_away, a.mode_counts, a.last_egg, a.castes, a.strategy, a.swarm_x, a.adults,
               a.swarm_count, a.stored_queens, a.activity_counts, a.swarm_delay, a.previous_colonies,
               a.colonies_started, a.colonies_killed, a.eaten, a.expired, a.killed);
    }
    void add(const RedInitiator& a) {
        fields(a.active, a.task, a.plane, a.x, a.y, a.dest_x, a.dest_y);
    }
    void add(const Player& a) {
        fields(a.plane, a.x, a.y, a.direction, a.type, a.color, a.mode, a.sprite_base, a.egg_carried,
               a.drop_alarm, a.nest_started, a.reborn_x, a.reborn_y, a.health, a.health_countdown,
               a.warn_health, a.wants_food, a.egg, a.scent, a.food_kind, a.fuzzy_x, a.fuzzy_y,
               a.goal_plane, a.goal_x, a.goal_y, a.last_x, a.last_y, a.command, a.move, a.distance,
               a.previous_distance, a.steps, a.crazy_count, a.crazy_direction, a.crazy_rotation, a.died,
               a.target_index, a.target_life, a.target_plane, a.target_x, a.target_y, a.started_fight);
    }
    void add(const Spider& a) {
        fields(a.enabled, a.x, a.y, a.direction, a.reverse, a.mode, a.command, a.chased, a.target,
               a.target_life, a.user_x, a.user_y, a.burp_count, a.eat_count, a.corpse_base, a.cycle,
               a.cycle2, a.revenge, a.death_count);
    }
    void add(const AntLions& a) {
        fields(a.x, a.y, a.mode, a.hold, a.frame, a.end, a.initial, a.eaten);
    }
    void add(const Creatures& a) {
        fields(a.spider, a.lions, a.sow_x, a.sow_y, a.sow_direction, a.sow_underneath, a.pillar_state,
               a.pillar_x, a.pillar_y, a.pillar_segment, a.pillar_direction, a.pillar_map);
    }
    void add(const Yard& a) {
        fields(a.patch, a.selected, a.seeds, a.black, a.red, a.black_colonies, a.colony_update,
               a.rain_count, a.migrate_x, a.migrate_y, a.grass, a.last_mow_x, a.last_mow_y, a.bird_x,
               a.bird_y, a.bird_goal_x, a.bird_goal_y, a.cat_x, a.cat_y, a.cat_direction, a.dog_patch_x,
               a.dog_patch_y, a.dog_bark_delay, a.red_colonies, a.house_colonies, a.for_sale, a.rain,
               a.boy_x, a.boy_y, a.boy_direction, a.boy_turn_count, a.boy_wait, a.boy_here, a.boy_patch_x,
               a.boy_patch_y, a.boy_frame, a.boy_stand_count, a.boy_message, a.boy_message_offset,
               a.boy_message_count, a.node_count, a.node_number, a.mowing, a.mow_x, a.mow_y, a.bird_delay,
               a.cat_delay, a.bird_on, a.bird_frame, a.cat_on, a.cat_cycle, a.cat_frame, a.dog_x, a.dog_y,
               a.dog_frame, a.dog_direction, a.dog_turn_count, a.foot_here, a.foot_toggle, a.foot_x,
               a.foot_y);
    }
    void add(const History& a) {
        fields(a.shown, a.black_population, a.red_population, a.black_food, a.red_food, a.black_health,
               a.red_health, a.surface_food, a.expired, a.eaten, a.killed, a.start, a.count, a.eggs_laid,
               a.eggs_died, a.score);
    }
    void add(const Allocation& a) {
        fields(a.preset, a.display_percent, a.automatic, a.defaults, a.levels, a.presets);
    }
    void add(const Controls& a) {
        fields(a.global_key, a.lay_down_queen, a.make_mode, a.activity, a.caste, a.ideal_caste, a.tool,
               a.experimental_tool, a.saved_pause, a.always_healthy, a.never_hungry, a.invincible,
               a.experiment_subtypes, a.experiment_last, a.experiment_repeat, a.special_actions,
               a.autotrack, a.music, a.effects, a.messages, a.picture_dialogs, a.silly);
    }
    void add(const Clocks& a) {
        fields(a.game_time, a.iteration, a.cycle, a.yard_cycle, a.speed, a.paused);
    }
    void add(const Tables& a) {
        fields(a.dx, a.dy, a.boy_dx, a.boy_dy, a.caste_modes, a.soldier_modes, a.worker_modes, a.turn,
               a.caste_choices, a.mode_choices, a.dog_a, a.dog_b, a.dog_c, a.dog_d, a.node_len, a.kid_f0,
               a.kid_x0, a.kid_y0, a.kid_f1, a.kid_x1, a.kid_y1, a.kid_f2, a.kid_x2, a.kid_y2, a.kid_f3,
               a.kid_x3, a.kid_y3, a.kid_f4, a.kid_x4, a.kid_y4, a.kid_f5, a.kid_x5, a.kid_y5, a.kid_f6,
               a.kid_x6, a.kid_y6, a.kid_f7, a.kid_x7, a.kid_y7, a.kid_f8, a.kid_x8, a.kid_y8, a.kid_f9,
               a.kid_x9, a.kid_y9, a.kid_f10, a.kid_x10, a.kid_y10, a.kid_f11, a.kid_x11, a.kid_y11,
               a.kid_f12, a.kid_x12, a.kid_y12, a.kid_f13, a.kid_x13, a.kid_y13, a.kid_f14, a.kid_x14,
               a.kid_y14, a.kid_f15, a.kid_x15, a.kid_y15, a.kid_f20, a.kid_x20, a.kid_y20, a.kid_f21,
               a.kid_x21, a.kid_y21, a.node_next0, a.node_next1, a.node_next2, a.out_f, a.out_x, a.out_y,
               a.out_chance, a.out_next, a.frame_dir, a.step_anim, a.dir_frame, a.foot_dx, a.foot_dy,
               a.kid_dx, a.kid_dy, a.patch_x, a.patch_y, a.dx9, a.dy9, a.spider_x, a.spider_y, a.seat_x,
               a.seat_y, a.search_dirs, a.uncarry, a.red_hatch_castes, a.carrying, a.combat_level,
               a.combat_odds, a.food_dx, a.food_dy, a.hole_border, a.sow, a.nest_fight_mode, a.tutorial_x,
               a.tutorial_y, a.tutorial_black, a.tutorial_red, a.lion_ring, a.knob, a.penny, a.clip,
               a.plug_v, a.plug_h, a.rocks5, a.rocks3);
    }
    void add(const Simulation& a) {
        fields(a.surface, a.trail_neighbours, a.black, a.red, a.black_mode_residue, a.ant_index,
               a.next_black_caste, a.initiator, a.census, a.water_table, a.warn_black_health, a.player,
               a.creatures, a.yard, a.history, a.controls, a.clocks, a.type, a.just_transferred, a.dirty,
               a.over, a.black_won, a.forced_attacks, a.lesson, a.lesson_given, a.lesson_threshold,
               a.lesson_temp, a.tutor_count, a.lesson_wait, a.sim, a.runtime, a.tables, a.sine);
    }
};
}  // namespace

std::uint64_t detail::continuation_hash(const Simulation& game, std::uint64_t remainder) {
    Hash digest;
    digest.fields(game, game.theme_time, game.theme, u32::wrap(static_cast<std::uint32_t>(remainder)),
                  game.identities);
    if (game.decisions || game.pending) {
        digest.fields(game.decisions, remainder, game.pending.has_value());
        if (game.pending) {
            const auto& p = *game.pending;
            const auto& d = p.decision;
            const auto value = d.cause ? static_cast<int>(*d.cause) : int(d.winner == Side::black);
            digest.fields(d.kind, d.id, d.subject, d.place, i16::wrap(value), p.resume,
                          p.lesson.action, p.lesson.navigation, p.slot, p.role, p.x, p.y,
                          p.foot.left, p.foot.top, p.foot.right, p.foot.bottom, p.foot.inside, p.foot.scan);
        }
    }
    if (game.exercise.action != LessonGoal::none || game.exercise.navigation)
        digest.fields(game.exercise.action, game.exercise.navigation);
    return digest.value;
}

std::uint64_t Engine::state_hash() const {
    return detail::continuation_hash(*game_, remainder_);
}

}  // namespace simant
