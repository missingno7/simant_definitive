#include "screen.hpp"

namespace painter {
using namespace simant;
using std::to_string;

static string coordinates(Location loc) {
    return to_string(loc.x)+", "+to_string(loc.y);
}

void Bindings::read(const Session& s, Strings tr) {
    *this = {};
    auto state = s.engine().state();
    auto counts = [&](Label label, int ColonyInfo::*member) {
        table.push_back({label,{state.black.*member,state.red.*member}});
    };
    counts(Label::adults,&ColonyInfo::adults);
    counts(Label::workers,&ColonyInfo::workers);
    counts(Label::soldiers,&ColonyInfo::soldiers);
    counts(Label::males,&ColonyInfo::males);
    counts(Label::young_queens,&ColonyInfo::young_queens);
    counts(Label::queens,&ColonyInfo::queens);
    counts(Label::brood,&ColonyInfo::census_brood);
    counts(Label::eggs,&ColonyInfo::eggs);
    counts(Label::larvae,&ColonyInfo::larvae);
    counts(Label::pupae,&ColonyInfo::pupae);
    counts(Label::food,&ColonyInfo::food);
    counts(Label::health,&ColonyInfo::health);
    if (!s.pinned()) return;
    const auto& pin = *s.pinned();
    const auto& a = pin.last;
    auto optional = [&](auto v) { return string(v ? tr(*v) : tr(Label::none)); };
    identity = "#"+to_string(std::uint64_t(a.id));
    fields = {
        {Label::kind,string(tr(a.kind))},
        {Label::colony,optional(a.colony)},
        {Label::caste,string(tr(a.caste))},
        {Label::activity,optional(a.activity)},
        {Label::load,string(tr(a.load))},
        {Label::heading,optional(a.direction)},
        {Label::cell,coordinates(a.cell)},
        {Label::plane,string(tr(a.cell.plane))},
        {Label::controlled,string(tr(a.controlled ? Label::yes : Label::no))}
    };
    if (pin.gone) loss = string(tr(Label::gone))+"  /  "+string(pin.death ? tr(*pin.death) : tr(pin.cause));
    for (auto it=pin.recent.rbegin(); it!=pin.recent.rend(); ++it) {
        string detail = coordinates(it->to);
        if (it->change==Change::turned) detail=optional(it->direction);
        if (it->change==Change::changed_activity) detail=optional(it->activity);
        if (it->change==Change::removed) detail=tr(it->cause);
        recent.push_back({to_string(it->step),string(tr(it->change)),detail});
    }

    auto order = [&](Label name, Label tip, Command command) {
        auto admission = s.engine().can(command);
        auto reason = tr(admission);
        if (name==Label::attack && admission==Admission::ineligible_individual && a.colony) {
            auto player = s.engine().individual(state.player.body);
            if (player && player->colony==a.colony) reason=tr(Label::ally);
        }
        orders.push_back({name,tip,command,reason,admission==Admission::allowed});
    };
    order(Label::attack,Label::attack_tip,Attack{a.id});
    order(Label::request_food,Label::food_tip,RequestFood{a.id});
    order(Label::exchange,Label::exchange_tip,Exchange{a.id});
    order(Label::target_prey,Label::prey_tip,TargetPrey{a.id});
}
} // namespace painter
