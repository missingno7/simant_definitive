#include "model.hpp"
#include <algorithm>

using namespace simant;
using namespace trial;

Model::Model(Strings source) : strings(source) {
    auto add = [&](QString key, auto label) { labels.insert(key, text(label)); };
    add("title", Label::title);
    add("step", Label::step);
    add("inspector", Label::inspector);
    add("hint", Label::select_hint);
    add("unpin", Label::unpin);
    add("commands", Label::commands);
    add("transitions", Label::transitions);
    add("stats", Label::statistics);
    add("overview", Label::overview);
    add("history", Label::history);
    add("range", Label::range);
    add("all", Label::all);
    add("last32", Label::last32);
    add("last16", Label::last16);
    add("black", Side::black);
    add("red", Side::red);
    add("reset", Label::reset);
    add("zoomIn", Label::zoom_in);
    add("zoomOut", Label::zoom_out);
    for (auto key : series) names.append(text(key));
    refresh();
}

QString Model::plane() const {
    return text(session.pinned() ? session.pinned()->last.cell.plane : Plane::surface);
}

void Model::unpin() {
    session.unpin();
    refresh();
}

void Model::execute(int index) {
    const auto admission = session.apply(commands.at(index));
    if (admission != Admission::allowed) qWarning() << text(admission);
    refresh();
}

static QString cell(Location at) {
    return QString("%1, %2").arg(at.x).arg(at.y);
}

void Model::refresh() {
    auto history = session.history();
    if (!std::ranges::equal(samples, history, [](const auto& a, const auto& b) {
        return std::ranges::all_of(series, [&](Series s) { return value(a, s) == value(b, s); });
    })) {
        samples.assign(history.begin(), history.end());
        emit historyChanged();
    }
    const auto state = session.engine().state();
    census.clear();
    auto row = [&](Label label, int ColonyInfo::*member) {
        census.append(QStringList{text(label), QString::number(state.black.*member),
                                  QString::number(state.red.*member)});
    };
    row(Label::adults, &ColonyInfo::adults);
    row(Label::workers, &ColonyInfo::workers);
    row(Label::soldiers, &ColonyInfo::soldiers);
    row(Label::males, &ColonyInfo::males);
    row(Label::young_queens, &ColonyInfo::young_queens);
    row(Label::queens, &ColonyInfo::queens);
    row(Label::brood, &ColonyInfo::census_brood);
    row(Label::eggs, &ColonyInfo::eggs);
    row(Label::larvae, &ColonyInfo::larvae);
    row(Label::pupae, &ColonyInfo::pupae);
    row(Label::food, &ColonyInfo::food);
    row(Label::health, &ColonyInfo::health);

    fields.clear();
    commands.clear();
    orders.clear();
    recent.clear();
    loss.clear();
    identity.clear();
    if (const auto& pin = session.pinned()) {
        const auto& a = pin->last;
        identity = "#" + QString::number(quint64(a.id));
        if (pin->gone)
            loss = text(Label::gone) + "  ·  " + (pin->death ? text(*pin->death) : text(pin->cause));
        auto field = [&](Label label, QString detail) { fields.append(QStringList{text(label), detail}); };
        field(Label::kind, text(a.kind));
        field(Label::colony, optional(a.colony));
        field(Label::caste, text(a.caste));
        field(Label::activity, optional(a.activity));
        field(Label::load, text(a.load));
        field(Label::heading, optional(a.direction));
        field(Label::cell, cell(a.cell));
        field(Label::plane, text(a.cell.plane));
        field(Label::controlled, text(a.controlled ? Label::yes : Label::no));

        for (auto it = pin->recent.rbegin(); it != pin->recent.rend(); ++it) {
            QString detail = cell(it->to);
            if (it->change == Change::turned) detail = optional(it->direction);
            if (it->change == Change::changed_activity) detail = optional(it->activity);
            if (it->change == Change::removed) detail = text(it->cause);
            recent.append(QStringList{QString::number(it->step), text(it->change), detail});
        }
        const auto player = session.engine().individual(state.player.body);
        auto order = [&](Label action, Label tip, Command command) {
            commands.push_back(command);
            const auto result = session.engine().can(command);
            const bool ally = action == Label::attack && result == Admission::ineligible_individual &&
                              player && a.colony && player->colony == a.colony;
            orders.append(QVariantMap{{"action", text(action)}, {"tip", text(tip)},
                {"reason", ally ? text(Label::ally) : text(result)}, {"allowed", result == Admission::allowed}});
        };
        order(Label::attack, Label::attack_tip, Attack{a.id});
        order(Label::request_food, Label::food_tip, RequestFood{a.id});
        order(Label::exchange, Label::exchange_tip, Exchange{a.id});
        order(Label::target_prey, Label::prey_tip, TargetPrey{a.id});
    }
    emit changed();
}
