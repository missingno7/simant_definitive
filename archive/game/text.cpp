#include "text.hpp"

#include <algorithm>
#include <array>
#include <map>
#include <stdexcept>
#include <string>
#include <tuple>

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_TRUETYPE_TABLES_H
#include FT_MULTIPLE_MASTERS_H

namespace play {
namespace {
Font readable(Font font) {
    if (font.face==Face::voice && font.pixels<16) font.face=Face::medium;
    return font;
}
struct Glyph {
    int left, top, advance, width, height;
    std::vector<unsigned char> ink;
};
struct Line {
    int left{}, right{}, top{}, bottom{};
    std::vector<std::pair<int, const Glyph*>> glyphs;
};
}

struct Type::Impl {
    FT_Library library{};
    std::array<FT_Face,4> faces{};
    std::map<std::tuple<Face,int,unsigned>, Glyph> cache;

    ~Impl() {
        for (auto face : faces) if (face) FT_Done_Face(face);
        if (library) FT_Done_FreeType(library);
    }

    void open(Face style, int weight) {
        const bool voice = style == Face::voice;
        const std::string path = std::string(SIMANT_FONT_DIR) + (voice ?
            "/fraunces/Fraunces-Italic[SOFT,WONK,opsz,wght].ttf" :
            "/ibmplexsans/IBMPlexSans[wdth,wght].ttf");
        auto& face = faces.at(static_cast<unsigned>(style));
        if (FT_New_Face(library,path.c_str(),0,&face))
            throw std::runtime_error("Cannot read font " + path);
        // File axis order is given by the OFL families' fvar tables.
        FT_Fixed sans[] = {weight << 16, 100 << 16};
        FT_Fixed italic[] = {16 << 16, weight << 16, 60 << 16, 0};
        if (FT_Set_Var_Design_Coordinates(face,voice ? 4u : 2u,voice ? italic : sans))
            throw std::runtime_error("Cannot select font variation in " + path);
    }

    const Glyph& glyph(Font font, unsigned code) {
        const auto key = std::tuple{font.face,font.pixels,code};
        if (auto it = cache.find(key); it != cache.end()) return it->second;
        auto face = faces.at(static_cast<unsigned>(font.face));
        if (FT_Set_Pixel_Sizes(face,0,static_cast<unsigned>(font.pixels)) ||
            !FT_Get_Char_Index(face,code) || FT_Load_Char(face,code,FT_LOAD_RENDER | FT_LOAD_TARGET_LIGHT))
            throw std::runtime_error("Cannot render character " + std::to_string(code));
        const auto slot = face->glyph;
        const auto& m = slot->bitmap;
        Glyph g{slot->bitmap_left,slot->bitmap_top,static_cast<int>(slot->advance.x >> 6),
                static_cast<int>(m.width),static_cast<int>(m.rows),{}};
        for (int j=0; j<g.height; ++j) {
            const auto row = m.buffer + j*m.pitch;
            g.ink.insert(g.ink.end(),row,row+g.width);
        }
        return cache.emplace(key,std::move(g)).first->second;
    }

    Line shape(Font font, std::string_view text) {
        Line line;
        int x = 0;
        for (std::size_t i=0;i<text.size();++i) {
            // SDL text input and filesystem display names use UTF-8. Retain
            // single-byte glyphs for the game's original text.
            const auto lead=static_cast<unsigned char>(text[i]);
            unsigned code=lead;
            const unsigned extra=lead>=0xf0 ? 3 : lead>=0xe0 ? 2 : lead>=0xc2 ? 1 : 0;
            if (extra && i+extra<text.size()) {
                unsigned value=lead & (0x7fu>>(extra+1));
                unsigned j=0;
                for (;j<extra;++j) {
                    const auto ch=static_cast<unsigned char>(text[i+1+j]);
                    if ((ch&0xc0)!=0x80) break;
                    value=(value<<6)|(ch&0x3f);
                }
                if (j==extra) { code=value; i+=extra; }
            }
            const auto& g = glyph(font,code);
            line.glyphs.emplace_back(x+g.left,&g);
            line.left = std::min(line.left,x+g.left);
            line.right = std::max(line.right,x+g.left+g.width);
            line.top = std::max(line.top,g.top);
            line.bottom = std::max(line.bottom,g.height-g.top);
            x += g.advance;
        }
        line.right = std::max(line.right,x);
        return line;
    }
};

Type::Type() : impl(std::make_unique<Impl>()) {
    if (FT_Init_FreeType(&impl->library)) throw std::runtime_error("Cannot initialize FreeType");
    impl->open(Face::regular,400);
    impl->open(Face::medium,500);
    impl->open(Face::bold,600);
    impl->open(Face::voice,500);
}
Type::~Type() = default;

int Type::width(Font font, std::string_view text) {
    auto line = impl->shape(readable(font),text);
    return line.right-line.left;
}

Mask Type::raster(Font font, std::string_view text) {
    font=readable(font);
    const auto line = impl->shape(font,text);
    const auto face=impl->faces.at(static_cast<unsigned>(font.face));
    const auto* table=static_cast<const TT_OS2*>(FT_Get_Sfnt_Table(face,ft_sfnt_os2));
    if (!table || table->version<2 || table->sCapHeight<=0)
        throw std::runtime_error("Missing font cap height");
    const int cap=(table->sCapHeight*font.pixels+face->units_per_EM/2)/face->units_per_EM;
    Mask mask{line.right-line.left,line.top+line.bottom,line.top,cap,{}};
    mask.alpha.resize(static_cast<std::size_t>(mask.width*mask.height));
    for (auto [x,g] : line.glyphs) {
        auto src = g->ink.begin();
        for (int j=0; j<g->height; ++j) {
            const int start=(j+line.top-g->top)*mask.width+(x-line.left);
            auto out = mask.alpha.begin()+start;
            for (int i=0; i<g->width; ++i,++out,++src) *out = std::max(*out,*src);
        }
    }
    return mask;
}
} // namespace play
