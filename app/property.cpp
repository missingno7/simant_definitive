#include "game.hpp"

namespace frontend {
void Game::property() {
  auto land = game.yard();
  int k = std::max(1, std::min(client.w / 514, (client.h - cap) / 226));
  int x = middle(client).x - 257 * k, y = middle(client).y - 113 * k - cap / 2;
  garden = {x, y, 514 * k, 226 * k};
  check(SDL_SetRenderClipRect(r, &client));
  pic(mode == 0 ? 7000 : 7001, {x, y, 281 * k, 226 * k}, k);
  pic(7003, {x + 281 * k, y, 233 * k, 226 * k}, k);
  for (int j = 0; j < 16; ++j)
    for (int i = 0; i < 12; ++i) {
      auto &patch = land[size_t(i)][size_t(j)];
      bool here = chosen.x == i && chosen.y == j;
      Ink color = patch.black   ? patch.red ? 0xaa00aa : pen
                  : patch.red   ? scarlet
                  : patch.house ? silver
                                : 0x00aa00;
      // Original yard_screen_origin, 28 across and 10 down the diagonal.
      int xx = x + (169 + i * 28 - j * 10) * k, yy = y + (67 + j * 10) * k;
      if (mode == 2 || here || patch.current) {
        for (int q = 0; q < 8; q++) {
          Rect strip{xx - q * k, yy + q * k, 25 * k, k};
          if (mode == 2)
            fillBox(strip, color);
          if (here || patch.current) {
            auto c = here ? gold : white;
            if (q == 0 || q == 7)
              fillBox(strip, c);
            else {
              fillBox({strip.x, strip.y, 2 * k, k}, c);
              fillBox({strip.x + 23 * k, strip.y, 2 * k, k}, c);
            }
          }
        }
      }
      if (mode == 3) {
        for (int t = 0; t < 2; t++) {
          int len = ((t ? patch.red : patch.black) + 3) / 4 * k;
          fillBox({xx + (4 + t * 6) * k, yy + 5 * k - len, 5 * k, len},
                  t ? scarlet : pen);
        }
      }
    }
  if (mode < 2)
    for (auto &a : game.individuals())
      if (a.cell.plane == Plane::yard) {
        int id = a.kind == Species::human
                     ? (state.environment.mowing ? 8100 : 8000)
                 : a.kind == Species::dog ? 8500
                 : a.kind == Species::cat ? 1300
                                          : 1250;
        int xx = x + a.cell.x * k, yy = y + a.cell.y * k;
        if (xx >= x && xx < x + 514 * k && yy >= y && yy < y + 226 * k) {
          pic(id,
              {xx - 12 * k, yy - image(id).height * k, 24 * k,
               image(id).height * k},
              k);
        }
      }
  auto b = client;
  b.y += b.h - cap;
  b.h = cap;
  fillBox(b, white);
  text(b,
       state.decision ? assets.lineAt(1010, 20)
       : messageTime  ? message
                      : advice,
       14);
  check(SDL_SetRenderClipRect(r, nullptr));
}
void Game::transfer() {
  Command cmd = Transfer{chosen};
  if (state.decision)
    cmd = Relocate{state.decision->id, chosen};
  else if (place)
    cmd = PlaceQueen{chosen};
  if (apply(cmd) && place) {
    notify(assets.lineAt(1010, 9));
    place = shift;
  }
}
void Game::yardInput(Input in) {
  auto p = in.at;
  if (in.action == Action::press && contains(garden, p)) {
    int k = garden.w / 514;
    int dy = (p.y - garden.y) / k - 67, dx = (p.x - garden.x) / k - 169 + dy;
    if (dx >= 0 && dy >= 0 && dx < 336 && dy < 160) {
      chosen = {dx / 28, dy / 10};
      if (in.delta >= 2 || place || state.decision)
        transfer();
    }
  }
}
} // namespace frontend
