#include "registry.hpp"

#include <tuple>
#include <type_traits>
#include <utility>

#include "simant/ant_lists.hpp"
#include "simant/black_nest.hpp"
#include "simant/creatures.hpp"
#include "simant/digging.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/map_patches.hpp"
#include "simant/pheromones.hpp"
#include "simant/random.hpp"
#include "simant/red_nest.hpp"
#include "simant/spider.hpp"
#include "simant/strategy.hpp"
#include "simant/surface_ants.hpp"
#include "simant/world_generation.hpp"
#include "simant/presentation.hpp"
#include "simant/yard.hpp"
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

// Game, colony or side come first. ActionInput, when needed, comes last.
// The parameters in between give the exact positional input types,
// including writable reference homes.
template<bool WithAction = false, class R, class... A, class... Prefix>
Result invoke(Call& c, R (*fn)(A...), Prefix&&... prefix) {
    constexpr auto count = sizeof...(A) - sizeof...(Prefix) - (WithAction ? 1 : 0);
    c.arity(count);
    auto run = [&]<std::size_t... I>(std::index_sequence<I...>) -> R {
        auto call = [&](auto&... suffix) -> R {
            return fn(prefix..., argument<std::tuple_element_t<sizeof...(Prefix) + I,
                                                              std::tuple<A...>>>(c, I)..., suffix...);
        };
        if constexpr (WithAction) {
            ActionInput input{c.modifiers, {}};
            return call(input);
        } else return call();
    };
    if constexpr (std::is_void_v<R>) {
        run(std::make_index_sequence<count>{});
        return {};
    } else return run(std::make_index_sequence<count>{});
}

