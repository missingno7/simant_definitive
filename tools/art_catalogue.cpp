// Native half of art_catalogue.py. Emit lossless specimens and their source keys.
#include "simant/decode_content.hpp"
#include "simant/world_art.hpp"
#include "windows_art.hpp"
#include "simant/winhelp.hpp"
#include "catalogue_png.hpp"

#include <iostream>
#include <sstream>
#include <map>

namespace fs = std::filesystem;
using namespace simant;
using namespace simant::resources;
using namespace simant::render;
namespace res = simant::resources;
using std::string, std::to_string;
using Colours = std::array<Pixel, 16>;
constexpr Pixel clear{0, 0, 0, 0}, white{255, 255, 255}, black{0, 0, 0};

struct Sheet {
    int w, h;
    std::vector<Pixel> data;
    Sheet(int x, int y, Pixel p = clear) : w(x), h(y), data(size_t(w) * h, p) {}
    operator Canvas() { return {w, h, data}; }
    Pixel &at(int x, int y) { return data.at(y * w + x); }

    void save(string db, int kind, int id, string variant = "", string note = "") const {
        auto file = db + "-" + to_string(kind) + "-" + to_string(id) +
                    (variant.empty() ? "" : "-" + variant) + ".png";
        catalogue::write_png(fs::path("items") / file, w, h,
                         {reinterpret_cast<const Byte *>(data.data()), data.size() * 4});
        std::cout << db << '\t' << kind << '\t' << id << '\t' << variant << '\t' << file << '\t' << note
                  << '\n';
    }
};

Sheet sheet(const ArtFrame &frame) {
    Sheet pic(frame.width, frame.height);
    for (size_t j = 0; j < pic.data.size(); ++j) {
        auto p = frame.pixels.at(j);
        pic.data[j] = {p.r, p.g, p.b, p.a};
    }
    return pic;
}

string str(const Bytes &b) {
    string s(b.begin(), b.end());
    while (!s.empty() && s.back() == 0) s.pop_back();
    return s;
}

Colours palette(const Palette &p) {
    Colours result;
    for (int n = 0; n < 16; n++) {
        auto component = [&](int j) -> Byte {
            if (!p.type) return (p.values.at(3 * n + j) >> 2) * 255 / 63;
            int bits = p.values.at(n) >> (2 - j);
            return 170 * (bits & 1) + 85 * ((bits >> 3) & 1);
        };
        result[n] = {component(0), component(1), component(2)};
    }
    return result;
}

void swatches(const string &db, int id, const Colours &colours, string mode) {
    Sheet row(16, 1);
    std::ranges::copy(colours, row.data.begin());
    row.save(db, 15, id, "", mode);
}

// Only the survey needs to paint unselected DOS records and historical font slots.
struct SurveyRenderer : Renderer {
    const Database &graphics, &shared;
    SurveyRenderer(const Database &g, const Database &s, const Font &a, const Font &b,
                   const Font &c, const Font &d, const Font &bios)
        : Renderer(::palette(std::get<Palette>(g.at(15, 0).value)), a, b, c, d, bios),
          graphics(g), shared(s) {}
    const Value &ui(Byte kind, SignedWord id) const;
    void picture(Canvas out, int x, int y, SignedWord id) const {
        const auto &im = std::get<res::Picture>(ui(2, id)).image;
        ArtFrame frame{im.width, im.height, 0, 0, {}, {}};
        for (auto ink : im.pixels)
            frame.pixels.push_back(ink == 255 ? clear : colour(im.depth == 1 && ink ? 15 : ink));
        Renderer::picture(out, x, y, frame);
    }
};

const res::Value& SurveyRenderer::ui(res::Byte kind, res::SignedWord id) const {
    const auto key = std::pair{kind, id};
    const auto it = std::ranges::lower_bound(graphics.records, key, {}, [](const res::Record& r) {
        return std::pair{r.key.kind, r.key.id};
    });
    if (it != graphics.records.end() && it->key.kind == kind && it->key.id == id)
        return it->value;
    return shared.at(kind, id).value;
}

