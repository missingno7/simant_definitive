// Persistent peer of sim_compare.py. Frames contain inputs only. The state line
// is hex in binding order, low byte first, independent of host integer layout.
#include <array>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "simant/ant_lists.hpp"
#include "simant/binding.hpp"
#include "simant/black_nest.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/pheromones.hpp"
#include "simant/random.hpp"
#include "simant/red_nest.hpp"
#include "simant/strategy.hpp"
#include "simant/surface_ants.hpp"
#include "simant/world_generation.hpp"
#include "simant/yellow_ant.hpp"
#include "simant/yellow_commands.hpp"

using namespace simant;

// GNU ld --wrap guards for the oracle executable only. No replacement results.
// The core archive keeps the original undefined references for the owners.
extern "C" i16 GUARD_IS_SURFACE_FOOD(const Game&, i16) {
    throw Fault("test reached unimplemented IsItFood");
}
extern "C" i16 GUARD_IS_SURFACE_HOLE(const Game&, i16, i16) {
    throw Fault("test reached unimplemented IsItHole");
}
extern "C" void GUARD_ENTER_NEST(Game&) {
    throw Fault("test reached unimplemented EnterNest");
}

// Nest-only doubles, mirrored by sim_compare.py. Check the sequence and all
// argument words as well as the final state, even for calls returning void.
static std::ostringstream calls;

static void record(const char* name, std::initializer_list<i16> args) {
    calls << ' ' << name;
    for (auto arg : args) calls << ',' << u16(arg).raw();
}

namespace simant {
i16 get_winner(Game&, i16 a, i16 b) {
    record("GetWinner", {a, b});
    return b;
}
i16 rand_turn(Game&, i16 dir) {
    record("RandTurn", {dir});
    return dir;
}
i16 get_new_mode(Game&, i16 caste, i16 type) {
    record("GetNewMode", {caste, type});
    return caste;
}
i16 get_new_mode_b(Game&, i16 caste) {
    record("GetNewModeB", {caste});
    return caste;
}
i16 get_new_mode_r(Game&, i16 caste) {
    record("GetNewModeR", {caste});
    return caste;
}
void yellow_fight(Game&, i16 list, i16 index) { record("YellowFight", {list, index}); }
void do_troph(Game&, i16 x, i16 y, i16 index) { record("DoTroph", {x, y, index}); }
}  // namespace simant

static int width(ElementType t) { return 1 << (static_cast<int>(t) / 2); }

static void dump(const Game& g) {
    std::string bytes;
    constexpr char digits[] = "0123456789abcdef";
    for (const auto& b : bindings()) {
        for (std::size_t i = 0; i < b.count; ++i) {
            auto v = static_cast<std::uint32_t>(b.get(g, i));
            for (int j = 0; j < width(b.type); ++j, v >>= 8) {
                bytes += digits[(v >> 4) & 15];
                bytes += digits[v & 15];
            }
        }
    }
    std::cout << bytes << std::endl;
}

static void load(Game& g, const std::string& bytes) {
    std::size_t pos = 0;
    auto digit = [&]() -> unsigned {
        char c = bytes.at(pos++);
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        throw Fault("invalid state byte");
    };
    for (const auto& b : bindings()) {
        for (std::size_t i = 0; i < b.count; ++i) {
            std::uint32_t v = 0;
            for (int j = 0; j < width(b.type); ++j) {
                unsigned high = digit();
                v |= (high * 16 + digit()) << (8 * j);
            }
            b.set(g, i, v);
        }
    }
    if (pos != bytes.size()) throw Fault("trailing state bytes");
}

