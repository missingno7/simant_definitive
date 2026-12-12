// Seeded unattended sessions. Only this test owns the command generator.
#include "simant/oracle/catalogue.hpp"
#include "simant/oracle/json.hpp"
#include "simant/oracle/scenario.hpp"
#include "simant/oracle/snapshot.hpp"
#include "simant/view_commands2.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdlib>
#include <iostream>
#include <map>
#include <string>

namespace {
using namespace simant;
using namespace simant::oracle;
using Kind = Command::Kind;
using Id = std::string_view;

// SplitMix64. Draw arguments in separate statements (C++ call argument order
// is unspecified). A game can be replayed alone with seed = base + game index.
struct Random {
    std::uint64_t state;
    std::uint32_t draw() {
        auto z = (state += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return static_cast<std::uint32_t>((z ^ (z >> 31)) >> 32);
    }
    int below(int n) {
        if (n <= 0) throw Fault("empty command domain");
        return static_cast<int>(draw() % static_cast<unsigned>(n));
    }
    i16 pick(int n) { return i16::wrap(below(n)); }
    const auto& one(const auto& choices) {
        return choices[static_cast<std::size_t>(below(static_cast<int>(std::size(choices))))];
    }
};

struct ZeroSeed { Id site; };
void check_zero_seed(const Game& g, const Fault& e) {
    if (g.sim.state()) return;
    const Id message = e.what();
    if (message == "InitSow: repeated S state with no available placement") throw ZeroSeed{"InitSow"};
    if (message == "GetOutB: zero S state repeats a northward retry without a hole") throw ZeroSeed{"GetOutB"};
    if (message == "GetOutR: zero S state repeats a northward retry without a hole") throw ZeroSeed{"GetOutR"};
}

struct Counts { std::uint64_t admitted{}, refused{}, avoided{}; };
struct Catalogue {
    std::map<Id, Command> commands;
    std::map<Id, Counts> counts;
    std::map<Kind, std::vector<Command>> controls;
    std::vector<i16> links, popups;
    explicit Catalogue(const Data& data) {
        for (const auto& m : command_catalogue()) {
            commands.emplace(m.id, m.command);
            counts.emplace(m.id, Counts{});
        }
        for (auto k : {Kind::behavior_weights, Kind::caste_weights,
                       Kind::health_warning, Kind::colony_health_warning})
            controls.emplace(k, control_choices(data, k));
        // ProcInfoEvent: use actual picture links in the card resources.
        for (auto db : {&data.shared, &data.graphics}) {
            for (const auto& record : db->records) {
                const auto* card = std::get_if<resources::Card>(&record.value);
                if (!card) continue;
                for (const auto& chunk : card->chunks) {
                    const auto* pic = std::get_if<resources::CardPicture>(&chunk.body);
                    if (!pic) continue;
                    for (const auto& link : pic->links) {
                        if (link.target >= 2) links.push_back(i16::wrap(link.target));
                        if (link.target < 0) popups.push_back(i16::wrap(-link.target));
                    }
                }
            }
        }
    }
};

// simant_recon/oracle/invariants.py::check. Grid dimensions and byte
// domains are structural. Check the actual emitted ant projection too.
template<std::size_t N, std::size_t Width>
void check_plane(const Json& lists, const AntList<N>& ants, const Array<Array<u8, 64>, Width>&,
                 const Array<Array<u8, 64>, Width>&, const char* name) {
    static_assert((Width == 128 && N == 1000) || (Width == 64 && N == 500));
    const auto& slots = lists.at(name).array();
    if (slots.size() > N || static_cast<int>(slots.size()) != ants.end.raw())
        throw Fault(std::string("list_extent ") + name);
    for (std::size_t i = 0; i < slots.size(); ++i) {
        const auto& ant = slots[i];
        const auto path = [&] { return std::string(name) + "[" + std::to_string(i) + "]"; };
        if (ant.null() != !ants.type[i]) throw Fault("tombstone_projection " + path());
        if (ant.null()) continue;
        const auto x = ant.at("x").integer(), y = ant.at("y").integer();
        if (x < 0 || x >= static_cast<int>(Width) || y < 0 || y >= 64) throw Fault("live_position " + path());
        const auto caste = ant.at("caste").integer();
        auto nonzero = [&](Id key) { return !ant.at(key).null() && ant.at(key).integer(); };
        if (ant.at("plane").str() != name || (!caste && ant.at("colony").str() == "black" &&
            !nonzero("egg_age") && !nonzero("fight_frame"))) throw Fault("tombstone_projection " + path());
        if (!caste && ant.at("mode").integer() != 10) {
            const auto age = ant.at("egg_age").integer();
            if (age < 0 || age > 7) throw Fault("egg_age " + path());
        }
    }
}

void invariants(const Game& g, std::string_view row) {
    // The writer uses fixed key order. Avoid reparsing the large byte grids.
    constexpr Id key = "\"ants\":";
    const auto begin = row.find(key), end = row.find(",\"world\":");
    if (begin == Id::npos || end == Id::npos || end <= begin + key.size()) throw Fault("snapshot: missing ants");
    const auto lists = parse(row.substr(begin + key.size(), end - begin - key.size()), "snapshot.ants");
    check_plane(lists, g.surface.ants, g.surface.terrain, g.surface.life, "surface");
    check_plane(lists, g.black.nest.ants, g.black.nest.terrain, g.black.nest.life, "black_nest");
    check_plane(lists, g.red.nest.ants, g.red.nest.terrain, g.red.nest.life, "red_nest");
    for (const auto& patch : {g.yard.patch, g.view.yard})
        if (patch[0] < 0 || patch[0] >= 12 || patch[1] < 0 || patch[1] >= 16) throw Fault("yard patch index");
    if (g.history.start < 0 || g.history.start >= 64 || g.history.count < 0 || g.history.count > 64)
        throw Fault("history index");
    if (g.creatures.lions.end < 0 || g.creatures.lions.end > 10) throw Fault("lion limit");
    if (g.player.health < 0 || g.player.health > 100) throw Fault("player_health");
    for (const auto& seeds : g.yard.seeds)
        for (auto seed : seeds) if (seed < 0) throw Fault("yard_seed_domain");
    for (const auto* c : {&g.black, &g.red}) {
        if (c->swarm_count < 0 || c->swarm_count > 50) throw Fault("swarm limit");
        if (c->health < 0 || c->health > 100) throw Fault("colony_health");
        for (auto x : c->nest.holes) if (x > 126) throw Fault("nest_hole_coordinates");
        const auto& p = c->last_egg;
        if (p[0] == -1 && p[1] == -1) continue;
        if (p[0] < 0 || p[0] >= 64 || p[1] < 0 || p[1] >= 64) throw Fault("last_egg_position");
    }
}

// invariants.py::roundtrip. DoLoadInitializations rebuilds life, recomputes
// the census, changes the view and pauses. Compare even the unused saved slots
// and tombstone bytes, excluding only the recipient's unsaved extra slot.
template<std::size_t N>
bool same_list(const AntList<N>& a, const AntList<N>& b) {
    auto same = [](const auto& x, const auto& y) { return std::equal(x.begin(), x.begin() + N, y.begin()); };
    return a.end == b.end && same(a.x,b.x) && same(a.y,b.y) && same(a.type,b.type) &&
           same(a.mode,b.mode) && same(a.status,b.status);
}

// Only at load is there a defined life/list projection. DoLoadInitializations
// walks inclusively backwards, so the first slot wins even if a tombstone.
// The unsaved slot at capacity belongs to the recipient. SetMyLife overlays
// the player and, for a queen, SetQueenTail (src/simulation/life_tiles.c).
template<class Grid, std::size_t N>
void loaded_life(const Game& g, i16 plane, const Grid& life, const AntList<N>& ants) {
    Grid expected;
    for (i16 i = ants.end; i >= 0; --i) expected[ants.x[i]][ants.y[i]] = ants.type[i];
    const auto& p = g.player;
    if (!p.mode && p.plane == plane) {
        auto mark = [&](i16 x, i16 y, u8 type) {
            if (x >= 0 && x.raw() < static_cast<int>(life.size()) && y >= 0 && y < 64)
                expected[x][y] = type;
        };
        mark(p.x, p.y, 255);
        if (p.type == 0x60) mark(p.x + g.tables.dx[p.direction ^ 4], p.y + g.tables.dy[p.direction ^ 4], 254);
    }
    if (expected != life) throw Fault("roundtrip: life on plane " + std::to_string(plane.raw()));
}

void roundtrip(const Game& g, const Game& prepared) {
    Game copy = prepared;
    load(copy, save(g));
    if (copy.clocks.paused != 1) throw Fault("roundtrip_pause");
    if (!same_list(g.surface.ants, copy.surface.ants) ||
        !same_list(g.black.nest.ants, copy.black.nest.ants) ||
        !same_list(g.red.nest.ants, copy.red.nest.ants)) throw Fault("roundtrip: ants");
    if (g.surface.terrain != copy.surface.terrain || g.black.nest.terrain != copy.black.nest.terrain ||
        g.red.nest.terrain != copy.red.nest.terrain) throw Fault("roundtrip: terrain");
    if (g.surface.alarm != copy.surface.alarm || g.black.home_scent != copy.black.home_scent ||
        g.red.home_scent != copy.red.home_scent || g.black.trail_scent != copy.black.trail_scent ||
        g.red.trail_scent != copy.red.trail_scent) throw Fault("roundtrip: pheromones");
    if (g.yard.seeds != copy.yard.seeds) throw Fault("roundtrip: generation_seeds");
    if (g.type != copy.type) throw Fault("roundtrip: game.type");
    if (g.clocks.game_time != copy.clocks.game_time) throw Fault("roundtrip: game_time");
    loaded_life(copy, 1, copy.surface.life, copy.surface.ants);
    loaded_life(copy, 2, copy.black.nest.life, copy.black.nest.ants);
    loaded_life(copy, 3, copy.red.nest.life, copy.red.nest.ants);
}

struct Play : SessionInput {
    Catalogue& catalogue;
    Random rng;
    Game game;
    std::array<SaveBytes, 8> slots;
    std::optional<i16> last_save;
    Point held;
    int interval{};
    bool trace;
    std::uint32_t passes{}, steps{};
    std::uint64_t digest = 14695981039346656037ULL;
    Id phase{"startup"};