// DisplayCard / win_PrintStyleTextInRect (src/ui/info_cards.c).
void paragraph(const SurveyRenderer &r, Canvas page, const CardText &box, short id) {
    auto text = str(std::get<Text>(r.ui(10, id)).text);
    std::vector<Run> runs;
    if (id != 865) runs = std::get<Style>(r.ui(21, id)).runs;
    for (auto pos = text.find('\0'); pos != string::npos; pos = text.find('\0')) {
        auto end = pos;
        while (end < text.size() && Byte(text[end]) < ' ') ++end;
        for (auto &run : runs)
            if (run.position >= end) run.position -= end - pos;
        text.erase(pos, end - pos);
    }
    const auto [top, left, bottom, right] = box.rect;
    const int height = std::max(r.height(2), r.height(5));
    size_t pos = 0, style = 0;
    for (int y = top; y + height <= bottom && pos < text.size(); y += height) {
        size_t start = pos, brk = 0;
        int x = 0, w = 0;
        auto font = [&] { return !runs.empty() && runs[style].face == 256 ? 5 : 2; };
        auto emit = [&] {
            if (pos <= start) return;
            auto run = std::string_view(text).substr(start, pos - start);
            page.fill(left + 1 + x, y + 4, r.width(run, font()), r.height(font()), r.colour(0));
            r.text(page, left + 1 + x, y + 4, run, r.colour(15), font());
        };
        while (w < right - left && pos < text.size()) {
            if (style + 1 < runs.size() && runs[style + 1].position <= pos) {
                emit();
                x = w;
                start = pos;
                ++style;
            }
            char ch = text[pos++];
            w += r.width({&ch, 1}, font());
            if (w < right - left) {
                if (ch == '\r' || ch == '\n') {
                    brk = pos - 1;
                    break;
                }
                if (std::string_view(" ([{").find(ch) != string::npos) brk = pos - 1;
                if (std::string_view("!),-.?]}").find(ch) != string::npos) brk = pos;
            }
            if (pos == text.size()) brk = pos;
        }
        if (brk) pos = brk;
        emit();
        while (pos < text.size() && text[pos] == ' ') ++pos;
        if (pos < text.size() && (text[pos] == '\r' || text[pos] == '\n')) ++pos;
    }
}

void cards(const SurveyRenderer &r, const Database &shared, const Database &graphics) {
    auto content = decode_content(shared, graphics);
    const auto &win = std::get<Window>(r.ui(0, 5));
    auto [x, y, right, bottom] = win.objects.at(2).bounds;
    for (const auto &rec : shared.records)
        if (auto c = std::get_if<Card>(&rec.value)) {
            auto id = rec.key.id;
            const auto &article = content->articles.at(id);
            Sheet page(right - x, bottom - y, r.colour(0));
            size_t drawn = 0;
            for (auto &chunk : c->chunks) {
                if (auto p = std::get_if<CardPicture>(&chunk.body)) {
                    if (drawn++ == article.illustrations.size()) break;
                    std::cout << "card D " << id << ' ' << p->bitmap << ' ' << p->rect[1]
                              << ' ' << p->rect[0] << '\n';
                    try {
                        r.picture(page, p->rect[1], p->rect[0], p->bitmap);
                    } catch (const Error &) {
                        std::cerr << "SHARED 17/" << id << " references absent picture 2/" << p->bitmap
                                  << '\n';
                    }
                } else {
                    const auto &t = std::get<CardText>(chunk.body);
                    for (auto frame : t.frames) paragraph(r, page, t, frame);
                }
            }
            // win_DrawObjectI type 18. Place the clipped content inside WIN_INFO.
            auto &title = win.objects.at(1);
            auto &row = std::get<WindowColors>(r.ui(0, 129)).rows.at(title.normal);
            int edge = win.objects[0].payload.at(0);
            Sheet frame(page.w + 2 * edge, page.h + y - win.bounds[1] + edge,
                        r.colour(std::get<WindowColors>(r.ui(0, 129)).rows.at(win.objects[0].normal)[0]));
            int h = title.bounds[3] - title.bounds[1];
            for (int a = edge; a < frame.w - edge; a++)
                for (int b = edge; b < edge + h; b++)
                    frame.at(a, b) = r.colour(row[b == edge + h - 1 ? 0 : 2 + ((a + b) & 1)]);
            int tw = r.width(article.title, 0), th = r.height(0);
            Canvas(frame).fill((frame.w - tw) / 2, edge + (h - th) / 2, tw, th, r.colour(row[2]));
            r.text(frame, (frame.w - tw) / 2, edge + (h - th) / 2, article.title, r.colour(row[0]), 0);
            r.picture(frame, edge, edge, 100);
            scale(frame, page, 1, edge, edge + h);
            frame.save("SHARED", 17, id, "", article.title);
        }
}

