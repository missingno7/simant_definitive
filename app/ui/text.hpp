#pragma once
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace ui {
using String = std::string;
using Rect = SDL_Rect;
using Point = SDL_Point;
using Texture = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;
using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
inline void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}

class Strings {
    std::map<String, String> en, cs;

public:
    bool czech{};
    Strings();
    const String& operator()(const String& key) const;
};

// Pixel sizes. A run is shaped and cached as a whole, including fallback faces.
class Text {
    using Font = std::unique_ptr<TTF_Font, decltype(&TTF_CloseFont)>;
    using Face = std::pair<int, bool>;
    SDL_Renderer* renderer;
    std::map<Face, std::vector<Font>> fonts;
    std::map<std::pair<Face, String>, Texture> runs;
    TTF_Font* face(int size, bool bold);

public:
    explicit Text(SDL_Renderer*);
    Point measure(const String&, int size, bool bold);
    void draw(const String&, int size, bool bold, Point, SDL_Color);
};
} // namespace ui
