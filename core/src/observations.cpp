#include "simant/observations.hpp"

#include "simant/experiment.hpp"
#include "simant/orders.hpp"
#include "simant/life_tiles.hpp"
#include "simant/table.hpp"

#include <algorithm>

namespace simant {

// recon: DrawControlLevels (src/ui/colony_controls.c)
Array<i32, 3> control_labels(const Simulation& g, AllocationKind allocation) {
    const auto& a = allocation == AllocationKind::behavior ? g.controls.activity : g.controls.caste;
    const auto& counts = g.black.activity_counts;
    i32 total = g.black.castes[0];
    if (allocation == AllocationKind::behavior) total = i32(counts[2]) + counts[1] + counts[0];
    Array<i32, 3> labels;
    for (i16 i = 0; i < 3; ++i) {
        if (a.display_percent) labels[i] = (i32{100} * a.levels[i] + 0x3fff) / 65535;
        else labels[i] = (a.levels[i] * u32(total) + 0x3fff) / 65535;
    }
    return labels;
}

// recon: EndGameDialog, ScoreDialog (src/ui/scenario_dialogs.c)
Score score_dialog(const Simulation& g) {
    Score result;
    result.total = calc_score(g, result.components);
    i32 scaled = result.total;
    if (g.type == game_type::full) scaled /= 5;
    result.rating = g.black_won ? i16{0} : i16{5};
    for (i32 threshold = 214220; threshold <= 856880; threshold += 214220)
        if (scaled >= threshold) ++result.rating;
    return result;
}

// recon: drawHistGraph (src/ui/history_window.c)
HistorySamples history_samples(const Simulation& g, i16 series) {
    const auto& h = g.history;
    using Samples = Array<i16, 64>;
    Array<const Samples*, 10> data;
    data[0] = &h.black_population;
    data[1] = &h.black_food;
    data[2] = &h.black_health;
    data[3] = &h.surface_food;
    data[4] = &h.expired;
    data[5] = &h.red_population;
    data[6] = &h.red_food;
    data[7] = &h.red_health;
    data[8] = &h.eaten;
    data[9] = &h.killed;
    // recon: HistGraphs, AltHistGraphs (src/simulation/tables.c)
    constexpr auto paired = table<i16>({5, 6, 7, 3, 9, 0, 1, 2, 9, 8});
    HistorySamples plot;
    plot.label = (series & 1) * 5 + (series >> 1);
    const auto& samples = *data[plot.label];
    const auto& other = *data[paired[plot.label]];
    i16 peak = 0;
    for (i16 n = h.count; n > 0; --n) {
        const i16 j = (h.start - n) & 63;
        peak = std::max(peak, std::max(samples[j], other[j]));
    }
    plot.peak = peak;
    for (i16 n = 0; n < 64; ++n) plot.values[n] = samples[(h.start + n) & 63];
    return plot;
}

// recon: CountAnts (src/simulation/ant_lists.c), SimColonies (src/simulation/yard.c)
GameProgress progress(const Simulation& g) {
    const auto& y = g.yard;
    const auto& b = g.black.castes;
    return {g.type, content_text(g, Topic::mode, 1001, g.type), g.clocks.game_time,
            g.clocks.speed, g.clocks.paused != 0, g.dirty != 0,
            g.over != 0, g.black_won != 0, b[5] != 0, g.red.castes[5] != 0,
            g.just_transferred != 0, y.black_colonies, y.red_colonies, y.house_colonies, 25,
            y.for_sale != 0, b[5] || b[0] || b[3] || b[4]};
}

// recon: DoAntSimY (src/simulation/yellow_ant.c), YellowCommand (src/ui/yellow_commands.c)
PlayerState player_status(const Simulation& g) {
    const auto& p = g.player;
    using Control = PlayerState::Control;
    const auto control = !p.mode ? Control::ant : p.mode == 1 ? Control::spider : Control::experimental;
    PlayerState result{control, p.plane, p.x, p.y, p.health, p.warn_health, p.health_countdown,
                        p.wants_food != 0, p.move != 0, p.drop_alarm != 0, p.nest_started != 0,
                        p.goal_plane, p.goal_x, p.goal_y, scene::ant(g, 0xff, {})};
    // recon: Feedback (src/simulation/tutorial.c)
    result.critical_warning = 10;
    // recon: Recruit, UnRecruit (src/simulation/strategy.c)
    // recon: TallyModePop (src/simulation/surface_ants.c)
    result.counted_followers = g.black.activity_counts[5];
    auto count_followers = [&](const auto& ants) {
        for (i16 i = 0; i < ants.end; ++i)
            if (ants.type[i] && !(ants.type[i] & 0x80) && ants.mode[i] == 6) ++result.followers;
    };
    count_followers(g.surface.ants);
    count_followers(g.black.nest.ants);
    count_followers(g.red.nest.ants);
    if (control == Control::spider) {
        const auto& spider = g.creatures.spider;
        result.body = {scene::Species::spider, spider.direction, spider.cycle, {}, scene::Caste::none,
                       scene::Load::none, {}, true, false, spider.mode};
        result.x = spider.x >> 4;
        result.y = spider.y >> 4;
    }
    return result;
}

// recon: CountAnts (src/simulation/ant_lists.c), MagnifyMenu (src/ui/editor_menus.c)
// EggStr identifies ages 1..2 as eggs, 3..5 as instars and 6..7 as pupae.
ColonyStatus colony_status(const Simulation& g, Side side) {
    const auto& c = side == Side::black ? g.black : g.red;
    const auto& a = c.castes;
    ColonyStatus result{side, c.adults, a[1], a[2], a[3], a[4], a[5], c.food, c.health,
                        c.stored_queens, c.fly_away, a[0]};
    // recon: Feedback (src/simulation/tutorial.c)
    if (side == Side::black) result.warning = g.warn_black_health;
    auto count = [&](i16 type) {
        if (!is_this_egg(type) || ((type & 0x80) != 0) != (side == Side::red)) return;
        const i16 age = type & 7;
        if (age <= 2) ++result.eggs;
        else if (age <= 5) ++result.larvae;
        else ++result.pupae;
    };
    auto brood = [&](const auto& list) {
        for (i16 i = list.end; i > 0;) count(list.type[--i]);
    };
    brood(g.surface.ants);
    brood(g.black.nest.ants);
    brood(g.red.nest.ants);
    if (!g.player.mode && g.player.type < 8) count(g.player.egg | g.player.color);
    return result;
}

// recon: DrawControlLevels (src/ui/colony_controls.c)
AllocationStatus allocation(const Simulation& g, AllocationKind group) {
    const auto& a = group == AllocationKind::behavior ? g.controls.activity : g.controls.caste;
    return {a.automatic != 0, a.display_percent != 0, a.preset, a.levels, control_labels(g, group)};
}

// recon: drawHistGraph, HistUpdate (src/ui/history_window.c)
HistorySeries history_series(const Simulation& g, Series series) {
    const auto index = i16::wrap(static_cast<int>(series));
    const auto plot = history_samples(g, index);
    constexpr auto units = table<Unit>({Unit::ants, Unit::ants, Unit::food, Unit::food,
        Unit::percent, Unit::percent, Unit::food, Unit::ants, Unit::ants, Unit::ants});
    return {series, content_text(g, Topic::history, 1050, plot.label), units[index],
            g.history.count, plot.values, g.history.shown[index] != 0};
}

// recon: HistUpdate (src/ui/history_window.c)
i16 history_revision(const Simulation& g) { return g.history.start; }

// recon: EndGameDialog, ScoreDialog (src/ui/scenario_dialogs.c)
Standing standing(const Simulation& g) {
    const auto score = score_dialog(g);
    return {score, content_text(g, Topic::rating, 1900, score.rating),
            g.type != game_type::experimental, g.history.score};
}

// recon: MakeMap, MakeHousePatch (src/simulation/map_patches.c)
// The eviction count has its own bounds and excludes the active patch.
Overview overview(const Simulation& g) {
    Overview result;
    const auto& yard = g.yard;
    for (i16 x = 0; x < 12; ++x) {
        for (i16 y = 0; y < 16; ++y) {
            const i16 n = (x << 4) + y;
            const bool here = yard.patch[0] == x && yard.patch[1] == y;
            const auto black = yard.black[x][y], red = yard.red[x][y];
            auto feature = PatchFeature::yard;
            if (n == 0) feature = PatchFeature::sink;
            else if (n == 1 || n == 16 || n == 32) feature = PatchFeature::kitchen;
            else if (n == 2 || n == 3 || (n >= 17 && n <= 19) || (n >= 33 && n <= 35))
                feature = PatchFeature::tiles;
            else if (n == 9 || n == 36 || n == 37) feature = PatchFeature::floor;
            else if (n <= 37) feature = PatchFeature::carpet;
            result[x][y] = {x, y, black, red, here, g.yard.selected[0] == x && g.yard.selected[1] == y,
                n <= 37, g.type == game_type::full && !here && (black || red) && (x < 2 || (x == 3 && y < 5)),
                feature, n == 5 || n == 6 || n == 15, n == 6 || n == 7 || n == 8,
                yard.boy_here && yard.boy_patch_x == x && yard.boy_patch_y == y,
                !yard.for_sale && yard.dog_patch_x == x && yard.dog_patch_y == y};
        }
    }
    return result;
}

// recon: MagnifyMenu (src/ui/editor_menus.c)
InspectionText describe(const Simulation& g, i16 list, i16 index, std::optional<i16> mode, i16 load) {
    InspectionText result{content_text(g, list == 1100 ? Topic::brood : Topic::caste, list, index),
                          content_text(g, Topic::load, 1103, load), {}};
    if (mode) result.activity = content_text(g, Topic::activity, 1102, *mode);
    return result;
}

// recon: MagnifyMenu (src/ui/editor_menus.c), IsLiftable (src/simulation/life_tiles.c)
Cell cell_state(const Simulation& g, i16 plane, i16 x, i16 y) {
    if (plane < 0 || plane > 3 || !valid_location(plane, x, y))
        // stop: invalid
        throw Fault("Cell outside the requested world plane");
    // Yard uses surface terrain and Life, but MagnifyMenu does no list lookup there.
    const i16 requested = plane;
    if (!plane) plane = 1;
    Cell c{requested, x, y, scene::ground_at(g, plane, x, y),
           is_diggable(g, plane, x, y) != 0, is_liftable(g, plane, x, y) != 0};
    c.creature = scene::creature_at(g, plane, x, y);
    // recon: EnterNest, ExitNest (src/simulation/yellow_ant.c)
    if (c.ground.entrance) {
        const bool red = plane == 1 ? x > 0x40 : plane == 3;
        const i16 column = plane == 1 ? y : x;
        const i16 return_x = (red ? g.red : g.black).nest.holes[column];
        c.passage = Passage{red ? Side::red : Side::black, column, {}};
        if (return_x) c.passage->surface_exit_x = return_x;
    }
    if (plane == 1) {
        c.tutorial_food_target = lesson_food_target(g, x, y);
        const i16 sx = x >> 1, sy = y >> 1;
        c.alarm = g.surface.alarm[sx][sy];
        c.black_home = g.black.home_scent[sx][sy];
        c.black_trail = g.black.trail_scent[sx][sy];
        c.red_home = g.red.home_scent[sx][sy];
        c.red_trail = g.red.trail_scent[sx][sy];
    }
    const auto [life, mode] = experiment::inspect(g, x, y, requested);
    if (life >= 0) c.occupant = scene::ant(g, life, mode);
    return c;
}

// recon: MagnifyMenu (src/ui/editor_menus.c)
Cell inspect_cell(const Simulation& g, i16 plane, i16 x, i16 y) {
    Cell c = cell_state(g, plane, x, y);
    if (c.occupant) {
        const auto [life, mode] = experiment::inspect(g, x, y, plane);
        const i16 caste = (life & 0x78) >> 3;
        c.description = describe(g, caste ? i16{1101} : i16{1100}, caste ? caste : life & 7, mode, caste);
    }
    return c;
}

// recon: DoExpMenu (src/ui/experiment_menu.c)
// recon: ProcYardEvent (src/ui/yard_window.c)
ToolStatus tools(const Simulation& g) {
    const auto& a = g.controls;
    return {g.type == game_type::experimental, a.tool == game_tool::life_transfer,
            a.tool == game_tool::spider_target, a.experimental_tool, a.experiment_subtypes, a.experiment_last,
            a.lay_down_queen == 1};
}

// recon: GiveLesson (src/simulation/tutorial.c)
std::optional<Lesson> tutorial(const Simulation& g) {
    if (g.type != game_type::tutorial || g.lesson < 1 || g.lesson > 56) return {};
    return tutorial_card(g, g.lesson);
}

// recon: GiveLesson (src/simulation/tutorial.c)
Lesson tutorial_card(const Simulation& g, i16 number) {
    const auto [picture, list] = lesson_content(g, number);
    Lesson state{number, 0, false, content_block(g, Topic::lesson, list),
                 {Topic::illustration, u32(picture)}, lesson_goal(number)};
    if (g.type != game_type::tutorial || g.lesson != number) return state;
    state.waits = g.lesson_wait;
    state.given = g.lesson_given != 0;
    if (state.given && (state.goal == LessonGoal::dig_and_stop || state.goal == LessonGoal::move_and_wait ||
                        state.goal == LessonGoal::scroll_or_wait)) state.threshold = g.lesson_threshold;
    return state;
}

// recon: win_PrintStyleTextInRect, ProcInfoEvent (src/ui/info_cards.c)
std::optional<i16> glossary_id(std::string word) {
    struct Term { std::string_view word; i16 id; };
    constexpr Term terms[] = {
        {"HIGHLIGHTED",901},{"CHITIN",910},{"MAXILLAE",911},{"OCELLI",912},
        {"INFRABUCCAL",913},{"CROP",914},{"MIDGUT",915},{"TROPHALLAXIS",916},
        {"CASTE",917},{"LARVAE",918},{"PUPATE",919},{"CASTES",920},{"PUPAE",921},
        {"ECLOSE",922},{"CALLOWS",923},{"PHEROMONES",924},{"BROOD",925},
        {"HONEYDEW",926},{"APHIDS",927},{"BREEDERS",928},{"RECRUIT",929},
        {"FORAGE",963},{"FORAGING",964},{"QUEENCHAMBER",965},{"NURSERIES",966},{"EGGS",967}
    };
    word.erase(0,word.find_first_not_of(' '));
    for (auto& ch : word) if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 'a' + 'A');
    for (const auto& [term,id] : terms) if (word == term) return id;
    return {};
}