Font fixed(View bytes, int height) {
    Font f{};
    f.last = 255;
    f.rect_height = height + 1;
    f.offset_widths.assign(256, 8);
    if (bytes.size() != size_t(256 * height)) throw std::runtime_error("Incomplete fixed font");
    for (int n = 0; n < 256; n++) {
        Glyph g{8, Word(height), {}};
        for (auto row : bytes.subspan(n * height, height))
            for (int x = 0; x < 8; x++) g.pixels.push_back((row >> (7 - x)) & 1);
        f.glyphs.push_back(g);
    }
    return f;
}

void specimen(string db, int kind, int id, const Font &f, const Database &art, const Database &shared) {
    SurveyRenderer r(art, shared, f, f, f, f, f);
    int w = std::ranges::max(f.glyphs, {}, &Glyph::width).width + 3, h = f.rect_height + 2;
    string sample = "The quick brown fox jumps over the lazy dog. 0123456789";
    int columns = 32;
    Sheet page(std::max(w * columns, r.width(sample) + 6), h * ((int(f.glyphs.size()) + 31) / 32 + 1), white);
    for (int n = 0; n < int(f.glyphs.size()); n++) {
        auto &g = f.glyphs[n];
        for (int y = 0; y < g.height; y++)
            for (int x = 0; x < g.width; x++)
                if (g.pixels[y * g.width + x])
                    page.at(n % columns * w + x + 1, n / columns * h + y + 1) = black;
    }
    r.text(page, 2, page.h - h + 1, sample, black);
    page.save(db, kind, id, "",
              to_string(f.glyphs.size()) + " slots / 32 per row / " + to_string(h - 3) + " px");
}

// MakeBalloon (src/graphics/balloons.c). Read its original 8x8 edge masks from stdin.
void speech(const SurveyRenderer &r) {
    int mask[11][16];
    for (auto &tile : mask)
        for (int &v : tile)
            if (!(std::cin >> v)) throw std::runtime_error("Missing speech edge mask");
    for (int id = 1200; id <= 1260; id += 10) {
        int n = 0;
        for (auto &msg : std::get<Strings>(r.ui(4, id)).strings) {
            std::vector<string> lines;
            string s = str(msg);
            int w = 0;
            for (;;) {
                auto split = s.find("\\n");
                lines.push_back(s.substr(0, split));
                w = std::max(w, r.width(lines.back()));
                if (split == string::npos) break;
                s.erase(0, split + 2);
            }
            w = (w + 23) & ~7;
            int bottom = 6 + r.height() * int(lines.size());
            Sheet bubble(w, bottom + (lines.size() == 1 ? 8 : 9));
            auto stamp = [&](int i, int x, int y) {
                for (int j = 0; j < 8 && y + j < bubble.h; j++)
                    for (int k = 0; k < 8; k++) {
                        int bit = 128 >> k;
                        bubble.at(x + k, y + j) =
                            !(mask[i][2 * j + 1] & bit) ? clear : (mask[i][2 * j] & bit ? white : black);
                    }
            };
            for (int x = 0; x < w; x += 8) {
                stamp(!x ? 0 : x == w - 8 ? 1 : 2, x, 0);
                for (int y = 8; y < bottom; y += 8) stamp(!x ? 4 : x == w - 8 ? 3 : 8, x, y);
                stamp(!x ? 5 : x == w - 8 ? 6 : 7, x, bottom);
            }
            stamp(10, 8, bottom);
            int y = 6;
            for (auto &line : lines) {
                r.text(bubble, 8 + ((-r.width(line) & 6) >> 1), y, line, black);
                y += r.height();
            }
            bubble.save("SHARED", 4, id, to_string(n++));
        }
    }
}

// win_DrawButtonBorder and win_DrawObjectI (src/window/drawing.c).
void text_button(const SurveyRenderer &r, int id, int j, const Object &o, string text, string suffix = "") {
    const auto &rows = std::get<WindowColors>(r.ui(0, 129)).rows;
    const auto &edge = rows.at(o.normal);
    auto [x, y, u, v] = o.bounds;
    int w = u - x, h = v - y;
    for (bool down : {false, true}) {
        auto &face = rows.at(down ? o.selected : o.normal);
        Sheet image(w, h, r.colour(face[2]));
        for (int a = 0; a < w; a++)
            for (int b = 0; b < h; b++) {
                int dx = std::min(a, w - 1 - a), dy = std::min(b, h - 1 - b);
                if (std::min(dx, dy) >= 3) continue;
                int index =
                    down ? (std::min(dx, dy) < 2 ? 3 : 0) : (dy < dx && ((a + b + x + y) & 1) ? 2 : 3);
                image.at(a, b) = r.colour(edge[index]);
            }
        int font = o.payload[0];
        r.text(image, (w - r.width(text, font)) / 2, (h - r.height(font)) / 2, text, r.colour(face[0]), font);
        image.save("HCEGANT", 0, id, to_string(j) + suffix + (down ? "-down" : "-up"));
    }
}