template<auto fn> Result game(Call& c) { return invoke(c, fn, c.game); }
template<auto fn> Result action(Call& c) { return invoke<true>(c, fn, c.game); }
template<auto fn> Result edit(Call& c) {
    EditInput input{};
    return invoke(c, fn, c.game, input);
}
template<auto fn> Result yard(Call& c) {
    ActionInput action_input{c.modifiers, {}};
    YardInput input{action_input};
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
    {"AddBlackAnts", game<add_black_ants>},
    {"AddRedAnts", game<add_red_ants>},
    {"GrabMap", game<grab_map>},
    {"GenerateTutorial", action<generate_tutorial>},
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
    {"ClearListB", with_nest<clear_nest_list, B>},
    {"ClearListR", with_nest<clear_nest_list, R>},
    {"AddAntToBList", with_nest<add_nest_ant, B>},
    {"AddAntToRList", with_nest<add_nest_ant, R>},
    {"AddAntToAList", game<add_surface_ant>},
    {"CountAnts", game<count_ants>},
    {"CompactListA", game<compact_surface_list>},
    {"CompactListB", with_nest<compact_nest_list, B>},
    {"CompactListR", with_nest<compact_nest_list, R>},
    {"RemoveFromAList", game<remove_surface_ant>},
    {"FindInAList", game<find_surface_ant>},
    {"FindInBList", nest<find_nest_ant, B>},
    {"FindInRList", nest<find_nest_ant, R>},
    {"DrownBList", with_nest<drown_nest_list, B>},
    {"DrownRList", with_nest<drown_nest_list, R>},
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
    {"JamScentBN", [](Call& c) { return invoke(c, jam_scent, c.game, Scent::black_home); }},
    {"JamScentRN", [](Call& c) { return invoke(c, jam_scent, c.game, Scent::red_home); }},
    {"JamScentBT", [](Call& c) { return invoke(c, jam_scent, c.game, Scent::black_trail); }},
    {"JamScentRT", [](Call& c) { return invoke(c, jam_scent, c.game, Scent::red_trail); }},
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
    {"ExchangeLives", action<exchange_lives>},
    {"DoLifeExchange", [](Call& c) -> Result {
        c.arity(3);
        return do_life_exchange(c.game, c.word(0), c.word(1), c.word(2), c.modifiers);
    }},
    {"DropMyEgg", drop<drop_player_egg>},
    {"PickupMyRock", game<pickup_player_rock>},
    {"FindEggAt", game<find_egg_at>},
    {"FindLifeAt", game<find_life_at>},
    {"EatMyFood", action<eat_player_food>},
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
    {"TryMyDropOrLift", action<try_player_drop_or_lift>},
    {"IsItAHole", game<is_hole_at>},
    {"EnterNest", edit<enter_nest>},

    // Surface ants
    {"DoAntSim", [](Call& c) -> Result {
        c.arity(0);
        ActionInput input{c.modifiers, {}};
        YardInput yard_input{input};
        do_ant_sim(c.game, yard_input);
        return {};
    }},
    {"DoSmells", action<do_smells>},
    {"ClrModePop", game<clear_mode_pop>},
    {"TallyModePop", game<tally_mode_pop>},
    {"FeedAnts", game<feed_ants>},
    {"DoAntSimA", action<do_ant_sim_a>},
    {"SimEggA", game<sim_egg_a>},
    {"SimQueenA", game<sim_queen_a>},
    {"LostHeadA", game<lost_head_a>},
    {"DoRestAnt", game<do_rest_ant>},
    {"DoRepoLoit", action<do_repo_loit>},
    {"DoRepoExit", action<do_repo_exit>},
    {"DoRepoFly", game<do_repo_fly>},
    {"DoDefendNest", action<do_defend_nest>},
    {"DoRandAntA", action<do_rand_ant_a>},
    {"DoRandAntAA", action<do_rand_ant_aa>},
    {"DoDigOutAntA", game<do_dig_out_ant_a>},
    {"DoToNestAnt", action<do_to_nest_ant>},
    {"DoToAlarm", action<do_to_alarm>},
    {"DoReturnFoodAnt", game<do_return_food_ant>},
    {"DoForageAnt", action<do_forage_ant>},
    {"DoRecruitAnt", action<do_recruit_ant>},
    {"GoInNest", game<go_in_nest>},
    {"StartFightA", game<start_fight_a>},
    {"GetWinner", game<get_winner>},
    {"DoFightA", game<do_fight_a>},
    {"DeadAntHere", game<dead_ant_here>},
    {"RandTurn", game<rand_turn>},
    {"DoAttackAnt", action<do_attack_ant>},

    // Black nest
    {"DoAntSimB", action<do_ant_sim_b>},
    {"DoNestAntB", action<do_nest_ant_b>},
    {"RaidInB", action<raid_in_b>},
    {"RaidOutB", action<raid_out_b>},
    {"DoRestB", action<do_rest_b>},
    {"DoDrownB", game<do_drown_b>},
    {"DoRandB", action<do_rand_b>},
    {"DoRecruitN", action<do_recruit_n>},
    {"DoNestFightB", game<do_nest_fight_b>},
    {"CheckNestFightB", action<check_nest_fight_b>},
    {"DropFoodB", game<drop_food_b>},
    {"SimEggB", game<sim_egg_b>},
    {"SimQueenB", action<sim_queen_b>},
    {"GetBestDir", game<get_best_dir>},
    {"QueenMoveB", action<queen_move_b>},
    {"MakeNewTailB", game<make_new_tail_b>},
    {"KillTailB", game<kill_tail_b>},
    {"LostHeadB", game<lost_head_b>},
    {"LostTailB", game<lost_tail_b>},
    {"TryMoveDirB", action<try_move_dir_b>},
    {"DoNestingB", action<do_nesting_b>},
    {"TryEatFoodB", game<try_eat_food_b>},
    {"EatFoodB", game<eat_food_b>},
    {"StealFoodB", game<steal_food_b>},
    {"DecEatB", game<dec_eat_b>},
    {"DoFoodInB", action<do_food_in_b>},
    {"DoDigInB", action<do_dig_in_b>},
    {"DoDigOutB", action<do_dig_out_b>},
    {"LeaveNestB", game<leave_nest_b>},
    {"GetOutB", action<get_out_b>},

    // Red nest
    {"DoAntSimR", action<do_ant_sim_r>},
    {"DoNestAntR", action<do_nest_ant_r>},
    {"RaidInR", game<raid_in_r>},
    {"StayInR", game<stay_in_r>},
    {"RaidOutR", game<raid_out_r>},
    {"DoRestR", action<do_rest_r>},
    {"DoDrownR", game<do_drown_r>},
    {"DoRandR", action<do_rand_r>},
    {"DoNestFightR", game<do_nest_fight_r>},
    {"CheckNestFightR", action<check_nest_fight_r>},
    {"DropFoodR", game<drop_food_r>},
    {"SimEggR", game<sim_egg_r>},
    {"SimQueenR", game<sim_queen_r>},
    {"QueenMoveR", game<queen_move_r>},
    {"MakeNewTailR", game<make_new_tail_r>},
    {"KillTailR", game<kill_tail_r>},
    {"LostHeadR", game<lost_head_r>},
    {"LostTailR", game<lost_tail_r>},
    {"TryMoveDirR", game<try_move_dir_r>},
    {"DoNestingR", game<do_nesting_r>},
    {"TryEatFoodR", game<try_eat_food_r>},
    {"EatFoodR", game<eat_food_r>},
    {"StealFoodR", game<steal_food_r>},
    {"DecEatR", game<dec_eat_r>},
    {"DoFoodInR", action<do_food_in_r>},
    {"DoDigInR", action<do_dig_in_r>},
    {"DoDigOutR", action<do_dig_out_r>},
    {"GetOutR", game<get_out_r>},

    // Strategy
    {"GetStrategy", edit<get_strategy>},
    {"GstrB", game<gstr_b>},
    {"SetCasteProd", game<set_caste_prod>},
    {"SetModeProd", game<set_mode_prod>},
    {"GstrR", edit<gstr_r>},
    {"StartAttack", edit<start_attack>},
    {"ForceModeA", game<force_mode_a>},
    {"ForceModeB", game<force_mode_b>},
    {"Recruit", game<recruit>},
    {"UnRecruit", game<unrecruit>},
    {"RecruitRed", game<recruit_red>},
    {"UnRecruitRed", game<unrecruit_red>},
    {"GetNewMode", game<get_new_mode>},
    {"GetNewModeB", game<get_new_mode_b>},
    {"GetNewModeR", game<get_new_mode_r>},
    {"GetForageDir", game<get_forage_dir>},
    {"GetNestDir", game<get_nest_dir>},
    {"GetAlarmDir", game<get_alarm_dir>},
    {"GetRandDir", game<get_rand_dir>},
    {"GetDefendDir", game<get_defend_dir>},
    {"GetRedDefendDir", game<get_red_defend_dir>},
    {"Bounce", game<bounce>},

    // Yard
    {"DoSimYard", yard<do_sim_yard>},
    {"SimRain", yard<sim_rain>},
    {"SimKidOutside", yard<sim_kid_outside>},
    {"GetMowDir", yard<get_mow_dir>},
    {"NotMowed", game<not_mowed>},
    {"IsValidYard", plain<is_valid_yard>},
    {"InitGrassMap", game<init_grass_map>},
    {"SimKidInside", yard<sim_kid_inside>},
    {"SimBird", game<sim_bird>},
    {"SimCat", yard<sim_cat>},
    {"SimDog", yard<sim_dog>},
    {"FollowBoyDir", yard<follow_boy_dir>},
    {"FollowCatDir", game<follow_cat_dir>},
    {"MakeBark", yard<make_bark>},
    {"FootFall", action<foot_fall>},
    {"MowerFall", action<mower_fall>},
    {"MaintainSwarm", game<maintain_swarm>},
    {"SimColonies", [](Call& c) -> Result {
        c.arity(0);
        sim_colonies(c.game);
        return {};
    }},
    {"GetNearbyPatches", game<get_nearby_patches>},
    {"Reproduce", game<reproduce>},
    {"StartMigrate", game<start_migrate>},
    {"EndMigrate", game<end_migrate>},

    // Yard creatures
    {"DoSow", game<do_sow>},
    {"DoAntLions", action<do_ant_lions>},
    {"SetAntLion", game<set_ant_lion>},
    {"FindInLionList", game<find_in_lion_list>},
    {"KillAntLion", game<kill_ant_lion>},
    {"DoPillar", game<do_pillar>},
    {"StorePillarMap", game<store_pillar_map>},
    {"ReplacePillarMap", game<replace_pillar_map>},
    {"MakeAPill", game<make_a_pill>},
    {"PlacePillTile", game<place_pill_tile>},
    {"PillGetLife", game<pill_get_life>},
    {"IsPillDead", game<is_pill_dead>},
    {"MakePillFood", game<make_pill_food>},
    {"PillFoodTile", game<pill_food_tile>},

    // Spider
    {"MoveSpider", action<move_spider>},
    {"ScanForAnts", game<scan_for_ants>},
    {"KillSpider", game<kill_spider>},
    {"SFoundAnt", game<spider_found_ant>},
    {"SpiderScan", action<spider_scan>},
    {"SGetDis", plain<spider_distance>},

    // Yellow ant
    {"DoAntMoveY", action<do_ant_move_y>},
    {"DoAntSimY", action<do_ant_sim_y>},
    {"ExitNest", edit<exit_nest>},
    {"GetMyDis", game<get_my_dis>},
    {"GetMyBestDirs", game<get_my_best_dirs>},
    {"GetMyRandDirs", game<get_my_rand_dirs>},
    {"CheckMyBestDirs", game<check_my_best_dirs>},
    {"GetMyNextRandDirs", game<get_my_next_rand_dirs>},
    {"GetMyInitialRandDir", game<get_my_initial_rand_dir>},
    {"GetMyBestDir", game<get_my_best_dir>},
    {"GetMyDir", game<get_my_dir>},
    {"YellowFight", action<yellow_fight>},

    // Player commands
    {"YellowDeath", action<yellow_death>},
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