    Play(Catalogue& cat, std::uint64_t seed, const Game& prepared, bool verbose)
        : catalogue(cat), rng{seed}, game(prepared), trace(verbose) { game.input = this; }

    u16 picture(PictureWait p) override { return p.ticks; }
    Command relocate(const Game& g) override {
        std::vector<Command> choices;
        for (i16 x = 0; x < 12; ++x)
            for (i16 y = 0; y < 16; ++y)
                if (g.yard.black[x][y]) choices.push_back({Kind::yard_relocate_after_death, x, y});
        if (choices.empty()) throw Fault("SpecialXfer: no populated patch");
        ++catalogue.counts.at("yard.relocate_after_death").admitted;
        const auto choice = rng.one(choices);
        if (trace) std::cerr << passes << " yard.relocate_after_death " << choice.value.raw()
                             << ' ' << choice.y.raw() << '\n';
        return choice;
    }

    void tile(Command& c) {
        const auto& v = game.view;
        const bool surface = c.kind == Kind::experiment_wall || c.kind == Kind::experiment_scent ||
                             c.kind == Kind::spider_walk || c.kind == Kind::spider_target;
        i16 plane = v.plane;
        if (surface) plane = 1;
        else if (!plane || !rng.below(5)) plane = 1 + rng.pick(3);
        c.plane = plane;
        const int width = plane == 1 ? 128 : 64;
        auto point = [&](i16& x, i16& y) {
            if (plane == v.plane && rng.below(4)) {
                x = v.origin[0] + rng.pick(v.columns.raw());
                y = v.origin[1] + rng.pick(v.rows.raw());
            } else {
                x = rng.pick(width);
                y = rng.pick(64);
            }
        };
        point(c.value, c.y);
        // Uniform tile clicks alone almost never find an exchange or attack.
        // Occasionally pick an occupied tile, still subject to visibility,
        // mode, tool and the dispatcher's actual postcondition.
        if (c.kind == Kind::exchange && plane == 1 && game.creatures.spider.enabled && rng.below(2)) {
            c.value = game.creatures.spider.x >> 4;
            c.y = game.creatures.spider.y >> 4;
        } else if ((c.kind == Kind::exchange || c.kind == Kind::attack ||
                    c.kind == Kind::request_food || c.kind == Kind::spider_target) && rng.below(4)) {
            auto target = [&](const auto& ants) {
                if (!ants.end) return;
                const auto i = rng.pick(ants.end.raw());
                c.value = ants.x[i];
                c.y = ants.y[i];
            };
            if (plane == 1) target(game.surface.ants);
            else if (plane == 2) target(game.black.nest.ants);
            else target(game.red.nest.ants);
        }
        if (c.kind == Kind::drop) c.retain_load = rng.below(2) != 0;
        if (c.kind == Kind::experiment_wall || c.kind == Kind::experiment_dig) {
            point(held[0], held[1]);
            c.held_tiles = {&held, 1};
        }
        if (c.kind == Kind::experiment_wall || c.kind == Kind::experiment_scent)
            c.reverse = rng.below(2) != 0;
    }