// Type 1 hot regions over menu and panel bitmaps. win_DrawObjectI
// (src/window/drawing.c) applies GRectInv to the selected rectangle.
void controls(const Database &g, const SurveyRenderer &r) {
    for (auto &rec : g.records)
        if (auto w = std::get_if<Window>(&rec.value)) {
            int id = rec.key.id;
            for (size_t j = 0; j < w->objects.size(); j++) {
                auto &o = w->objects[j];
                std::cout << "rect D " << id << ' ' << j;
                for (auto v : o.bounds) std::cout << ' ' << v;
                std::cout << '\n';
                if (o.type == 5) text_button(r, id, j, o, str(o.text.value()));
                if (o.type == 17) {
                    text_button(r, id, j, o, "LOAD", "load");
                    text_button(r, id, j, o, "SAVE", "save");
                }
                if (o.type != 1 || !(o.flags & 0x808)) continue;
                auto [x, y, u, v] = o.bounds;
                for (auto &base : w->objects)
                    if (base.type == 6 && (base.flags & 1)) {
                        short pic = base.payload[0] + 256 * base.payload[1];
                        auto &image = std::get<res::Picture>(r.ui(2, pic)).image;
                        int dx = x - base.bounds[0], dy = y - base.bounds[1];
                        if (dx < 0 || dy < 0 || dx + u - x > image.width || dy + v - y > image.height)
                            continue;
                        Sheet button(u - x, v - y);
                        r.picture(button, -dx, -dy, pic);
                        auto save = [&](string state) {
                            button.save("HCEGANT", 0, id, to_string(j) + "-" + state, to_string(pic));
                        };
                        save("up");
                        for (int a = 0; a < button.w; a++)
                            for (int b = 0; b < button.h; b++) r.invert(button, a, b);
                        save(o.flags & 8 ? "selected" : "down");
                        break;
                    }
            }
        }
}

void spider(const Database &shared) {
    const Artwork pictures;
    WorldArt art(pictures);
    Engine session(GameType::quick, {2, 12345, 305419896}, decode_sine(shared));
    WorldView view(session, Plane::surface);
    view.plane = {};
    view.spider = SpiderState{};
    view.spider->x_sixteenths = view.spider->y_sixteenths = 0;
    view.spider_body = Individual{};
    view.spider_body->activity = Activity::walking;
    for (int dir = 0; dir < 8; dir++)
        for (int phase = 0; phase < 8; phase++) {
            view.spider_body->direction = Heading(dir);
            view.spider->motion_phase = phase;
            Sheet frame(80, 80);
            art.draw(frame, view, -40, -40, 0);
            if (std::ranges::all_of(frame.data, [](Pixel p) { return !p.a; }))
                throw std::runtime_error("Empty spider pose");
            frame.save("HCEGANT", 2, 1000 + dir, "stride" + to_string(phase));
        }
}

void save_bank(const Sheet &full, string db, int id, string prefix = "") {
    full.save(db, 9, id, prefix);
    for (int t = 0; t < full.h; t++) {
        Sheet tile(16, 16);
        for (int y = 0; y < 16; y++) {
            auto start = full.data.begin() + (t / 16 * 16 + y) * full.w + t % 16 * 16;
            std::copy_n(start, 16, tile.data.begin() + 16 * y);
        }
        tile.save(db, 9, id, prefix + "tile" + to_string(t));
    }
}

void tiles(const Tiles &bank, int id, const Colours &colours) {
    for (int group = 0; group < (bank.stride == 192 ? 3 : 1); group++) {
        string suffix = bank.stride == 192 ? std::array{"black", "red", "player"}[group] : "";
        Sheet full(256, int(bank.tiles.size()));
        for (int t = 0; t < int(bank.tiles.size()); t++) {
            const auto &tile = bank.tiles[t];
            for (int j = 0; j < 256; j++) {
                if (!tile.replace.empty() && !tile.replace[j]) continue;
                int index = tile.pixels[j];
                if (!tile.prefix.empty() && tile.prefix[j])
                    index ^= group == 1 && t < 112 ? 2 : group == 2 ? 0 : 15;
                full.at(t % 16 * 16 + j % 16, t / 16 * 16 + j / 16) = colours[index];
            }
        }
        save_bank(full, "HCEGANT", id, suffix);
    }
}

