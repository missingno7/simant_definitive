#include "game.hpp"
#include <cmath>

namespace frontend {
Game::Game(SDL_Renderer *renderer, const Assets &data, EngineSeeds initial,
           bool random)
    : ui(renderer), world(data.graphics), r(renderer), assets(data),
      game(GameType::quick, initial, data.sine), seeds(initial),
      randomize(random),
      dir(reinterpret_cast<const char8_t *>(SDL_getenv("SIMANT_ASSETS"))),
      shared(resources::read_database(dir, "SHARED")),
      font(resources::read_font(dir, 4)),
      art(data.graphics, shared, font, font, font, font, font), sound(dir) {
  ribbonArt();
  refresh();
}
String Game::original(int id) const {
  auto &data = assets.content->lists.at(id);
  String out;
  for (size_t i = 0; i < data.size(); ++i) {
    if (!out.empty())
      out += " ";
    out += assets.lineAt(id, int(i));
  }
  return out;
}
void Game::notify(String s) {
  message = std::move(s);
  messageTime = 3200;
}
void Game::show(Layer next) {
  edgePan = false;
  layer = next;
  drop = highlight = -1;
  ui.focus.clear();
  ui.hot.clear();
  ui.down.clear();
  definition.clear();
  page = 0;
  pressed = false;
  stroke.clear();
  if (next != Layer::orders)
    target.reset();
  if (next == Layer::none)
    ui.keyboard = false;
}
void Game::close() {
  held = false;
  if (layer == Layer::options)
    tool = subtool;
  show(Layer::none);
}
void Game::refresh() {
  auto old = actor;
  state = game.state();
  actor = human() ? std::nullopt : game.individual(state.player.body);
  audioRequests();
  for (auto &e : game.take_events()) {
    if (yardEvent(e))
      continue;
    if (auto a = std::get_if<Advice>(&e.data))
      advice = a->message == AdviceKey::clear
                   ? ""
                   : assets.lineAt(1020, int(a->message));
    if (auto p = std::get_if<Prompt>(&e.data))
      notify(assets.lineAt(1010, int(p->message)));
    if (auto p = std::get_if<Notice>(&e.data))
      notify(assets.lineAt(1010, 23 + int(p->message)));
    if (std::holds_alternative<ColonyAttack>(e.data))
      notify(assets.lineAt(1020, 5));
    if (auto d = std::get_if<DigRefused>(&e.data))
      notify(assets.lineAt(1010, d->filling ? 21 : 22));
    if (auto o = std::get_if<OrderEnded>(&e.data)) {
      if (o->outcome == OrderOutcome::completed) {
        landing = o->goal;
        feedback = 450;
      }
      if (o->outcome == OrderOutcome::refused ||
          o->outcome == OrderOutcome::blocked ||
          o->outcome == OrderOutcome::target_gone)
        notify(tr("refused"));
    }
    if (auto p = std::get_if<Picture>(&e.data)) {
      if (state.decision)
        ending += (ending.empty() ? "" : " ") + original(int(p->text));
      else
        pendingPictures.push_back(*p);
    }
    if (auto l = std::get_if<LessonGiven>(&e.data)) {
      lesson = l->number;
      lessonPic = int(l->illustration);
    }
    chatter(e);
    if (std::holds_alternative<Transferred>(e.data)) {
      place = false;
      tracking = true;
      for (auto &m : marks)
        m.reset();
      tracks.clear();
    }
  }
  for (auto &t : game.take_transitions())
    if (scent == 6 && t.kind == Species::ant && t.change == Change::moved &&
        t.from.plane == Plane::surface)
      tracks.emplace(t.from.x, t.from.y);
  snapshot.reset();
  world.invalidate();
  if (state.decision) {
    if (state.decision->kind == Decision::Kind::relocation) {
      yard = true;
      mode = 2;
      propertyView.step.reset();
      propertyView.preview.reset();
      propertyView.prompt.clear();
      children[1].open = true;
      chosen = state.patch;
      close();
      raise(1);
    } else
      show(Layer::finish);
  }
  if (actor &&
      (!old || old->id != actor->id || actor->cell.plane != old->cell.plane)) {
    if (layer == Layer::orders)
      close();
    tracking = true;
  }
  if (tracking && actor && layer != Layer::orders)
    world.show(actor->cell, true);
}
bool Game::apply(Command c) {
  auto a = game.can(c);
  if (a != Admission::allowed) {
    notify(reason(a));
    return false;
  }
  if (game.apply(c) != a)
    throw std::logic_error("Command admission changed");
  refresh();
  return true;
}
void Game::start(GameType type) {
  close();
  started = true;
  current.clear();
  lastClick = -1000;
  world.vx = world.vy = 0;
  back.clear();
  card = 128;
  counts[0] = counts[1] = false;
  stack = {3, 2, 1, 0, 4, 5};
  feedback = 0;
  layout();
  for (auto &m : marks)
    m.reset();
  mini = false;
  yard = place = false;
  propertyView = {};
  tracking = true;
  lesson = mode = scent = tool = variant = credit = messageTime = eventTime =
      cueTime = speechTime = 0;
  advice.clear();
  ending.clear();
  pendingPictures.clear();
  tracks.clear();
  speed = 1;
  cursor.reset();
  world.zoom = std::clamp(children[0].rect.w / 300, 2, 10);
  world.scale = world.goal = world.zoom;
  world.resize(children[0].rect);
  mapScale = mapGoal = 1;
  mapX = mapY = 0;
  if (randomize)
    seeds = {SDL_rand_bits(), uint16_t(SDL_rand_bits()), SDL_rand_bits()};
  apply(NewGame{type, seeds});
  if (!state.settings.effects)
    apply(SetNotification{Notification::effects, true});
  if (human())
    view(Plane::surface);
  else
    focusPlayer();
}
void Game::step(unsigned count) {
  while (started && count-- && !place && !propertyView.notice &&
         !game.pending() && !game.over()) {
    bool ok = game.step();
    if (ok || game.pending())
      refresh();
    if (!ok)
      break;
  }
}
void Game::advance(int ms) {
  if (!started || place || propertyView.notice || state.decision || game.over() ||
      layer != Layer::none || drop >= 0)
    return;
  credit += ms * 5463;
  unsigned ticks = unsigned(credit / 100000);
  credit %= 100000;
  constexpr unsigned intervals[] = {21, Engine::normal, 4, 1};
  if (ticks && (game.advance(ticks, intervals[speed]) || game.pending()))
    refresh();
}
void Game::animate(int ms) {
  now = (now + ms) % 1000000000;
  if (started && layer == Layer::none) {
    if (edgePan && over(pointer) == 0 && !pressed && moving < 0 && drop < 0 &&
        contains(world.area, pointer) && !ui.keyboard) {
      int d = px(7);
      int dx = int(pointer.x >= world.area.x + world.area.w - d) -
               int(pointer.x < world.area.x + d);
      int dy = int(pointer.y >= world.area.y + world.area.h - d) -
               int(pointer.y < world.area.y + d);
      if (dx || dy) {
        tracking = false;
        world.pan(dx * ms * 0.52 * u, dy * ms * 0.52 * u);
      }
    }
    world.animate(ms);
    double prev = mapScale;
    mapScale += (mapGoal - mapScale) * (1 - std::exp(-ms / 60.));
    if (std::abs(mapScale - mapGoal) < 0.002)
      mapScale = mapGoal;
    mapX = (mapAX + mapX) * mapScale / prev - mapAX;
    mapY = (mapAY + mapY) * mapScale / prev - mapAY;
  }
  ui.animate(ms);
  sound.pump();
  for (int *timer :
       {&feedback, &messageTime, &eventTime, &cueTime, &speechTime})
    *timer = std::max(0, *timer - ms);
  if (pressed && !drag && !held && first && now - downAt >= 380 &&
      (!human() || !tool)) {
    held = true;
    open(*first);
  }
}
void Game::frame() {
  if (!eventTime && !pendingPictures.empty() && !state.decision) {
    auto p = pendingPictures.front();
    pendingPictures.pop_front();
    eventText = original(int(p.text));
    eventPic = int(p.illustration);
    eventTime = 8500;
  }
  ui.begin();
  buttons.clear();
  if (started) {
    yardSize();
    play();
    yardNotice();
  } else if (layer == Layer::none)
    title();
  else {
    fillBox({0, 0, W, H}, 0xababab);
    systemMenu();
  }
  if (layer != Layer::none)
    sheet();
  ui.end();
  tooltip();
  check(SDL_RenderPresent(r));
}
} // namespace frontend
