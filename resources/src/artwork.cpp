#include <simant/artwork.hpp>

#include "windows_art.hpp"

#include <cstdlib>

namespace simant::resources {
namespace {
namespace fs = std::filesystem;
using namespace std::string_literals;

enum class Press { none, index, rgb };

struct Rule {
    const char* name;
    char source;
    SignedWord id, window;
    unsigned object;
    SignedWord stamp;
    Press press;
    int width, height;
    unsigned count;
    int dx, dy, content_key;
    ArtSource policy;
};

constexpr Rule rules[] = {
#include "art_table.inc"
};

constexpr Rgba clear{0, 0, 0, 0};
using Palette16 = std::array<Rgba, 16>;

// DIB nibbles are system indices. SHG pictures carry their own RGB tables.
Palette16 ribbon_palette(const Palette16& vga) {
    constexpr unsigned slots[] = {
#include "art_palette.inc"
    };
    static_assert(std::size(slots) == 16);
    Palette16 inks;
    for (unsigned i = 0; i < inks.size(); ++i) inks[i] = vga.at(slots[i]);
    return inks;
}

Palette16 palette(const Database& db, SignedWord id) {
    const auto& p = std::get<Palette>(db.at(15, id).value);
    Palette16 colours;
    for (unsigned i = 0; i < 16; ++i) {
        auto channel = [&](unsigned j) -> Byte {
            if (!p.type) return static_cast<Byte>((p.values.at(3 * i + j) >> 2) * 255 / 63);
            int bits = p.values.at(i) >> (2 - j);
            return static_cast<Byte>(170 * (bits & 1) + 85 * ((bits >> 3) & 1));
        };
        colours[i] = {channel(0), channel(1), channel(2)};
    }
    return colours;
}

ArtFrame raster(const Image& im, const Palette16& inks, bool pressed = false) {
    ArtFrame result{im.width, im.height, 0, 0, {}, {}};
    for (auto i : im.pixels) {
        unsigned slot = im.depth == 1 && i ? 15u : i;
        result.pixels.push_back(i == 255 ? clear : inks.at(pressed ? slot ^ 15u : slot));
    }
    return result;
}

ArtFrame crop(const ArtFrame& image, const Window& window, const Rule& rule) {
    unsigned base = 1;
    if (rule.window == 0) base = 3;
    if (rule.window == 1 || rule.window == 25) base = 4;
    if (rule.window == 18 || rule.window == 19 || rule.window == 21) base = 2;
    const auto& origin = window.objects.at(base).bounds;
    auto [x, y, r, b] = window.objects.at(rule.object).bounds;
    if (x < origin[0] || y < origin[1] || r - origin[0] > image.width || b - origin[1] > image.height)
        throw Error(rule.name, {}, "object within picture");
    ArtFrame result{r - x, b - y, x - origin[0], y - origin[1], {}, {}};
    for (int j = 0; j < result.height; ++j)
        for (int i = 0; i < result.width; ++i) {
            auto p = image.pixels.at(static_cast<std::size_t>((j + result.dy) * image.width + i + result.dx));
            if (rule.press == Press::rgb) {
                p.r ^= 255;
                p.g ^= 255;
                p.b ^= 255;
            }
            result.pixels.push_back(p);
        }
    return result;
}

ArtFrame glyph(const Glyph& g, const Rule& rule) {
    if (g.width > rule.width || g.height != rule.height) throw Error(rule.name, {}, "glyph within cell");
    ArtFrame frame{rule.width, rule.height, 0, 0, {}, {}};
    for (int y = 0; y < rule.height; ++y)
        for (int x = 0; x < rule.width; ++x)
            frame.pixels.push_back(
                x < g.width && g.pixels.at(static_cast<std::size_t>(y * g.width + x)) ? Rgba{} : clear);
    return frame;
}

template <class Map, class K> const auto& require(const Map& map, K key, const std::string& name) {
    auto it = map.find(key);
    if (it == map.end()) throw Error(name, {}, "mapped artwork");
    return it->second;
}

// Only the picture layer. Card text, links and navigation are still live.
ArtFrame card_layer(const Artwork& art, const Card& card) {
    ArtFrame frame{320, 201, 0, 0, {}, {}};
    frame.pixels.resize(320 * 201, clear);
    for (const auto& chunk : card.chunks)
        if (auto p = std::get_if<CardPicture>(&chunk.body)) {
            const auto& image = art.illustration(p->bitmap).front();
            for (int j = 0; j < image.height; ++j)
                for (int i = 0; i < image.width; ++i) {
                    const int x = p->rect[1] + i, y = p->rect[0] + j;
                    auto ink = image.pixels.at(static_cast<std::size_t>(j * image.width + i));
                    if (x >= 0 && x < 320 && y >= 0 && y < 201 && ink.a)
                        frame.pixels.at(static_cast<std::size_t>(320 * y + x)) = ink;
                }
        }
    return frame;
}

fs::path asset_root() {
    const auto* env = std::getenv("SIMANT_ASSETS");
    if (!env || !*env) throw Error("SIMANT_ASSETS", {}, "DOS directory with HCEGANT.NDX");
    return fs::path(reinterpret_cast<const char8_t*>(env));
}
} // namespace

Artwork::Artwork() : Artwork(asset_root()) {}

Artwork::Artwork(const fs::path& dos, fs::path windows) {
    if (windows.empty()) {
        const auto* env = std::getenv("SIMANT_WINDOWS_ASSETS");
        windows = env && *env ? fs::path(reinterpret_cast<const char8_t*>(env))
                              : dos.parent_path().parent_path() / "simantw_recon" / "assets";
    }
    const auto graphics = read_database(dos, "HCEGANT");
    const auto shared = read_database(dos, "SHARED");
    const auto vga = palette(graphics, 0), ega = palette(graphics, 1);
    const auto system = detail::windows_palette(), ribbon = ribbon_palette(vga);
    std::map<int, Window> layouts;
    std::map<int, Card> cards;
    std::map<std::pair<char, int>, ArtFrame> pictures;
    for (auto [source, db] : {std::pair{'W', "WINGANT"}, {'A', "SHARED"}, {'M', "MWINNT"}}) {
        for (const auto& [key, body] : detail::windows_records(windows, db)) {
            if (key.kind == 2) {
                auto selected = std::ranges::find_if(rules, [&](auto& r) {
                    return r.source == source && r.id == key.id;
                });
                if (selected == std::end(rules)) continue;
                const auto& inks = selected->policy == ArtSource::vga ? ribbon : system;
                pictures[{source, key.id}] =
                    detail::windows_picture({body, windows / (db + ".DAT"s), key}, source == 'M', inks);
            }
            if (source == 'W' && key.kind == 0 && std::ranges::any_of(rules, [&](auto& r) {
                    return r.source == source && r.object && r.window == key.id;
                }))
                layouts[key.id] = std::get<Window>(decode(key, body));
            if (source == 'A' && key.kind == 17) cards[key.id] = std::get<Card>(decode(key, body));
        }
    }
    auto shell = detail::shell_images(windows);
    auto help_pictures = detail::help_images(windows);
    auto fixed = detail::fixed_fonts(windows);

    // Compose cards only after all referenced illustrations have resolved.
    for (bool compose : {false, true})
        for (const auto& r : rules) {
            if ((r.source == 'P' || r.source == 'K') != compose) continue;
            if (sources.emplace(r.name, r.policy).first->second != r.policy)
                throw Error(r.name, {}, "same source and palette for all states");
            auto& dest = images[r.name];
            auto start = dest.size();
            auto id = r.id;
            const std::string name = r.name;
            switch (r.source) {
            case 'V':
                dest.push_back({16, 1, 0, 0, {vga.begin(), vga.end()}, {}});
                break;
            case 'T':
                for (const auto& tile : std::get<Tiles>(graphics.at(9, id).value).tiles) {
                    auto& frame = dest.emplace_back();
                    frame.width = frame.height = 16;
                    for (unsigned j = 0; j < 256; ++j)
                        frame.pixels.push_back(
                            !tile.replace.empty() && !tile.replace.at(j) ? clear : vga.at(tile.pixels.at(j)));
                }
                break;
            case 'F':
            case 'G': {
                auto& font_data = fonts[name];
                if (r.source == 'F')
                    font_data = read_font(dos, static_cast<unsigned>(id));
                else
                    font_data = require(fixed, id, name);
                for (const auto& g : font_data.glyphs) dest.push_back(glyph(g, r));
                break;
            }
            case 'C': {
                const auto& mask = std::get<Cursor>((id ? graphics : shared).at(7, id).value).image;
                auto frame = raster(std::get<Cursor>(graphics.at(8, id).value).image, vga);
                for (std::size_t i = 0; i < frame.pixels.size(); ++i)
                    if (mask.pixels.at(i)) {
                        if (frame.pixels[i] != vga[0])
                            throw Error(name, {}, "destination independent cursor");
                        frame.pixels[i] = clear;
                    }
                dest.push_back(std::move(frame));
                break;
            }
            case 'S':
            case 'D': {
                const auto& db = r.source == 'S' ? shared : graphics;
                const auto& image = std::get<Picture>(db.at(2, id).value).image;
                bool pressed = r.press == Press::index;
                auto frame = raster(image, id == 28000 ? ega : vga, pressed);
                if (r.object) {
                    frame = crop(frame, std::get<Window>(graphics.at(0, r.window).value), r);
                }
                if (r.stamp) {
                    auto tool = raster(std::get<Picture>(graphics.at(2, r.stamp).value).image, vga, pressed);
                    if (tool.width > frame.width || tool.height > frame.height)
                        throw Error(name, {}, "tool stamp within well");
                    int x = (frame.width - tool.width) / 2, y = (frame.height - tool.height) / 2;
                    for (int j = 0; j < tool.height; ++j)
                        for (int i = 0; i < tool.width; ++i) {
                            auto ink = tool.pixels.at(static_cast<std::size_t>(j * tool.width + i));
                            if (ink.a)
                                frame.pixels.at(static_cast<std::size_t>((j + y) * frame.width + i + x)) = ink;
                        }
                }
                dest.push_back(std::move(frame));
                break;
            }
            case 'A':
            case 'W':
            case 'M': {
                const auto& frame = require(pictures, std::pair{r.source, int(id)}, name);
                if (r.object)
                    dest.push_back(crop(frame, require(layouts, r.window, name), r));
                else
                    dest.push_back(frame);
                break;
            }
            case 'I':
            case 'R':
                dest.push_back(require(shell, id, name));
                break;
            case 'H':
                streams.emplace("bm" + std::to_string(id), name);
                dest.push_back(require(help_pictures, id, name));
                if (r.policy == ArtSource::vga)
                    for (auto& ink : dest.back().pixels) {
                        auto found = std::ranges::find(system, ink);
                        if (found == system.end()) throw Error(name, {}, "Win16 system ink in Help");
                        ink = ribbon.at(static_cast<std::size_t>(found - system.begin()));
                    }
                break;
            case 'K':
                articles.emplace(id, name);
                dest.push_back(card_layer(*this, std::get<Card>(shared.at(17, id).value)));
                break;
            case 'P':
                articles.emplace(id, name);
                dest.push_back(card_layer(*this, require(cards, id, name)));
                break;
            default:
                throw Error(name, {}, "supported artwork source");
            }
            if (dest.size() - start != r.count) throw Error(name, {}, "mapped state count");
            for (auto j = start; j < dest.size(); ++j) {
                auto& frame = dest[j];
                if (frame.width != r.width || frame.height != r.height ||
                    frame.pixels.size() != static_cast<std::size_t>(r.width * r.height))
                    throw Error(name, {},
                                std::to_string(r.width) + "x" + std::to_string(r.height) + " pixels");
                // GiveLesson 11. Keep the surviving MWINNT lettering and
                // use the actual surface Map inks for its two symbols.
                if (name == "lesson.foodKey") {
                    for (int y = 0; y < frame.height; ++y)
                        for (int x = 0; x < frame.width; ++x) {
                            auto& ink = frame.pixels.at(static_cast<std::size_t>(y * frame.width + x));
                            if (x >= 1 && x <= 4 && y >= 7 && y <= 10)
                                ink = vga[1];
                            else if (x >= 110 && !ink.r)
                                ink = vga[9];
                            else if (ink.r)
                                ink = vga[11];
                        }
                }
                frame.dx += r.dx;
                frame.dy += r.dy;
            }
            if (name.starts_with("info.") || name.starts_with("scene.") || name.starts_with("death.") ||
                name.starts_with("lesson.")) {
                // Engine lesson keys follow the DOS illustration sequence.
                illustrations.emplace(r.content_key, name);
            }
        }
}

ArtSource Artwork::source(std::string_view identity) const {
    return require(sources, identity, std::string(identity));
}
const Frames& Artwork::at(std::string_view identity) const {
    return require(images, identity, std::string(identity));
}
const Font& Artwork::font(std::string_view identity) const {
    return require(fonts, identity, std::string(identity));
}
const Frames& Artwork::illustration(int key) const {
    return at(require(illustrations, key, "illustration " + std::to_string(key)));
}
const Frames& Artwork::help(std::string_view stream) const {
    return at(require(streams, stream, std::string(stream)));
}
const ArtFrame& Artwork::card(int article) const {
    return at(require(articles, article, "article " + std::to_string(article))).front();
}
} // namespace simant::resources