// YellowDialog, SpiderDialog, AntLionDialog and DrawSimPayoff.
void scenes(const SurveyRenderer &r) {
    for (short id : {9110, 9200, 12000, 16200}) {
        auto &im = std::get<res::Picture>(r.ui(2, id)).image;
        Sheet frame(im.width, im.height);
        r.picture(frame, 0, 0, id);
        int count = id == 9110 ? 1 : 3;
        for (int j = 1; j <= count; j++) {
            if (id == 9110) r.picture(frame, 72, 62, 9111);
            if (id == 9200) r.picture(frame, 38, j == 1 ? 39 : 52, id + j);
            if (id == 12000) r.picture(frame, 46, 77, id + j);
            if (id == 16200)
                for (auto [x, y] :
                     {std::pair{72, 74}, {87, 66}, {175, 64}, {191, 66}, {159, 122}, {179, 124}})
                    r.picture(frame, x, y, 16209 + j);
            frame.save("HCEGANT", 2, id, "layer" + to_string(j));
        }
    }
}

// menu_printf_label, menu_set_state_colours. Compare the three text
// treatments on identical labels, independent of session availability.
void menus(const SurveyRenderer &r) {
    auto &bar = std::get<Menu>(r.ui(6, 0));
    for (size_t j = 0; j < bar.items.size(); j++) {
        auto &list = bar.items[j].strings;
        int w = 0;
        for (auto &line : list) w = std::max(w, r.width(str(line), 0));
        Sheet menu((w + 8) * 3, (int(list.size()) + 1) * 16, r.colour(14));
        Canvas(menu).fill(w + 8, 0, w + 8, menu.h, r.colour(7));
        for (int col = 0; col < 3; col++) {
            int y = 0;
            auto draw = [&](string line) {
                if (!line.empty()) line[0] &= 127;
                r.text(menu, col * (w + 8) + 4, y + 1, line, r.colour(col == 2 ? 12 : col ? 14 : 7), 0);
                y += 16;
            };
            draw(str(bar.titles.strings.at(j)));
            for (auto &line : list) draw(str(line));
        }
        menu.save("SHARED", 6, 0, to_string(j), "Menu / normal, selected, disabled");
    }
}

void dos(const fs::path &dir, const Database &art, const Database &shared) {
    auto bios = read_bios_font(dir);
    auto a = read_font(dir, 1), b = read_font(dir, 2), c = read_font(dir, 3), d = read_font(dir, 4);
    SurveyRenderer r(art, shared, a, b, c, d, bios);
    auto vga = palette(std::get<Palette>(art.at(15, 0).value));
    auto ega = palette(std::get<Palette>(art.at(15, 1).value));
    swatches("HCEGANT", 0, vga, "mode 8 VGA DAC");
    swatches("HCEGANT", 1, ega, "mode 0 EGA");
    for (int i = 1; i <= 4; i++) specimen("FONT", 11, i, read_font(dir, i), art, shared);
    specimen("BIOS", 11, 0, bios, art, shared);
    auto small = res::detail::load(dir / "../portable/runtime/bios-reference/font-8x8.bin");
    specimen("BIOS", 11, 1, fixed(small, 8), art, shared);
    for (auto db : {&art, &shared})
        for (auto &rec : db->records) {
            auto [name, k, id] = rec.key;
            if (auto p = std::get_if<res::Picture>(&rec.value)) {
                const auto &im = p->image;
                Sheet pic(im.width, im.height);
                for (size_t j = 0; j < im.pixels.size(); j++) {
                    int ink = im.pixels[j];
                    if (ink != 255) pic.data[j] = (id == 28000 ? ega : vga)[im.depth == 1 && ink ? 15 : ink];
                }
                pic.save(name, k, id);
            }
            if (auto bank = std::get_if<Tiles>(&rec.value)) tiles(*bank, id, vga);
            if (auto f = std::get_if<Font>(&rec.value)) specimen(name, k, id, *f, art, shared);
            if (k == 8) {
                auto &im = std::get<Cursor>(rec.value).image;
                auto &mask = std::get<Cursor>(r.ui(7, id)).image;
                Sheet cursor(im.width, im.height);
                for (size_t j = 0; j < im.pixels.size(); j++) {
                    if (!mask.pixels.at(j))
                        cursor.data[j] = vga[im.pixels[j]];
                    else if (im.pixels[j])
                        throw Error(name, rec.key, "destination-independent cursor");
                }
                cursor.save(name, k, id);
            }
        }
    int k, id;
    while (std::cin >> k >> id && k) {
        std::vector<string> lines;
        if (k == 4)
            for (auto &line : std::get<Strings>(shared.at(k, id).value).strings) lines.push_back(str(line));
        else {
            auto text = str(std::get<Text>(shared.at(k, id).value).text);
            std::replace(text.begin(), text.end(), '\r', '\n');
            std::istringstream input(text);
            for (string line; std::getline(input, line);) lines.push_back(line);
        }
        int width = 1;
        for (auto &line : lines) width = std::max(width, r.width(line));
        Sheet text(width + 6, int(lines.size()) * 12 + 4, white);
        int y = 2;
        for (auto &line : lines) {
            r.text(text, 3, y, line, black);
            y += 12;
        }
        text.save("SHARED", k, id);
    }
    menus(r);
    speech(r);
    for (int n = 0; n < 25; n++) {
        int a, b;
        if (!(std::cin >> a >> b)) throw std::runtime_error("Missing map pair");
        Sheet pair(8, 8);
        for (int j = 0; j < 64; j++) pair.data[j] = vga[(j + j / 8) & 1 ? a : b];
        pair.save("MAP", 0, n);
    }
    scenes(r);
    cards(r, shared, art);
    controls(art, r);
    spider(shared);
}

