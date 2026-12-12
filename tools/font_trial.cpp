// Standalone probe, not linked to the game. Select -DSTB, -DTTF or neither.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#if defined(STB)
#define STB_TRUETYPE_IMPLEMENTATION
#include <stb_truetype.h>
#elif defined(TTF)
#include <SDL3/SDL.h>
// The offline installation supplies the shared library without its headers.
extern "C" {
struct TTF_Font;
int TTF_Version();
bool TTF_Init();
TTF_Font* TTF_OpenFont(const char*, float);
int TTF_GetFontAscent(const TTF_Font*);
SDL_Surface* TTF_RenderText_Blended(TTF_Font*, const char*, size_t, SDL_Color);
void TTF_CloseFont(TTF_Font*);
void TTF_Quit();
}
#else
#include <ft2build.h>
#include FT_FREETYPE_H
FT_Library library;
#endif

constexpr int width = 810, height = 480;
unsigned char image[height][width];
void ink(int x, int y, int a) {
    if (x >= 0 && x < width && y >= 0 && y < height)
        image[y][x] = static_cast<unsigned char>(22 + a * 210 / 255);
}

void line(const char* path, int size, int baseline, std::string text) {
    int pen = 15;
#if defined(STB)
    std::ifstream file(path, std::ios::binary);
    std::vector<unsigned char> data(std::istreambuf_iterator<char>{file}, {});
    stbtt_fontinfo face;
    if (data.empty() || !stbtt_InitFont(&face, data.data(), 0)) std::exit(2);
    float scale = stbtt_ScaleForMappingEmToPixels(&face, float(size));
    for (char c : text) {
        int w,h,l,t,adv,bearing;
        auto p = stbtt_GetCodepointBitmap(&face, scale, scale, c, &w,&h,&l,&t);
        for (int j=0; j<h; ++j) for (int i=0; i<w; ++i)
            ink(pen+l+i,baseline+t+j,p[j*w+i]);
        stbtt_FreeBitmap(p,nullptr);
        stbtt_GetCodepointHMetrics(&face,c,&adv,&bearing);
        pen += int(adv*scale+0.5f);
    }
#elif defined(TTF)
    auto face = TTF_OpenFont(path,float(size));
    if (!face) std::exit(2);
    auto s = TTF_RenderText_Blended(face,text.c_str(),0,{255,255,255,255});
    if (!s) std::exit(3);
    for (int j=0; j<s->h; ++j) for (int i=0; i<s->w; ++i) {
        Uint8 r,g,b,a;
        if (!SDL_ReadSurfacePixel(s,i,j,&r,&g,&b,&a)) std::exit(4);
        ink(pen+i,baseline-TTF_GetFontAscent(face)+j,a);
    }
    SDL_DestroySurface(s);
    TTF_CloseFont(face);
#else
    FT_Face face;
    if (FT_New_Face(library,path,0,&face) || FT_Set_Pixel_Sizes(face,0,size)) std::exit(2);
    for (char c : text) {
        if (FT_Load_Char(face,c,FT_LOAD_RENDER | FT_LOAD_TARGET_LIGHT)) std::exit(3);
        auto glyph = face->glyph;
        auto& m = glyph->bitmap;
        for (unsigned j=0; j<m.rows; ++j) for (unsigned i=0; i<m.width; ++i)
            ink(pen+glyph->bitmap_left+i,baseline-glyph->bitmap_top+j,m.buffer[j*m.pitch+i]);
        pen += glyph->advance.x >> 6;
    }
    FT_Done_Face(face);
#endif
}

int main(int argc, char** argv) {
    if (argc != 4) return 1;
#if defined(TTF)
    std::printf("SDL_ttf %d\n", TTF_Version());
    if (!TTF_Init()) return 2;
#elif !defined(STB)
    if (FT_Init_FreeType(&library)) return 2;
#endif
    for (auto& row : image) std::fill_n(row,width,22);
    int y = 0;
    for (int n : {2,3,4}) {
        line(argv[1],7*n,y+11*n,"Black nest   Recruit +5   Followers 0123456789");
        line(argv[1],14*n,y+29*n,"Surface   38 / 100");
        line(argv[2],8*n,y+42*n,"Nothing needs you right now");
        y += 50*n;
    }
#if defined(TTF)
    TTF_Quit();
#elif !defined(STB)
    FT_Done_FreeType(library);
#endif
    std::ofstream out(argv[3],std::ios::binary);
    out << "P5\n" << width << " " << height << "\n255\n";
    out.write(reinterpret_cast<char*>(image),sizeof(image));
    return out ? 0 : 5;
}
