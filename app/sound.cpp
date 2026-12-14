#include "game.hpp"
#include <cmath>
#include <iostream>

namespace frontend {
namespace {
using Kind = AudioRequest::Kind;

// TickCount is GetTickCount()/55. MacTickCount is three times that
// integer, so e.g. an eight-Mac-tick frame takes three whole ticks.
struct Speaker {
  uint64_t deadline{};
  int line{};
  bool wanted{};
};
struct Candidates {
  std::optional<Location> current, last;
  bool matched{};
};
struct Speech {
  Candidates fight, egg, queen, rest;
  Speaker black, red, eggs, queens, resting, spider{0, -1};
  int lastMode{};
  uint32_t step{};
  Texture bubble{nullptr, SDL_DestroyTexture};
};

enum class ActionSound {
  effect, song, delay, waitSong, picture, dialog, spider, lion, fight, shock,
  payoff, result
};
struct Stage {
  ActionSound action;
  int value{};
  std::vector<Camera::Pose> poses;
  int interval = 1;
};
} // namespace

struct Sound::State {
  explicit State(uint16_t seed) : random(seed) {}
  audio::SoundRandom random; // Separate presentation stream (D12).
  Speech speech;
  bool active = true, music = true, effects = true, dummy{};
  uint64_t tick{};
  int fraction{}, elapsed{};
  std::deque<Stage> stages;

  void effect(int id) { stages.push_back({ActionSound::effect, id}); }
  void song(int id) { stages.push_back({ActionSound::song, id}); }
  void delay(int ticks) { stages.push_back({ActionSound::delay, ticks}); }
  void dialog(int seconds) { stages.push_back({ActionSound::dialog, seconds * 18}); }

  // W26 and W4 waits only sequence presentation. Neither the device nor
  // a completed song can release an engine decision or advance the game.
  void service(Sound &out) {
    using A = ActionSound;
    while (!stages.empty()) {
      auto action = stages.front().action;
      auto &value = stages.front().value;
      switch (action) {
      case A::effect:
        out.play(Kind::effect, value);
        break;
      case A::song:
        out.play(Kind::music, value);
        break;
      case A::delay:
      case A::dialog:
        if (elapsed < value)
          return;
        break;
      case A::waitSong:
        if (!out.mixer.done() && (!value || elapsed < value))
          return;
        break;
      case A::picture:
        // The individual W30 owns both input dismissal and timeout.
        return;
      case A::spider:
        // SpiderDialog, AnTab repeats after four 8-Mac-tick frames.
        if (elapsed < 8 * 18) {
          if (elapsed >= value) {
            out.play(Kind::effect, 45);
            value += 4 * 3;
          }
          return;
        }
        break;
      case A::lion:
        // mySoundIsDone returns 1. Frame 1 at +30, then 2,3,2,3...
        if (elapsed < 100) {
          if (elapsed >= value) {
            out.play(Kind::effect, value ? 37 : 38);
            value = value ? value + 20 : 10;
          }
          return;
        }
        break;
      case A::fight:
      case A::shock:
        // AnimYellowFight tests the clock strictly, then sets the next
        // deadline to MacTickCount()+6. Each facing draw separates two
        // sound rolls. Shock always plays and rolls for the tile instead.
        if (elapsed < 1 + value * 3)
          return;
        if (action == A::shock) {
          out.play(Kind::effect, 49);
          random.below(2);
        } else if (random.below(2))
          out.play(Kind::effect, 37);
        random.below(8);
        if (++value < (action == A::shock ? 32 : 6))
          return;
        break;
      case A::payoff:
        // DrawSimPayoff checks DialogAbortOrCont before its 600 deadline.
        if (elapsed < 10 * 18 && value < 20005) {
          if (out.mixer.done())
            out.play(Kind::music, value++);
          return;
        }
        break;
      case A::result:
        if (!out.mixer.done())
          return;
        out.play(Kind::music, 10003 + random.below(2));
        break;
      }
      stages.pop_front();
      elapsed = 0;
    }
  }
};

Sound::Sound(const std::filesystem::path &path, uint16_t seed)
    : state(std::make_unique<State>(seed)),
      bank(resources::read_database(path, "SOUND")), mixer(bank) {
  SDL_AudioSpec spec{SDL_AUDIO_U8, 1, 5576};
  if (SDL_InitSubSystem(SDL_INIT_AUDIO))
    stream.reset(SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
                                           &spec, nullptr, nullptr));
  if (!stream) {
    std::cerr << "Audio unavailable: " << SDL_GetError() << '\n';
    return;
  }
  state->dummy = String(SDL_GetCurrentAudioDriver()) == "dummy";
  // myBeginSound (tu_gr_768C_7712), Windows multimedia path. One
  // replaceable wave, mono U8, independent of the MIDI channels. The
  // pitch and priority arguments are unused on this path.
  spec.freq = 4096;
  effects.reset(SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
                                           &spec, nullptr, nullptr));
  check(bool(effects));
  check(SDL_ResumeAudioStreamDevice(effects.get()));
  check(SDL_ResumeAudioStreamDevice(stream.get()));
}
Sound::~Sound() = default;