// Win16 rgb[16] (packed DIBs), XferLifeTileColor and XferLifeTileMono.
Colours rgb() {
    Colours result;
    for (int n = 0; n < 16; n++) {
        auto channel = [&](int bit) -> Byte { return n == 8 ? 192 : n & bit ? (n > 8 ? 255 : 128) : 0; };
        result[n] = {channel(1), channel(2), channel(4)};
    }
    return result;
}

void win_tiles(string db, int id, View bytes) {
    bool mono = db == "MWINNT", life = id >= 13;
    int count = life ? 128 : 256;
    auto colours = rgb();
    if (mono && life) count = 384;
    if (bytes.size() != size_t(mono ? (life ? 16384 : 8192) : count * 128))
        throw Error(db, Key{db, 9, short(id)}, "tile bank length");
    Sheet full(256, count);
    for (int t = 0; t < count; t++)
        for (int y = 0; y < 16; y++)
            for (int x = 0; x < 16; x++) {
                auto &dst = full.at(t % 16 * 16 + x, t / 16 * 16 + y);
                if (mono) {
                    int p = t * 32 + y * 2 + x / 8, bit = 128 >> (x % 8);
                    if (!life || !(bytes[12288 + (p % 4096)] & bit)) dst = bytes[p] & bit ? white : black;
                } else {
                    int n = (bytes[t * 128 + (15 - y) * 8 + x / 2] >> (x % 2 ? 0 : 4)) & 15;
                    if (!life || n != 13) dst = colours[n];
                }
            }
    save_bank(full, db, id);
}
// Win16 DATs share the container and LZSS but also carry packed DIBs.
void windows(const fs::path &dir, std::string name, const Database &art, const Database &shared) {
    std::map<int, Image> and_masks;
    for (auto &[key, body] : res::detail::windows_records(dir, name)) {
        auto [database, kind, id] = key;
        res::detail::Reader src{body, dir / (name + ".DAT"), key};
        string db = name == "SHARED" ? "WIN-SHARED" : name;
        if (kind == 17) {
            auto card = std::get<Card>(decode(*src.key, body));
            for (auto &chunk : card.chunks)
                if (auto p = std::get_if<CardPicture>(&chunk.body))
                    std::cout << "card W " << id << ' ' << p->bitmap << ' ' << p->rect[1]
                              << ' ' << p->rect[0] << '\n';
        }
        if (kind == 0 && id < 128) {
            // Type 13 payload words at 40 and 42, win_SetButtonBitmaps.
            res::detail::Reader win{body, src.file, src.key};
            auto n = win.from(12).le();
            win.take(44 + 4 * n);
            for (int j = 0; j < n; j++) {
                auto obj = win.part(win.from(34).le());
                if (db == "WINGANT") {
                    std::cout << "rect W " << id << ' ' << j;
                    auto bounds = obj;
                    for (int i = 0; i < 4; ++i) std::cout << ' ' << bounds.sle();
                    std::cout << '\n';
                }
                if (obj.data[33] == 13) {
                    auto pair = obj.from(40);
                    std::cout << "pair " << db << ' ' << id << ' ' << j << ' ' << pair.le() << ' '
                              << pair.le() << '\n';
                }
            }
        }
        if (kind == 22) {
            auto pat = std::get<Patterns>(decode(*src.key, body));
            for (int n = 0; n < pat.header[1]; n++) {
                Sheet tile(8, 8);
                for (int j = 0; j < 64; j++)
                    tile.data[j] = pat.inverted.at(n * 8 + j / 8) & (128 >> (j % 8)) ? black : white;
                tile.save(db, kind, id, to_string(n));
            }
        }
        if (kind == 9 && id >= 9 && id <= 21) {
            if (db == "MWINNT" && id >= 20)
                specimen(db, kind, id, fixed(body, id == 20 ? 8 : 14), art, shared);
            else if (db == "WINGANT" && (id == 13 || id == 14))
                std::cerr << db << " 9/" << id << ": no established layout for " << body.size() << " bytes\n";
            else
                win_tiles(db, id, body);
        }
        if (kind == 7) and_masks[id] = std::get<Cursor>(decode(*src.key, body)).image;
        if (kind == 8) {
            auto im = std::get<Cursor>(decode(*src.key, body)).image;
            auto &mask = and_masks.at(id);
            Sheet pic(im.width, im.height);
            for (size_t j = 0; j < pic.data.size(); j++) {
                if (!mask.pixels.at(j))
                    pic.data[j] = rgb()[im.pixels[j]];
                else
                    src.require(!im.pixels[j], "destination independent cursor");
            }
            pic.save(db, kind, id);
        }
        if (kind == 15)
            swatches(db, id, palette(std::get<Palette>(decode(*src.key, body))), "stored PC palette");
        if (kind != 2) continue;
        sheet(res::detail::windows_picture({body, src.file, src.key}, db == "MWINNT")).save(db, kind, id);
    }
}

