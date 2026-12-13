#include "check.hpp"
#include "simant/presentation.hpp"
#include "simant/scene.hpp"

using namespace simant;
using namespace simant::scene;

// Regression cases for the VGA blits and generated rows compared live in
// tests/oracle/scene_compare.py. The regular gate needs no DOS image.
static void cells() {
    Game g;
    g.view.scent_layer = 2;
    g.black.trail_scent[1][1] = 17;
    g.surface.life[2][2] = 255;
    g.surface.life[3][2] = 254;
    g.player.type = 96;
    g.player.direction = 6;
    auto list = edit(g, 1, {2, 2, 2, 1});
    CHECK(list.size() == 4);
    CHECK(std::get<Resource>(list.at(0).content).index == 241);
    CHECK(list.at(1).actor && list.at(1).actor->player && list.at(1).actor->caste == Caste::queen);
    CHECK(list.at(1).actor->facing == 6 && list.at(3).actor->segment == Segment::tail);
    const auto head = std::get<Resource>(list.at(1).content);
    CHECK(head.database == "HCEGANT" && head.kind == 9 && head.id == 17 && head.index == 102);
    CHECK(std::get<Resource>(list.at(3).content).index == 110);
    g.surface.terrain[2][2] = 0x48;
    const auto overlay = world(g, 1, {2, 2, 1, 1});
    CHECK(overlay.front().ground && overlay.front().ground->food);
    CHECK(overlay.front().ground->overlay == MapSource::black_trail && overlay.front().ground->intensity == 17);
    const auto unscented = edit(g, 1, {2, 2, 1, 1}, false);
    CHECK(unscented.front().ground->overlay == MapSource::ground && g.view.scent_layer == 2);
    CHECK(std::get<Resource>(overlay.front().content).index == 241);
    g.surface.terrain[2][2] = 0x6e;
    const auto tail = world(g, 1, {2, 2, 1, 1}).front();
    CHECK(tail.actor && tail.actor->species == Species::caterpillar && tail.actor->segment == Segment::tail);
    g.black.trail_scent[1][1] = 16;
    g.surface.terrain[2][2] = 80;
    CHECK(std::get<Resource>(edit(g, 1, {2, 2, 1, 1}).at(0).content).index == 80);
    CHECK(edit(g, 1, {0, 0, 128, 64}).size() == 8194);
    g.player.type = 128;
    CHECK_FAULT(edit(g, 1, {2, 2, 1, 1}));
    CHECK_FAULT(edit(g, 4, {0, 0, 1, 1}));
    CHECK_FAULT(edit(g, 1, {0, 63, 1, 2}));
    g.red.nest.life[0][0] = 255;
    auto overview = map(g, 3, {2, 3, 5, 6});
    CHECK(overview.size() == 4097);
    CHECK(std::get<Colour>(overview.front().content).source == MapSource::life);
    CHECK(overview.front().actor->player && overview.at(1).ground.has_value());
    CHECK(std::get<Colour>(overview.front().content).index == 1);
    CHECK(overview.back().at.x == 2 && std::get<Outline>(overview.back().content).rows == 6);
    // map_expand_scent_colours doubles each sample in both directions.
    g.black.home_scent[0][0] = 33;
    g.black.home_scent[1][0] = 255;
    overview = map(g, 4, {});
    CHECK(std::get<Colour>(overview.at(0).content).index == 17);
    CHECK(std::get<Colour>(overview.at(0).content).source == MapSource::black_home);
    CHECK(std::get<Colour>(overview.at(0).content).intensity == 33);
    CHECK(std::get<Colour>(overview.at(2).content).index == 23);
    CHECK(std::get<Colour>(overview.at(4).content).index == 11);
    g.surface.terrain[0][0] = 144;
    CHECK_FAULT(map(g, 1, {}));
    g.red.nest.terrain[0][1] = 160;
    CHECK_FAULT(map(g, 3, {}));
}

static void redraws() {
    Game g;
    g.sim.seed(0xba61);
    auto& v = g.view;
    auto& s = g.creatures.spider;
    v.plane = 1;
    v.columns = v.rows = 10;
    s.enabled = 1;
    s.x = 80;
    s.y = 96;
    s.mode = 2;
    Rect rect{0, 0, 10, 10};
    CHECK_FAULT(edit(g, 1, rect)); // active palps need an admitted draw
    const auto actor = world(g, 1, rect).back();
    CHECK(actor.actor && actor.actor->species == Species::spider && actor.actor->state == s.mode);
    CHECK(actor.at.x == 5 && actor.at.y == 6 && !g.view.palp_variant);
    EditInput input{true, {}};
    edit_update_draw(g, input);
    const auto after = g.sim.state();
    auto a = edit(g, 1, rect);
    auto b = edit(g, 1, rect);
    CHECK(a.size() == 121 && b.size() == a.size());
    CHECK(std::get<Line>(a.back().content).dx == std::get<Line>(b.back().content).dx);
    CHECK(std::get<Line>(a.back().content).part == Part::palp);
    CHECK(g.sim.state() == after);
    s.mode = 5;
    s.cycle = 4;
    CHECK_FAULT(edit(g, 1, rect));
    s.enabled = 0;
    v.prompts = {900, 20};
    v.edit_message = 902;
    v.edit_deadline = 4;
    const i32 ticks[] = {4, 5};
    input.ticks = ticks;
    edit_update_draw(g, input);
    auto ribbon = edit(g, 1, rect).back();
    CHECK(ribbon.layer == Layer::ribbon && std::get<Resource>(ribbon.content).index == 2);
    edit_update_draw(g, input);
    CHECK(edit(g, 1, rect).size() == 100);
    v.edit_message = 800;
    CHECK_FAULT(edit(g, 1, rect));
}

static void yard_order() {
    Game g;
    auto& y = g.yard;
    g.sim.seed(0x75af);
    g.view.mode = 0;
    y.rain = 1;
    CHECK_FAULT(yard(g, 0));
    const auto passive = yard_overview(g, 0);
    CHECK(passive.raining && !g.view.raindrops);
    CHECK(std::get<Resource>(passive.entries.front().content).scenery == Scenery::yard);
    CHECK(std::get<Patch>(passive.entries.back().content).marker == Marker::current_patch);
    ActionInput action{};
    YardViewInput view{true, false, false, action};
    redraw_yard(g, view);
    const auto after = g.sim.state();
    const auto first = yard(g, 0);
    const auto second = yard(g, 0);
    CHECK(first.size() == second.size());
    int rain = 0;
    for (std::size_t i = 0; i < first.size(); ++i) {
        const auto& d = first[i];
        if (d.layer != Layer::rain) continue;
        ++rain;
        CHECK(d.priority == 1000 && d.at.x == second[i].at.x && d.at.y == second[i].at.y);
    }
    CHECK(rain == 14 && g.sim.state() == after);
    CHECK(first.back().layer == Layer::cursor);
    y.cat_on = 1;
    y.cat_frame = 6;
    CHECK_FAULT(yard(g, 0));
    y.cat_on = 0;
    y.boy_frame = 12;
    CHECK_FAULT(yard(g, 1));
    y.black[0][0] = 255;
    const auto bar = std::get<Bar>(yard(g, 3).at(3).content);
    CHECK(bar.height == 64 && bar.side == Side::black && bar.strength == 255);
    CHECK(std::get<Patch>(yard(g, 2).at(3).content).black == 255);
}

int main() {
    cells();
    redraws();
    yard_order();
    return simant_test::result();
}
