#include "paint.hpp"
#include <ft2build.h>
#include FT_FREETYPE_H
#include <map>
#include <stdexcept>

namespace painter {
struct Glyph {
    int advance, x, y;
    int w, h;
    std::vector<Uint8> alpha;
};

struct Text::Cache {
    FT_Library library{};
    FT_Face fonts[2]{};
    std::map<std::pair<int,Uint32>, Glyph> glyphs;
    ~Cache() {
        for (auto f : fonts) if (f) FT_Done_Face(f);
        if (library) FT_Done_FreeType(library);
    }
    const Glyph& next(const char*& p, size_t& n, Face style) {
        Uint32 ch = SDL_StepUTF8(&p, &n);
        auto key = std::pair{style.bold ? -style.px : style.px, ch};
        if (auto it = glyphs.find(key); it != glyphs.end()) return it->second;
        auto f = fonts[style.bold];
        if (FT_Set_Pixel_Sizes(f,0,style.px) || !FT_Get_Char_Index(f,ch) ||
            FT_Load_Char(f,ch,FT_LOAD_RENDER | FT_LOAD_TARGET_LIGHT))
            throw std::runtime_error("Cannot rasterize Segoe UI code point " + std::to_string(ch));
        auto g = f->glyph;
        auto& b = g->bitmap;
        Glyph result{int(g->advance.x/64),g->bitmap_left,-g->bitmap_top,int(b.width),int(b.rows),{}};
        for (int y=0; y<result.h; ++y) {
            auto row = b.buffer+y*b.pitch;
            result.alpha.insert(result.alpha.end(),row,row+b.width);
        }
        return glyphs.emplace(key,std::move(result)).first->second;
    }
};

Text::Text() : cache(std::make_unique<Cache>()) {
    if (FT_Init_FreeType(&cache->library)) throw std::runtime_error("FreeType initialization failed");
    const char* paths[]{TRIAL_FONT_REGULAR, TRIAL_FONT_BOLD};
    for (int i=0; i<2; ++i)
        if (FT_New_Face(cache->library,paths[i],0,&cache->fonts[i]))
            throw std::runtime_error(std::string("Cannot load ")+paths[i]);
}
Text::~Text() = default;

int Text::width(std::string_view s, Face face) {
    auto p = s.data();
    auto n = s.size();
    int w = 0;
    while (n) w += cache->next(p,n,face).advance;
    return w;
}

void Text::draw(Canvas c, Box r, Color ink, std::string_view s, Face face, Align align) {
    int space = r.w-width(s,face);
    if (space<0) throw std::runtime_error("Text exceeds column by "+std::to_string(-space)+": "+std::string(s));
    int x = r.x+(align==right ? space : align==center ? space/2 : 0);
    int baseline = r.cy()+(face.px*35+50)/100;
    auto p = s.data();
    auto n = s.size();
    while (n) {
        const auto& g = cache->next(p,n,face);
        for (int j=0; j<g.h; ++j)
            for (int i=0; i<g.w; ++i)
                c.blend(x+g.x+i,baseline+g.y+j,ink,g.alpha[j*g.w+i]);
        x += g.advance;
    }
}
} // namespace painter
