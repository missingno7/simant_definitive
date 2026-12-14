#include "game.hpp"
#include <iostream>

using namespace frontend;

namespace {
void require(bool ok, const String &what) {
  if (!ok)
    throw std::runtime_error(what);
}

void exercise(Game &app) {
  using A = Action;
  auto click = [&](const String &id) {
    auto w = app.ui.find(id);
    require(w && w->interactive && !w->disabled, "Missing " + id);
    Point p = middle(w->rect);
    app.input({A::press, p, 0, {}});
    app.input({A::release, p, 0, {}});
    app.frame();
  };
  auto key = [&](String name) {
    app.input({A::shortcut, {}, 0, name});
    app.frame();
  };
  app.frame();
  click("quick");
  auto button = app.users[0][0];
  app.users[0][0] = 4;
  click("surface");
  auto hash = app.game.state_hash();
  click("user0");
  require(app.trails && !app.trailMap.empty(), "Trails must redraw without a step");
  auto clean = app.trailMap;
  Transition ant{};
  ant.subject = app.state.player.body;
  ant.change = Change::moved;
  ant.kind = Species::ant;
  ant.colony = Side::black;
  ant.caste = Caste::worker;
  ant.to = {Plane::surface, 55, 54};
  app.recordTrails({&ant, 1});
  require(app.trailMap != clean, "Missed intermediate ant mark");
  click("user0");
  require(!app.trails && app.trailMap == clean && app.game.state_hash() == hash,
          "Trails did not restore the surface without a step");
  app.users[0][0] = button;
  click("blackNest");
  for (int i = 0; i < 2; ++i) {
    key(i ? "Ctrl+C" : "Ctrl+B");
    auto well = app.wells[i];
    auto &ratios = i ? app.state.settings.caste : app.state.settings.behavior;
    String keyName = i ? "caste" : "behavior";
    auto outside = Point{well.x + 1, well.y + 1};
    app.input({A::press, outside, 0, {}});
    app.input({A::release, middle(well), 0, {}});
    require(ratios.automatic, "Invalid drag entered the triangle");
    click(keyName + "manual");
    click(keyName + "2");
    app.input({A::press, middle(well), 0, {}});
    app.input({A::hover, {well.x - 100, well.y + well.h + 12}, 0, {}});
    require(ratios.shares[1] == 65535, "Left edge");
    app.input({A::hover, {well.x + well.w + 30, well.y + well.h}, 0, {}});
    require(ratios.shares[2] == 65535, "Right edge");
    app.input({A::release, {well.x, well.y - 20}, 0, {}});
    require(ratios.shares[0] == 65535, "Apex");
    click(keyName + "3");
    click(keyName + "2");
    require(ratios.preset == 1 && ratios.shares[0] == 65535, "Recall preset");
    click(keyName + "count0");
    require(app.counts[i], "Count display");
    click(keyName + "Help");
    require(app.topics.at(size_t(app.topic)).id == (i ? 0x1300u : 0x1200u),
            "Triangle topic");
    click("helpClose");
  }

  // Both panels retain their own scale. Grow from the left edge, then
  // drag beyond the limit and shrink back. Every hit uses art coordinates.
  for (int id : {2, 3}) {
    app.raise(id);
    String name = id == 2 ? "behavior" : "caste";
    auto &ratios = id == 2 ? app.state.settings.behavior : app.state.settings.caste;
    auto resize = [&](int steps, int expected) {
      auto b = app.children[id].rect;
      Point from{b.x, middle(b).y}, to{b.x - steps * 210, middle(b).y};
      app.input({A::press, from, 0, {}});
      app.input({A::release, to, 0, {}});
      app.frame();
      auto after = app.children[id].rect;
      require(after.w == 210 * expected + 2 * app.dpi &&
              after.h == 170 * expected + app.cap + app.dpi, "Snapped panel bounds");
    };
    for (int k : {1, 2, 3}) {
      if (k > 1)
        resize(1, k);
      click(name + "automatic");
      require(ratios.automatic, "Scaled Auto");
      click(name + "manual");
      click(name + "1");
      require(!ratios.automatic && ratios.preset == 0, "Scaled Manual or Set");
      bool previous = app.counts[id - 2];
      click(name + "count2");
      require(app.counts[id - 2] != previous, "Scaled plate");
      auto well = app.wells[id - 2];
      require(well.w == (id == 2 ? 111 : 109) * k && well.h == 96 * k, "Scaled well");
      app.input({A::press, middle(well), 0, {}});
      app.input({A::release, {well.x + 50 * k - 1, well.y + 48 * k - 1}, 0, {}});
      require(ratios.shares[0] == 32767 && ratios.shares[2] == (id == 2 ? 13107 : 13702),
              "Scaled allocation");
    }
    resize(5, 3);
    resize(-6, 1);
    app.command(0x1a);
    app.frame();
  }
  key("Ctrl+H");
  for (int n = 0; n < 10; ++n) {
    click("series" + to_string(n));
    require(app.graphs.size() == size_t(std::min(n + 1, 4)), "History limit");
    require(app.graphs.front().series == n / 2 + 5 * (n % 2), "Series mapping");
    require(app.graphs.front().colour == n % 4, "Eviction colour");
  }
  click("series7");
  click("series1");
  require(app.graphs.front().colour == 3 && app.graphs.back().series == 3,
          "Colour release and reuse");
  key("Shift+F1");
  click("series1");
  require(app.topics.at(size_t(app.topic)).id == 0x1504, "Graph context");
  click("helpClose");
  click("close4");
  auto pop = middle(app.ui.find("pop1")->rect);
  app.input({A::press, pop, 0, {}});
  app.animate(120);
  app.frame();
  require(app.layer == Game::Layer::population, "Population capture");
  require(app.overlay.x + app.overlay.w == app.ribbon.x + app.ribbon.w &&
          app.overlay.y == app.bar, "Population anchored under gauges");
  app.input({A::release, {0, 0}, 0, {}});
  require(app.layer == Game::Layer::none, "Population release");
  app.frame();
  key("Delete");
  click("menu3");
  click("item52");
  require(app.topics.at(size_t(app.topic)).id == 0xfd34, "Messages menu context");
  click("helpClose");
  app.input({A::context, pop, 0, {}});
  require(app.helpArmed, "Right button arms Help");
  app.input({A::cancel, {}, 0, {}});
  require(!app.helpArmed, "Escape disarms Help");
  key("Delete");
  click("menu3");
  click("item53");
  require(app.topics.at(size_t(app.topic)).id == 0xfd35, "Events menu context");
  click("contents");
  click("topic7");
  click("topic2");
  click("topic1");
  require(app.helpPopup == 201 && app.topic == 151, "Worker popup");
  app.input({A::cancel, {}, 0, {}});
  app.frame();
  click("helpSearch");
  for (auto letter : {"G", "L", "O"})
    key(letter);
  click("result0");
  require(app.topic == 1, "Glossary keyword");
  auto browse = std::ranges::find_if(app.topics, [](const auto &t) {
    return t.next.has_value();
  });
  require(browse != app.topics.end(), "Help browse chain");
  int from = int(browse - app.topics.begin());
  app.topic = from;
  app.frame();
  click("helpNext");
  require(app.topic == int(*browse->next), "Next browse topic");
  click("helpPrev");
  require(app.topic == from, "Previous browse topic");
  require(std::ranges::count_if(app.assets.artwork.entries(), [](const auto &entry) {
            return entry.first.starts_with("help.");
          }) == 66 && app.topics.size() == 339, "Help catalogue");
  // Exercise all authored paragraphs, including tabs and bitmap targets,
  // without repeatedly painting the underlying world.
  for (app.topic = 0; app.topic < int(app.topics.size()); ++app.topic) {
    app.ui.begin();
    app.buttons.clear();
    app.help();
    app.ui.end();
  }
  app.close();
  key("Ctrl+I");
  auto word = app.ui.find("definition9");
  require(word != nullptr, "Highlighted term");
  app.input({A::press, middle(word->rect), 0, {}});
  require(app.definition == "901", "Styled definition");
  app.frame();
  app.input({A::release, {0, 0}, 0, {}});
  require(app.definition.empty(), "Definition release");
  click("article2");
  require(app.card == 130, "Anatomy");
  click("article3");
  require(app.card == 131, "Head");
  click("article0");
  require(app.card == 130, "Subject index");
  click("article2");
  require(app.card == 128, "Top");
  click("article0");
  require(app.card == 130, "Previous");
  click("close5");
  key("Ctrl+I");
  require(app.card == 128 && app.cardIndex == 0, "Info reopen");
  for (int id = 127; id <= 179; ++id) {
    app.card = id;
    app.ui.begin();
    app.buttons.clear();
    app.book(app.client);
    app.ui.end();
    auto &data = std::get<resources::Card>(app.shared.at(17, int16_t(id)).value);
    auto widget = app.ui.widgets().begin();
    for (auto &chunk : data.chunks) {
      auto pic = std::get_if<resources::CardPicture>(&chunk.body);
      if (!pic)
        continue;
      for (auto &hot : pic->links) {
        while (widget != app.ui.widgets().end() && widget->id.starts_with("definition") &&
               widget->label != app.tr("info"))
          ++widget;
        require(widget != app.ui.widgets().end(), "Card hotspot " + to_string(id));
        app.card = id;
        app.activate(widget->id);
        if (hot.target > 2)
          require(app.card == hot.target, "Card destination " + to_string(id));
        if (hot.target < 0)
          require(app.definition == to_string(-hot.target), "Picture definition");
        app.definition.clear();
        ++widget;
      }
    }
    app.card = id;
    std::vector<String> definitions;
    for (auto &entry : app.ui.widgets())
      if (entry.id.starts_with("definition"))
        definitions.push_back(entry.id);
    for (auto &keyName : definitions) {
      app.activate(keyName);
      require(!app.definition.empty(), "Definition on " + to_string(id));
      app.ui.begin();
      app.buttons.clear();
      app.book(app.client);
      app.ui.end();
      app.definition.clear();
    }
  }
  require(std::ranges::count_if(app.assets.artwork.entries(), [&](const auto &entry) {
            return entry.first.starts_with("info.") &&
                   app.assets.artwork.source(entry.first) == resources::ArtSource::native;
          }) == 18, "Missing Windows card illustrations");
  app.card = 163;
  require(app.cardTitle() == "Trophallaxis", "Windows spelling");
}
} // namespace

int main() try {
  if (!SDL_getenv("SIMANT_ASSETS"))
    return 77;
  check(SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE));
  check(SDL_Init(SDL_INIT_VIDEO));
  check(TTF_Init());
  {
    Assets assets;
    Surface surface(SDL_CreateSurface(1280, 720, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
    check(bool(surface));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
    check(bool(renderer));
    Game app(renderer.get(), assets, {3, 12345, 305419896});
    app.resize(1280, 720, 1, 100);
    exercise(app);
  }
  TTF_Quit();
  SDL_Quit();
  return 0;
} catch (const std::exception &e) {
  std::cerr << e.what() << '\n';
  return 1;
}