// recon: DisplayCard, ProcInfoEvent and PopUpInfoWindow (src/ui/info_cards.c)
ArticleText information_card(const Simulation& g, i16 selected) {
    using K = ArticleTarget::Kind;
    if (!g.content)
        // stop: invalid
        throw Fault("Missing encyclopedia content");
    const auto& data = *g.content;
    auto card = [&](i16 id) -> const Article& {
        if (!data.articles.contains(id))
            // stop: invalid
            throw Fault("Missing encyclopedia card " + std::to_string(id.raw()));
        return data.articles.at(id);
    };
    auto paragraph = [&](Topic topic, i16 id) -> Text {
        if (!data.paragraphs.contains(id))
            // stop: invalid
            throw Fault("Missing encyclopedia text " + std::to_string(id.raw()));
        return {{topic, u32(id)}, data.paragraphs.at(id)};
    };
    const i16 id = selected;
    const auto& source = card(id);
    ArticleText result{{{Topic::article, u32(id)}, source.title}, {}, {}, {}};
    for (auto picture : source.illustrations)
        result.illustrations.push_back({Topic::illustration, u32(picture)});
    for (auto target : source.targets) {
        if (target == 1) result.links.push_back({K::back, 0, "Back"});
        else if (target < 0) {
            const auto definition = paragraph(Topic::definition, -target);
            result.links.push_back({K::definition, -target, definition.text, definition});
        } else if (data.articles.contains(target)) {
            result.links.push_back({K::article, target, card(target).title});
        } else {
            // The shipped cards 127 and 129 reference an absent card 2.
            // Report the broken link without preventing reading its source.
            result.links.push_back({K::article, target,
                                    "Missing encyclopedia card " + std::to_string(target.raw())});
        }
    }
    for (auto frame : source.frames) {
        result.paragraphs.push_back(paragraph(Topic::article, frame));
        if (const auto it = data.highlighted.find(frame); it != data.highlighted.end())
            for (const auto& word : it->second)
                if (const auto term = glossary_id(word))
                    result.links.push_back({K::definition, *term, word, paragraph(Topic::definition, *term)});
    }
    return result;
}