    Command generate(Id id) {
        auto c = catalogue.commands.at(id);
        switch (c.kind) {
        case Kind::new_game: case Kind::speed: case Kind::yard_mode: c.value = rng.pick(4); break;
        case Kind::save: case Kind::load: {
            c.value = rng.pick(8);
            c.file_select = true;
            if (last_save && rng.below(2)) {
                c.value = *last_save;
                c.file_select = c.kind == Kind::load;
            }
            c.buffer = &slots[static_cast<std::size_t>(c.value.raw())];
            break;
        }
        case Kind::option_toggle: c.value = rng.pick(6); break;
        case Kind::plane: c.value = 1 + rng.pick(3); break;
        case Kind::map_mode: c.value = 4 + rng.pick(5); break;
        case Kind::edit_scent: c.value = rng.pick(6) - 1; break;
        case Kind::scroll: c.value = rng.pick(255) - 127; c.y = rng.pick(127) - 63; break;
        case Kind::center_tile: case Kind::walk: case Kind::dig: case Kind::pick_up: case Kind::drop:
        case Kind::attack: case Kind::request_food: case Kind::exchange: case Kind::spider_walk:
        case Kind::spider_target: case Kind::experiment_inspect: case Kind::experiment_wall:
        case Kind::experiment_dig: case Kind::experiment_add_ant: case Kind::experiment_add_food:
        case Kind::experiment_scent: case Kind::experiment_kill: tile(c); break;
        case Kind::help: {
            constexpr Window views[] = {Window::edit, Window::map, Window::yard, Window::history,
                                        Window::caste, Window::behavior, Window::player_help};
            c.window = rng.one(views);
            break;
        }
        case Kind::behavior_automatic: case Kind::caste_automatic: case Kind::release:
        case Kind::yard_queen_placement_mode: case Kind::window_focus_step: c.value = rng.pick(2); break;
        case Kind::dialog_choose: c.value = rng.pick(game.schedule.prompt == Prompt::yes_no ? 2 : 3); break;
        case Kind::dialog_save_decision:
        case Kind::behavior_preset: case Kind::caste_preset: c.value = rng.pick(3); break;
        case Kind::behavior_weights: case Kind::caste_weights:
        case Kind::health_warning: case Kind::colony_health_warning: return rng.one(catalogue.controls.at(c.kind));
        case Kind::history_toggle_series: c.value = rng.pick(10); break;
        case Kind::info_follow_link: c.value = rng.one(catalogue.links); break;
        case Kind::info_popup: c.value = rng.one(catalogue.popups); break;
        case Kind::recruit: {
            constexpr int counts[] = {5, 10, 1000};
            c.value = i16::wrap(rng.one(counts));
            break;
        }
        case Kind::yard_select_patch: case Kind::yard_transfer_patch:
        case Kind::yard_relocate_after_death: case Kind::yard_place_queen:
            c.value = rng.pick(12); c.y = rng.pick(16); break;
        case Kind::experiment_select_tool:
            c.value = rng.pick(7);
            if (c.value && rng.below(3)) c.subtype = rng.pick(c.value == 5 ? 5 : 2);
            break;
        case Kind::cheat:
            if (c.cheat == Cheat::add_ants || c.cheat == Cheat::remove_ants) c.value = rng.pick(2);
            c.elapsed = c.second_elapsed = 15 * 18;
            if (c.cheat == Cheat::payoff_animation) c.elapsed = 10 * 18;
            break;
        case Kind::window_focus_or_dismiss:
            if (!game.schedule.windows.empty()) c.window = rng.one(game.schedule.windows);
            break;
        case Kind::end_game_continue: c.elapsed = 100 * 18; break;
        default: break; // fixed selectors from command_catalogue
        }
        return c;
    }

