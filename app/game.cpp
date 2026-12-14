#include "game.hpp"
#include <cmath>

namespace frontend {
Game::Game(SDL_Renderer *renderer, const Assets &data, EngineSeeds initial,
           bool random)
    : ui(renderer), world(data.artwork), r(renderer), assets(data),
      game(GameType::quick, initial, data.sine), seeds(initial),
      randomize(random),
      dir(reinterpret_cast<const char8_t *>(SDL_getenv("SIMANT_ASSETS"))),
      shared(data.shared), art(data.artwork, "font.game.4"), sound(dir, initial.simulation) {
  ui.childAt = [this](Point p) { return over(p); };
  ribbonArt();
  refresh();
  sound.play(AudioRequest::Kind::music, 10001);
}
void Game::effect(int id) {
  sound.play(AudioRequest::Kind::effect, id);
}
// EditMessage and DrawRibbonMessage use TickCount = GetTickCount()/55,
// scaling finite durations by 3/2 and expiring strictly after the deadline.
void Game::prompt(String s, int ticks, bool optional) {
  if (optional && (!state.settings.advice || messageTime || state.paused || place))
    return;
  adviceActive = optional;
  message = std::move(s);
  messageTime = (ticks * 3 / 2 + 1) * 55 - now % 55;
}
void Game::notify(String s) {
  adviceActive = false;
  message = std::move(s);
  messageTime = 3200;
}
void Game::show(Layer next) {
  edgePan = menuFocus = assigning = false;
  systemChild = moving = adjusting = -1;
  layer = next;
  if (next == Layer::about)
    dialogMs = 0;
  if (next == Layer::population)
    teach(LessonGoal::inspect_population);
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
  toolPress = false;
  show(Layer::none);
}
void Game::refresh() {
  auto old = actor;
  auto paused = state.paused;
  auto selection = state.player.selection;
  world.laser.reset();
  state = game.state();
  actor = human() ? std::nullopt : game.individual(state.player.body);
  if (!state.settings.advice && propertyView.advice)
    propertyView.prompt.clear();
  if (paused != state.paused || selection != state.player.selection ||
      (!state.settings.advice && adviceActive)) {
    messageTime = 0;
    adviceActive = false;
  }
  advice = !state.paused ? "" : dialogText.at(1010).at(state.player.selection == Selection::body ? 3 :
                                           state.player.selection == Selection::prey ? 17 : 2);
  auto events = game.take_events();
  auto transitions = game.take_transitions();
  audioRequests(events, transitions, old ? &*old : nullptr);
  for (auto &e : events) {
    if (yardEvent(e))
      continue;
    editEvent(e);
    if (auto a = std::get_if<Advice>(&e.data))
      if (a->message != AdviceKey::clear && state.settings.advice) {
        prompt(assets.lineAt(1020, resources::advice_index(a->message)), 120, !a->urgent);
        if (a->urgent)
          adviceActive = true;
      }
    if (auto p = std::get_if<Prompt>(&e.data))
      prompt(dialogText.at(1010).at(size_t(resources::prompt_index(p->message))), p->duration_ticks, true);
    queueDialog(e.data);
    if (std::holds_alternative<ColonyAttack>(e.data))
      prompt(assets.lineAt(1020, 5), 120, true);
    if (auto d = std::get_if<DigRefused>(&e.data))
      prompt(dialogText.at(1010).at(d->filling ? 21 : 22), d->filling ? 180 : 120);
    if (auto o = std::get_if<OrderEnded>(&e.data)) {
      if (o->outcome == OrderOutcome::refused ||
          o->outcome == OrderOutcome::blocked ||
          o->outcome == OrderOutcome::target_gone)
        notify(tr("refused"));
    }
    chatter(e);
    if (std::holds_alternative<Transferred>(e.data)) {
      place = false;
      tracking = true;
      for (auto &m : marks)
        m.reset();
    }
  }
  if (trails && !yard && !scent && children[1].open)
    recordTrails(transitions);
  snapshot.reset();
  lastScent = -1;
  world.invalidate();
  if ((!dialogs.empty() || state.decision) && layer != Layer::sequence)
    nextDialog();
  if (actor) {
    bool newBody = !old || old->id != actor->id;
    bool crossed = !newBody && actor->cell.plane != old->cell.plane;
    if ((newBody || crossed) && layer == Layer::orders)
      close();
    // DoAntMoveY leaves an already visible destination plane alone.
    if (newBody || (tracking && !world.following) || (crossed && world.plane != actor->cell.plane) ||
        (autoTrack && layer != Layer::orders && old->cell != actor->cell)) {
      if (world.plane != actor->cell.plane)
        scent = 0;
      world.show(actor->cell, true);
      tracking = false;
    }
  }
  syncPose();
  editTransitions(transitions);
}
bool Game::apply(Command c) {
  auto a = game.can(c);
  if (a != Admission::allowed) {
    rejected(c, a);
    if (std::holds_alternative<Transfer>(c) &&
        (a == Admission::requires_full || a == Admission::colony_too_small ||
         a == Admission::no_black_colony)) {
      dialogs.push_back({Dialog::picture, nullptr, a == Admission::requires_full ? 10000 :
                          a == Admission::colony_too_small ? 10002 : 10004});
      nextDialog();
    } else
      notify(reason(a));
    return false;
  }
  if (std::holds_alternative<Acknowledge>(c))
    sound.reset();
  if (game.apply(c) != a)
    throw std::logic_error("Command admission changed");
  refresh();
  return true;
}
// The desktop loop restores the appropriate pointer before the next frame.
void Game::busy() {
  if (busyCursor)
    check(SDL_SetCursor(busyCursor.get()));
}
void Game::start(GameType type) {
  busy();
  close();
  started = true;
  current.clear();
  dirty = chooserLoad = false;
  editTitle.clear();
  back.clear();
  card = 128;
  counts[0] = counts[1] = false;
  letters.clear();
  if (state.tutorial)
    children[0].saved = {};
  layout();
  for (auto &m : marks)
    m.reset();
  mini = trails = false;
  yard = place = false;
  propertyView = {};
  tracking = true;
  mode = scent = tool = variant = credit = messageTime =
      cueTime = 0;
  sound.reset();
  advice.clear();
  dialogs.clear();
  speed = 1;
  cursor.reset();
  // Account for the wider terrain below the tiled windows when choosing
  // the initial close-up (about 30 cells across the whole desktop).
  int initialZoom = children[0].rect.w / 300;
  if (!children[0].scale)
    initialZoom = std::max(initialZoom, W / (30 * 16));
  world.zoom = std::clamp(initialZoom, 2, 10);
  world.scale = world.goal = world.zoom;
  world.extra[0] = world.extra[1] = {};
  world.resize(children[0].rect);
  resetEdit();
  mapScale = mapGoal = 1;
  mapX = mapY = 0;
  if (randomize)
    seeds = {SDL_rand_bits(), uint16_t(SDL_rand_bits()), SDL_rand_bits()};
  bool options[5];
  for (int j = 0; j < 5; j++)
    options[j] = checked(0x32 + j);
  apply(NewGame{type, seeds});
  for (int j = 0; j < 5; j++)
    if (options[j] != checked(0x32 + j))
      command(0x32 + j);
  if (type == GameType::tutorial && !children[0].saved.w) {
    children[0].saved = children[0].rect;
    fitChild(0);
  }
  if (human())
    view(Plane::surface);
  else
    focusPlayer();
  tracking = false;
}
void Game::step(unsigned count) {
  while (started && layer == Layer::none && count-- && !place && !propertyView.notice &&
         !game.pending() && !game.over()) {
    pollLesson();
    bool ok = game.step();
    dirty |= ok;
    if (ok || game.pending())
      refresh();
    if (!ok)
      break;
  }
}
void Game::advance(int ms) {
  if (!activeWindow || !started || state.decision || game.over() || layer != Layer::none ||
      drop >= 0 || systemChild >= 0 || adjusting >= 0 || place || propertyView.notice)
    return;
  if (mini || !stroke.empty() || (pressed && !drag && !mapDrag))
    return;
  credit += ms * 5463;
  unsigned ticks = unsigned(credit / 100000);
  credit %= 100000;
  constexpr unsigned intervals[] = {21, Engine::normal, 4, 1};
  // Stop on the first step that enters a modal sequence, even at Ultra.
  while (ticks-- && layer == Layer::none && !state.decision && !propertyView.notice) {
    pollLesson();
    if (game.advance(1, intervals[speed]) || game.pending()) {
      dirty = true;
      refresh();
    }
  }
}
void Game::animate(int ms) {
  if (!activeWindow)
    return;
  now = (now + ms) % 1000000000;
  if (started && layer == Layer::none) {
    if (moving >= 20 && scrollPart && now >= repeatAt)
      scrollBar(moving - 20, true);
    if (edgePan && over(pointer) == 0 && !pressed && moving < 0 && drop < 0 &&
        world.visible(pointer) && !ui.keyboard) {
      int d = px(7);
      int dx = int(!world.visible({pointer.x + d, pointer.y})) -
               int(pointer.x < world.area.x + d);
      int dy = int(pointer.y >= world.area.y + world.area.h - d) -
               int(pointer.y < world.area.y + d);
      if (dx || dy) {
        tracking = false;
        world.pan(dx * ms * 0.52 * u, dy * ms * 0.52 * u);
      }
    }
    world.animate(ms);
    mapMotion(ms);
    editTime(ms);
  }
  ui.animate(ms);
  // A single host frame can cross the end of a scene or a dialog.
  // Never charge the next picture for time spent in the preceding scene.
  for (int remaining = ms; remaining > 0;) {
    int slice = eventPose || layer == Layer::sequence ? std::min(remaining, 55) : remaining;
    bool playing = eventPose;
    sound.pump(slice);
    syncPose();
    if (!playing && !eventPose)
      tickDialog(slice);
    remaining -= slice;
  }
  for (int *timer :
       {&flashTime, &messageTime, &cueTime})
    *timer = std::max(0, *timer - ms);
}
void Game::frame() {
  ui.begin();
  buttons.clear();
  if (started) {
    yardSound();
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
  toolCursor();
  check(SDL_RenderPresent(r));
}
} // namespace frontend