void Sound::play(Kind kind, int id) {
  if (kind != Kind::stop_music &&
      (!state->active || !(kind == Kind::music ? state->music : state->effects)))
    return;
  audio::PlaybackRequest request{kind, id, uint32_t(state->tick)};
  if (trace)
    trace(request);
  if (kind == Kind::effect) {
    const auto &pcm = bank.sample(id);
    if (effects) {
      check(SDL_ClearAudioStream(effects.get()));
      check(SDL_PutAudioStreamData(effects.get(), pcm.data(), int(pcm.size())));
      check(SDL_FlushAudioStream(effects.get()));
    }
  } else {
    if (stream)
      check(SDL_ClearAudioStream(stream.get()));
    mixer.dispatch(request);
  }
}

// MAINWNDPROC saves both options and clears the active flags. Keep the
// preferences untouched and gate playback instead. Activation doesn't
// restart the stopped song.
void Sound::focus(bool active) {
  if (state->active == active)
    return;
  state->active = active;
  if (!active) {
    play(Kind::stop_music, 0);
    if (effects)
      check(SDL_ClearAudioStream(effects.get()));
  }
}

void Sound::reset() {
  state->stages.clear();
  state->elapsed = 0;
  state->speech = {};
}

void Sound::interrupt() {
  if (state->stages.empty())
    return;
  const auto &stage = state->stages.front();
  using A = ActionSound;
  if (stage.action == A::spider || stage.action == A::lion ||
      stage.action == A::dialog ||
      stage.action == A::payoff ||
      (stage.action == A::waitSong && stage.value == 300)) {
    state->stages.pop_front();
    state->elapsed = 0;
    state->service(*this);
  }
}

void Sound::pump(int ms) {
  state->fraction += ms;
  while (state->fraction >= 55) {
    state->fraction -= 55;
    ++state->tick;
    if (!state->stages.empty())
      ++state->elapsed;
    // A script can advance minutes in one call. Drive the real sequencer
    // from script time without filling the dummy device's buffer.
    if ((!stream || state->dummy) && !mixer.done()) {
      mixer.render_tick();
      mixer.finish_pass();
    }
    state->service(*this);
  }
  if (!stream || state->dummy)
    return;
  int queued = SDL_GetAudioStreamQueued(stream.get());
  if (queued < 0)
    check(false);
  while (queued < 230) {
    auto data = mixer.render_tick();
    check(SDL_PutAudioStreamData(stream.get(), data.data(), int(data.size())));
    queued += int(data.size());
    mixer.finish_pass();
    state->service(*this);
  }
}

void Game::rejected(const Command &c, Admission why) {
  // YellowCommand, ExchangeLives, processSpider, SetAlarmDropState,
  // XferPatch, PlaceQueenInYard and ProcYardRibbonEvent.
  if (why == Admission::decision_pending || why == Admission::game_over)
    return;
  if (auto t = std::get_if<Transfer>(&c)) {
    if (t->patch.x == state.patch.x && t->patch.y == state.patch.y)
      return;
  } else if (!std::holds_alternative<Exchange>(c) &&
             !std::holds_alternative<TargetPrey>(c) &&
             !std::holds_alternative<QueenDropOrLift>(c) &&
             !std::holds_alternative<FoundNest>(c) &&
             !std::holds_alternative<SetAlarm>(c) &&
             !std::holds_alternative<MatingFlight>(c) &&
             !std::holds_alternative<PlaceQueen>(c) &&
             !std::holds_alternative<Relocate>(c))
    return;
  sound.play(Kind::effect, 1);
}

