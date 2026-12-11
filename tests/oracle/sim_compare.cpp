// Persistent peer of sim_compare.py. Frames contain inputs only. The state line
// is hex in binding order, low byte first, independent of host integer layout.
#include <array>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "simant/ant_lists.hpp"
#include "simant/binding.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/life_tiles.hpp"
#include "simant/pheromones.hpp"
#include "simant/random.hpp"
#include "simant/world_generation.hpp"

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
    else throw Fault("unknown simulation function " + fn);
    std::cout << '\n';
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