void help(const fs::path &dir) {
    std::map<string, string> titles;
    for (auto &topic : read_winhelp(dir))
        for (auto &para : topic.paragraphs)
            for (auto &run : para)
                if (run.kind == HelpRun::Kind::picture) titles.emplace(run.value, topic.title);
    for (auto &[id, frame] : res::detail::help_images(dir)) {
        auto key = "bm" + to_string(id);
        sheet(frame).save("SIMANT.HLP", 6, id, "", titles.contains(key) ? titles.at(key) : "unassigned");
    }
}

// QuickDraw BitsRect / PackBitsRect and region-masked variants. V1 documents
// also contain text and drawing commands. Export only their embedded rasters.
Bytes unpack(res::detail::Reader &src, int stride) {
    if (stride < 8) return src.bytes(stride);
    auto packed = src.part(stride > 250 ? src.be() : src.byte());
    Bytes row;
    while (!packed.data.empty()) {
        int n = packed.byte();
        if (n < 128) {
            auto run = packed.take(n + 1);
            row.insert(row.end(), run.begin(), run.end());
        } else if (n > 128)
            row.insert(row.end(), 257 - n, packed.byte());
    }
    src.require(int(row.size()) == stride, "PackBits row");
    return row;
}

void mac(const fs::path &path) {
    int id = std::stoi(path.stem().string());
    auto bytes = res::detail::load(path);
    res::detail::Reader src{bytes, path};
    src.take(514);
    auto rect = [](res::detail::Reader &r) -> Quad { return {r.sbe(), r.sbe(), r.sbe(), r.sbe()}; };
    auto [top, left, bottom, right] = rect(src);
    bool mono = src.peek() == 17;
    Sheet image(right - left, bottom - top);
    int parts = 0;
    while (!src.data.empty()) {
        if (mono) {
            if (parts) break;
            while (src.data.size() > 28 && ((src.peek() != 0x98 && src.peek() != 0x90) || src.data[1] != 0))
                src.byte();
            if (src.data.size() <= 28) break;
        } else {
            if (src.data.size() % 2) src.byte();
            if (!parts) {
                src.take(30);
                while (src.data.size() >= 4 && (src.data[1] < 0x90 || src.data[1] > 0x99)) src.take(2);
            }
            if (src.data.size() < 4 || src.data[1] == 0xa0) break;
            src.byte();
        }
        int op = src.byte();
        src.require(op == 144 || op == 145 || op == 152 || op == 153, "bitmap opcode");
        int stride = src.be() & 32767;
        auto bounds = rect(src);
        Colours colours{white, black};
        int depth = 1;
        if (!mono) {
            src.take(18);
            depth = src.be();
            src.take(22);
            int count = src.be() + 1;
            src.require((depth == 1 || depth == 4) && count == (1 << depth), "indexed PixMap");
            for (int j = 0; j < count; j++) {
                src.be();
                colours[j] = {Byte(src.be() >> 8), Byte(src.be() >> 8), Byte(src.be() >> 8)};
            }
        }
        auto from = rect(src), dest = rect(src);
        if (mono) {
            dest = from;
            top = from[0];
            left = from[1];
            image = Sheet(from[3] - left, from[2] - top);
        }
        src.require(from[2] - from[0] == dest[2] - dest[0] && from[3] - from[1] == dest[3] - dest[1],
                    "native size");
        src.be();
        // Nonrectangular QuickDraw regions encode changes to the previous scanline.
        std::vector<bool> visible(image.data.size(), true);
        if (op & 1) {
            auto region = src.part(src.be() - 2);
            auto box = rect(region);
            std::vector<bool> line(image.w, region.data.empty());
            int next = region.data.empty() ? 32767 : region.be();
            for (int y = top; y < bottom; y++) {
                if (y == next) {
                    for (int x = region.be(); x != 32767; x = region.be()) {
                        int end = region.be();
                        for (; x < end && x < right; x++)
                            if (x >= left) line.at(x - left).flip();
                    }
                    next = region.be();
                }
                for (int x = left; x < right; x++)
                    visible[(y - top) * image.w + x - left] =
                        line[x - left] && y >= box[0] && x >= box[1] && y < box[2] && x < box[3];
            }
        }
        for (int y = bounds[0]; y < bounds[2]; y++) {
            auto row = unpack(src, stride);
            if (y < from[0] || y >= from[2]) continue;
            for (int x = from[1]; x < from[3]; x++) {
                int bit = (x - bounds[1]) * depth;
                int index = (row.at(bit / 8) >> (8 - depth - bit % 8)) & ((1 << depth) - 1);
                int u = x - from[1] + dest[1] - left, v = y - from[0] + dest[0] - top;
                if (u >= 0 && u < image.w && v >= 0 && v < image.h && visible[v * image.w + u])
                    image.at(u, v) = colours[index];
            }
        }
        ++parts;
    }
    if (parts) image.save("PICT", mono ? 1 : 2, id, mono ? "raster" : "");
    if (mono) std::cerr << "PICT 1/" << id << (parts ? " raster only" : " no bitmap") << '\n';
}