// recon: TallyModePop (src/simulation/surface_ants.c), CountAnts (src/simulation/ant_lists.c)
// recon: ProcModeEvent, ProcCasteEvent (src/ui/colony_controls.c)
AllocationDetails allocation_details(const Simulation& g, AllocationKind group) {
    const bool jobs = group == AllocationKind::behavior;
    const auto& a = jobs ? g.controls.activity : g.controls.caste;
    AllocationDetails result;
    for (i16 i = 0; i < 3; ++i) {
        result.counts[i] = jobs ? g.black.activity_counts[i] : g.black.castes[i];
        // Selecting a preset first writes the live levels into the active slot.
        result.presets[i] = i == a.preset ? a.levels : a.presets[i];
    }
    if (!jobs) result.counts[0] = g.black.castes[3] + g.black.castes[4];
    return result;
}

// recon: processEdit (src/ui/yellow_commands.c)
// recon: TryMyDropOrLift, PickupMyObject, PickupMyEgg, PickupMyRock, PickupMyFood (src/simulation/life_tiles.c)
std::optional<CellVerb> interaction_at(const Simulation& g, i16 plane, i16 x, i16 y) {
    using V = CellVerb;
    const auto& p = g.player;
    const auto goal = tile_action(g, plane, x, y);
    if (goal.command == 3) return V::attack;
    if (goal.command == 4) return V::request_food;
    if (goal.command == 2) return V::dig;
    if (p.type & 8) return V::drop;
    // SetGoalsY maps Yard to surface before the pickup helpers run.
    constexpr i16 surface = 1;
    const i16 destination = plane ? plane : surface;
    const bool carrier = p.type == 0x10 || p.type == 0x30;
    i16 index;
    if ((p.type == 0x10 || p.health < 10) && find_egg_at(g, index, destination, x, y) >= 0)
        return p.health < 10 ? V::eat : V::pick_up;
    else if (carrier && is_this_pebble(destination, get_map(g, destination, x, y)))
        return V::pick_up;
    else if (is_food_at(g, destination, x, y) && (p.wants_food || carrier))
        return p.wants_food ? V::eat : V::pick_up;
    else if ((g.controls.special_actions || (p.type == 0x40 && !p.nest_started)) &&
             destination == 1 && p.plane == 1 && p.x == x && p.y == y)
        return V::dig;
    return {};
}

}  // namespace simant
