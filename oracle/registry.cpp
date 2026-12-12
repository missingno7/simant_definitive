#include "registry.hpp"

#include <tuple>
#include <type_traits>
#include <utility>

#include "simant/ant_lists.hpp"
#include "simant/creatures.hpp"
#include "simant/digging.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/map_patches.hpp"
#include "simant/pheromones.hpp"
#include "simant/random.hpp"
#include "simant/surface_ants.hpp"
#include "simant/spider.hpp"
#include "simant/world_generation.hpp"
#include "simant/yellow_ant.hpp"

namespace simant::oracle {

void Call::arity(std::size_t count) const {
    if (args.size() != count) throw Fault("expected " + std::to_string(count) + " arguments");
}

namespace {

template<class T>
T argument(Call& c, std::size_t i) {
    const auto& a = c.args.at(i);
    const auto& type = a.at("type").str();
    const auto value = a.at("value").integer();
    if constexpr (std::is_same_v<T, i16&>) {
        if (type != "ref_i16" || i16::wrap(value).raw() != value) throw Fault("expected ref_i16");
        auto [it, fresh] = c.outputs.emplace(a.at("name").str(), i16::wrap(value));
        if (!fresh) throw Fault("duplicate output home");
        return it->second;
    } else {
        static_assert(std::is_same_v<T, i16> || std::is_same_v<T, u16> || std::is_same_v<T, u8>);
        constexpr auto expected = std::is_same_v<T, i16> ? "i16" : std::is_same_v<T, u16> ? "u16" : "u8";
        if (type != expected || T::wrap(value).raw() != value)
            throw Fault("invalid " + type + " argument " + a.at("name").str() + ", expected " + expected);
        return T::wrap(value);
    }
}

// Bind Game, colony or side first. The remaining C++ parameters specify
// the exact positional input types, including writable reference homes.
template<class R, class... A, class... Prefix>
Result invoke(Call& c, R (*fn)(A...), Prefix&&... prefix) {
    constexpr auto count = sizeof...(A) - sizeof...(Prefix);
    c.arity(count);
    auto run = [&]<std::size_t... I>(std::index_sequence<I...>) -> R {
        return fn(prefix..., argument<std::tuple_element_t<sizeof...(Prefix) + I,
                                                          std::tuple<A...>>>(c, I)...);
    };
    if constexpr (std::is_void_v<R>) {
        run(std::make_index_sequence<count>{});
        return {};
    } else return run(std::make_index_sequence<count>{});
}

template<auto fn> Result game(Call& c) { return invoke(c, fn, c.game); }
template<auto fn> Result action(Call& c) {
    ActionInput input{c.modifiers, {}};
    return invoke(c, fn, c.game, input);
}
template<auto fn> Result plain(Call& c) { return invoke(c, fn); }
template<auto fn, Side side> Result sided(Call& c) { return invoke(c, fn, c.game, side); }
template<auto fn, Side side> Result nest(Call& c) {
    auto& n = side == Side::black ? c.game.black.nest : c.game.red.nest;
    return invoke(c, fn, n);
}
template<auto fn, Side side> Result with_nest(Call& c) {
    auto& n = side == Side::black ? c.game.black.nest : c.game.red.nest;
    return invoke(c, fn, c.game, n);
}

template<auto fn> Result drop(Call& c) {
    c.arity(5);
    return fn(c.game, c.word(0), c.word(1), c.word(2), c.word(3), c.word(4), c.modifiers);
}

template<auto fn> Result draw(Call& c) {
    c.arity(0);
    return (c.game.sim.*fn)();
}

constexpr Side B = Side::black, R = Side::red;
struct Entry {
    std::string_view name;
    Adapter call;
};

constexpr Entry registry[] = {
    // Random streams
    {"SetSRandSeed", [](Call& c) -> Result {
        c.arity(1);
        c.game.sim.seed(c.word(0));
        return {};
    }},
    {"GetSRandSeed", [](Call& c) -> Result {
        c.arity(0);
        return u32(c.game.sim.state());
    }},
    {"SetRRandSeed", plain<set_runtime_seed>},
    {"GetRRandSeed", [](Call& c) -> Result {
        c.arity(0);
        if (!c.platform_count) throw Fault("missing bios_tick_count");
        return get_runtime_seed(*c.platform_count);
    }},
    {"SeedSRand", [](Call& c) -> Result {
        c.arity(0);
        seed_sim(c.game);
        return {};
    }},
    {"SeedRRand", [](Call& c) -> Result {
        c.arity(0);
        seed_runtime(c.game);
        return {};
    }},
    {"SRand1", [](Call& c) -> Result {
        c.arity(1);
        return c.game.sim.below(argument<u16>(c, 0));
    }},
    {"SRand2", draw<&SimRng::rand2>},
    {"SRand4", draw<&SimRng::rand4>},
    {"SRand8", draw<&SimRng::rand8>},
    {"SRand16", draw<&SimRng::rand16>},
    {"SRand32", draw<&SimRng::rand32>},
    {"SRand64", draw<&SimRng::rand64>},
    {"SRand128", draw<&SimRng::rand128>},
    {"SRand256", draw<&SimRng::rand256>},
    {"SGIRand", [](Call& c) -> Result { c.arity(1); return c.game.sim.max_of_two(c.word(0)); }},
    {"SGRand", [](Call& c) -> Result { c.arity(1); return c.game.sim.min_of_two(c.word(0)); }},
    {"SGSRand", [](Call& c) -> Result { c.arity(1); return c.game.sim.signed_min_of_two(c.word(0)); }},
    {"RRand", [](Call& c) -> Result { c.arity(1); return c.game.runtime.below(c.word(0)); }},

    // World, yard and creatures
    {"InitSimVars", game<init_sim_vars>},
    {"InitSimYard", game<init_sim_yard>},
    {"ClrArrays", game<clear_arrays>},
    {"RandYard", game<rand_yard>},
    {"RandWorld", game<rand_world>},
    {"MakeBlkQueen", sided<make_queen, B>},
    {"MakeRedQueen", sided<make_queen, R>},
    {"PlaceBlackQueen", game<place_black_queen>},
    {"PlaceRedQueen", game<place_red_queen>},
    {"InitYelloAnt", game<init_yellow_ant>},
    {"fracSIN", game<frac_sin>},
    {"fracCOS", game<frac_cos>},
    {"AddFood", game<add_food>},
    {"InitSpider", game<init_spider>},
    {"InitAntLions", game<init_ant_lions>},
    {"AddRandAntLion", game<add_rand_ant_lion>},
    {"AddAntLion", game<add_ant_lion>},
    {"InitPillar", game<init_pillar>},
    {"InitSow", game<init_sow>},

    // Map patches
    {"FillMap", game<fill_map>},
    {"FillMapLegs", game<fill_map_legs>},
    {"TileFrame1", game<tile_frame1>},
    {"TileFrame2", game<tile_frame2>},
    {"MakeKnob", game<make_knob>},
    {"MakePenny", game<make_penny>},
    {"MakeClip", game<make_clip>},
    {"MakePlugV", game<make_plug_v>},
    {"MakePlugH", game<make_plug_h>},
    {"MakeOutletV", game<make_outlet_v>},
    {"MakeOutletH", game<make_outlet_h>},
    {"MakeSink", game<make_sink>},
    {"MakeKitchenWall", game<make_kitchen_wall>},
    {"MakeLint2", game<make_lint>},
    {"CarpetFloorR", game<carpet_floor_r>},
    {"CarpetFloorL", game<carpet_floor_l>},
    {"FloorTiles", game<floor_tiles>},
    {"AddRock3", game<add_rock3>},
    {"AddRock5", game<add_rock5>},
    {"AddRocks", game<add_rocks>},
    {"MakeHousePatch", game<make_house_patch>},
    {"MakeYardPatch", game<make_yard_patch>},
    {"MakeMap", game<make_map>},

    // Ant lists
    {"BuildAntListA", game<build_surface_list>},
    {"ClearListB", nest<clear_nest_list, B>},
    {"ClearListR", nest<clear_nest_list, R>},
    {"AddAntToBList", nest<add_nest_ant, B>},
    {"AddAntToRList", nest<add_nest_ant, R>},
    {"AddAntToAList", game<add_surface_ant>},
    {"CountAnts", game<count_ants>},
    {"CompactListA", game<compact_surface_list>},
    {"CompactListB", nest<compact_nest_list, B>},
    {"CompactListR", nest<compact_nest_list, R>},
    {"RemoveFromAList", game<remove_surface_ant>},
    {"FindInAList", game<find_surface_ant>},
    {"FindInBList", nest<find_nest_ant, B>},
    {"FindInRList", nest<find_nest_ant, R>},
    {"DrownBList", nest<drown_nest_list, B>},
    {"DrownRList", nest<drown_nest_list, R>},
    {"ExitHole", game<exit_hole>},
    {"GetFromAlist", game<get_from_surface_list>},

    // Digging
    {"CanBeHouseHole", plain<can_be_house_hole>},
    {"HoleBorder", game<hole_border>},
    {"RIsItDirt", plain<smoothing_solid>},
    {"SmoothEdgesR", with_nest<smooth_edges, R>},
    {"SmoothEdgesB", with_nest<smooth_edges, B>},
    {"FixExitMapR", with_nest<fix_exit_map, R>},
    {"FixExitMapB", with_nest<fix_exit_map, B>},
    {"DigTileB", sided<dig_tile, B>},
    {"DigTileR", sided<dig_tile, R>},
    {"DigTileThemB", sided<dig_tile_them, B>},
    {"DigTileThemR", sided<dig_tile_them, R>},
    {"MakeNewHoleB", sided<make_new_hole, B>},
    {"MakeNewHoleR", sided<make_new_hole, R>},
    {"DigMyTile", game<dig_my_tile>},
    {"DigOutRNest", sided<dig_out_nest, R>},
    {"DigOutBNest", sided<dig_out_nest, B>},
    {"DigMyNewHole", game<dig_my_new_hole>},
    {"CreateNewHole", game<create_new_hole>},
    {"FloodNestB", game<flood_black_nest>},

    // Food, water and counts
    {"DoWater", game<do_water>},
    {"PlaceDrop", game<place_drop>},
    {"InitWater", game<init_water>},
    {"AddWater", game<add_water>},
    {"DropWater", game<drop_water>},
    {"PickupFoodA", game<pickup_surface_food>},
    {"DropFoodA", game<drop_surface_food>},
    {"FoodFall", game<food_fall>},
    {"PickupFoodB", [](Call& c) { return invoke(c, pickup_nest_food, c.game, c.game.black); }},
    {"PickupFoodR", [](Call& c) { return invoke(c, pickup_nest_food, c.game, c.game.red); }},
    {"PlaceEggB", sided<place_egg, B>},
    {"PlaceEggR", sided<place_egg, R>},
    {"GetDir", plain<get_dir>},
    {"GetDis", plain<get_dis>},
    {"InNestBounds", plain<in_nest_bounds>},
    {"GetExitDirB", with_nest<get_exit_dir, B>},
    {"GetExitDirR", with_nest<get_exit_dir, R>},
    {"GetEnterDirB", with_nest<get_enter_dir, B>},
    {"GetEnterDirR", with_nest<get_enter_dir, R>},
    {"FullCount", action<full_count>},
    {"CountUpdate", action<count_update>},

    // Pheromones
    {"FillHolesBN", [](Call& c) { return invoke(c, fill_holes, c.game, c.game.black); }},
    {"FillHolesRN", [](Call& c) { return invoke(c, fill_holes, c.game, c.game.red); }},
    {"ColonySmellBN", [](Call& c) { return invoke(c, decay_home_scent, c.game.black); }},
    {"ColonySmellRN", [](Call& c) { return invoke(c, decay_home_scent, c.game.red); }},
    {"ColonySmellBT", game<decay_black_trail>},
    {"ColonySmellRT", game<decay_red_trail>},
    {"SmoothAlarm", game<smooth_alarm>},
    {"AlarmHere", game<alarm_here>},
    {"AlarmHere2", game<alarm_here2>},
    {"JamScentBN", [](Call& c) { return invoke(c, jam_scent, c.game.black.home_scent); }},
    {"JamScentRN", [](Call& c) { return invoke(c, jam_scent, c.game.red.home_scent); }},
    {"JamScentBT", [](Call& c) { return invoke(c, jam_scent, c.game.black.trail_scent); }},
    {"JamScentRT", [](Call& c) { return invoke(c, jam_scent, c.game.red.trail_scent); }},
    {"DecTSmell", game<dec_trail>},
    {"GetSmellT", game<get_smell_t>},

    // Life, tiles and player actions
    {"IsValidA", plain<valid_surface>},
    {"IsValidB", plain<valid_nest>},
    {"IsValidLocation", plain<valid_location>},
    {"GetMap", game<get_map>},
    {"GetLife", game<get_life>},
    {"SetMap", game<set_map>},
    {"IsYellowAnt", plain<is_yellow_ant>},
    {"IsClearTile", game<is_clear_tile>},
    {"IsClear3x3", game<is_clear_3x3>},
    {"IsItDirt", plain<is_dirt>},
    {"IsThisGrass", plain<is_this_grass>},
    {"IsItDigable", game<is_diggable>},
    {"SetLife", game<set_life>},
    {"SetQueenTail", game<set_queen_tail>},
    {"SetMyLife", game<set_player_life>},
    {"SetMyHealth", game<set_player_health>},
    {"GetAntIndex", game<get_ant_index>},
    {"SetAntIndex", game<set_ant_index>},
    {"FindLifeIndex", game<find_life_index>},
    {"FindAntIndex", game<find_ant_index>},
    {"AddAntToList", game<add_ant_to_list>},
    {"IsThisEgg", plain<is_this_egg>},
    {"IsThisPebble", plain<is_this_pebble>},
    {"IsItNFood", plain<is_nest_food>},
    {"IsItFood", game<is_surface_food>},
    {"IsItHole", game<is_surface_hole>},
    {"ClearLife", game<clear_life>},
    {"ClearMyLife", game<clear_player_life>},
    {"MoveMyLife", game<move_player_life>},
    {"TargetAnt", game<target_ant>},
    {"EndTargetMode", game<end_target_mode>},
    {"StartLifeTransfer", game<start_life_transfer>},
    {"EndLifeTransferMode", game<end_life_transfer_mode>},
    {"ExchangeLives", [](Call& c) -> Result {
        c.arity(3);
        ActionInput input{c.modifiers, {}};
        exchange_lives(c.game, c.word(0), c.word(1), c.word(2), input);
        return {};
    }},
    {"DoLifeExchange", [](Call& c) -> Result {
        c.arity(3);
        return do_life_exchange(c.game, c.word(0), c.word(1), c.word(2), c.modifiers);
    }},
    {"DropMyEgg", drop<drop_player_egg>},
    {"PickupMyRock", game<pickup_player_rock>},
    {"FindEggAt", game<find_egg_at>},
    {"FindLifeAt", game<find_life_at>},
    {"EatMyFood", [](Call& c) -> Result {
        c.arity(1);
        ActionInput input{c.modifiers, {}};
        eat_player_food(c.game, c.word(0), input);
        return {};
    }},
    {"PickupMyEgg", game<pickup_player_egg>},
    {"TileCanBeMovedOn", game<tile_can_be_moved_on>},
    {"IsNotBarrier", game<is_not_barrier>},
    {"IsNotObstacle", game<is_not_obstacle>},
    {"IsItYellow", game<is_player_at>},
    {"IsLessThanHole", game<is_less_than_hole>},
    {"IsSamePlane", game<is_same_plane>},
    {"IsThisFood", game<is_this_food>},
    {"IsItFoodAt", game<is_food_at>},
    {"DropMyFood", drop<drop_player_food>},
    {"DropPebble", game<drop_pebble>},
    {"DropMyRock", drop<drop_player_rock>},
    {"PickupMyFood", game<pickup_player_food>},
    {"DropMyObject", drop<drop_player_object>},
    {"PickupMyObject", game<pickup_player_object>},
    {"IsLiftable", game<is_liftable>},
    {"TryMyDropOrLift", [](Call& c) -> Result {
        c.arity(3);
        ActionInput input{c.modifiers, {}};
        return try_player_drop_or_lift(c.game, c.word(0), c.word(1), c.word(2), input);
    }},
    {"IsItAHole", game<is_hole_at>},
    {"EnterNest", [](Call& c) -> Result {
        EditInput edit{};
        return invoke(c, enter_nest, c.game, edit);
    }},
};

}  // namespace

i16 Call::word(std::size_t i) {
    return argument<i16>(*this, i);
}

Adapter lookup(std::string_view function) {
    for (auto& entry : registry)
        if (entry.name == function) return entry.call;
    return nullptr;
}

}  // namespace simant::oracle
