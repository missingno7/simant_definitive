#pragma once
#include CLAY_HEADER_PATH
#include <memory>
#include <SDL3/SDL_surface.h>

namespace ui {
class Fonts {
    struct Cache;
    std::unique_ptr<Cache> cache;
public:
    Fonts();
    ~Fonts();
    void hook();
    void draw(SDL_Surface*, SDL_Rect, Clay_TextRenderData);
};
void blend(SDL_Surface*, int x, int y, Clay_Color, int alpha);
}
