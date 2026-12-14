#include "four.hpp"
namespace four {
String Game::reason(Admission a) const {
  static constexpr const char *keys[]{"",
                                      "invalid",
                                      "outside",
                                      "plane",
                                      "over",
                                      "pending",
                                      "stale",
                                      "stale",
                                      "noPlayer",
                                      "needAnt",
                                      "needSpider",
                                      "needQueen",
                                      "needSurface",
                                      "deeper",
                                      "targeting",
                                      "here",
                                      "idle",
                                      "wrong",
                                      "loaded",
                                      "unloaded",
                                      "missing",
                                      "ineligible",
                                      "room",
                                      "requiresFull",
                                      "tooSmall",
                                      "noColony",
                                      "noBreeders",
                                      "noQueens",
                                      "range",
                                      "lesson",
                                      "requiresQuick",
                                      "experiment"};
  return a == Admission::allowed ? "" : ui.tr(keys[int(a)]);
}

String Game::caste(Caste c) const {
  static constexpr const char *keys[]{"ant",   "brood", "worker", "soldier",
                                      "male",  "young", "queen",  "replete",
                                      "fight", "ant"};
  return ui.tr(keys[int(c)]);
}

String Game::name(const CellInfo &c) const {
  String s;
  if (c.creature)
    s = tr(c.creature->species == Species::sowbug    ? "bug"
           : c.creature->species == Species::antlion ? "lion"
                                                     : "pillar");
  if (state.spider && c.at.plane == Plane::surface &&
      state.spider->x_sixteenths / 16 == c.at.x &&
      state.spider->y_sixteenths / 16 == c.at.y)
    s = tr("spider");
  if (c.occupant) {
    auto &a = *c.occupant;
    if (!s.empty())
      s += " / ";
    s += tr(a.controlled            ? "yellow"
            : a.colony == Side::red ? "red"
                                    : "black") +
         " ";
    s += a.brood_phase ? tr(*a.brood_phase <= 2   ? "egg"
                            : *a.brood_phase <= 5 ? "larva"
                                                  : "pupa")
                       : caste(a.caste);
  }
  if (c.food)
    s += (s.empty() ? "" : "  ") + tr("food") + " " + to_string(c.food);
  if (!s.empty())
    return s;
  if (c.entrance)
    return tr(c.entrance->colony == Side::red ? "red" : "black") + " " +
           tr(c.at.plane == Plane::surface ? "hill" : "exit");
  if (c.pebble)
    return tr("stone");
  const char *names[] = {"ground", "floor",    "rocks", "wall",   "lion",
                         "rain",   "tunnel",   "dirt",  "grass",  "water",
                         "water",  "entrance", "exit",  "object", "outlet"};
  return tr(names[int(c.terrain)]);
}
std::vector<Order> Game::orders(Location at) const {
  std::vector<Order> out;
  if (human())
    return out;
  auto add = [&](String id, String key, Command command, bool always = false) {
    if (always || game.can(command) == Admission::allowed)
      out.push_back({id, tr(id), key, command});
  };
  if (actor && actor->cell == at) {
    if (founder()) {
      add("open", "1", QueenDropOrLift{}, true);
      add("found", "2", FoundNest{}, true);
    } else if (spider()) {
      add("chase", "1", SelectTarget{Selection::prey}, true);
      add("prey", "2", ToggleSpider{SpiderAbility::hunt}, true);
    } else {
      add("r5", "1", Recruit{RecruitCount::five}, true);
      add("r10", "2", Recruit{RecruitCount::ten}, true);
      add("rh", "3", Release{ReleaseCount::half}, true);
      add("ra", "4", Release{ReleaseCount::all}, true);
      add("alarm", "0", SetAlarm{!state.player.depositing_alarm}, true);
    }
    add("exchange", "X", SelectTarget{Selection::body}, true);
    add("drop", "D", Drop{at});
    add("pick", "E", PickUp{at});
    add("stop", "S", Stop{});
    return out;
  }
  auto c = game.inspect(at).value();
  auto id = c.occupant ? c.occupant->id : IndividualId{};
  if (!c.occupant && state.spider &&
      game.individual(state.spider->id)->cell == at)
    id = state.spider->id;
  if (state.player.selection != Selection::none) {
    if (state.player.selection == Selection::body)
      add("exchange", "X", Exchange{id}, true);
    else
      add("chase", "T", TargetPrey{id}, true);
    return out;
  }
  if (id != IndividualId{}) {
    add("attack", "T", Attack{id});
    add("ask", "R", RequestFood{id});
    add("chase", "T", TargetPrey{id});
  }
  add("dig", "G", Dig{at});
  add("drop", "D", Drop{at});
  if (c.food || c.liftable || c.pebble || c.occupant)
    add(c.food && state.player.hungry ? "eat" : "pick", "E", PickUp{at});
  if (spider())
    add("walk", "W", SpiderWalk{at}, true);
  else
    add(c.entrance ? (at.plane == Plane::surface ? "enter" : "leave") : "walk",
        "W", Walk{at}, true);
  if (id != IndividualId{})
    add("exchange", "X", Exchange{id});
  return out;
}
void Game::open(Location at) {
  show(Layer::orders);
  target = at;
  actions = orders(at);
}
void Game::go(Location at, bool act) {
  if (human()) {
    if (tool == 0)
      open(at);
    else {
      stroke = {at};
      paintStroke();
    }
    return;
  }
  if (actor && actor->cell == at && state.player.selection == Selection::none) {
    open(at);
    return;
  }
  bool choosing = state.player.selection != Selection::none;
  auto list = orders(at);
  for (auto &o : list)
    if (choosing || act || o.key == "W") {
      if (apply(o.command)) {
        landing = at;
        feedback = 450;
        if (choosing)
          focusPlayer();
      }
      return;
    }
}
std::vector<String> Game::variants() const {
  static const std::vector<String> choices[] = {
      {},
      {"wall", "rocks"},
      {"dig", "fill"},
      {"black", "red"},
      {"one", "scatter"},
      {"blackHome", "blackTrail", "redHome", "redTrail", "alarm"},
      {"spray", "stream"}};
  return choices[tool];
}
void Game::paintStroke() {
  if (stroke.empty())
    return;
  landing = stroke.back();
  feedback = 450;
  switch (tool) {
  case 1:
    apply(PaintWall{stroke, ctrl ? Barrier::erase : Barrier(variant)});
    break;
  case 2:
    apply(Excavate{stroke, variant == 1});
    break;
  case 3:
    apply(PlaceAnt{stroke, Side(variant)});
    break;
  case 4:
    apply(PaintFood{stroke, bool(variant % 2), ctrl});
    break;
  case 5:
    apply(PaintScent{stroke, Scent((variant + 1) % 5), ctrl});
    break;
  case 6:
    apply(Kill{stroke, variant == 0});
    break;
  }
  stroke.clear();
}
void Game::change(int i, Point p) {
  auto b = wells[i];
  int lower = std::clamp((p.y - b.y) * 65535 / b.h, 0, 65535);
  int right =
      std::clamp(lower / 2 + (p.x - middle(b).x) * 65535 / b.w, 0, lower);
  auto a = Uint16(65535 - lower), d = Uint16(lower - right), s = Uint16(right);
  teach(i ? LessonGoal::focus_caste : LessonGoal::focus_behavior);
  if (i)
    apply(SetCaste{a, d, s});
  else
    apply(SetBehavior{a, d, s});
}
} // namespace four
