#include "game.hpp"
#include <cmath>

namespace frontend {
void Game::resetEdit() {
  mapFocus.reset();
  miniPress = miniDrag = mapDrag = toolPress = false;
  flyout = editScent = -1;
  std::fill_n(variantsByTool, 7, 0);
  scenes.clear();
  stagedMotion = false;
  world.laser.reset();
  world.pose.reset();
  world.resetViews();
  trailMap.clear();
}

// DoAntMoveY: when an advance covers several steps, keep the last
// reported heading and load at each intermediate player position.
// Relocations and changes of plane cut directly to the new observation.
void Game::editTransitions(const std::vector<Transition> &changes) {
  if (stagedMotion && !changes.empty()) {
    stagedMotion = false;
    scenes.clear();
    world.pose.reset();
  }
  if (!actor || spider() || !scenes.empty())
    return;
  std::vector<const Transition *> poses;
  for (auto &t : changes) {
    if (t.subject != actor->id)
      continue;
    if (t.change == Change::relocated || t.change == Change::changed_plane ||
        t.change == Change::took_control)
      poses.clear();
    if (t.change != Change::moved && t.change != Change::turned &&
        t.change != Change::changed_form)
      continue;
    if (!poses.empty() && poses.back()->step == t.step)
      poses.back() = &t;
    else
      poses.push_back(&t);
  }
  constexpr int intervals[] = {21, Engine::normal, 4, 1};
  for (size_t i = 1; i < poses.size(); ++i) {
    auto &t = *poses[i - 1];
    if (t.to.plane != actor->cell.plane || !t.direction)
      continue;
    Occupant a{t.subject,   t.colony.value(), t.caste,
               t.load,      Segment::whole,   t.activity,
               t.direction, t.brood_phase,    true};
    scenes.push_back({{t.to, a}, (intervals[speed] * 55 + 2) / 3});
  }
  if (!scenes.empty()) {
    stagedMotion = true;
    world.pose = scenes.front().pose;
  }
}

void Game::editTime(int ms) {
  if (pressed && !stroke.empty() && tool >= 5 && over(origin) == over(pointer))
    extendStroke({Action::hover, pointer}, pick(pointer));
  if (pressed && first && !drag && !mapDrag && !held && !human() &&
      !doublePress && !shift && state.player.selection == Selection::none &&
      now - downAt >= 6 * 55 &&
      (playerAt(*first) || game.inspect(*first)->occupant)) {
    held = true;
    open(*first);
  }
  if (stagedMotion && !world.snapshot)
    return;
  while (!scenes.empty() && ms >= scenes.front().duration) {
    ms -= scenes.front().duration;
    scenes.pop_front();
    world.pose.reset();
    if (!scenes.empty())
      world.pose = scenes.front().pose;
    world.invalidate();
  }
  if (!scenes.empty())
    scenes.front().duration -= ms;
  else
    stagedMotion = false;
}

// DoLaserFire draws two lines displaced by (1, 1) and a 3x3 hit
// on each native raster before display scaling.
void Camera::Laser::draw(render::Canvas canvas, bool map) const {
  int x = from.x_sixteenths, y = from.y_sixteenths;
  int tx = to.x * 16 + 7, ty = to.y * 16 + 7;
  if (map) {
    x = x / 16 * 4;
    y = y / 16 * 4;
    tx = to.x * 4;
    ty = to.y * 4;
  }
  canvas.line(x, y, tx, ty, ink);
  canvas.line(x + 1, y + 1, tx + 1, ty + 1, ink);
  canvas.fill(tx, ty, 3, 3, map ? mapHit : editHit);
}

void Game::local() {
  if (yard && world.plane != Plane::surface)
    world.switchPlane(Plane::surface);
  world.setLayer(editScent >= 0 ? editScent : scent == 6 ? 0 : scent);
  world.draw(ui, game, cursor);
  auto a = world.area;
  check(SDL_SetRenderClipRect(r, &a));
  // DoWater stamps the raindrops into terrain. DrawMapFoot is confined
  // to Map. Neither uses a second stretched bitmap over the Edit tiles.
  if (!world.layer)
    balloon(a, world.zoom);
  check(SDL_SetRenderClipRect(r, nullptr));
}

void Game::focusPlayer() {
  if (actor) {
    cursor.reset();
    if (actor->cell.plane != world.plane)
      scent = 0;
    world.show(actor->cell, true);
    edgePan = false;
    teach(LessonGoal::center_player);
  }
}
void Game::view(Plane plane) {
  close();
  yard = false;
  cursor.reset();
  tracking = false;
  scent = 0;
  editScent = -1;
  mapScale = mapGoal = 1;
  mapX = mapY = 0;
  if (plane != world.plane)
    world.switchPlane(plane);
  if (plane == Plane::surface)
    teach(LessonGoal::view_surface);
}

// YellowBirth, AnimYellowFight, AnimYellowInsane. Work only on pose
// copies. TickCount advances every 55 ms, MacTickCount = 3 * TickCount.
// Local choices never consume a simulation draw (D12).
void Game::editEvent(const Event &e, const std::optional<Individual> &old) {
  if (auto alarm = std::get_if<Alarm>(&e.data))
    editScent = alarm->depositing ? 1 : 0;
  if (std::holds_alternative<Transferred>(e.data)) {
    resetEdit();
    return;
  }
  if (auto hit = std::get_if<LaserHit>(&e.data)) {
    world.laser = Camera::Laser{*hit, e.place, art.colour(3), art.colour(2),
                                art.colour(1)};
    return;
  }
  auto add = [&](Camera::Pose pose, int duration) {
    if (stagedMotion) {
      scenes.clear();
      stagedMotion = false;
    }
    if (scenes.empty()) {
      world.pose = pose;
      world.invalidate();
    }
    scenes.push_back({pose, duration});
  };
  Camera::Pose pose{e.place, {}};
  auto &body = pose.body;
  body.controlled = true;
  body.colony = Side::black;
  if (auto phase = std::get_if<BroodDevelopment>(&e.data)) {
    body.caste = Caste::brood;
    if (phase->phase == 2) {
      body.brood_phase = 1;
      add(pose, 15 * 55);
    }
    body.brood_phase = phase->phase;
    add(pose, 4 * 55);
    return;
  }
  auto fight = std::get_if<Fight>(&e.data);
  auto death = std::get_if<Death>(&e.data);
  if ((!fight || !fight->opponent) && !death)
    return;
  if (!old || old->kind != Species::ant)
    return;
  auto cause = death ? death->cause : DeathCause::combat;
  bool insane = cause >= DeathCause::drowning && cause <= DeathCause::spray;
  bool shock = cause == DeathCause::electrocution;
  if (death && !insane && !shock && cause != DeathCause::antlion &&
      cause != DeathCause::spider)
    return;
  bool front = children[0].open;
  for (auto i = stack.rbegin(); i != stack.rend() && *i != 0; ++i)
    if (children[*i].open)
      front = false;
  int count = fight                             ? 6
              : shock                           ? 32
              : !front                          ? 8
              : !insane && state.settings.music ? 64
                                                : 32;
  body.caste = fight ? Caste::fight : old->caste;
  body.load = fight ? Load::none : old->load;
  auto ground = game.inspect(e.place).value().terrain_art;
  for (int i = 0; i < count; ++i) {
    if (cause == DeathCause::antlion)
      pose.ground = i == 0 ? 0x3b : 0x3c + (1 - (i & 1));
    if (shock)
      pose.ground = ground - (SDL_rand(2) ? 3 : 0);
    int direction = -1;
    if (insane) {
      // GetBestDir: try a nearby point, then return to the origin.
      auto goal = e.place;
      if (pose.at == goal && i + 1 != count) {
        goal.x += SDL_rand(7) - 3;
        goal.y += SDL_rand(7) - 3;
      }
      auto distance = [&](Location p) {
        int x = goal.x - p.x, y = goal.y - p.y;
        return x * x + y * y;
      };
      int threshold = distance(pose.at), fallback = -1;
      constexpr int dx[] = {0, 1, 1, 1, 0, -1, -1, -1};
      constexpr int dy[] = {-1, -1, 0, 1, 1, 1, 0, -1};
      for (int j = 0; j < 8; ++j) {
        Location n{e.place.plane, pose.at.x + dx[j], pose.at.y + dy[j]};
        auto c = game.inspect(n);
        if (!c || c->obstacle || c->pebble || distance(n) >= threshold)
          continue;
        threshold = distance(n);
        bool clear = n.plane == Plane::surface
                         ? c->terrain_art < 16
                         : ((c->terrain_art + 0x70) & 255) < 8;
        if (clear && !c->occupant)
          direction = j;
        else
          fallback = j;
      }
      if (direction < 0)
        direction = fallback;
      if (direction >= 0) {
        pose.at.x += dx[direction];
        pose.at.y += dy[direction];
      }
    }
    body.heading = Heading(direction >= 0 ? direction : SDL_rand(8));
    add(pose, (insane ? 2 : 3) * 55);
  }
}
} // namespace frontend