static void call(Game& g, const std::string& fn, const std::vector<i16>& args,
                 const ActionInput& input) {
    auto a = [&](std::size_t i) { return args.at(i); };
    auto& black = g.black.nest;
    auto& red = g.red.nest;
    const auto& [keys, edit, tick, sample] = input;
    i16 x = -123, y = -124, type = -125, mode = -126, status = -127;
    if (fn == "GetAntIndex") {
        auto result = get_ant_index(g, a(0), a(1), x, y, type, mode, status);
        std::cout << result.raw() << ' ' << x.raw() << ' ' << y.raw() << ' ' << type.raw()
                  << ' ' << mode.raw() << ' ' << status.raw();
    } else if (fn == "FindEggAt" || fn == "FindLifeAt") {
        auto find = fn == "FindEggAt" ? find_egg_at : find_life_at;
        auto result = find(g, x, a(0), a(1), a(2));
        std::cout << result.raw() << ' ' << x.raw();
    } else if (fn == "CompactListA") compact_surface_list(g);
    else if (fn == "CompactListB") compact_nest_list(black);
    else if (fn == "CompactListR") compact_nest_list(red);
    else if (fn == "RemoveFromAList") remove_surface_ant(g, a(0));
    else if (fn == "FindInAList") std::cout << find_surface_ant(g, a(0), a(1)).raw();
    else if (fn == "FindInBList") std::cout << find_nest_ant(black, a(0), a(1), a(2)).raw();
    else if (fn == "FindInRList") std::cout << find_nest_ant(red, a(0), a(1), a(2)).raw();
    else if (fn == "DrownBList") drown_nest_list(black, a(0));
    else if (fn == "DrownRList") drown_nest_list(red, a(0));
    else if (fn == "ExitHole") std::cout << exit_hole(g, a(0), a(1), a(2), a(3), a(4)).raw();
    else if (fn == "AddAntToAList") add_surface_ant(g, a(0), a(1), a(2), a(3), a(4));
    else if (fn == "GetFromAlist") std::cout << get_from_surface_list(g, a(0)).raw();
    else if (fn == "DigMyNewHole") std::cout << dig_my_new_hole(g, a(0), a(1)).raw();
    else if (fn == "CreateNewHole") create_new_hole(g, a(0), a(1));
    else if (fn == "FloodNestB") flood_black_nest(g);
    else if (fn == "DoWater") do_water(g);
    else if (fn == "PlaceDrop") place_drop(g, a(0));
    else if (fn == "InitWater") init_water(g);
    else if (fn == "AddWater") add_water(g, a(0));
    else if (fn == "DropWater") drop_water(g, a(0));
    else if (fn == "PickupFoodA") pickup_surface_food(g, a(0), a(1));
    else if (fn == "PickupFoodB") pickup_nest_food(g, g.black, a(0), a(1));
    else if (fn == "PickupFoodR") pickup_nest_food(g, g.red, a(0), a(1));
    else if (fn == "DropFoodA") std::cout << drop_surface_food(g, a(0), a(1)).raw();
    else if (fn == "FoodFall") food_fall(g, a(0), a(1));
    else if (fn == "PlaceEggB") place_egg(g, Side::black, a(0), a(1), a(2));
    else if (fn == "PlaceEggR") place_egg(g, Side::red, a(0), a(1), a(2));
    else if (fn == "GetDir") std::cout << get_dir(a(0), a(1), a(2), a(3)).raw();
    else if (fn == "GetDis") std::cout << get_dis(a(0), a(1), a(2), a(3)).raw();
    else if (fn == "InNestBounds") std::cout << in_nest_bounds(a(0), a(1)).raw();
    else if (fn == "GetExitDirB") std::cout << get_exit_dir(g, black, a(0), a(1), a(2)).raw();
    else if (fn == "GetExitDirR") std::cout << get_exit_dir(g, red, a(0), a(1), a(2)).raw();
    else if (fn == "GetEnterDirB") std::cout << get_enter_dir(g, black, a(0), a(1), a(2)).raw();
    else if (fn == "GetEnterDirR") std::cout << get_enter_dir(g, red, a(0), a(1), a(2)).raw();
    else if (fn == "TryAntTheme") try_ant_theme(g, tick, sample);
    else if (fn == "SeedSRand") seed_sim(g, tick);
    else if (fn == "SeedRRand") seed_runtime(g, tick, sample);
    else if (fn == "FillHolesBN") fill_holes(g, g.black);
    else if (fn == "FillHolesRN") fill_holes(g, g.red);
    else if (fn == "ColonySmellBN") decay_home_scent(g.black);
    else if (fn == "ColonySmellRN") decay_home_scent(g.red);
    else if (fn == "ColonySmellBT") decay_black_trail(g);
    else if (fn == "ColonySmellRT") decay_red_trail(g);
    else if (fn == "SmoothAlarm") smooth_alarm(g);
    else if (fn == "AlarmHere") alarm_here(g, a(0), a(1), a(2));
    else if (fn == "AlarmHere2") alarm_here2(g, a(0), a(1), a(2));
    else if (fn == "JamScentBN") jam_scent(g.black.home_scent, a(0), a(1), a(2));
    else if (fn == "JamScentRN") jam_scent(g.red.home_scent, a(0), a(1), a(2));
    else if (fn == "JamScentBT") jam_scent(g.black.trail_scent, a(0), a(1), a(2));
    else if (fn == "JamScentRT") jam_scent(g.red.trail_scent, a(0), a(1), a(2));
    else if (fn == "DecTSmell") dec_trail(g, a(0), a(1), a(2));
    else if (fn == "GetSmellT") std::cout << get_smell_t(g, a(0), a(1), a(2), a(3)).raw();
    else if (fn == "SetAntIndex") set_ant_index(g, a(0), a(1), a(2), a(3), a(4), a(5), a(6));
    else if (fn == "FindLifeIndex")
        std::cout << find_life_index(g, a(0), a(1), a(2), a(3), a(4), a(5)).raw();
    else if (fn == "FindAntIndex") std::cout << find_ant_index(g, a(0), a(1), a(2), a(3)).raw();
    else if (fn == "AddAntToList")
        std::cout << add_ant_to_list(g, a(0), a(1), a(2), a(3), a(4), a(5)).raw();
    else if (fn == "IsThisEgg") std::cout << is_this_egg(a(0)).raw();
    else if (fn == "IsThisFood") std::cout << is_this_food(g, a(0), a(1)).raw();
    else if (fn == "IsItFoodAt") std::cout << is_food_at(g, a(0), a(1), a(2)).raw();
    else if (fn == "IsItAHole") std::cout << is_hole_at(g, a(0), a(1), a(2)).raw();
    else if (fn == "IsLiftable") std::cout << is_liftable(g, a(0), a(1), a(2)).raw();
    else if (fn == "DropPebble") drop_pebble(g, a(0), a(1), a(2));
    else if (fn == "DropMyFood")
        std::cout << drop_player_food(g, a(0), a(1), a(2), a(3), a(4), keys).raw();
    else if (fn == "DropMyRock")
        std::cout << drop_player_rock(g, a(0), a(1), a(2), a(3), a(4), keys).raw();
    else if (fn == "DropMyObject")
        std::cout << drop_player_object(g, a(0), a(1), a(2), a(3), a(4), keys).raw();
    else if (fn == "PickupMyFood") std::cout << pickup_player_food(g, a(0), a(1), a(2)).raw();
    else if (fn == "PickupMyObject") std::cout << pickup_player_object(g, a(0), a(1), a(2)).raw();
    else if (fn == "TryMyDropOrLift")
        std::cout << try_player_drop_or_lift(g, a(0), a(1), a(2), input).raw();
    else if (fn == "IsThisPebble") std::cout << is_this_pebble(a(0), a(1)).raw();
    else if (fn == "IsItNFood") std::cout << is_nest_food(a(0)).raw();
    else if (fn == "ClearLife") clear_life(g, a(0), a(1), a(2), a(3));
    else if (fn == "ClearMyLife") clear_player_life(g, a(0), a(1), a(2), a(3), a(4));
    else if (fn == "MoveMyLife") move_player_life(g, a(0), a(1), a(2), a(3), a(4));
    else if (fn == "DoEditAndMapUpdateDraw") edit_and_map_update_draw(g, edit);
    else if (fn == "GotoMyAnt") goto_my_ant(g, edit);
    else if (fn == "TargetAnt") target_ant(g);
    else if (fn == "EndTargetMode") end_target_mode(g);
    else if (fn == "StartLifeTransfer") start_life_transfer(g);
    else if (fn == "EndLifeTransferMode") end_life_transfer_mode(g);
    else if (fn == "ExchangeLives") exchange_lives(g, a(0), a(1), a(2), input);
    else if (fn == "DoLifeExchange") std::cout << do_life_exchange(g, a(0), a(1), a(2), keys).raw();
    else if (fn == "DropMyEgg")
        std::cout << drop_player_egg(g, a(0), a(1), a(2), a(3), a(4), keys).raw();
    else if (fn == "PickupMyRock") std::cout << pickup_player_rock(g, a(0), a(1), a(2)).raw();
    else if (fn == "EatMyFood") eat_player_food(g, a(0), input);
    else if (fn == "PickupMyEgg") std::cout << pickup_player_egg(g, a(0), a(1), a(2)).raw();
    else if (fn == "TileCanBeMovedOn")
        std::cout << tile_can_be_moved_on(g, a(0), a(1), a(2), a(3), a(4), a(5), a(6)).raw();
    else if (fn == "IsNotBarrier") std::cout << is_not_barrier(g, a(0)).raw();
    else if (fn == "IsNotObstacle") std::cout << is_not_obstacle(g, a(0), a(1), a(2)).raw();
    else if (fn == "IsItYellow") std::cout << is_player_at(g, a(0), a(1), a(2)).raw();
    else if (fn == "IsLessThanHole") std::cout << is_less_than_hole(g, a(0)).raw();
    else if (fn == "IsSamePlane") std::cout << is_same_plane(g, a(0)).raw();
    else if (fn == "DoAntSimB") do_ant_sim_b(g);
    else if (fn == "DoNestAntB") do_nest_ant_b(g, a(0), a(1), a(2));
    else if (fn == "RaidInB") raid_in_b(g, a(0), a(1), a(2));
    else if (fn == "RaidOutB") raid_out_b(g, a(0), a(1), a(2));
    else if (fn == "DoRestB") do_rest_b(g, a(0), a(1), a(2));
    else if (fn == "DoDrownB") do_drown_b(g, a(0), a(1), a(2));
    else if (fn == "DoRandB") do_rand_b(g, a(0), a(1), a(2), a(3));
    else if (fn == "DoRecruitN") do_recruit_n(g, a(0), a(1), a(2));
    else if (fn == "DoNestFightB") do_nest_fight_b(g, a(0), a(1));
    else if (fn == "CheckNestFightB") std::cout << check_nest_fight_b(g, a(0), a(1), a(2)).raw();
    else if (fn == "DropFoodB") std::cout << drop_food_b(g, a(0), a(1)).raw();
    else if (fn == "SimEggB") sim_egg_b(g, a(0), a(1));
    else if (fn == "SimQueenB") sim_queen_b(g, a(0), a(1), a(2), a(3));
    else if (fn == "GetBestDir") std::cout << get_best_dir(g, a(0), a(1), a(2), a(3), a(4)).raw();
    else if (fn == "QueenMoveB") std::cout << queen_move_b(g, a(0), a(1), a(2)).raw();
    else if (fn == "MakeNewTailB") make_new_tail_b(g, a(0));
    else if (fn == "KillTailB") kill_tail_b(g, a(0));
    else if (fn == "LostHeadB") std::cout << lost_head_b(g, a(0), a(1), a(2)).raw();
    else if (fn == "LostTailB") std::cout << lost_tail_b(g, a(0), a(1), a(2)).raw();
    else if (fn == "TryMoveDirB") std::cout << try_move_dir_b(g, a(0), a(1), a(2)).raw();
    else if (fn == "DoNestingB") do_nesting_b(g, a(0), a(1), a(2), a(3));
    else if (fn == "TryEatFoodB") try_eat_food_b(g, a(0), a(1));
    else if (fn == "EatFoodB") eat_food_b(g, a(0), a(1));
    else if (fn == "StealFoodB") steal_food_b(g, a(0), a(1));
    else if (fn == "DecEatB") dec_eat_b(g);
    else if (fn == "DoFoodInB") do_food_in_b(g, a(0), a(1), a(2));
    else if (fn == "DoDigInB") do_dig_in_b(g, a(0), a(1), a(2), a(3));
    else if (fn == "DoDigOutB") do_dig_out_b(g, a(0), a(1), a(2));
    else if (fn == "LeaveNestB") std::cout << leave_nest_b(g, a(0), a(1)).raw();
    else if (fn == "GetOutB") std::cout << get_out_b(g, a(0)).raw();
    else if (fn == "DoAntSimR") do_ant_sim_r(g);
    else if (fn == "DoNestAntR") do_nest_ant_r(g, a(0), a(1), a(2));
    else if (fn == "RaidInR") raid_in_r(g, a(0), a(1), a(2));
    else if (fn == "StayInR") stay_in_r(g, a(0), a(1), a(2));
    else if (fn == "RaidOutR") raid_out_r(g, a(0), a(1), a(2));
    else if (fn == "DoRestR") do_rest_r(g, a(0), a(1), a(2));
    else if (fn == "DoDrownR") do_drown_r(g, a(0), a(1), a(2));
    else if (fn == "DoRandR") do_rand_r(g, a(0), a(1), a(2), a(3));
    else if (fn == "DoNestFightR") do_nest_fight_r(g, a(0), a(1));
    else if (fn == "CheckNestFightR") std::cout << check_nest_fight_r(g, a(0), a(1), a(2)).raw();
    else if (fn == "DropFoodR") std::cout << drop_food_r(g, a(0), a(1)).raw();
    else if (fn == "SimEggR") sim_egg_r(g, a(0), a(1));
    else if (fn == "SimQueenR") sim_queen_r(g, a(0), a(1), a(2), a(3));
    else if (fn == "QueenMoveR") std::cout << queen_move_r(g, a(0), a(1), a(2)).raw();
    else if (fn == "MakeNewTailR") make_new_tail_r(g, a(0));
    else if (fn == "KillTailR") kill_tail_r(g, a(0));
    else if (fn == "LostHeadR") std::cout << lost_head_r(g, a(0), a(1), a(2)).raw();
    else if (fn == "LostTailR") std::cout << lost_tail_r(g, a(0), a(1), a(2)).raw();
    else if (fn == "TryMoveDirR") std::cout << try_move_dir_r(g, a(0), a(1), a(2)).raw();
    else if (fn == "DoNestingR") do_nesting_r(g, a(0), a(1), a(2), a(3));
    else if (fn == "TryEatFoodR") try_eat_food_r(g, a(0), a(1));
    else if (fn == "EatFoodR") eat_food_r(g, a(0), a(1));
    else if (fn == "StealFoodR") steal_food_r(g, a(0), a(1));
    else if (fn == "DecEatR") dec_eat_r(g);
    else if (fn == "DoFoodInR") do_food_in_r(g, a(0), a(1), a(2));
    else if (fn == "DoDigInR") do_dig_in_r(g, a(0), a(1), a(2), a(3));
    else if (fn == "DoDigOutR") do_dig_out_r(g, a(0), a(1), a(2));
    else if (fn == "GetOutR") std::cout << get_out_r(g, a(0)).raw();
    else if (fn == "FightBalloons")
        report_balloon(g.view, g.view.balloons.fight, a(0), a(1), a(2));
    else if (fn == "RestBalloons")
        report_balloon(g.view, g.view.balloons.rest, a(0), a(1), a(2));
    else if (fn == "QueenBalloons")
        report_balloon(g.view, g.view.balloons.queen, a(0), a(1), a(2));
    else if (fn == "EggBalloons")
        report_balloon(g.view, g.view.balloons.egg, a(0), a(1), a(2));
    else throw Fault("unknown simulation function " + fn);
    std::cout << " |" << calls.str() << '\n';
    calls.str("");
}