void Game::buttonSound(const Widget &button) {
  // ProcYardRibbonEvent, GotoSpider, GotoMyAnt and DoBookMark. Disabled
  // controls do not reach Game::apply, even on an explicit release.
  const auto &id = button.id;
  if (button.disabled) {
    if (id == "mate" || id == "place")
      yardAction(id == "place");
    if (id == "spider")
      sound.play(Kind::effect, 1);
    if (layer == Layer::orders)
      for (auto &order : actions)
        if (id == order.id + "Order")
          rejected(order.command, game.can(order.command));
  } else if (!ctrl && id.size() == 5) {
    int index = id.back() - '0';
    if (id.starts_with("mark") && index >= 0 && index < 7 && !marks[index])
      sound.play(Kind::effect, 1);
  }
}

void Game::yardSound() {
  // Draw_SimYard -> DrawMower. Even a frame removing the sprite has
  // already requested the running sound. The other animals use MapMode
  // and YardMode at simulation time, independent of the window being open.
  if (yard && children[1].open && mode < 2 && !state.paused &&
      state.environment.pushing_mower())
    sound.play(Kind::effect, 36);
}

void Game::audioRequests(std::span<const Event> events,
                         std::span<const Transition> transitions, const Individual *old) {
  using A = ActionSound;
  auto &s = *sound.state;
  s.music = state.settings.music;
  s.effects = state.settings.effects;
  auto &voices = s.speech;
  if (voices.step != state.step) {
    voices.step = state.step;
    for (auto v : {&voices.fight, &voices.egg, &voices.queen, &voices.rest}) {
      v->last.reset();
      v->matched = false;
    }
  }

  const bool propertyVisible = yard && mode < 2;
  auto animal = [&](const Transition &t) {
    if (!propertyVisible || t.change != Change::changed_activity)
      return;
    if (t.kind == Species::bird && t.activity == Activity::leaving &&
        !s.random.below(2))
      s.effect(7);
    if (t.kind == Species::cat && t.activity == Activity::fleeing)
      s.effect(14);
  };

  auto death = std::ranges::find_if(events, [](auto &e) {
    return std::holds_alternative<Death>(e.data);
  });
  auto animateStage = [&](const Event &e, int count, int interval) {
    if (old && old->kind == Species::ant) {
      auto &stage = s.stages.back();
      stage.poses = poses(e, *old, count);
      stage.interval = interval;
    }
  };
  // YellowDeath emits Picture before Death. Both the confused walk and
  // the electric shock are played before the picture, even with Events off.
  if (death != events.end()) {
    const auto &victim = std::get<Death>(death->data);
    if (victim.surroundings) {
      int count = frontChild() == 0 ? 32 : 8;
      s.delay(1 + (count - 1) * 2);
      animateStage(*death, count, 2);
    } else if (victim.cause == DeathCause::electrocution) {
      s.stages.push_back({A::shock});
      animateStage(*death, 32, 3);
    }
  }

  auto event = [&](const Event &e) {
    if (std::holds_alternative<DoorMovement>(e.data) && propertyVisible)
      s.effect(24);
    if (std::holds_alternative<SpiderMealCycle>(e.data) &&
        state.settings.chatter && !s.random.below(2))
      s.effect(10);
    if (std::holds_alternative<LaserHit>(e.data))
      s.effect(55);
    if (auto f = std::get_if<Fight>(&e.data); f && f->opponent) {
      s.stages.push_back({A::fight});
      animateStage(e, 6, 3);
    }
    if (auto p = std::get_if<Predator>(&e.data); p && state.settings.pictures) {
      s.stages.push_back({p->cause == DeathCause::spider ? A::spider : A::lion});
      if (p->cause == DeathCause::spider)
        s.stages.push_back({A::picture}); // SpiderDialog's forced PictStrnDialog before the song.
    }
    if (std::holds_alternative<Meal>(e.data) && state.settings.pictures) {
      s.effect(42);
      s.delay(15);
      s.effect(45);
      s.delay(15);
      s.dialog(3);
    }
    // YellowBirth emits the song before the founding marker, the egg
    // effect before phase 2, and the final effect after phase 7.
    if (auto b = std::get_if<BirthSong>(&e.data))
      s.stages.push_back({A::waitSong, b->stage == BirthStage::founding ? 300 : 0});
    if (auto b = std::get_if<BroodDevelopment>(&e.data)) {
      if (b->phase == 2) {
        s.delay(15);
        Event egg = e;
        egg.data = BroodDevelopment{1};
        animateStage(egg, 1, 15);
      }
      s.delay(4);
      animateStage(e, 1, 4);
    }
    if (auto p = std::get_if<Picture>(&e.data);
        std::holds_alternative<LessonGiven>(e.data) || (p && (p->mandatory || state.settings.pictures)))
      s.stages.push_back({A::picture});
    if (auto n = std::get_if<Notice>(&e.data)) {
      if (n->message == PlayerNotice::predation) {
        // AnimYellowFight for the predator ends early when the song ends.
        int frames = frontChild() == 0 ? (s.music ? 64 : 32) : 8;
        s.stages.push_back({s.music ? A::waitSong : A::delay, 1 + (frames - 1) * 3});
        if (death != events.end())
          animateStage(*death, frames, 3);
      }
      if (state.settings.pictures) {
        s.stages.push_back({A::dialog, 100 + 3 * 18});
      }
    }
    if (std::holds_alternative<Payoff>(e.data)) {
      s.delay(50);
      s.stages.push_back({A::payoff, 20003});
    }
    if (auto result = std::get_if<Result>(&e.data)) {
      s.song(result->winner == Side::black ? 10008 : 10010);
      s.stages.push_back({A::result});
    }
  };

  // Drain the three queues together. This preserves intra-step order even
  // when advance() admitted several steps before the next refresh.
  size_t ei = 0, ti = 0;
  auto consume = [&](size_t endEvent, size_t endTransition) {
    while (ei < endEvent) {
      const auto &e = events[ei++];
      // DoSimYard runs the human (including the door and local impacts)
      // before bird and cat, then the dog and remaining simulation phases.
      while (ti < endTransition && (transitions[ti].step < e.step ||
             (transitions[ti].step == e.step &&
              !std::holds_alternative<DoorMovement>(e.data) &&
              !std::holds_alternative<HumanMessage>(e.data))))
        animal(transitions[ti++]);
      event(e);
    }
    while (ti < endTransition)
      animal(transitions[ti++]);
  };
  for (auto a : game.take_audio()) {
    consume(a.events_before, a.transitions_before);
    if (a.kind == Kind::stop_music)
      sound.play(a.kind, 0);
    else if (a.kind == Kind::music)
      s.song(audio::sound_id(a.cue));
    else if (propertyVisible || (a.cue != AudioCue::meow && a.cue != AudioCue::bark_one &&
                                 a.cue != AudioCue::bark_two && a.cue != AudioCue::bark_three))
      s.effect(audio::sound_id(a.cue));
  }
  consume(events.size(), transitions.size());
  s.service(sound);
}

