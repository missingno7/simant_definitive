#include "game.hpp"

namespace frontend {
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
void Game::menu() {
  auto at = *target;
  auto c = game.inspect(at).value();
  auto p = world.project(at);
  if (!contains(world.area, p))
    p = pointer;
  p.x += world.zoom * 9;
  p.y -= px(12);
  if (actor && actor->cell == at && !held) {
    int id = founder() ? 4502 : spider() ? 4504 : 4500;
    int win = founder() ? 8 : spider() ? 32 : 7;
    int n = founder() ? 2 : spider() ? 3 : 5;
    auto b = popup(image(id).width, image(id).height, p);
    pic(id, b, u);
    for (int j = 0; j < n; j++) {
      auto o = actions.at(size_t(!founder() && !spider() && j == 4 ? 5 : j));
      auto status = game.can(o.command);
      hotPicture(
          b, win, 1, 2 + j, o.id + "Order", o.label,
          [this, o] {
            close();
            apply(o.command);
          },
          false, reason(status), status != Admission::allowed);
      if (status != Admission::allowed) {
        auto a = crop(win, 1, 2 + j);
        fillBox(sub(b, a.x, a.y, a.w, a.h, u), silver, 0, 145);
      }
    }
    hotPicture(b, win, 1, n + 2, "askHelp", tr("help"), [this] {
      helpOn(founder()  ? "The New Queen"
             : spider() ? "The Spider"
                        : "The Yellow Ant");
    });
    return;
  }
  auto b = popup(82, 86, p);
  pic(4510, b, u);
  text(sub(b, 2, 2, 78, 13, u), name(c), 13);
  if (c.occupant) {
    auto &a = *c.occupant;
    if (a.activity)
      text(sub(b, 3, 28, 76, 19, u), tr("act" + to_string(int(*a.activity))),
           13);
    text(sub(b, 3, 64, 76, 16, u), tr(loads[int(a.load)]), 13);
  } else
    fillBox(sub(b, 2, 16, 78, 67, u), 0xc3c3c3);
  control(b, "askInfo", tr("info"), [this, c] {
    constexpr int cards[] = {130, 164, 140, 141, 143, 144, 145, 142, 150, 130};
    card = c.occupant   ? cards[int(c.occupant->caste)]
           : c.food     ? 173
           : c.entrance ? 147
                        : 128;
    close();
    raise(5);
  });
}
} // namespace frontend
