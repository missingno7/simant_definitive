#include "four.hpp"
#include <cmath>
#include <iostream>

namespace four {
Sound::Sound(const std::filesystem::path &path)
    : bank(resources::read_database(path, "SOUND")), mixer(bank) {
  SDL_AudioSpec spec{SDL_AUDIO_U8, 1, 5576};
  if (SDL_InitSubSystem(SDL_INIT_AUDIO))
    stream.reset(SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
                                           &spec, nullptr, nullptr));
  if (stream)
    check(SDL_ResumeAudioStreamDevice(stream.get()));
  else
    std::cerr << "Audio unavailable: " << SDL_GetError() << '\n';
}
void Sound::pump() {
  if (!stream)
    return;
  int queued = SDL_GetAudioStreamQueued(stream.get());
  if (queued < 0)
    check(false);
  while (queued < 230) {
    auto data = mixer.render_tick();
    check(SDL_PutAudioStreamData(stream.get(), data.data(), int(data.size())));
    queued += int(data.size());
    mixer.finish_pass();
  }
}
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
void Game::resize(int w, int h, float density, int scale) {
  bool reflow = started && W > 0;
  bool opened[6]{};
  for (int j = 0; j < 6; ++j)
    opened[j] = children[j].open;
  edgePan = false;
  W = ui.width = w;
  H = ui.height = h;
  displayScale = std::clamp(scale ? scale / 100 : int(std::round(density)), 1,
                            std::max(1, std::min(w / 640, h / 480)));
  dpi = displayScale;
  ui.scale = dpi * 100;
  cap = ui.fonts.measure("Ag", px(14), false).y + px(10);
  menuH = cap - px(3);
  u = std::clamp(manualScale ? manualScale : 2 * dpi, 1,
                 std::max(1, std::min(w / 636, (h - 3 * cap) / 251)));
  // Two native art pixels per logical picture pixel at normal desktop DPI.
  // Keep the text readable even when the smallest art size is requested.
  if (manualScale) {
    ui.scale = std::max(85, u * 50);
    dpi = std::max(1, (ui.scale + 50) / 100);
    cap = ui.fonts.measure("Ag", px(14), false).y + px(10);
    menuH = cap - px(3);
  }
  bar = menuH + 73 * u;
  ribbon = {(W - 636 * u) / 2, menuH, 636 * u, 73 * u};
  layout();
  if (reflow)
    for (int j = 0; j < 6; ++j)
      children[j].open = opened[j];
  yardSize();
}
void Game::yardSize() {
  auto &c = children[1];
  if (yard && c.open && !c.saved.w &&
      (c.rect.h < 226 * u + 2 * cap || c.rect.w < 514 * u)) {
    autoYard = true;
    c.saved = c.rect;
    c.rect = {0, bar, W, H - bar};
    raise(1);
  } else if (!yard && autoYard) {
    if (c.saved.w)
      c.rect = c.saved;
    c.saved = {};
    autoYard = false;
  }
}
void Game::layout() {
  autoYard = false;
  int tw = 210 * u + 2 * dpi, th = 170 * u + cap + dpi;
  int right = std::min(W - 180 * dpi, std::max(2 * tw, W * 44 / 100));
  int edge = W - right;
  int split = H - th;
  children[0] = {{0, bar, edge, H - bar}};
  children[1] = {{edge, bar, right, split - bar}};
  children[2] = {{W - 2 * tw, split, tw, th}};
  children[3] = {{W - tw, split, tw, th}};
  children[4] = {{(W - 320 * u) / 2, (H + bar - 180 * u - cap) / 2,
                  320 * u + 2 * dpi, 180 * u + cap + dpi},
                 false};
  int iw = std::min(W, 320 * u + px(20)),
      ih = std::min(H - bar, 200 * u + cap + px(20));
  children[5] = {{(W - iw) / 2, (H + bar - ih) / 2, iw, ih}, false};
  moving = -1;
}
int Game::over(Point p) const {
  for (auto i = stack.rbegin(); i != stack.rend(); i++)
    if (children[*i].open && contains(children[*i].rect, p))
      return *i;
  return -1;
}
void Game::raise(int i) {
  std::erase(stack, i);
  stack.push_back(i);
  children[i].open = true;
  if (i == 1)
    teach(LessonGoal::focus_map);
  if (i == 2)
    teach(LessonGoal::focus_behavior);
  if (i == 3)
    teach(LessonGoal::focus_caste);
  if (i == 4)
    teach(LessonGoal::inspect_population);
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
void Game::teach(LessonGoal goal) {
  if (state.tutorial && game.can(LessonAction{goal}) == Admission::allowed)
    apply(LessonAction{goal});
}
void Game::refresh() {
  auto old = actor;
  state = game.state();
  actor = human() ? std::nullopt : game.individual(state.player.body);
  for (auto a : game.take_audio()) {
    if (a.kind == AudioRequest::Kind::effect && (a.id == 35 || a.id == 9)) {
      cue = tr(a.id == 9                 ? "spray"
               : state.environment.mower ? "mower"
                                         : "foot");
      cueTime = 1900;
    }
    sound.mixer.dispatch(a);
  }
  for (auto &e : game.take_events()) {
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
    if (state.settings.chatter && speechTime <= 0) {
      int list = std::holds_alternative<EggChatter>(e.data)     ? 1240
                 : std::holds_alternative<QueenChatter>(e.data) ? 1250
                 : std::holds_alternative<Resting>(e.data)      ? 1260
                 : std::holds_alternative<Fight>(e.data)
                     ? (e.step % 2 ? 1220 : 1230)
                     : 0;
      if (list && e.place.plane == world.plane &&
          contains(world.area, world.project(e.place))) {
        voice = e.place;
        speech = assets.lineAt(
            list, int(e.step % assets.content->lists.at(list).size()));
        speechTime = 2100;
      }
    }
    if (std::holds_alternative<Transferred>(e.data)) {
      yard = false;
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
      children[1].open = true;
      chosen = state.patch;
      close();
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
void Game::focusPlayer() {
  if (actor) {
    tracking = true;
    cursor.reset();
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
  mapScale = mapGoal = 1;
  mapX = mapY = 0;
  if (plane == Plane::surface)
    teach(LessonGoal::view_surface);
  if (actor && actor->cell.plane == plane) {
    focusPlayer();
    return;
  }
  Location at{plane, plane == Plane::surface ? 64 : 32,
              plane == Plane::surface ? 32 : 8};
  Side side = plane == Plane::red_nest || (plane == Plane::surface &&
                                           world.plane == Plane::red_nest)
                  ? Side::red
                  : Side::black;
  auto cells = game.plane(plane).value();
  for (auto &c : cells.cells)
    if ((plane == Plane::surface && c.entrance && c.entrance->colony == side) ||
        (plane != Plane::surface && c.occupant &&
         c.occupant->caste == Caste::queen)) {
      at = c.at;
      break;
    }
  world.show(at);
}
void Game::step(unsigned count) {
  while (started && count-- && !game.pending() && !game.over()) {
    bool ok = game.step();
    if (ok || game.pending())
      refresh();
    if (!ok)
      break;
  }
}
void Game::advance(int ms) {
  if (!started || state.decision || game.over() || layer != Layer::none ||
      drop >= 0)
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
} // namespace four