    // The scenario grammar doesn't include every menu. Reject wrong-window,
    // wrong-tool and out-of-phase events that apply_command silently ignores.
    bool available(const Command& c) const {
        const auto& s = game.schedule;
        const auto front = s.windows.empty() ? Window::other : s.windows.front();
        if (c.plane && *c.plane != game.view.plane) return false;
        if (c.kind >= Kind::experiment_inspect && c.kind <= Kind::experiment_kill)
            return game.controls.experimental_tool.raw() ==
                   static_cast<int>(c.kind) - static_cast<int>(Kind::experiment_inspect);
        switch (c.kind) {
        case Kind::load: return !c.buffer->empty();
        case Kind::dialog_save_decision: return s.prompt == Prompt::save_decision;
        case Kind::dialog_choose: return s.prompt == Prompt::yes_no && c.value < 2;
        case Kind::dialog_continue: return modal_window(game);
        case Kind::end_game_continue: return s.open(Window::end_game);
        case Kind::yard_relocate_after_death: return s.relocating && game.yard.black[c.value][c.y];
        case Kind::yard_mating_flight: case Kind::yard_place_queen: return game.type == game_type::full;
        case Kind::map_mode: return s.open(Window::map);
        case Kind::map_traces_toggle: case Kind::population: case Kind::center_tile: return front == Window::map;
        case Kind::edit_scent: case Kind::minimap: case Kind::window_zoom:
        case Kind::window_resize: return front == Window::edit;
        case Kind::help: return c.window == Window::player_help ? game.player.mode <= 1 : front == c.window;
        case Kind::history_toggle_series: case Kind::history_inspect: return front == Window::history;
        case Kind::info_follow_link: case Kind::info_back: case Kind::info_popup: return front == Window::info;
        case Kind::behavior_display_toggle: return front == Window::behavior;
        case Kind::caste_display_toggle: return front == Window::caste;
        case Kind::experiment_enter: return game.type == game_type::quick &&
                                            (front == Window::edit || front == Window::map);
        case Kind::experiment_leave: return game.type == game_type::experimental &&
                                            (front == Window::edit || front == Window::map);
        case Kind::queen_drop_or_lift: return !game.player.mode && game.player.type == 0x40 &&
                                               !game.player.nest_started;
        case Kind::recruit: return c.value == 1000 || game.player.type != 0x40 || game.player.nest_started;
        case Kind::stop: case Kind::center: case Kind::release: case Kind::alarm_toggle:
            return game.player.mode <= 1;
        case Kind::window_close: case Kind::window_move: case Kind::window_lower:
        case Kind::window_focus_step: case Kind::window_focus_or_dismiss: return !s.windows.empty();
        default: return true;
        }
    }