// Timed Edit actions use the very same stage as their cue. The queue
// advances on the presentation clock, including while a notice is pending.
void Game::syncPose() {
  auto &s = *sound.state;
  if (!s.stages.empty() && s.stages.front().action == ActionSound::waitSong &&
      (s.stages.front().value == 300 || !s.stages.front().value)) {
    eventPose = true;
    scenes.clear();
    return;
  }
  if (s.stages.empty() || s.stages.front().poses.empty()) {
    if (eventPose) {
      world.pose.reset();
      world.invalidate();
      if (actor && (autoTrack || actor->cell.plane != world.plane))
        world.show(actor->cell, true);
    }
    eventPose = false;
    return;
  }
  auto &stage = s.stages.front();
  auto index = size_t(s.elapsed / stage.interval);
  const auto &pose = stage.poses.at(index);
  if (!eventPose || !world.pose || world.pose->at.plane != pose.at.plane) {
    scenes.clear();
    world.show(pose.at, true);
  }
  eventPose = true;
  if (!world.pose || world.pose->at != pose.at || world.pose->body != pose.body ||
      world.pose->ground != pose.ground) {
    world.pose = pose;
    world.invalidate();
  }
}

void Sound::pictureDone() {
  // An earlier effect can still be draining when the user clicks through.
  auto &queue = state->stages;
  auto picture = std::ranges::find(queue, ActionSound::picture, &Stage::action);
  if (picture == queue.end())
    return;
  if (picture == queue.begin())
    state->elapsed = 0;
  queue.erase(picture);
  state->service(*this);
}

