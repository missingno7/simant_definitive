#include "game.hpp"

namespace frontend {
namespace {
// Windows ANTEDIT_MODULE A4BC..C19A. Coordinates are relative to the Yard
// buffer. Apply a pose offset once, before sorting and scaling the whole scene.
constexpr int yardWidth = 512, yardHeight = 226;

// MakeBalloon, tail 0 (GR_MODULE 59E4). Each row is ink followed by mask.
// Font slot 2 uses FONT1 in the DOS art catalogue.
void boyBalloon(Game &app, render::Canvas scene, int left, int origin,
                SpeechKey key) {
  render::Renderer art(app.assets.artwork, "font.game.1");
  auto &bytes = std::get<resources::Strings>(app.shared.at(4, 1200).value).strings.at(size_t(resources::speech_index(key)));
  String message(bytes.begin(), bytes.end());
  std::vector<String> lines;
  int width = 0;
  for (;;) {
    auto split = message.find("\\n");
    lines.push_back(message.substr(0, split));
    width = std::max(width, art.width(lines.back()));
    if (split == String::npos)
      break;
    message.erase(0, split + 2);
  }
  width = (width + 23) & ~7;
  int bottom = 6 + art.height() * int(lines.size());
  int top = origin - bottom - (lines.size() == 1 ? 8 : 9);
  constexpr unsigned tiles[][8] = {
      {0, 0, 0, 0, 0x000f, 0x0f3f, 0x3f7f, 0x3f7f},
      {0, 0, 0, 0, 0x00f0, 0xf0fc, 0xfcfe, 0xfcfe},
      {0, 0, 0, 0, 0x00ff, 0xffff, 0xffff, 0xffff},
      {0xfcfe, 0xfcfe, 0xfcfe, 0xfcfe, 0xfcfe, 0xfcfe, 0xfcfe, 0xfcfe},
      {0x3f7f, 0x3f7f, 0x3f7f, 0x3f7f, 0x3f7f, 0x3f7f, 0x3f7f, 0x3f7f},
      {0x3f7f, 0x3f7f, 0x0f3f, 0x000f, 0, 0, 0, 0},
      {0xfcfe, 0xfcfe, 0xf0fc, 0x00f0, 0, 0, 0, 0},
      {0xffff, 0xffff, 0xffff, 0x00ff, 0, 0, 0, 0},
      {0xffff, 0xffff, 0xffff, 0x7cff, 0x70f8, 0x60f0, 0x40e0, 0x0040}};
  auto tile = [&](int id, int x, int y, int rows) {
    for (int j = 0; j < rows; ++j) {
      auto row = tiles[id][j];
      for (int i = 0; i < 8; ++i) {
        auto bit = 128u >> i;
        if (row & bit)
          scene.fill(left + x + i, top + y + j, 1, 1,
                     art.colour(row & (bit << 8) ? 0 : 15));
      }
    }
  };
  for (int x = 0; x < width; x += 8) {
    bool last = x == width - 8;
    tile(!x ? 0 : last ? 1 : 2, x, 0, 8);
    if (!x || last)
      for (int y = 8; y < bottom; y += 8)
        tile(last ? 3 : 4, x, y, std::min(8, bottom - y));
    tile(!x ? 5 : last ? 6 : x == 8 ? 8 : 7, x, bottom, 8);
  }
  scene.fill(left + 8, top + 8, width - 16, bottom - 8, art.colour(0));
  int y = top + 6;
  for (auto &line : lines) {
    art.text(scene, left + 8 + ((-art.width(line) & 6) >> 1), y, line,
             art.colour(15));
    y += art.height();
  }
}

void actors(Game &app, render::Canvas scene) {
  auto &s = app.state;
  auto &env = s.environment;
  auto &m = env.motion;
  auto &v = app.propertyView;
  auto man = m.human;
  struct Sprite {
    const resources::ArtFrame *frame;
    int x, y, depth;
    size_t slot, order;
  };
  // hanim_SetObjectPos keeps an object's place among its peers until its
  // depth, byte-aligned width or height changes. Hidden objects are removed.
  enum Slot : size_t { cat, dog, human, mower, bird, sign, queens };
  auto previous = v.layers;
  v.layers = {};
  std::vector<Sprite> sprites;
  auto add = [&](size_t slot, const resources::ArtFrame &pic, int x, int y) {
    auto &old = previous[slot];
    int depth = y + pic.dy + pic.height;
    bool keep = old.depth == depth && old.height == pic.height &&
                old.width == (pic.width & ~7);
    v.layers[slot] = {depth, pic.width & ~7, pic.height, 0};
    sprites.push_back(
        {&pic, x, y, depth, slot, keep ? old.order : previous.size()});
  };
  auto pose = [&](Slot slot, Species kind, YardPose p) {
    add(slot, resources::yard_pose(app.assets.artwork, kind, p), p.x, p.y);
  };

  if (m.cat)
    pose(cat, Species::cat, *m.cat);
  if (!s.evicted)
    pose(dog, Species::dog, m.dog);
  bool visible = (app.mode || m.task != HumanTask::inside) && man.family != YardPose::Family::absent;
  if (visible)
    pose(human, Species::human, man);
  if (env.pushing_mower()) {
    if (man.family == YardPose::Family::mowing && man.facing == Heading::east)
      add(mower, app.image("actor.yard.mower", 1), man.x, man.y);
    else if (man.family == YardPose::Family::mowing && man.facing == Heading::west)
      add(mower, app.image("actor.yard.mower", 2), man.x, man.y);
  } else
    add(mower, app.image("actor.yard.mower"), 98, 181);
  if (m.bird)
    pose(bird, Species::bird, *m.bird);
  if (s.evicted)
    add(sign, app.image("actor.yard.sale"), 170, 186);

  // DrawRain, DrawSwarm and TooFar. Only a new Yard draw moves the particles.
  // D12 isolates all of these draws from both simulation streams.
  // SRand1 (src/simulation/random.c), with a private presentation seed.
  auto draw = [&](int limit) {
    v.random = Uint16((v.random << 1) ^ ((v.random & 0x8000) ? 0x1bf5 : 0));
    return v.random % limit;
  };
  std::array<Point, 14> rain{};
  if (env.raining)
    for (auto &p : rain)
      p = {50 + draw(400), draw(150)};
  for (size_t side = 0; side < 2; ++side) {
    const auto &colony = side ? s.red : s.black;
    int count = std::min({16, colony.swarm, colony.stored_queens});
    for (int i = 0; i < count; ++i) {
      auto &d = v.swarm[side][size_t(i)];
      if (std::abs(d.x) > 15 || std::abs(d.y) > 15)
        d = side ? Point{} : Point{draw(16) - 10, draw(16) - 10};
      d.x += draw(3) - 1;
      d.y += draw(3) - 1;
      add(queens + side * 16 + size_t(i), app.image(side ? "actor.yard.swarm.red" : "actor.yard.swarm.black"),
          178 + 28 * s.patch.x - 10 * s.patch.y + d.x,
          46 + 10 * s.patch.y + d.y);
    }
  }
  // hanim_AddAnimObject inserts after equal depths. Recompose from the clean
  // background with the original masks, then the balloon (999) and rain (1000).
  std::stable_sort(sprites.begin(), sprites.end(), [](auto a, auto b) {
    return a.depth == b.depth ? a.order < b.order : a.depth < b.depth;
  });
  size_t order = 0;
  for (auto p : sprites) {
    v.layers[p.slot].order = order++;
    app.art.picture(scene, p.x, p.y, *p.frame);
  }
  // win_Recalc: W1.2 top 44 - (W1 top 24 + inset 2) - caption 18 = 0.
  if (visible && env.speech)
    boyBalloon(app, scene, man.x + resources::yard_pose(app.assets.artwork, Species::human, man).dx + 4, man.y,
               *env.speech);
  if (env.raining)
    for (auto p : rain)
      app.art.picture(scene, p.x, p.y, app.image("actor.yard.rain"));
}

void colonies(Game &app, render::Canvas scene) {
  auto land = app.game.yard();
  auto &art = app.art;
  // SetYardMode writes 7022,21,20 into a bottom-up DIB. The decoded art
  // is top-down. Its first grid line is at row 65 of the viewport.
  scene.fill(0, 0, scene.width, scene.height, art.colour(13));
  for (const auto &frame : app.assets.artwork.at("property.grid"))
    art.picture(scene, 0, 0, frame);
  for (int x = 0; x < 12; ++x)
    for (int y = 0; y < 16; ++y) {
      auto &patch = land[size_t(x)][size_t(y)];
      int dx = x * 28 - y * 10, dy = y * 10;
      if (app.mode == 2) {
        // DrawSimColonies and colour TrapFill. The mixed pair uses the
        // Windows palette's grey brush and pen (8), grey 12 in DOS.
        constexpr int fill[] = {15, 31, 35, 72}, edge[] = {15, 19, 35, 72};
        int c = patch.black ? int(patch.red != 0) : patch.red ? 2 : 3;
        auto ink = art.colour(fill[c] == edge[c] ? fill[c] & 15 : 12);
        for (int i = 0; i <= 7; ++i)
          scene.fill(169 + dx - i, 67 + dy + i, 25, 1, ink);
      } else {
        // DrawColonyBars -> GRectFill -> colour GBoxFill includes both
        // endpoints and takes the low nibble, including for red (0x23).
        auto bar = [&](int strength, int offset, int colour) {
          int h = (strength + 3) / 4;
          if (h)
            scene.fill(168 + dx + offset, 71 + dy - h, 10, h + 1,
                       art.colour(colour));
        };
        bar(patch.black, 0, 15);
        bar(patch.red, 12, 3);
      }
    }
}

bool same(Patch a, Patch b) { return a.x == b.x && a.y == b.y; }

// YardArea, SpecialXfer and PlaceQueenInYard all truncate the row before
// computing the column, including signed division just above the first row.
Patch patchAt(Rect viewport, Point point) {
  int k = viewport.w / yardWidth;
  int y = ((point.y - viewport.y) / k - 67) / 10;
  return {((point.x - viewport.x) / k - 169 + y * 10) / 28, y};
}

void invert(Game &app, render::Canvas scene, Patch p) {
  // InvertPatch -> TrapFill sentinel path -> GInvBox. Adjacent two-row
  // inversions cancel in the interior, leaving a sloping outline.
  int left = 169 + 28 * p.x - 10 * p.y - int(app.mode < 2);
  int top = 67 + 10 * p.y;
  for (int row = 0; row < 7; ++row)
    for (int i = 0; i <= 23; ++i) {
      app.art.invert(scene, left + i - row, top + row);
      app.art.invert(scene, left + i - row, top + row + 1);
    }
}

// TickCount = GetTickCount()/55. EditMessage multiplies by 3/2 before
// adding to that clock. DrawAnimYardMessage clears *after* the deadline.
int ticks(const Game &app) { return app.now / 55; }

void yardPrompt(Game &app, int index, int duration, int list = 1010) {
  auto &v = app.propertyView;
  v.advice = list == 1020;
  v.prompt = v.advice ? app.assets.lineAt(list, index) : app.dialogText.at(list).at(size_t(index));
  v.expiry = ticks(app) + duration * 3 / 2;
  if (app.yard && !v.advice)
    app.prompt(v.prompt, duration);
}

void notice(Game &app, TextKey key) {
  auto &v = app.propertyView;
  v.notice = resources::text_id(key);
  v.deadline = ticks(app) + 15 * 18; // DialogWaitInit(15)
  app.ui.down.clear();
  app.ui.hot.clear();
}

bool relocating(const Game &app) {
  return app.state.decision &&
         app.state.decision->kind == Decision::Kind::relocation;
}
} // namespace

void Game::property() {
  auto &v = propertyView;
  int height = yardHeight + image("property.legend").height;
  int k = std::max(1, std::min(client.w / yardWidth, client.h / height));
  if (manualScale && children[1].saved.w)
    k = std::min(k, u);
  garden = {middle(client).x - yardWidth * k / 2,
            middle(client).y - height * k / 2, yardWidth * k, yardHeight * k};
  v.pixels.resize(yardWidth * yardHeight);
  render::Canvas scene(yardWidth, yardHeight, v.pixels);
  // UpdateWindows admits every step at Slow/Normal, every second/fourth
  // at Fast/Ultra, and alternates background Yard draws. A forced redraw
  // (mode, load or command) always observes the actual current pose.
  unsigned interval = speed < 2 ? 1u : speed == 2 ? 2u : 4u;
  if (stack.back() != 1)
    interval *= 2;
  auto pass = [interval](unsigned step) {
    return (step + interval - 1) / interval;
  };
  bool due = v.step && pass(*v.step) != pass(state.step);
  bool elapsed =
      ticks(*this) < v.colonyStamp || ticks(*this) - v.colonyStamp >= 0x48;
  bool redraw = !v.step || v.mode != mode || (due && (mode < 2 || elapsed));
  if (redraw) {
    if (elapsed)
      v.colonyStamp = ticks(*this);
    if (mode <= 1) {
      if (!v.step || v.mode != mode)
        v.layers = {};
      art.picture(scene, 0, 0, image(mode ? "property.house" : "property.yard"));
      art.picture(scene, 0, 0, image("property.right"));
      actors(*this, scene);
    } else
      colonies(*this, scene);
    v.step = state.step;
    v.mode = mode;
    invert(*this, scene, state.patch);
    v.drawnPreview.reset();
  }
  if (redraw || v.preview || v.drawnPreview) {
    for (auto p : {v.drawnPreview, v.preview})
      if (p && !same(*p, state.patch))
        invert(*this, scene, *p);
    v.drawnPreview = v.preview;
    if (!v.surface)
      v.surface = texture(yardWidth, yardHeight, v.pixels);
    else
      check(SDL_UpdateTexture(v.surface.get(), nullptr, v.pixels.data(),
                              yardWidth * 4));
  }
  check(SDL_SetRenderClipRect(r, &client));
  auto dst = fr(garden);
  check(SDL_RenderTexture(r, v.surface.get(), nullptr, &dst));

  // W25.5 and W25.22 (0x1916), relative to the background and strip.
  auto strip = sub(garden, 0, yardHeight, yardWidth, height - yardHeight, k);
  pic("property.legend", strip, k);
  auto field = sub(strip, 136, 6, 245, 15, k);
  if (ticks(*this) > v.expiry)
    v.prompt.clear();
  auto line = place && !v.retry                       ? assets.lineAt(1010, 8)
              : relocating(*this) && v.prompt.empty() ? assets.lineAt(1010, 20)
                                                      : v.prompt;
  text(field, line, 14);
  check(SDL_SetRenderClipRect(r, nullptr));
}

// Keep the Yard's message deadline separate from the desktop toasts.
bool Game::yardEvent(const Event &event) {
  auto &v = propertyView;
  if (auto a = std::get_if<Advice>(&event.data)) {
    if (a->message != AdviceKey::clear && state.settings.advice &&
        (a->urgent || v.prompt.empty() || ticks(*this) > v.expiry))
      yardPrompt(*this, resources::advice_index(a->message), 120, 1020);
  } else if (auto p = std::get_if<Prompt>(&event.data))
    yardPrompt(*this, resources::prompt_index(p->message), p->duration_ticks);
  else if (std::holds_alternative<ColonyAttack>(event.data) &&
           state.settings.advice &&
           (v.prompt.empty() || ticks(*this) > v.expiry))
    yardPrompt(*this, 5, 120, 1020);
  else if (auto picture = std::get_if<Picture>(&event.data)) {
    if (picture->text == TextKey::select_another_colony ||
        picture->text == TextKey::transfer_to_house ||
        picture->text == TextKey::transfer_to_yard) {
      if (picture->mandatory || state.settings.pictures)
        notice(*this, picture->text);
      v.prompt.clear();
      return true;
    }
  } else if (std::holds_alternative<Transferred>(event.data)) {
    v.step.reset();
    v.preview.reset();
    v.prompt.clear();
    chosen = state.patch;
  }
  return false;
}

// W30, PictureDialog without an illustration. Preserve authored line breaks.
void Game::yardNotice() {
  auto &v = propertyView;
  if (!yard || !children[1].open) {
    v.step.reset();
    v.preview.reset();
  }
  if (v.retry && ticks(*this) >= v.retry) {
    v.retry = 0;
    if (!shift)
      place = false;
  }
  if (!v.notice)
    return;
  if (ticks(*this) >= v.deadline) {
    v.notice = 0;
    sound.pictureDone();
    return;
  }
  int count = int(assets.content->lists.at(v.notice).size());
  int w = px(50), h = ui.fonts.measure("Ag", px(14), false).y;
  for (int i = 0; i < count; ++i)
    w = std::max(w, width(assets.lineAt(v.notice, i), 14));
  w = std::min(W - px(16), w + px(8));
  v.dialog = {(W - w) / 2, (H - count * h - px(8)) / 2, w, count * h + px(8)};
  box(v.dialog, white, true);
  for (int i = 0; i < count; ++i)
    text({v.dialog.x + px(4), v.dialog.y + px(2) + i * h, w - px(8), h},
         assets.lineAt(v.notice, i), 14);
}

// ProcYardRibbonEvent and PlaceQueenInYard. StopSimulation is a frontend
// hold. The player's pause setting survives the capture untouched.
void Game::yardAction(bool placement) {
  if (!placement) {
    auto result = game.can(MatingFlight{});
    if (result == Admission::allowed) {
      apply(MatingFlight{});
      yardPrompt(*this, 6, 180);
    } else {
      effect(1);
      yardPrompt(*this, result == Admission::requires_full ? 15 : 5, 180);
    }
    return;
  }
  if (game.can(BeginPlacement{}) == Admission::no_queens) {
    effect(1);
    yardPrompt(*this, state.type == GameType::full ? 7 : 16, 180);
    return;
  }
  if (!apply(BeginPlacement{}))
    return;
  raise(1);
  ui.hot.clear();
  ui.focus.clear();
  ui.keyboard = false;
  chosen = state.patch;
  place = true;
  propertyView.preview.reset();
  propertyView.prompt.clear();
  propertyView.retry = 0;
}

void Game::transfer() {
  auto &v = propertyView;
  if (relocating(*this)) {
    Command cmd = Relocate{state.decision->id, chosen};
    auto result = game.can(cmd);
    if (result == Admission::allowed)
      apply(cmd);
    else {
      effect(1);
      yardPrompt(*this, result == Admission::outside_world ? 10 : 19, 120);
    }
  } else if (place) {
    Command cmd = PlaceQueen{chosen};
    v.preview.reset();
    if (game.can(cmd) == Admission::allowed) {
      apply(cmd);
      v.step.reset();
      yardPrompt(*this, 9, 120);
      place = shift && state.black.stored_queens > 0;
    } else {
      effect(1);
      yardPrompt(*this, 10, 120);
      place = shift;
      if (shift)
        v.retry = ticks(*this) + 30 / 3; // myDelay(30)
    }
  } else if (!same(chosen, state.patch)) {
    Command cmd = Transfer{chosen};
    auto result = game.can(cmd);
    if (result == Admission::allowed)
      apply(cmd);
    else {
      effect(1);
      notice(*this, result == Admission::requires_full
                        ? TextKey::transfer_full_game_only
                    : result == Admission::colony_too_small
                        ? TextKey::transfer_population_too_low
                        : TextKey::no_black_colony);
    }
  }
}

void Game::yardFocusLost() {
  if (place) {
    place = false;
    propertyView.prompt.clear();
    propertyView.retry = 0;
    propertyView.preview.reset();
  }
}

bool Game::yardCapture(Input in) {
  using A = Action;
  auto &v = propertyView;
  auto a = in.action;
  if (v.notice) {
    if (a == A::activate || (a == A::press && contains(v.dialog, in.at))) {
      v.notice = 0;
      sound.pictureDone();
    } else if (a == A::press)
      effect(1);
    return true;
  }
  if (!started || !yard || layer != Layer::none || drop >= 0)
    return false;
  if (!relocating(*this) && !place) {
    if (a == A::context && over(in.at) == 1 && contains(garden, in.at)) {
      yardInput(in);
      return true;
    }
    return false;
  }
  if (a == A::cancel) {
    yardFocusLost();
    return true;
  }
  if (v.retry)
    return true;
  if (a == A::press || a == A::hover || a == A::context) {
    pointer = in.at;
    if (place && a != A::hover && over(in.at) != 1) {
      yardFocusLost();
      return false;
    }
  }
  yardInput(in);
  return true;
}

void Game::yardInput(Input in) {
  using A = Action;
  if (!garden.w)
    return;
  auto &v = propertyView;
  auto a = in.action;
  if (a == A::left || a == A::right || a == A::up || a == A::down) {
    chosen.x =
        std::clamp(chosen.x + int(a == A::right) - int(a == A::left), 0, 11);
    chosen.y =
        std::clamp(chosen.y + int(a == A::down) - int(a == A::up), 0, 15);
    if (!place || game.can(PlaceQueen{chosen}) == Admission::allowed)
      v.preview = chosen;
    else
      v.preview.reset();
    return;
  }
  if (a == A::activate) {
    transfer();
    return;
  }
  if (in.action == A::hover && place) {
    auto p = patchAt(garden, in.at);
    v.preview.reset();
    if (contains(garden, in.at) &&
        game.can(PlaceQueen{p}) == Admission::allowed)
      v.preview = chosen = p;
    return;
  }
  if (in.action != A::press && in.action != A::context)
    return;
  if (!contains(garden, in.at) && !relocating(*this))
    return;
  auto p = patchAt(garden, in.at);
  if (!place && !relocating(*this) &&
      (p.x < 0 || p.y < 0 || p.x >= 12 || p.y >= 16))
    return;
  v.preview.reset();
  chosen = p;
  // Win16 sends WM_LBUTTONDBLCLK and WM_RBUTTONDBLCLK as 0x2000 and 0x4000.
  if ((in.delta & 2) || place || relocating(*this))
    transfer();
}
} // namespace frontend
