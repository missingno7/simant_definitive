#include "text.hpp"
#include <ft2build.h>
#include FT_FREETYPE_H
#include <SDL3/SDL_stdinc.h>
#include <algorithm>
#include <stdexcept>
#include <unordered_map>
#include <vector>

namespace ui {
struct Glyph {
    int left, top, width, height, advance;
    std::vector<unsigned char> mask;
};

struct Fonts::Cache {
    FT_Library library{};
    FT_Face faces[2]{};
    std::unordered_map<uint64_t, Glyph> glyphs;

    ~Cache() {
        for (auto face : faces) if (face) FT_Done_Face(face);
        if (library) FT_Done_FreeType(library);
    }

    const Glyph& glyph(int font, int size, uint32_t cp) {
        uint64_t key = (uint64_t(font)<<48) | (uint64_t(size)<<32) | cp;
        auto it = glyphs.find(key);
        if (it != glyphs.end()) return it->second;
        auto f = faces[font];
        if (!FT_Get_Char_Index(f, cp) || FT_Load_Char(f, cp, FT_LOAD_RENDER | FT_LOAD_TARGET_LIGHT))
            throw std::runtime_error("Cannot rasterize code point " + std::to_string(cp));
        auto g = f->glyph;
        auto& b = g->bitmap;
        if (b.pixel_mode != FT_PIXEL_MODE_GRAY) throw std::runtime_error("Expected grayscale glyph");
        Glyph item{g->bitmap_left, g->bitmap_top, int(b.width), int(b.rows), int(g->advance.x>>6)};
        for (int y=0; y<item.height; ++y) {
            auto row = b.buffer + y*b.pitch;
            item.mask.insert(item.mask.end(), row, row+b.width);
        }
        return glyphs.emplace(key, std::move(item)).first->second;
    }

    Clay_Dimensions run(Clay_StringSlice s, int font, int size, SDL_Surface* out = nullptr,
                        SDL_Rect box = {}, Clay_Color color = {}) {
        auto face = faces[font];
        if (face->size->metrics.y_ppem != size && FT_Set_Pixel_Sizes(face, 0, size))
            throw std::runtime_error("Cannot size Segoe UI");
        auto m = face->size->metrics;
        int baseline = box.y + (box.h + int((m.ascender+m.descender)>>6))/2;
        SDL_Rect clip{};
        if (out) SDL_GetSurfaceClipRect(out, &clip);
        int pen = 0;
        size_t bytes = s.length;
        while (bytes) {
            auto cp = SDL_StepUTF8(&s.chars, &bytes);
            if (!cp) throw std::runtime_error("Unexpected NUL in UI text");
            auto& g = glyph(font, size, cp);
            if (out) {
                int x0 = box.x+pen+g.left, y0 = baseline-g.top;
                for (int y=std::max(0,clip.y-y0); y<std::min(g.height,clip.y+clip.h-y0); ++y)
                    for (int x=std::max(0,clip.x-x0); x<std::min(g.width,clip.x+clip.w-x0); ++x)
                        blend(out, x0+x, y0+y, color, g.mask[y*g.width+x]);
            }
            pen += g.advance;
        }
        return {float(pen), float(m.height>>6)};
    }
};

Fonts::Fonts() : cache(std::make_unique<Cache>()) {
    if (FT_Init_FreeType(&cache->library)) throw std::runtime_error("FreeType initialization failed");
    int i=0;
    for (auto path : {TRIAL_FONT_REGULAR, TRIAL_FONT_BOLD})
        if (FT_New_Face(cache->library, path, 0, &cache->faces[i++]))
            throw std::runtime_error(std::string("Cannot open ") + path);
}
Fonts::~Fonts() = default;

void Fonts::hook() {
    Clay_SetMeasureTextFunction([](Clay_StringSlice s, Clay_TextElementConfig* cfg, void* context) {
        return static_cast<Cache*>(context)->run(s, cfg->fontId, cfg->fontSize);
    }, cache.get());
}

void Fonts::draw(SDL_Surface* out, SDL_Rect box, Clay_TextRenderData t) {
    cache->run(t.stringContents, t.fontId, t.fontSize, out, box, t.textColor);
}
}