    bool submit(Id id) {
        phase = id;
        const auto c = generate(id);
        // As in app/view.cpp, bring a distant selection into the logical
        // Edit viewport with ordinary scroll events. Otherwise the spider
        // usually faces an empty viewport between the two nests.
        const auto& v = game.view;
        if (c.kind == Kind::spider_target && game.controls.tool == game_tool::spider_target &&
            game.player.mode == 1 && v.plane == 1 && game.schedule.open(Window::edit)) {
            const i16 dx = c.value - v.origin[0], dy = c.y - v.origin[1];
            if (dx < 0 || dx >= v.columns) submit("view.scroll", {Kind::scroll, dx - v.columns / 2});
            if (dy < 0 || dy >= v.rows) submit("view.scroll", {Kind::scroll, 0, dy - v.rows / 2});
        }
        return submit(id, c);
    }

    bool submit(Id id, Command c) {
        phase = id;
        auto& counts = catalogue.counts.at(id);
        if (trace) {
            std::cerr << passes << ' ' << id << ' ' << c.value.raw() << ' ' << c.y.raw();
            if (c.plane) std::cerr << " plane=" << c.plane->raw();
            if (c.subtype) std::cerr << " subtype=" << c.subtype->raw();
            if (c.window != Window::other) std::cerr << " window=" << static_cast<int>(c.window);
            if (c.retain_load) std::cerr << " retain_load";
            if (c.reverse) std::cerr << " reverse";
            if (c.file_select) std::cerr << " file_select";
            for (const auto& p : c.held_tiles) std::cerr << " to=" << p[0].raw() << ',' << p[1].raw();
            if (c.kind == Kind::behavior_weights || c.kind == Kind::caste_weights)
                for (auto weight : c.weights) std::cerr << ' ' << weight.raw();
            std::cerr << '\n';
        }
        // CheatKeys.queen-right-edge covers the initial spill, but the
        // appended out-of-grid head violates live_position and SimQueenB/R
        // subsequently index LifeB/R with that same column.
        if (c.kind == Kind::cheat && game.player.x >= 62 &&
            (c.cheat == Cheat::create_black_queen || c.cheat == Cheat::create_red_queen)) {
            const auto& colony = c.cheat == Cheat::create_black_queen ? game.black : game.red;
            if (colony.nest.ants.end < ant_ids::nest_limit) {
                ++counts.avoided;
                if (trace) std::cerr << "avoided: queen outside nest\n";
                return false;
            }
        }
        // processEdit tests IsItYellow(MePlane,x,y) even when the displayed
        // plane is surface. The right half would read past LifeB or LifeR.
        const auto& v = game.view;
        if (c.kind == Kind::walk && c.plane == v.plane && v.plane == 1 && c.value >= 64 &&
            (game.player.plane == 2 || game.player.plane == 3) && !game.player.mode &&
            game.controls.tool == game_tool::normal && game.schedule.open(Window::edit) &&
            c.value >= v.origin[0] && c.value < v.origin[0] + v.columns &&
            c.y >= v.origin[1] && c.y < v.origin[1] + v.rows) {
            ++counts.avoided;
            if (trace) std::cerr << "avoided: IsItYellow outside nest\n";
            return false;
        }
        if (available(c)) {
            if (c.kind == Kind::save && c.file_select && !c.buffer->empty()) {
                open_prompt(game, Prompt::yes_no);
                if (!submit("dialog.choose")) throw Fault("overwrite prompt refused");
                if (game.schedule.dialog_result.value() != 0) {
                    ++counts.refused;
                    return false;
                }
            }
            if (game.dirty && !game.schedule.end_chooser &&
                (c.kind == Kind::new_game || c.kind == Kind::cancel_new_game || c.kind == Kind::load)) {
                open_prompt(game, Prompt::save_decision);
                if (!submit("dialog.save_decision")) throw Fault("save prompt refused");
                const auto decision = game.schedule.dialog_result.value();
                if (decision == 2 || (decision == 1 && !submit("session.save"))) {
                    ++counts.refused;
                    return false;
                }
                c.prompt_answered = true;
            }
            phase = id;
            Game trial = game;
            try {
                dispatch(trial, c, passes);
                game = std::move(trial);
                if (c.kind == Kind::save) last_save = c.value;
                ++counts.admitted;
                return true;
            } catch (const NotAdmitted&) {
                // Both preconditions and postconditions can refuse a command.
            } catch (const Fault& e) {
                check_zero_seed(trial, e);
                throw;
            }
        }
        if (trace) std::cerr << "refused\n";
        ++counts.refused;
        return false;
    }