int main(int argc, char **argv) try {
    if (argc != 4) throw std::runtime_error("Run python tools/art_catalogue.py");
    auto art = read_database(argv[1], "HCEGANT"), shared = read_database(argv[1], "SHARED");
    std::vector<fs::path> pictures;
    for (auto &f : fs::directory_iterator(argv[3]))
        if (f.path().extension() == ".pict") pictures.push_back(f.path());
    if (pictures.empty()) throw std::runtime_error("No Mac .pict files in " + string(argv[3]));
    std::ranges::sort(pictures);
    for (auto &path : pictures) mac(path);
    dos(argv[1], art, shared);
    for (auto &[id, font] : res::detail::fixed_fonts(argv[2])) {
        font.first = 0;
        font.glyphs.insert(font.glyphs.begin(), 32, Glyph{});
        font.offset_widths.insert(font.offset_widths.begin(), 32, 8);
        specimen("FONTRES", 8, id, font, art, shared);
    }
    for (unsigned i = 1; i <= 4; ++i) {
        auto a = read_font(argv[1], i), b = read_font(argv[2], i);
        if (a.image != b.image || a.locations != b.locations || a.offset_widths != b.offset_widths)
            throw std::runtime_error("FONT" + to_string(i) + " glyphs differ between editions");
    }
    help(argv[2]);
    int id;
    string file, name;
    auto icons = res::detail::shell_images(argv[2]);
    while (std::cin >> id >> file >> name) {
        auto &frame = icons.at(id);
        if (!frame.invert.empty()) {
            Sheet mask(32, 32);
            for (size_t i = 0; i < frame.invert.size(); ++i)
                if (frame.invert[i]) mask.data[i] = white;
            mask.save("SIMANTW", 1, id, "xor", name + " / invert destination");
        }
        sheet(frame).save("SIMANTW", file.ends_with(".CUR") ? 1 : 3, id, "", name);
    }
    swatches("WIN16", 0, rgb(), "packed DIB");
    for (auto name : {"WINGANT", "MWINNT", "SHARED"}) windows(argv[2], name, art, shared);
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
