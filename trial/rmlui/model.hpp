#pragma once
#include "graph.hpp"

namespace ui {
using namespace simant;
using std::string;
using std::to_string;

struct Row {
    string label, text, detail;
    bool enabled = false;
};

struct Model {
    Session game;
    Strings strings;
    Graph graph;
    std::vector<Row> facts, events, orders, census;
    std::vector<Command> commands;
    bool pinned = false, expanded = false;
    string status, step, plane, range, toggle;
    Rml::DataModelHandle handle;

    explicit Model(Strings s) : strings(s), graph(s) {}
    string tr(auto key) const { return string(strings(key)); }
    string optional(auto key) const { return key ? tr(*key) : tr(Label::none); }
    static string cell(Location l) { return to_string(l.x) + ", " + to_string(l.y); }

    void bind(Rml::Context& context) {
        auto m = context.CreateDataModel("game");
        handle = m.GetModelHandle();
        auto row = m.RegisterStruct<Row>();
        row.RegisterMember("label", &Row::label);
        row.RegisterMember("text", &Row::text);
        row.RegisterMember("detail", &Row::detail);
        row.RegisterMember("enabled", &Row::enabled);
        m.RegisterArray<std::vector<Row>>();
        auto line = m.RegisterStruct<Line>();
        line.RegisterMember("name", &Line::name);
        line.RegisterMember("colour", &Line::colour);
        line.RegisterMember("selected", &Line::selected);
        m.RegisterArray<std::vector<Line>>();
        m.RegisterArray<std::vector<string>>();
        auto bind = [&](string name, auto& data) {
            require(m.Bind(name, &data), "Cannot bind " + name);
        };
        bind("pinned", pinned);
        bind("expanded", expanded);
        bind("status", status);
        bind("step", step);
        bind("plane", plane);
        bind("range", range);
        bind("toggle", toggle);
        bind("facts", facts);
        bind("events", events);
        bind("orders", orders);
        bind("census", census);
        bind("lines", graph.lines);
        bind("ticks", graph.ticks);
        bind("first", graph.first);
        bind("last", graph.last);
        auto label = [&](string name, Label key) {
            require(m.BindFunc(name, [this,key](Rml::Variant& v){ v = tr(key); }), "Missing label " + name);
        };
        label("inspect", Label::inspector);
        label("hint", Label::select_hint);
        label("unpin", Label::unpin);
        label("changes", Label::transitions);
        label("actions", Label::commands);
        label("statistics", Label::statistics);
        label("overview", Label::overview);
        label("history", Label::history);
        label("span_label", Label::range);
        label("series", Label::series);
        label("reset", Label::reset);
        label("zoom_in", Label::zoom_in);
        label("zoom_out", Label::zoom_out);
        bind("black", black);
        bind("red", red);
    }
    string black = tr(Side::black), red = tr(Side::red);

    void refresh() {
        auto state = game.engine().state();
        step = tr(Label::step) + " " + to_string(state.step);
        toggle = tr(expanded ? Label::collapse : Label::expand);
        range = tr(graph.range == 0 ? Label::all : graph.range == 1 ? Label::last32 : Label::last16);
        graph.update(game.history());
        census.clear();
        auto count = [&](Label label, int ColonyInfo::*member) {
            census.push_back({tr(label), to_string(state.black.*member), to_string(state.red.*member)});
        };
        count(Label::adults, &ColonyInfo::adults);
        count(Label::workers, &ColonyInfo::workers);
        count(Label::soldiers, &ColonyInfo::soldiers);
        count(Label::males, &ColonyInfo::males);
        count(Label::young_queens, &ColonyInfo::young_queens);
        count(Label::queens, &ColonyInfo::queens);
        count(Label::brood, &ColonyInfo::census_brood);
        count(Label::food, &ColonyInfo::food);
        count(Label::health, &ColonyInfo::health);
        pinned = game.pinned().has_value();
        if (pinned) inspect(*game.pinned(), state.player.body);
        handle.DirtyAllVariables();
    }

    void inspect(const Pin& pin, IndividualId player) {
        auto& ant = pin.last;
        status = pin.gone ? tr(Label::gone) + "  /  " + (pin.death ? tr(*pin.death) : tr(pin.cause)) : "";
        facts.clear();
        auto field = [&](Label key, string value) { facts.push_back({tr(key), value, {}}); };
        field(Label::identity, "#" + to_string(uint64_t(ant.id)));
        field(Label::kind, tr(ant.kind));
        field(Label::colony, optional(ant.colony));
        field(Label::caste, tr(ant.caste));
        field(Label::activity, optional(ant.activity));
        field(Label::load, tr(ant.load));
        field(Label::heading, optional(ant.direction));
        field(Label::cell, cell(ant.cell));
        field(Label::plane, tr(ant.cell.plane));
        field(Label::controlled, tr(ant.controlled ? Label::yes : Label::no));
        events.clear();
        for (auto it = pin.recent.rbegin(); it != pin.recent.rend(); ++it)
            events.push_back({to_string(it->step), tr(it->change), cell(it->to)});

        auto controlled = game.engine().individual(player);
        bool ally = controlled && ant.colony && controlled->colony == ant.colony;
        orders.clear();
        commands.clear();
        auto order = [&](Label key, Label tip, Command command) {
            commands.push_back(command);
            auto reason = game.engine().can(command);
            bool same = key == Label::attack && ally && reason == Admission::ineligible_individual;
            orders.push_back({tr(key), same ? tr(Label::ally) : tr(reason), tr(tip), reason == Admission::allowed});
        };
        order(Label::attack, Label::attack_tip, Attack{ant.id});
        order(Label::request_food, Label::food_tip, RequestFood{ant.id});
        order(Label::exchange, Label::exchange_tip, Exchange{ant.id});
        order(Label::target_prey, Label::prey_tip, TargetPrey{ant.id});
    }
};
} // namespace ui
