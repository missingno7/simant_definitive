#include "check.hpp"
#include "simant/binding.hpp"
#include "simant/game.hpp"
#include "simant/oracle/json.hpp"
#include "simant/oracle/snapshot.hpp"

using namespace simant;
using namespace simant::oracle;

int main() {
    Game g;
    g.black.nest.ants.end = 4;
    auto& ants = g.black.nest.ants;
    ants.type[1] = 9;
    ants.mode[1] = 1;
    ants.status[1] = 19;
    ants.type[2] = 0x92;
    ants.mode[2] = 10;
    ants.status[2] = 0x13;
    ants.type[3] = 7;
    g.yard.red[2][0] = 97;
    g.black.swarm_x[0] = 255;
    g.red.last_egg[1] = -12;
    g.controls.effects = 0;
    g.controls.music = 1;
    g.controls.silly = 1;
    binding("YellowDied").set(g, 0, 3);
    binding("software_tick").set(g, 0, 0xffffffff);
    binding("bios_tick").set(g, 0, 5);
    auto row = parse(snapshot(g, 8), "snapshot");
    CHECK(row.at("tick").integer() == 8 && row.at("phase").str() == "after_step");
    CHECK(row.at("clocks").at("software_tick").integer() == 4294967295LL);
    CHECK(row.at("clocks").at("bios_tick").integer() == 5);
    CHECK(row.at("player").at("died").integer() == 3);
    CHECK(row.at("options").at("sound_effects").integer() == 0);
    CHECK(row.at("options").at("music").integer() == 1);
    CHECK(row.at("options").at("silly_sounds").integer() == 1);
    CHECK(row.at("yard").at("red_populations").array()[2].array()[0].integer() == 97);
    CHECK(row.at("yard").at("swarm").at("black").at("x").array()[0].integer() == -1);
    CHECK(row.at("colonies").at("red").at("queen_and_eggs").at("last_egg_tile").array()[1].integer() == -12);
    const auto& slots = row.at("ants").at("black_nest").array();
    CHECK(slots.size() == 4 && slots[0].null());
    CHECK(slots[1].at("scratch").at("nesting_phase").integer() == 2);
    CHECK(slots[1].at("scratch").at("carried_egg_age").integer() == 3);
    CHECK(slots[2].at("direction").null() && slots[2].at("fight_frame").integer() == 2);
    CHECK(slots[2].at("scratch").at("winner").at("direction").str() == "SE");
    CHECK(slots[3].at("direction").null() && slots[3].at("egg_age").integer() == 7);
    ants.end = 501;
    CHECK_FAULT(snapshot(g, 1));
    return simant_test::result();
}
