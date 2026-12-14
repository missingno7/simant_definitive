#include "game.hpp"
#include <iostream>

namespace frontend {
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
void Game::audioRequests() {
  for (auto a : game.take_audio()) {
    if (a.kind == AudioRequest::Kind::effect && (a.id == 35 || a.id == 9)) {
      cue = tr(a.id == 9                 ? "spray"
               : state.environment.mower ? "mower"
                                         : "foot");
      cueTime = 1900;
    }
    sound.mixer.dispatch(a);
  }
}
void Game::chatter(const Event &e) {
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
}
void Game::balloon(Rect a, int z) {
  if (speechTime && voice.plane == world.plane) {
    auto p = world.project(voice);
    if (contains(a, p)) {
      auto split = speech.find("\\n");
      auto one = speech.substr(0, split),
           two = split == String::npos ? "" : speech.substr(split + 2);
      int w = std::max(width(one, 14), width(two, 14)) + px(16);
      int h = two.empty() ? cap : cap * 2;
      Rect t{std::clamp(p.x - w / 2, a.x, std::max(a.x, a.x + a.w - w)),
             p.y - h - 12 * z, w, h};
      if (t.y < a.y)
        t.y = p.y + 12 * z;
      box(t, white);
      text({t.x, t.y, w, cap}, one, 14);
      text({t.x, t.y + cap, w, cap}, two, 14);
    }
  }
}
} // namespace frontend
