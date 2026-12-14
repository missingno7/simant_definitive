#include "game.hpp"
#include <iostream>

using namespace frontend;
namespace {
using Kind = AudioRequest::Kind;
void require(bool ok, const String &what) {
  if (!ok)
    throw std::runtime_error(what);
}

void exercise(Game &app) {
  auto &sound = app.sound;
  require(sound.mixer.song() == 10001, "ShowIntro");
  std::vector<audio::PlaybackRequest> log;
  sound.trace = [&](audio::PlaybackRequest cue) {
    std::cout << cue.tick << " "
              << (cue.kind == Kind::music ? "song" :
                  cue.kind == Kind::effect ? "effect" : "stop")
              << " " << cue.id << '\n';
    log.push_back(cue);
  };
  auto expect = [&](std::initializer_list<int> ids, const String &what) {
    require(std::ranges::equal(log, ids, {}, &audio::PlaybackRequest::id), what);
    log.clear();
  };
  auto event = [&](EventData value) {
    Event e{app.state.step, {}, {}, value};
    app.audioRequests({&e, 1}, {});
  };
  auto ticks = [&](int n) { app.animate(n * 55); };
  auto key = [&](String k) { app.input({Action::shortcut, {}, 0, k}); };
  app.start(GameType::quick);
  app.frame();
  app.command(3);
  app.close();
  expect({10001}, "New");
  auto hash = app.game.state_hash();
  sound.focus(false);
  sound.focus(false);
  sound.play(Kind::music, 20005);
  event(LaserHit{});
  sound.focus(true);
  require(sound.mixer.done() && app.game.state_hash() == hash,
          "Activation changed song or simulation");
  event(LaserHit{});
  expect({0, 55}, "Focus");
  key("Ctrl+J");
  key("Ctrl+K");
  sound.focus(false);
  sound.focus(true);
  sound.play(Kind::music, 20005);
  event(LaserHit{});
  expect({0, 0}, "Restore disabled options");
  key("Ctrl+J");
  key("Ctrl+K");
  for (auto k : {"1", "2", "Ctrl+2", "3", "4"})
    key(k);
  expect({0, 11013, 11014, 11015, 11016, 11017}, "YellowCommand");
  app.apply(MatingFlight{});
  app.apply(SetAlarm{true});
  expect({1, 1}, "Rejected actions");
  app.activate("mark0");
  key("Home");
  expect({1, 15}, "Unset bookmark and Home");
  app.command(0x21);
  app.frame();
  for (auto id : {"mate", "place"}) {
    auto widget = app.ui.find(id);
    require(widget && widget->disabled, "Quick Yard refusal");
    auto at = middle(widget->rect);
    app.input({Action::press, at, 0, {}});
    app.input({Action::release, at, 0, {}});
  }
  app.place = true;
  app.yardInput({Action::press, {app.garden.x, app.garden.y}, 0, {}});
  app.place = false;
  app.command(0x26);
  expect({1, 1, 1}, "Mate, Place and out-of-bounds click");
  event(SpiderMealCycle{});
  expect({}, "Quiet spider");
  app.command(0x36);
  event(SpiderMealCycle{});
  expect({10}, "Spider after ten meals");
  app.command(0x36);

  Transition cat{}, bird{};
  cat.change = bird.change = Change::changed_activity;
  cat.kind = Species::cat;
  cat.activity = Activity::fleeing;
  bird.kind = Species::bird;
  bird.activity = Activity::leaving;
  Transition animals[]{bird, cat};
  auto yard = [&] {
    event(DoorMovement{});
    app.audioRequests({}, animals);
    app.yardSound();
  };
  app.state.environment.motion.task = HumanTask::mowing;
  yard();
  app.yard = true;
  app.mode = 2;
  yard();
  expect({}, "Patch and strategic");
  app.mode = 0;
  app.children[1].open = false;
  yard();
  expect({24, 7, 14}, "Closed Yard");
  app.children[1].open = true;
  app.mode = 1;
  yard();
  app.state.paused = true;
  app.yardSound();
  expect({24, 7, 14, 36}, "House and paused mower");
  app.state.paused = false;
  app.yard = false;

  event(Meal{});
  ticks(14);
  expect({42}, "First bite");
  ticks(1);
  expect({45}, "Second bite");
  ticks(15);
  sound.interrupt();
  event(Predator{DeathCause::antlion});
  ticks(99);
  expect({38, 37, 37, 37, 37, 37}, "Lion odd frames");
  ticks(1);
  event(Predator{DeathCause::spider});
  ticks(23);
  expect({45, 45}, "Spider frame wrap");
  ticks(1);
  sound.interrupt();
  expect({45}, "Spider interrupt");
  sound.reset();
  app.command(0x34);
  event(Meal{});
  event(Predator{DeathCause::antlion});
  expect({}, "Events disabled");
  event(Death{DeathCause::electrocution});
  ticks(94);
  require(log.size() == 32 && log.back().tick - log.front().tick == 93 &&
          std::ranges::all_of(log, [](auto a) { return a.id == 49; }),
          "Electrocution");
  log.clear();
  app.command(0x34);
  Event shock[]{
      {app.state.step, {}, app.actor->cell,
       Picture{TextKey::death_electrocuted, PictureKey::death_fight_or_electrocution, false}},
      {app.state.step, {}, app.actor->cell, Death{DeathCause::electrocution}}};
  app.audioRequests(shock, {}, &*app.actor);
  event(LaserHit{});
  ticks(93);
  require(app.eventPose && log.size() == 31, "Shock poses before picture");
  ticks(1);
  require(!app.eventPose && log.size() == 32, "Shock finishes at W30");
  log.clear();
  sound.pictureDone();
  expect({55}, "Dismiss electrocution picture");
  event(Picture{TextKey::humans_driven_out, PictureKey::none, true});
  event(LaserHit{});
  ticks(1);
  expect({}, "Picture holds subsequent cues");
  sound.pictureDone();
  expect({55}, "Picture dismiss");
  app.state.decision = Decision{Decision::Kind::result, 1, {}, {}};
  for (auto text : {TextKey::humans_driven_out, TextKey::eliminate_reds_to_win}) {
    event(Picture{text, PictureKey::none, true});
    event(LaserHit{});
  }
  expect({}, "First decision picture");
  sound.pictureDone();
  expect({55}, "Second decision picture still holds its own cue");
  sound.pictureDone();
  expect({55}, "Final decision picture released");
  app.state.decision.reset();
  event(Payoff{});
  ticks(49);
  expect({}, "Payoff lead");
  ticks(1);
  require(log.size() == 1 && log.front().id == 20003, "Payoff start");
  ticks(180);
  expect({20003, 20004}, "Payoff completion");
  for (auto winner : {Side::red, Side::black}) {
    event(Result{winner});
    ticks(2400);
    require(log.size() == 2 && log.front().id == (winner == Side::red ? 10010 : 10008) &&
            (log.back().id == 10003 || log.back().id == 10004),
            "Result followed by one theme");
    log.clear();
  }
  app.start(GameType::full);
  app.frame();
  key("Q");
  app.step(2);
  app.apply(Dig{{Plane::black_nest, 34, 5}});
  app.step(8);
  log.clear();
  require(app.apply(FoundNest{}), "Founding");
  expect({20000}, "Founding song before the egg");
  ticks(600);
  require(log.size() == 3 && log.back().tick - log.front().tick == 39,
          "Egg hold and six brood phases");
  expect({28, 49, 20001}, "Birth");
  app.start(GameType::experimental);
  log.clear();
  app.apply(Kill{{{Plane::surface, 55, 54}}, false});
  // ExpKillAnts loops eight times even in single-cell mode.
  expect({9, 9, 9, 9, 9, 9, 9, 9}, "Experiment kill");
  require(!app.cueTime, "Kill incorrectly raised a spray alert");
  sound.trace = {};
}

void fight(Game &app) {
  app.start(GameType::quick);
  std::vector<uint32_t> frames;
  app.sound.trace = [&](audio::PlaybackRequest cue) {
    std::cout << cue.tick << " effect " << cue.id << '\n';
    require(cue.kind == Kind::effect && cue.id == 37, "Fight cue");
    frames.push_back(cue.tick);
  };
  Event e{app.state.step, {}, {}, Fight{Opponent{}}};
  app.audioRequests({&e, 1}, {});
  app.animate(17 * 55);
  // Seed 0xa000, alternating SRand2 and SRand8.
  require(frames == std::vector<uint32_t>{1, 4, 7, 10}, "Six fight rolls");
  app.sound.trace = {};

  Transition walk{};
  walk.subject = app.actor->id;
  walk.change = Change::moved;
  walk.to = app.actor->cell;
  walk.direction = Heading::north;
  walk.colony = Side::black;
  walk.caste = Caste::worker;
  app.editTransitions({walk});
  ++walk.step;
  ++walk.to.x;
  app.editTransitions({walk});
  require(app.world.pose && app.world.pose->at == app.actor->cell &&
              app.scenes.size() == 2, "Later advance interrupted walking");
  app.animate(app.scenes.front().duration);
  require(app.world.pose && app.world.pose->at == walk.to, "Next walking pose");
}

void speakers(Game &app) {
  app.start(GameType::quick);
  app.command(0x36);
  app.frame();
  app.animate(55);
  Location first{Plane::black_nest, 34, 10}, last{Plane::black_nest, 36, 10};
  auto draw = [&] { app.balloon(app.world.area, app.world.zoom); };
  auto talk = [&](EventData data, Location where) {
    app.chatter(Event{app.state.step, {}, where, data});
  };
  talk(Fight{}, first);
  talk(Fight{}, last);
  talk(EggChatter{}, first);
  talk(QueenChatter{}, first);
  talk(Resting{}, first);
  draw();
  require(app.voice == last && app.speech == app.assets.lineAt(1220, 1),
          "First list and last visible location");
  app.scent = 1;
  draw();
  require(app.speech.empty(), "Scent suppression");
  app.scent = 0;
  app.animate(62 * 55);
  draw();
  require(app.speech == app.assets.lineAt(1220, 1), "Strict deadline");
  app.animate(55);
  draw();
  require(app.speech == app.assets.lineAt(1220, 2), "Independent fight clock");
  app.state.paused = true;
  app.animate(20000);
  draw();
  require(app.speech == app.assets.lineAt(1220, 2), "Pause");
  ++app.state.step;
  app.audioRequests({}, {});
  talk(Fight{}, last);
  talk(Fight{}, first);
  draw();
  require(app.voice == last, "Keep current speaker");
  ++app.state.step;
  app.audioRequests({}, {});
  talk(Fight{}, {Plane::surface, 34, 10});
  talk(QueenChatter{}, first);
  draw();
  require(app.speech == app.assets.lineAt(1250, 1), "Independent queen");
  app.command(0x36);
  draw();
  require(app.speech.empty(), "Silly off");
}

void alternateSpeakers(Game &app) {
  app.start(GameType::quick);
  app.command(0x36);
  app.frame();
  app.animate(55);
  auto say = [&](EventData value, int y) {
    ++app.state.step;
    app.audioRequests({}, {});
    app.chatter(Event{app.state.step, {}, {Plane::black_nest, 34, y}, value});
    app.balloon(app.world.area, app.world.zoom);
  };
  say(Fight{}, 1);
  require(app.speech.empty(), "Three rows of clearance");
  // S seed 0x4000 gives 0x8000, 0x1bf5, 0x37ea, 0x6fd4.
  say(Fight{}, 10);
  require(app.speech == app.assets.lineAt(1230, 1), "Independent red roll");
  say(EggChatter{}, 10);
  require(app.speech.empty(), "Egg quarter chance");
  say(Resting{}, 10);
  require(app.speech == app.assets.lineAt(1260, 1), "Rest line");
}
} // namespace

int main() try {
  if (!SDL_getenv("SIMANT_ASSETS"))
    return 77;
  check(SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE));
  check(SDL_SetHintWithPriority(SDL_HINT_AUDIO_DRIVER, "dummy", SDL_HINT_OVERRIDE));
  check(SDL_Init(SDL_INIT_VIDEO));
  check(TTF_Init());
  {
    Assets assets;
    Surface surface(SDL_CreateSurface(1280, 720, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
    check(bool(surface));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
    check(bool(renderer));
    for (auto test : {exercise, speakers, alternateSpeakers, fight}) {
      uint16_t seed = test == alternateSpeakers ? 0x4000 : test == fight ? 0xa000 : 1;
      Game app(renderer.get(), assets, {3, seed, 305419896});
      app.resize(1280, 720, 1, 100);
      test(app);
    }
  }
  TTF_Quit();
  SDL_Quit();
  return 0;
} catch (const std::exception &e) {
  std::cerr << e.what() << '\n';
  return 1;
}