// BalloonIsVisible allows three tiles above the speaker. Test the source
// position again on drawing, since the camera can move between steps.
static bool visible(const Game &app, Location at) {
  const auto &camera = app.world;
  auto p = camera.project(at);
  return !app.yard && at.plane == camera.plane && contains(camera.area, p) &&
         p.y - camera.area.y >= 48 * camera.scale;
}

void Game::chatter(const Event &e) {
  if (!state.settings.chatter || state.step != e.step)
    return;
  auto &v = sound.state->speech;
  auto f = std::get_if<Fight>(&e.data);
  auto *group = f && !f->opponent ? &v.fight
                : std::holds_alternative<EggChatter>(e.data) ? &v.egg
                : std::holds_alternative<QueenChatter>(e.data) ? &v.queen
                : std::holds_alternative<Resting>(e.data) ? &v.rest
                                                         : nullptr;
  if (!group || group->matched || !visible(*this, e.place))
    return;
  if (group->current == e.place)
    group->matched = true;
  else
    group->last = e.place;
}

// MakeBalloon, tu_gr_59E4_5F0E and src/graphics/balloons.c. Compose
// the two monochrome planes as opaque black runs with white interiors.
// DrawBalloons selects font slot 2 (FONT1), tail 0 for all six voices.
static Texture makeBalloon(Game &app, const String &caption) {
  render::Renderer font(app.assets.artwork, "font.game.1");
  std::vector<String> lines;
  int w = 0;
  for (size_t i = 0;;) {
    auto end = caption.find("\\n", i);
    lines.push_back(caption.substr(i, end - i));
    w = std::max(w, font.width(lines.back()));
    if (end == String::npos)
      break;
    i = end + 2;
  }
  w = (w + 23) & ~7;
  int bottom = 6 + font.height() * int(lines.size());
  int h = bottom + (lines.size() == 1 ? 8 : 9);
  constexpr render::Pixel clear{0, 0, 0, 0}, black{0, 0, 0}, paper{255, 255, 255};
  std::vector<render::Pixel> pixels(size_t(w * h), clear);
  render::Canvas c{w, h, pixels};
  c.fill(4, 4, w - 8, bottom, black);
  c.fill(2, 5, w - 4, bottom - 2, black);
  c.fill(1, 6, w - 2, bottom - 4, black);
  c.fill(4, 5, w - 8, bottom - 2, paper);
  c.fill(2, 6, w - 4, bottom - 4, paper);
  c.fill(9, bottom + 3, 5, 1, paper);
  for (int i = 0; i < 4; ++i) {
    c.fill(8, bottom + 4 + i, 8, 1, clear);
    c.fill(8 + (i == 3), bottom + 4 + i, i == 3 ? 1 : 5 - i, 1, black);
    if (i < 3)
      c.fill(9, bottom + 4 + i, 3 - i, 1, paper);
  }
  int y = 6;
  for (auto &line : lines) {
    font.text(c, 8 + ((-font.width(line) & 6) >> 1), y, line, black);
    y += font.height();
  }
  return app.texture(w, h, pixels);
}