int main() try {
    std::ios::sync_with_stdio(false);
    for (const auto& b : bindings())
        std::cout << b.name << ' ' << static_cast<int>(b.type) << ' ' << b.count << '\n';
    std::cout << "-" << std::endl;
    std::string line, bytes;
    std::array<int, 7> lengths;
    if (!std::getline(std::cin, line)) throw Fault("missing list metadata");
    std::istringstream sizes(line);
    for (auto& length : lengths)
        if (!(sizes >> length)) throw Fault("missing list length");
    while (std::getline(std::cin, line)) {
        Game g;
        auto& b = g.view.balloons;
        std::size_t next = 0;
        for (auto* list : {&g.view.prompts, &b.spider.messages, &b.black.messages, &b.red.messages,
                           &b.eggs.messages, &b.queens.messages, &b.resting.messages}) {
            list->length = i16::wrap(lengths.at(next++));
        }
        std::istringstream in(line);
        std::string name;
        in >> name;
        if (name == "world") {
            int seed, v;
            in >> seed;
            for (auto& sample : g.sine) {
                if (!(in >> v)) throw Fault("missing sine sample");
                sample = i16::wrap(v);
            }
            g.type = game_type::quick;
            g.just_transferred = 1;
            g.runtime = RuntimeRng(424242);
            rand_world(g, u16::wrap(seed), 1, 1, 11, 8);
        } else {
            int keys, v, open;
            std::int64_t tick, sample;
            if (!(in >> keys >> tick >> sample >> open)) throw Fault("missing command inputs");
            std::array<i32, 32> ticks;
            for (std::size_t i = 0; i < ticks.size(); ++i)
                ticks[i] = i32::wrap(tick) + i32::wrap(i);
            std::vector<i16> args;
            while (in >> v) args.push_back(i16::wrap(v));
            if (!std::getline(std::cin, bytes)) throw Fault("missing initial state");
            load(g, bytes);
            call(g, name, args, {u8::wrap(keys), {open != 0, ticks}, i32::wrap(tick),
                                 i32::wrap(sample)});
        }
        dump(g);
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