    void commands() {
        if (game.clocks.paused && !rng.below(3)) submit("simulation.pause_toggle");
        if (!rng.below(interval)) {
            Id id = rng.one(command_catalogue()).id;
            // Mix unrestricted samples with follow-ups for multi-event tools.
            if (game.controls.tool == game_tool::life_transfer && !rng.below(2)) {
                constexpr Id transfer[] = {"view.focus_spider", "player.exchange", "player.exchange",
                                           "player.exchange_begin_or_cancel"};
                id = rng.one(transfer);
            } else if (game.player.mode == 1 && !rng.below(2)) {
                constexpr Id spider[] = {"spider.walk", "spider.target_begin_or_cancel", "spider.hunt_toggle",
                                         "spider.laser_toggle", "spider.target", "view.focus_spider"};
                id = rng.one(spider);
            } else if (game.type == game_type::experimental && !rng.below(3)) {
                constexpr Id tools[] = {"experiment.inspect", "experiment.wall", "experiment.dig",
                    "experiment.add_ant", "experiment.add_food", "experiment.scent", "experiment.kill"};
                const auto tool = game.controls.experimental_tool.raw();
                if (tool < 0 || tool > 6 || !rng.below(3)) id = "experiment.select_tool";
                else id = tools[tool];
            }
            submit(id);
            if (modal_window(game) && !submit("dialog.continue")) throw Fault("modal dismissal refused");
        }
    }

