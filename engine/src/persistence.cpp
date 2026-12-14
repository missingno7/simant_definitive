#include "hash.hpp"
#include "save.hpp"

namespace simant {
namespace {

enum class Operation { hash, read, write };

// The regression digest keeps its original widths and conditional suffix.
// Version 1 stores all continuation operands, including observation-only brood phase.
template<Operation op>
struct StateFields {
    static constexpr bool reading = op == Operation::read;
    static constexpr bool hashing = op == Operation::hash;
    template<class T> using Field = std::conditional_t<reading, T&, const T&>;

    std::uint64_t value = 14695981039346656037ull;
    std::span<const std::byte> input{};
    std::vector<std::byte> output;

    std::uint64_t word(std::uint64_t v, unsigned bytes) {
        if constexpr (reading) {
            if (input.size() < bytes) throw LoadError::wrong_size;
            v = 0;
            for (unsigned i = 0; i < bytes; ++i)
                v |= std::to_integer<std::uint64_t>(input[i]) << (8 * i);
            input = input.subspan(bytes);
        } else {
            for (unsigned i = 0; i < bytes; ++i, v >>= 8) {
                if constexpr (hashing) {
                    value ^= v & 255;
                    value *= 1099511628211ull;
                } else output.push_back(static_cast<std::byte>(v & 255));
            }
        }
        return v;
    }
    void add(Field<bool> b) {
        const auto n = word(b, 1);
        if (n > 1) throw LoadError::invalid_encoding;
        if constexpr (reading) b = n != 0;
    }
    void add(Field<std::uint64_t> v) {
        [[maybe_unused]] auto n = word(v, 8);
        if constexpr (reading) v = n;
    }
    void add(Field<int> v) {
        [[maybe_unused]] auto n = word(static_cast<std::uint32_t>(v), 4);
        if constexpr (reading) v = static_cast<std::int32_t>(n);
    }
    template<class T> requires std::is_enum_v<T>
    void add(T& v) {
        constexpr bool wide = hashing || std::is_same_v<std::remove_const_t<T>, IndividualId>;
        [[maybe_unused]] auto n = word(static_cast<std::uint64_t>(v), wide ? 8 : 1);
        if constexpr (reading) v = static_cast<T>(n);
    }
    template<class T> requires requires(T n) { n.raw(); }
    void add(T& v) {
        [[maybe_unused]] auto n = word(static_cast<std::uint64_t>(v.raw()), sizeof(v.raw()));
        if constexpr (reading) v = T::wrap(static_cast<std::int64_t>(n));
    }
    template<class T> requires requires(T a) { a.begin(); }
    void add(T& a) {
        for (auto& item : a) add(item);
    }
    template<class T> requires requires(T a) { a.has_value(); }
    void add(T& item) {
        bool present = item.has_value();
        add(present);
        if constexpr (reading) {
            if (present) item.emplace();
            else item.reset();
        }
        if (present) add(*item);
    }
    void add(Field<SimRng> rng) {
        auto state = rng.state();
        add(state);
        if constexpr (reading) rng.seed(state);
    }
    void add(Field<RuntimeRng> rng) {
        auto state = rng.state();
        add(state);
        if constexpr (reading) rng = RuntimeRng(state);
    }
    void fields(auto&... items) { (add(items), ...); }
    void add(Field<Location> p) { fields(p.plane, p.x, p.y); }
    void add(Field<Individual> a) {
        add(a.id);
        if (a.id == IndividualId{}) return;
        fields(a.kind, a.colony, a.caste, a.cell, a.direction, a.load, a.activity,
               a.form, a.carrier, a.controlled);
        if constexpr (!hashing) add(a.brood_phase);
    }
    void add(Field<identity::Tag> tag) { fields(tag.body, tag.brood, tag.parent); }
    void length(auto& list, std::size_t limit) {
        if constexpr (op == Operation::write)
            if (list.size() > UINT16_MAX) throw std::length_error("Save identity row exceeds 16-bit length");
        [[maybe_unused]] auto n = word(list.size(), hashing ? 8 : 2);
        if constexpr (reading) {
            if (n > limit) throw LoadError::invalid_identity;
            list.resize(static_cast<std::size_t>(n));
        }
    }
    void add(Field<identity::Table> ids) {
        fields(ids.enabled, ids.next, ids.patch, ids.pending, ids.reason);
        constexpr unsigned capacity[] = {1, 1000, 500, 500, 10, 1, 1, 3, 1, 1, 1, 1};
        unsigned i = 0;
        for (auto& row : ids.rows) {
            length(row, capacity[i++]);
            add(row);
        }
        length(ids.tiles, 128 * 64 + 64 * 64);
        for (auto& tile : ids.tiles) fields(tile.tag, tile.stamp);
    }
    void add(Field<Pending> p) {
        auto& d = p.decision;
        fields(d.kind, d.id, d.subject, d.place);
        if constexpr (hashing) {
            auto payload = i16::wrap(d.cause ? static_cast<int>(*d.cause) : int(d.winner == Side::black));
            add(payload);
        } else fields(d.cause, d.winner);
        fields(p.resume, p.lesson.action, p.lesson.navigation, p.slot, p.role, p.x, p.y,
               p.foot.left, p.foot.top, p.foot.right, p.foot.bottom, p.foot.inside, p.foot.scan);
    }
    void game(Field<Simulation> g, Field<std::uint64_t> credit) {
        fields(g, g.theme_time, g.theme);
        if constexpr (hashing) {
            auto low = u32::wrap(static_cast<std::uint32_t>(credit));
            add(low);
        }
        add(g.identities);
        if (!hashing || g.decisions || g.pending) fields(g.decisions, credit, g.pending);
        if (!hashing || g.exercise.action != LessonGoal::none || g.exercise.navigation)
            fields(g.exercise.action, g.exercise.navigation);
    }

