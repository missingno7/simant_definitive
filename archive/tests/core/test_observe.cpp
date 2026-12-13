#include <algorithm>
#include <cstdlib>

#include "check.hpp"
#include "simant/catalogue.hpp"
#include "simant/observe.hpp"
#include "simant/session_resources.hpp"
#include "simant/yard.hpp"

using namespace simant;
using K = Command::Kind;

struct Log : SessionInput {
    std::vector<Notification> events;
    void posted(const Notification& event) override { events.push_back(event); }
    u16 notice(const Request& r) override { return r.ticks; }
    Command relocate(const Game&, const Request&) override { throw Fault("unexpected relocation"); }
};

int main() {
    const auto* assets = std::getenv("SIMANT_ASSETS");
    if (!assets) return 77;
    Game g;
    resources::prepare_session(g, assets);
    const auto menu = pending_request(g).value();
    CHECK(menu.kind == RequestKind::choose_game && menu.waits && !menu.ticks);
    CHECK_FAULT(menu.choice(Answer::new_game));
    CHECK_FAULT(menu.meaning({K::save}));
    auto start = std::ranges::find_if(menu.choices, [](const Response& reply) {
        return reply.meaning == Answer::new_game && reply.command.value == game_type::quick;
    });
    if (start == menu.choices.end()) return 1;
    auto cmd = start->command;
    CHECK(!availability(g, cmd).allowed());
    cmd.startup = SessionSeeds{12345, 424242, {}};
    cmd.startup->startup_ticks[0] = 2;
    cmd.startup->startup_ticks[1] = 3;
    cmd.startup->startup_ticks[2] = 4;
    CHECK(availability(g, cmd).allowed());
    submit(g, cmd);
    CHECK(progress(g).name.text == start->label && !pending_request(g));
    CHECK(logical_view(g).columns == 22 && logical_view(g).rows == 21);
    CHECK(!confirm_changes(g, false));
    for (i16 n = 1; n <= 56; ++n) {
        const auto lesson = tutorial_card(g, n);
        CHECK(lesson.number == n && !lesson.content.text.empty() && lesson.goal == lesson_goal(n));
        CHECK(!lesson.given && !lesson.threshold);
    }
    CHECK_FAULT(tutorial_card(g, 0));
    CHECK_FAULT(tutorial_card(g, 57));
    CHECK(!tutorial(g) && !tools(g).experimental && !standing(g).rating.text.empty());
    CHECK(!information(g, true).links.empty());
    const auto cards = information_cards(g);
    CHECK(cards.at(128).title.ref == information(g, true).title.ref);
    CHECK(!cards.at(139).paragraphs.empty() && !cards.at(139).illustrations.empty());
    for (const auto& link : cards.at(128).links)
        if (link.command.kind == K::info_follow_link)
            CHECK(cards.at(link.command.value).title.text == link.label);
    for (auto kind : {AllocationKind::behavior, AllocationKind::caste}) {
        auto copy = std::make_unique<Game>(g);
        const bool jobs = kind == AllocationKind::behavior;
        submit(*copy, {K::open_view, 0, 0, jobs ? Window::behavior : Window::caste});
        auto& control = jobs ? copy->controls.activity : copy->controls.caste;
        control.presets[control.preset].fill(0);
        const auto details = allocation_details(*copy, kind);
        for (i16 i = 0; i < 3; ++i) {
            submit(*copy, {jobs ? K::behavior_preset : K::caste_preset, i});
            CHECK(allocation(*copy, kind).shares == details.presets[i]);
        }
        auto& colony = copy->black;
        colony.castes[3] = 4;
        colony.castes[4] = 3;
        for (i16 i = 0; i < 3; ++i) {
            colony.activity_counts[i] = i + 2;
            colony.castes[i] = i + 9;
        }
        const auto now = allocation_details(*copy, kind).counts;
        CHECK(now[0].raw() == (jobs ? 2 : 7) && now[1].raw() == (jobs ? 3 : 10) && now[2].raw() == (jobs ? 4 : 11));
    }
    {
        auto copy = std::make_unique<Game>(g);
        copy->view.scent_layer = 0;
        copy->surface.alarm[5][4] = 128;
        const scene::Rect cells{10, 8, 1, 1};
        const auto plain = scene::untinted_world(*copy, 1, cells);
        CHECK(scene::world(*copy, 1, cells).front().ground->intensity == 128);
        CHECK(!plain.front().ground->intensity);
        CHECK(std::get<scene::Resource>(plain.front().content).index == copy->surface.terrain[10][8]);
    }
    {
        const auto v = logical_view(g);
        const i16 x = v.origin[0] ? v.origin[0] - 1 : v.columns;
        CHECK(cell_actions(g, v.plane, x, v.origin[1]).empty());
        const auto actions = cell_actions(g, v.plane, x, v.origin[1], TargetView::after_scroll);
        CHECK(!actions.empty());
        for (const auto& action : actions)
            CHECK(availability(g, action.command, TargetView::after_scroll).allowed());
    }
    const auto tick = g.schedule.clock.tick;
    CHECK_FAULT(submit(g, {K::experiment_inspect, 0, 0}));
    CHECK(g.schedule.clock.tick == tick && !g.schedule.inspection);
    g.history.score = -1;
    const auto score = standing(g);
    CHECK(score.stored_score == -1 && g.history.score == -1);
    submit(g, {K::score});
    CHECK(g.history.score == score.score.total && standing(g).rating.ref == score.rating.ref);
    submit(g, {K::dialog_continue});
    Log log;
    g.input = &log;
    edit_message(g, message_token(g.view.prompts, 2), 120, 1, 0, 0);
    CHECK(log.events.size() == 1 && log.events.front().content.ref == notifications(g).local->ref);
    CHECK(log.events.front().anchor.kind == Anchor::Kind::player && log.events.front().anchor.x == g.player.x);
    edit_message(g, message_token(g.view.advice, 0), 120, 1, 0, 0);
    CHECK(log.events.size() == 2 && log.events.back().content.ref.topic == Topic::advice);
    const auto entry = scene::edit_ribbon(g, {0, 0, 10, 10}).value();
    const auto ref = std::get<scene::Resource>(entry.content).message.value();
    CHECK(resolve(g, ref).text == log.events.back().content.text);
    edit_message(g, 0, -2, 1, 0, 0);
    auto& q = g.view.balloons;
    q.count = 1;
    q.tokens[0] = message_token(q.black.messages, 0);
    q.planes[0] = g.view.plane;
    q.points[0][0] = (g.view.origin[0] + 1) * g.view.tile_width;
    q.points[0][1] = (g.view.origin[1] + 4) * g.view.tile_height;
    g.controls.silly = 0;
    g.creatures.spider.enabled = 0;
    ActionInput samples{};
    samples.edit.open = true;
    samples.edit.clock = &g.schedule.clock;
    edit_update_draw(g, samples.edit);
    CHECK(log.events.size() == 3 && log.events.back().anchor.kind == Anchor::Kind::ant);
    CHECK(log.events.back().anchor.y == g.view.origin[1] + 4);
    CHECK(log.events.back().content.ref == notifications(g).speech.value().ref);
    YardInput yard_input{samples};
    send_boy_msg(g, yard_input, 3);
    CHECK(log.events.size() == 4 && log.events.back().anchor.kind == Anchor::Kind::human);
    CHECK(log.events.back().content.ref == notifications(g).human.value().ref);
    g.input = nullptr;
    g.surface.terrain[64][12] = g.surface.terrain[65][12] = 0x50;
    g.black.nest.holes[12] = 53;
    g.red.nest.holes[12] = 65;
    g.black.nest.terrain[12][0] = 0x18;
    const auto left = inspect_cell(g, 1, 64, 12).passage.value();
    const auto right = inspect_cell(g, 1, 65, 12).passage.value();
    CHECK(left.nest == Side::black && left.column == 12 && left.surface_exit_x.value() == 53);
    CHECK(right.nest == Side::red && right.column == 12 && right.surface_exit_x.value() == 65);
    CHECK(inspect_cell(g, 2, 12, 0).passage->surface_exit_x.value() == 53);
    g.black.nest.holes[12] = 0;
    CHECK(!inspect_cell(g, 1, 64, 12).passage->surface_exit_x);
    CHECK(inspect_cell(g, 1, 64, 12).tutorial_food_target && !inspect_cell(g, 1, 64, 12).ground.food);
    CHECK(lesson_goal(43) == LessonGoal::map_help && lesson_goal(46) == LessonGoal::inspect_population);
    CHECK(lesson_goal(52) == LessonGoal::forty_one_followers && lesson_goal(36) == LessonGoal::view_house);
    CHECK_FAULT(inspect_cell(g, 2, 64, 0));
    CHECK_FAULT(inspect_cell(g, -1, 0, 0));
    g.surface.life[65][12] = 16;
    const auto yard = inspect_cell(g, 0, 65, 12);
    CHECK(!yard.plane && yard.passage->nest == Side::red && yard.occupant);
    CHECK(yard.description && !yard.description->activity);
    CHECK(inspect_cell(g, 1, 65, 12).description->activity);
    for (const auto& action : player_status(g).actions) CHECK(availability(g, action).allowed());
    for (const auto& mapping : command_catalogue()) {
        CHECK(!mapping.purpose().empty());
        if (!mapping.parameters.empty()) CHECK(!mapping.arguments().empty());
    }

    // Distinguish the population census from live brood across both nests.
    auto& nest = g.black.nest.ants;
    g.surface.ants.end = g.red.nest.ants.end = 0;
    nest.end = 4;
    nest.type[0] = 1;
    nest.type[1] = 4;
    nest.type[2] = 7;
    nest.type[3] = 0x85;
    const auto black = colony_status(g, Side::black);
    CHECK(black.eggs == 1 && black.larvae == 1 && black.pupae == 1);
    CHECK(colony_status(g, Side::red).larvae == 1);
    nest.type[0] = 0x10;
    nest.mode[0] = nest.mode[3] = 6;
    nest.mode[1] = nest.mode[2] = 0;
    CHECK(player_status(g).followers == 1);
    g.black.activity_counts[5] = 15;
    g.red.nest.ants.end = g.surface.ants.end = 1;
    g.red.nest.ants.type[0] = g.surface.ants.type[0] = 0x30;
    g.red.nest.ants.mode[0] = g.surface.ants.mode[0] = 6;
    CHECK(player_status(g).followers == 3 && player_status(g).counted_followers == 15);
    g.surface.ants.type[0] = 0;
    CHECK(player_status(g).followers == 2);
    g.player.warn_health = 7;
    g.warn_black_health = 52;
    CHECK(player_status(g).warning == 7 && player_status(g).critical_warning == 10);
    CHECK(colony_status(g, Side::black).warning == i16{52});
    CHECK(!colony_status(g, Side::red).warning);
    g.history.start = 1;
    g.history.count = 2;
    g.history.red_health[63] = 24;
    g.history.red_health[0] = 75;
    const auto health = history_series(g, Series::red_health);
    CHECK(health.unit == Unit::percent && health.count == 2 && !health.label.text.empty());
    CHECK(health.samples[62] == 24 && health.samples[63] == 75);
    const auto revision = history_revision(g);
    CHECK(revision == history_revision(g));
    history_update(g);
    CHECK(revision != history_revision(g));

    g.player.mode = 1;
    g.creatures.spider.x = 53;
    g.creatures.spider.y = 95;
    const auto player = player_status(g);
    CHECK(player.body.species == scene::Species::spider && player.x == 3 && player.y == 5);
    CHECK(availability(g, {K::exchange_begin_or_cancel}).allowed());
    g.dirty = 1;
    const auto question = confirm_changes(g, true).value();
    CHECK(question.kind == RequestKind::save_changes && !question.content.text.empty());
    CHECK(question.content.ref != save_choices(g, false).content.ref);
    CHECK(!availability(g, {K::pause}).allowed());
    const auto cancel = question.choice(Answer::cancel).command;
    CHECK(question.meaning(cancel) == Answer::cancel && availability(g, cancel).allowed());
    submit(g, cancel);
    CHECK(!pending_request(g) && progress(g).dirty);
    return simant_test::result();
}