    void start_session() {
        Scenario start_game;
        start_game.game = rng.pick(4);
        auto& seeds = start_game.seeds;
        seeds.simulation = u16::wrap(1 + rng.below(65535));
        seeds.runtime = u32::wrap(rng.draw());
        for (auto& tick : seeds.startup_ticks) tick = u32::wrap(rng.draw());
        if (trace) std::cerr << "game=" << start_game.game.raw() << " S=" << seeds.simulation.raw()
            << " R=" << seeds.runtime.raw() << " ticks=" << seeds.startup_ticks[0].raw() << ','
            << seeds.startup_ticks[1].raw() << ',' << seeds.startup_ticks[2].raw() << '\n';
        start(game, start_game);
        game.audio.requests.clear();
        // Also let some games run for long stretches without menu changes.
        interval = rng.below(4) ? 2 : 16;
    }

    void run(const Game& prepared, std::uint32_t limit) {
        start_session();
        while (passes < limit) {
            commands();
            phase = "begin_pass";
            const bool stepped = begin_pass(game);
            if (game.schedule.open(Window::end_game)) {
                if (!submit("dialog.end_game_continue") || !submit("session.new_game"))
                    throw Fault("end-game chooser refused");
            }
            phase = "finish_pass";
            finish_pass(game);
            game.audio.requests.clear();
            phase = "snapshot";
            const auto row = snapshot(game, passes + 1);
            phase = "invariants";
            invariants(game, row);
            phase = "roundtrip";
            roundtrip(game, prepared);
            // FNV-1a over the canonical UTF-8 bytes with a single LF per pass.
            for (char byte : row)
                digest = (digest ^ static_cast<unsigned char>(byte)) * 1099511628211ULL;
            digest = (digest ^ 10) * 1099511628211ULL;
            if (stepped) ++steps;
            ++passes;
            if (trace) std::cerr << "pass " << passes << " digest " << std::hex << digest << std::dec << '\n';
        }
    }
};

template<class T>
T number(Id arg) {
    T value{};
    const auto end = arg.data() + arg.size();
    const auto [pos, error] = std::from_chars(arg.data(), end, value);
    if (error != std::errc{} || pos != end) throw Fault("invalid integer: " + std::string(arg));
    return value;
}
}  // namespace

int main(int argc, char** argv) {
    try {
        if (argc != 4 && !(argc == 5 && Id(argv[4]) == "--trace"))
            throw Fault("usage: soak SEED GAMES PASSES [--trace]");
        const auto seed = number<std::uint64_t>(argv[1]);
        const auto games = number<std::uint32_t>(argv[2]);
        const auto limit = number<std::uint32_t>(argv[3]);
        if (!limit || !games) throw Fault("expected positive games and passes");
        const auto* assets = std::getenv("SIMANT_ASSETS");
        if (!assets || !*assets) throw Fault("set SIMANT_ASSETS to the original game directory");
        const Data data(assets);
        Game prepared;
        data.prepare(prepared);
        Catalogue catalogue(data);
        for (std::uint32_t i = 0; i < games; ++i) {
            Play play(catalogue, seed + i, prepared, argc == 5);
            Id stop = "ok";
            try {
                try {
                    play.run(prepared, limit);
                } catch (const Fault& e) {
                    check_zero_seed(play.game, e);
                    throw;
                }
            } catch (ZeroSeed zero) {
                stop = zero.site;
            } catch (const std::exception& e) {
                std::cerr << "soak --seed " << seed + i << " --games 1 --passes " << play.passes + 1
                          << " at " << play.phase << ": " << e.what() << '\n';
                throw;
            }
            std::cout << "game " << seed + i << ' ' << play.passes << ' ' << play.steps << ' '
                      << std::hex << play.digest << std::dec << ' ' << stop << std::endl;
        }
        for (const auto& [id, counts] : catalogue.counts)
            std::cout << "command " << id << ' ' << counts.admitted << ' ' << counts.refused
                      << ' ' << counts.avoided << '\n';
        std::cout.flush();
        if (!std::cout) throw Fault("digest write failed");
    } catch (const std::exception& e) {
        std::cerr << "soak: " << e.what() << '\n';
        return 1;
    }
}
