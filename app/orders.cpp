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
  if (playerAt(at) && state.player.selection == Selection::none) {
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
// IsItYellow: both queen marks belong to the player. Spider picking uses
// squared native-pixel distance, including the surrounding leg area.
bool Game::playerAt(Location at) const {
  if (!actor || actor->cell.plane != at.plane)
    return false;
  if (spider()) {
    int x = at.x * 16 + 8 - state.spider->x_sixteenths;
    int y = at.y * 16 + 8 - state.spider->y_sixteenths;
    return x * x + y * y < 512;
  }
  auto c = game.inspect(at);
  return c && c->occupant && c->occupant->controlled;
}

void Game::open(Location at) {
  bool own = playerAt(at);
  if (!own && !game.inspect(at).value().occupant) {
    held = false;
    return;
  }
  show(Layer::orders);
  target = own ? actor->cell : at;
  actions = own ? orders(*target) : std::vector<Order>{};
}

void Game::orderKey(const Order &o) {
  if (o.id == "r10" && ctrl)
    apply(Recruit{RecruitCount::all});
  else
    apply(o.command);
}

// processEdit and processSpider: double click requests a specific verb,
// including a pickup attempt on bare ground. Never substitute walking.
void Game::go(Location at, bool act) {
  if (human()) {
    if (!tool)
      open(at);
    else {
      stroke = {at};
      paintStroke();
      stroke.clear();
    }
    return;
  }
  if (!actor)
    return;
  auto c = game.inspect(at).value();
  auto id = c.occupant ? c.occupant->id : IndividualId{};
  if (state.player.selection == Selection::body) {
    if (!c.occupant && state.spider && at.plane == Plane::surface)
      id = state.spider->id;
    if (apply(Exchange{id, at}))
      focusPlayer();
    return;
  }
  if (state.player.selection == Selection::prey) {
    apply(TargetPrey{id});
    return;
  }
  if (!act && playerAt(at)) {
    if (!c.occupant || c.occupant->part != Segment::tail)
      focusPlayer();
    return;
  }
  if (spider()) {
    if (act && game.can(TargetPrey{id}) == Admission::allowed)
      apply(TargetPrey{id});
    else
      apply(SpiderWalk{at, act});
  } else if (!act)
    apply(Walk{at});
  else if (c.occupant && !c.occupant->controlled &&
           c.occupant->caste != Caste::brood) {
    if (actor->colony == c.occupant->colony)
      apply(RequestFood{id});
    else
      apply(Attack{id});
  } else if (at.plane != Plane::surface &&
             game.can(Dig{at}) == Admission::allowed)
    apply(Dig{at});
  else if (actor->load != Load::none)
    apply(Drop{at});
  else
    apply(PickUp{at});
}

// MapAreaEvent forwards Shift (including a double click) to processEdit.
// With AutoTrack off, update just the inverted lens until release.
bool Game::viewInput(Input in) {
  using A = Action;
  auto p = in.at;
  auto at = pick(p);
  if (in.action == A::press && at) {
    mapDrag = over(p) == 1 && !shift;
    doublePress = (in.delta & 2) != 0;
    pressed = true;
    first = at;
    cursor.reset();
    drag = false;
    if (mapDrag) {
      mapFocus = at;
      if (autoTrack || doublePress)
        world.show(*at);
      if (doublePress) {
        raise(0);
        mapFocus.reset();
        pressed = mapDrag = false;
      }
    } else {
      if (over(p) == 0)
        teach(LessonGoal::focus_local);
      if (human()) {
        if (tool) {
          repeatStroke = 0;
          stroke = {*at};
          paintStroke();
        } else if (game.inspect(*at)->occupant) {
          held = true;
          open(*at);
        }
      }
    }
    return true;
  }
  if (!pressed || !first)
    return false;
  if (mapDrag) {
    if (mapScale > 1 && (p.x != last.x || p.y != last.y)) {
      drag = true;
      mapX += last.x - p.x;
      mapY += last.y - p.y;
      mapFocus.reset();
    } else if (!drag && at && over(p) == 1)
      mapFocus = at;
    if (mapFocus && (autoTrack || in.action == A::release))
      world.show(*mapFocus);
    if (in.action == A::release) {
      pressed = mapDrag = false;
      mapFocus.reset();
    }
  } else if (!stroke.empty()) {
    extendStroke(in, over(origin) == over(p) ? at : std::nullopt);
  } else {
    if (over(origin) == 0 &&
        std::abs(p.x - origin.x) + std::abs(p.y - origin.y) > px(7))
      drag = true;
    if (drag) {
      world.pan(last.x - p.x, last.y - p.y);
      teach(LessonGoal::scroll_or_wait);
    }
    if (in.action == A::release) {
      pressed = false;
      if (!drag && !held && !human())
        go(*first, doublePress);
    }
  }
  last = p;
  return true;
}

void Game::menu() {
  auto at = *target;
  bool own = actor && actor->cell == at;
  String id = !own ? "panel.inspect" : founder() ? "menu.queen"
                                : spider() ? "menu.spider" : "menu.worker";
  auto &im = image(id);
  Point p = held ? origin : world.project(at);
  if (!own) {
    p = world.project(at);
    p.x += world.zoom * 8;
    p.y -= world.zoom * 24;
  }
  if (p.x + im.width * u > W)
    p.x -= im.width * u;
  if (p.y + im.height * u > H)
    p.y -= im.height * u;
  auto b = popup(im.width, im.height, p);
  pic(id, b, u);
  if (own) {
    constexpr const char *worker[] = {"five", "ten", "release", "all", "exchange", "help"};
    constexpr const char *queen[] = {"digHole", "startBrood", "help"};
    constexpr const char *hunter[] = {"target", "hunt", "exchange", "help"};
    auto rows = founder() ? queen : spider() ? hunter : worker;
    int n = founder() ? 2 : spider() ? 3 : 5;
    for (int j = 0; j <= n; ++j) {
      auto key = id + "." + rows[j];
      bool overItem = contains(piece(b, key), pointer);
      if (j == n) {
        hotPicture(
            b, key, "askHelp", tr("help"),
            [this] {
              held = false;
              helpContext(spider() ? 0x20100 : founder() ? 0x30100 : 0x10100);
            },
            overItem);
        continue;
      }
      auto o = actions.at(size_t(!founder() && !spider() && j == 4 ? 5 : j));
      hotPicture(
          b, key, o.id + "Order", o.label,
          [this, o] {
            bool all = o.id == "r10" && shift;
            close();
            if (all)
              apply(Recruit{RecruitCount::all});
            else
              orderKey(o);
          },
          overItem, reason(game.can(o.command)));
    }
    return;
  }
  // win_DrawExamineWindow: lists 1100..1103. An occupancy mark without
  // a matching list entry has mode zero.
  auto a = game.inspect(at).value().occupant.value();
  int row = lifeRow(a);
  int activity = int(a.activity.value_or(Activity::random));
  text(sub(b, 2, 2, 77, 13, u),
       row ? assets.lineAt(1101, row)
           : assets.lineAt(1100, a.brood_phase.value_or(0)),
       13);
  text(sub(b, 3, 28, 75, 19, u), assets.lineAt(1102, activity), 13);
  text(sub(b, 3, 64, 75, 16, u), assets.lineAt(1103, row), 13);
}
} // namespace frontend
