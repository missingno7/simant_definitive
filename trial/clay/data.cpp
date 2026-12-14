#include "data.hpp"
#include <algorithm>

namespace ui {
static std::string cell(Location p) {
    return std::to_string(p.x) + ", " + std::to_string(p.y);
}

void Data::bind(const Session& s, Strings tr, int range, std::bitset<10> shown) {
    auto state = s.engine().state();
    table.clear();
    auto row = [&](L key, int ColonyInfo::*member) {
        table.push_back({tr(key), state.black.*member, state.red.*member});
    };
    row(L::adults, &ColonyInfo::adults);
    row(L::workers, &ColonyInfo::workers);
    row(L::soldiers, &ColonyInfo::soldiers);
    row(L::males, &ColonyInfo::males);
    row(L::young_queens, &ColonyInfo::young_queens);
    row(L::queens, &ColonyInfo::queens);
    row(L::brood, &ColonyInfo::census_brood);
    row(L::eggs, &ColonyInfo::eggs);
    row(L::larvae, &ColonyInfo::larvae);
    row(L::pupae, &ColonyInfo::pupae);
    row(L::food, &ColonyInfo::food);
    row(L::health, &ColonyInfo::health);

    points = s.history();
    constexpr int limits[]{0,32,16};
    first = range ? std::max(0,int(points.size())-limits[range]) : 0;
    points = points.subspan(first);
    int peak = 0;
    for (auto& p : points)
        for (auto key : series)
            if (shown[int(key)]) peak = std::max(peak,value(p,key));
    int unit = 1;
    while (peak > 40*unit) unit *= 10;
    if (peak > 20*unit) unit *= 2;
    ceiling = std::max(1,(peak+4*unit-1)/(4*unit))*4*unit;

    events.clear();
    fields.clear();
    orders.clear();
    lost = {};
    if (!s.pinned()) return;
    auto& pin = *s.pinned();
    auto& a = pin.last;
    if (pin.gone) lost = pin.death ? tr(*pin.death) : tr(pin.cause);
    identity = "#" + std::to_string(uint64_t(a.id));
    auto optional = [&](auto v) { return v ? tr(*v) : tr(L::none); };
    auto field = [&](L key, SV v) { fields.push_back({tr(key),std::string(v)}); };
    field(L::kind, tr(a.kind));
    field(L::colony, optional(a.colony));
    field(L::caste, tr(a.caste));
    field(L::activity, optional(a.activity));
    field(L::load, tr(a.load));
    field(L::heading, optional(a.direction));
    field(L::cell, cell(a.cell));
    field(L::plane, tr(a.cell.plane));
    field(L::controlled, tr(a.controlled ? L::yes : L::no));
    for (auto i=pin.recent.rbegin(); i!=pin.recent.rend(); ++i)
        events.push_back({std::to_string(i->step), tr(i->change), cell(i->to)});

    auto order = [&](Command cmd, L title, L tip) {
        auto admission = s.engine().can(cmd);
        auto reason = tr(admission);
        if (title == L::attack && admission == Admission::ineligible_individual && a.colony) {
            auto player = s.engine().individual(state.player.body);
            if (player && player->colony == a.colony) reason = tr(L::ally);
        }
        orders.push_back({cmd,tr(title),tr(tip),reason,admission == Admission::allowed});
    };
    order(Attack{a.id}, L::attack, L::attack_tip);
    order(RequestFood{a.id}, L::request_food, L::food_tip);
    order(Exchange{a.id}, L::exchange, L::exchange_tip);
    order(TargetPrey{a.id}, L::target_prey, L::prey_tip);
}
}