    void add(Field<Surface::Displacement> a) {
        fields(a.x, a.y);
    }
    void ants(auto& a) {
        fields(a.x, a.y, a.type, a.mode, a.status, a.end);
    }
    void add(Field<TrailNeighbours> a) {
        fields(a.header, a.shortage_format, a.descriptors, a.changed);
    }
    void add(Field<Surface> a) {
        if constexpr (hashing) add(a.displaced);
        fields(a.terrain, a.life);
        ants(a.ants);
        fields(a.alarm, a.reserved_scent, a.alarm_snapshot,
               a.rain_x, a.rain_y, a.clear_rain, a.terrain_set, a.tileset_id, a.barrier, a.drop_direction,
               a.food, a.last_food_drop, a.next_feed, a.dead_index, a.dead_x, a.dead_y);
    }
    void add(Field<Nest> a) {
        fields(a.terrain, a.life, a.exits, a.holes, a.last_hole, a.last_exit, a.total_x, a.total_y, a.dug,
               a.center_x, a.center_y);
        ants(a.ants);
    }
    void add(Field<Colony> a) {
        fields(a.nest, a.home_scent, a.trail_scent, a.food, a.health, a.queens, a.lost, a.eat_count,
               a.fly_away, a.mode_counts, a.last_egg, a.castes, a.strategy, a.swarm_x, a.adults,
               a.swarm_count, a.stored_queens, a.activity_counts, a.swarm_delay, a.previous_colonies,
               a.colonies_started, a.colonies_killed, a.eaten, a.expired, a.killed);
    }
    void add(Field<RedInitiator> a) {
        fields(a.active, a.task, a.plane, a.x, a.y, a.dest_x, a.dest_y);
    }
    void add(Field<Player> a) {
        fields(a.plane, a.x, a.y, a.direction, a.type, a.color, a.mode, a.sprite_base, a.egg_carried,
               a.drop_alarm, a.nest_started, a.reborn_x, a.reborn_y, a.health, a.health_countdown,
               a.warn_health, a.wants_food, a.egg, a.scent, a.food_kind, a.fuzzy_x, a.fuzzy_y,
               a.goal_plane, a.goal_x, a.goal_y, a.last_x, a.last_y, a.command, a.move, a.distance,
               a.previous_distance, a.steps, a.crazy_count, a.crazy_direction, a.crazy_rotation, a.died,
               a.target_index, a.target_life, a.target_plane, a.target_x, a.target_y, a.started_fight);
    }
    void add(Field<Spider> a) {
        fields(a.enabled, a.x, a.y, a.direction, a.reverse, a.mode, a.command, a.chased, a.target,
               a.target_life, a.user_x, a.user_y, a.burp_count, a.eat_count, a.corpse_base, a.cycle,
               a.cycle2, a.revenge, a.death_count);
    }
    void add(Field<AntLions> a) {
        fields(a.x, a.y, a.mode, a.hold, a.frame, a.end, a.initial, a.eaten);
    }
    void add(Field<Creatures> a) {
        fields(a.spider, a.lions, a.sow_x, a.sow_y, a.sow_direction, a.sow_underneath, a.pillar_state,
               a.pillar_x, a.pillar_y, a.pillar_segment, a.pillar_direction, a.pillar_map);
    }
    void add(Field<Yard> a) {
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
    void add(Field<History> a) {
        fields(a.shown, a.black_population, a.red_population, a.black_food, a.red_food, a.black_health,
               a.red_health, a.surface_food, a.expired, a.eaten, a.killed, a.start, a.count, a.eggs_laid,
               a.eggs_died, a.score);
    }
    void add(Field<Allocation> a) {
        fields(a.preset, a.display_percent, a.automatic, a.defaults, a.levels, a.presets);
    }
    void add(Field<Controls> a) {
        fields(a.global_key, a.lay_down_queen, a.make_mode, a.activity, a.caste, a.ideal_caste, a.tool,
               a.experimental_tool, a.saved_pause, a.always_healthy, a.never_hungry, a.invincible,
               a.experiment_subtypes, a.experiment_last, a.experiment_repeat, a.special_actions,
               a.autotrack, a.music, a.effects, a.messages, a.picture_dialogs, a.silly);
    }
    void add(Field<Clocks> a) {
        fields(a.game_time, a.iteration, a.cycle, a.yard_cycle, a.speed, a.paused);
    }
    void add(Field<Tables> a) {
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
    void add(Field<Simulation> a) {
        fields(a.surface);
        if constexpr (hashing) add(a.trail_neighbours);
        fields(a.black, a.red);
        if constexpr (hashing) add(a.black_mode_residue);
        fields(a.ant_index,
               a.next_black_caste, a.initiator, a.census, a.water_table, a.warn_black_health, a.player,
               a.creatures, a.yard, a.history, a.controls, a.clocks, a.type, a.just_transferred, a.dirty,
               a.over, a.black_won, a.forced_attacks, a.lesson, a.lesson_given, a.lesson_threshold,
               a.lesson_temp, a.tutor_count, a.lesson_wait, a.sim, a.runtime);
        if constexpr (hashing) fields(a.tables, a.sine);
    }
};

std::uint64_t checksum(std::span<const std::byte> bytes) {
    std::uint64_t h = 14695981039346656037ull;
    const auto* data = bytes.data();
    const auto size = bytes.size();
    for (std::size_t i = 0; i < size; ++i)
        h = (h ^ std::to_integer<unsigned>(data[i])) * 1099511628211ull;
    return h;
}

constexpr unsigned magic = 0x544e4153; // SANT
constexpr unsigned version = 1;
constexpr unsigned header = 26;
}  // namespace

std::uint64_t detail::continuation_hash(const Simulation& game, std::uint64_t remainder) {
    StateFields<Operation::hash> digest;
    digest.game(game, remainder);
    return digest.value;
}

std::uint64_t Engine::state_hash() const {
    return detail::continuation_hash(*game_, remainder_);
}

Engine::Engine(std::unique_ptr<Simulation> g, std::uint64_t credit)
    : game_(std::move(g)), remainder_(credit) {}

std::vector<std::byte> Engine::save() const {
    if (!game_->events.empty() || !game_->audio.empty() || !game_->identities.events.empty())
        throw std::logic_error("Drain events, audio and transitions before saving");
    StateFields<Operation::hash> content;
    content.add(game_->sine);
    StateFields<Operation::write> data;
    data.output.reserve(90000);
    data.game(*game_, remainder_);
    StateFields<Operation::write> file;
    file.output.reserve(header + data.output.size());
    file.word(magic, 4);
    file.word(version, 2);
    file.word(data.output.size(), 4);
    file.word(content.value, 8);
    file.word(checksum(data.output), 8);
    file.output.insert(file.output.end(), data.output.begin(), data.output.end());
    return std::move(file.output);
}

std::variant<Engine, LoadError> Engine::load(std::span<const std::byte> bytes, const SineTable& sine) {
    if (bytes.size() < header) return LoadError::wrong_size;
    StateFields<Operation::read> file;
    file.input = bytes;
    if (file.word(0, 4) != magic) return LoadError::bad_magic;
    if (file.word(0, 2) != version) return LoadError::unsupported_version;
    if (file.word(0, 4) != bytes.size() - header) return LoadError::wrong_size;
    auto content_id = file.word(0, 8);
    auto expected = file.word(0, 8);
    if (expected != checksum(file.input)) return LoadError::bad_checksum;
    auto g = std::make_unique<Simulation>();
    for (std::size_t i = 0; i < sine.size(); ++i) g->sine[i] = i16::wrap(sine[i]);
    StateFields<Operation::hash> content;
    content.add(g->sine);
    if (content_id != content.value) return LoadError::different_content;
    std::uint64_t credit{};
    try {
        file.game(*g, credit);
        if (!file.input.empty()) return LoadError::wrong_size;
        return SaveAccess::finish(std::move(g), credit);
    } catch (LoadError error) {
        return error;
    } catch (const Fault&) {
        return LoadError::invalid_encoding;
    }
}

}  // namespace simant
