#include "text.hpp"
#include <fstream>
#include <filesystem>

namespace ui {
static std::map<String, String> load(const String& name) {
    auto base = SDL_GetBasePath();
    check(base != nullptr);
    auto path = String(base) + "strings/" + name;
    std::ifstream input(std::filesystem::path(std::u8string(path.begin(), path.end())));
    if (!input) throw std::runtime_error("Missing string table " + name);
    std::map<String, String> table;
    for (String line; std::getline(input, line);) {
        if (line.empty() || line.front() == '#') continue;
        auto at = line.find('=');
        if (!at || at == line.npos || at + 1 == line.size() ||
            !table.emplace(line.substr(0, at), line.substr(at + 1)).second)
            throw std::runtime_error("Invalid string entry in " + name + " " + line);
    }
    return table;
}

Strings::Strings() : en(load("en.txt")), cs(load("cs.txt")) {
    for (const auto& [key, value] : en)
        if (!cs.contains(key)) throw std::runtime_error("Missing Czech string " + key);
    for (const auto& [key, value] : cs)
        if (!en.contains(key)) throw std::runtime_error("Missing English string " + key);
}

const String& Strings::operator()(const String& key) const {
    const auto& table = czech ? cs : en;
    auto it = table.find(key);
    if (it == table.end()) throw std::runtime_error("Missing interface string " + key);
    return it->second;
}

Text::Text(SDL_Renderer* r) : renderer(r) {
    int major{};
    TTF_GetHarfBuzzVersion(&major, nullptr, nullptr);
    if (!major) throw std::runtime_error("SDL3_ttf needs HarfBuzz support");
    face(16, false);
    face(16, true);
}

TTF_Font* Text::face(int size, bool bold) {
    auto& chain = fonts[{size, bold}];
    if (!chain.empty()) return chain.front().get();
    const char* dir = SDL_getenv("SIMANT_FONT_DIR");
    const char* base = SDL_GetBasePath();
    String root = dir ? dir : String(base ? base : "") + "fonts";
    auto open = [&](String file) {
        String path = root + "/" + file;
        Font font(TTF_OpenFont(path.c_str(), float(size)), TTF_CloseFont);
        if (!font)
            throw std::runtime_error("Cannot open " + path + " (set SIMANT_FONT_DIR) " + SDL_GetError());
        if (!chain.empty()) check(TTF_AddFallbackFont(chain.front().get(), font.get()));
        chain.push_back(std::move(font));
    };
    open(bold ? "NotoSans-SemiBold.ttf" : "NotoSans-Regular.ttf");
    if (const char* extra = SDL_getenv("SIMANT_FALLBACK_FONTS")) {
        String files(extra);
        for (size_t start = 0; start < files.size();) {
            size_t end = files.find(';', start);
            open(files.substr(start, end - start));
            if (end == files.npos) break;
            start = end + 1;
        }
    }
    return chain.front().get();
}

Point Text::measure(const String& s, int size, bool bold) {
    Point p{};
    check(TTF_GetStringSize(face(size, bold), s.data(), s.size(), &p.x, &p.y));
    return p;
}

void Text::draw(const String& s, int size, bool bold, Point p, SDL_Color color) {
    const auto key = std::make_pair(Face{size, bold}, s);
    auto it = runs.find(key);
    if (it == runs.end()) {
        Surface surface(TTF_RenderText_Blended(face(size, bold), s.data(), s.size(), {255, 255, 255, 255}),
                        SDL_DestroySurface);
        check(bool(surface));
        Texture texture(SDL_CreateTextureFromSurface(renderer, surface.get()), SDL_DestroyTexture);
        check(bool(texture));
        if (runs.size() >= 512) runs.clear();
        it = runs.emplace(key, std::move(texture)).first;
    }
    auto* tex = it->second.get();
    check(SDL_SetTextureColorMod(tex, color.r, color.g, color.b));
    SDL_FRect dst{float(p.x), float(p.y), float(tex->w), float(tex->h)};
    check(SDL_RenderTexture(renderer, tex, nullptr, &dst));
}
} // namespace ui