void Game::balloon(Rect a, int z) {
  if (!state.settings.chatter) {
    speech.clear();
    return;
  }
  auto &s = *sound.state;
  auto &v = s.speech;
  int chosenList = 0, chosenLine = 0;
  Point anchor{};
  auto offer = [&](const Speaker &speaker, int list, int offset,
                   Location at, Point position) {
    if (!chosenList && speaker.wanted && visible(*this, at)) {
      chosenList = list;
      chosenLine = speaker.line + offset;
      voice = at;
      anchor = position;
    }
  };
  auto roll = [&](Speaker &speaker, int list, int base, bool wide, bool rare) {
    if (state.paused || s.tick <= speaker.deadline)
      return;
    auto delay = wide ? s.random.below(64) : s.random.below(32);
    speaker.deadline = s.tick + uint64_t(base + delay);
    speaker.wanted = !(rare ? s.random.below(4) : s.random.below(2));
    int size = list == 1210 ? 5 : int(assets.content->lists.at(list).size());
    if (speaker.wanted && ++speaker.line >= size)
      speaker.line = 0;
  };

  // PreDrawBalloons precedes DrawSpider. A current speaker that occurs
  // again wins over the last visible candidate of the same kind.
  if (!scent && !world.layer) {
    auto group = [&](Candidates &g, Speaker &speaker, int list, int base) {
      if (!g.matched && g.last) {
        g.current = g.last;
        g.matched = true;
        speaker.deadline = 0;
        if (list == 1220)
          v.red.deadline = 0;
        else
          speaker.wanted = false;
      }
      if (!g.matched)
        return;
      roll(speaker, list, base, list == 1260, list == 1240 || list == 1250);
      auto p = world.project(*g.current);
      offer(speaker, list, 0, *g.current, p);
      if (list == 1220) {
        roll(v.red, 1230, 60, false, false);
        offer(v.red, 1230, 0, *g.current, p);
      }
    };
    group(v.fight, v.black, 1220, 60);
    group(v.egg, v.eggs, 1240, 170);
    group(v.queen, v.queens, 1250, 180);
    group(v.rest, v.resting, 1260, 120);
  }

  // DrawSpider has its own Silly check, outside the ELayerMode guard.
  if (state.spider && world.plane == Plane::surface) {
    auto &sp = *state.spider;
    double x = sp.x_sixteenths * world.scale - world.left;
    double y = sp.y_sixteenths * world.scale - world.top;
    if (x >= 0 && x <= a.w && y >= 0 && y <= a.h) {
      auto body = game.individual(sp.id).value();
      constexpr Activity modes[]{Activity::idle, Activity::walking,
                                 Activity::pursuing, Activity::feeding,
                                 Activity::fleeing, Activity::dying};
      auto found = std::ranges::find(modes, body.activity);
      if (found == std::end(modes))
        throw std::logic_error("Unknown spider speech mode");
      int index = int(found - modes);
      roll(v.spider, 1210, 180, true, false);
      if (v.lastMode != index || index > 4) {
        v.spider.deadline = s.tick + 30 + uint64_t(s.random.below(32));
        v.spider.wanted = false;
        v.lastMode = index;
      } else {
        constexpr Point headings[]{{0,-1},{1,-1},{1,0},{1,1},
                                   {0,1},{-1,1},{-1,0},{-1,-1}};
        auto dir0 = headings[int(body.direction.value())];
        Location at{Plane::surface, (sp.x_sixteenths + 8 * dir0.x) / 16,
                     (sp.y_sixteenths + 8 * dir0.y) / 16};
        offer(v.spider, 1210, 5 * index, at,
              {a.x + int(std::round(x + 8 * dir0.x * world.scale)),
               a.y + int(std::round(y + 8 * dir0.y * world.scale))});
      }
    }
  }

  if (!chosenList) {
    speech.clear();
    return;
  }
  auto caption = assets.lineAt(chosenList, chosenLine);
  if (!v.bubble || speech != caption) {
    v.bubble = makeBalloon(*this, caption);
    speech = caption;
  }
  auto dst = fr({anchor.x + 4 * z, anchor.y - (v.bubble->h + 4) * z,
                 v.bubble->w * z, v.bubble->h * z});
  check(SDL_RenderTexture(r, v.bubble.get(), nullptr, &dst));
}
} // namespace frontend
