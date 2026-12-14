// Pipe decoded banks and actual RGBA output directly to world_art.py.
#include "simant/decode_content.hpp"
#include "simant/import.hpp"
#include "simant/event_content.hpp"
#include "simant/world_art.hpp"

#include <cstdio>
#include <fstream>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

using namespace simant;
using namespace simant::render;

namespace {
void emit(const auto& pixels) {
    if (std::fwrite(pixels.data(), sizeof(pixels[0]), pixels.size(), stdout) != pixels.size())
        throw std::runtime_error("Cannot write world comparison stream");
}

// artwork.py geometry hashes the recalled payload. Invert the planar expansion
// using only the decoder output, including both masks of the compact banks.
void banks(const resources::Database& db) {
    for (int id : {9,10,13,14,15,16,17,18,19,20}) {
        const auto& bank = std::get<resources::Tiles>(db.at(9, static_cast<short>(id)).value);
        resources::Bytes data;
        for (const auto& t : bank.tiles) {
            for (unsigned y = 0; y < 16; ++y) {
                auto plane = [&](const auto& bytes, unsigned bit) {
                    for (unsigned half : {0u,8u}) {
                        unsigned packed = 0;
                        for (unsigned i = 0; i < 8; ++i)
                            packed = packed*2 + ((unsigned(bytes.at(y*16+half+i)) >> bit) & 1);
                        data.push_back(static_cast<resources::Byte>(packed));
                    }
                };
                if (!t.replace.empty()) plane(t.replace, 0);
                if (!t.prefix.empty()) plane(t.prefix, 0);
                for (unsigned bit = 0; bit < 4; ++bit) plane(t.pixels, bit);
            }
        }
        emit(data);
    }
}

// life.surface and life.nest byCaste, plus the replete row. Exercise every
// heading, all seven brood ages and all three colours on both backgrounds.
void poses(const resources::Artwork& artwork, const Engine& game, const WorldArt& art, const resources::Database& db) {
    using enum Caste;
    static_assert(resources::illustration_id(PictureKey::lesson_help) == 17009);
    static_assert(resources::illustration_id(PictureKey::death_foot) == 9155);
    static_assert(resources::text_id(TextKey::death_electrocuted) == 10045);
    static_assert(resources::speech_index(SpeechKey::watch_tv) == 21);
    static_assert(resources::prompt_index(PromptKey::ate_brood) == 13);
    const resources::WorldPictures pictures(artwork);
    for (bool house : {false,true}) {
        const auto& ground = artwork.at(house ? "world.house" : "world.yard");
        for (auto plane : {Plane::surface, Plane::black_nest, Plane::red_nest}) {
            CellInfo cell{};
            cell.at.plane = plane;
            for (int stamp = 0; stamp < 256; ++stamp) {
                cell.terrain_variant = static_cast<std::uint8_t>(stamp);
                const auto old_index = static_cast<std::uint8_t>(plane == Plane::surface ? stamp : stamp - 0x70);
                if (pictures.terrain(house, cell).pixels != ground.at(old_index).pixels)
                    throw std::logic_error("Changed ground pixels for stamp " + std::to_string(stamp));
            }
        }
        WorldView tiles(game,Plane::surface);
        tiles.spider.reset();
        tiles.plane.house = house;
        for (auto& c : tiles.plane.cells) {
            c.occupant.reset();
            c.terrain_variant = static_cast<std::uint8_t>(c.at.y*16+c.at.x);
        }
        std::vector<Pixel> pixels(256*256);
        art.draw({256,256,pixels},tiles,0,0,0);
        emit(pixels);
        std::vector<Pixel> crop(97*83);
        art.draw({97,83,crop},tiles,13,27,0);
        for (unsigned i = 0; i < crop.size(); ++i)
            if (crop[i] != pixels[(i/97+27)*256+i%97+13])
                throw std::logic_error("Incorrect non-aligned crop");
    }
    Occupant mark{};
    mark.caste = unknown;
    mark.heading = Heading::south_east;
    mark.mark = AntMark::unnamed_a;
    if (resources::life_slot(mark) != 91) throw std::logic_error("First unnamed ant mark");
    mark.mark = AntMark::unnamed_b;
    if (resources::life_slot(mark) != 123) throw std::logic_error("Second unnamed ant mark");
    mark.mark = AntMark::ordinary;
    mark.caste = worker;
    mark.controlled = true;
    mark.part = Segment::tail;
    if (resources::life_slot(mark) != 27) throw std::logic_error("Residual player tail");
    constexpr Caste rows[]{brood,worker,worker,worker,male,worker,soldier,soldier,
                           new_queen,soldier,replete,unknown,queen,queen,fight};
    for (const auto plane : {Plane::surface, Plane::black_nest, Plane::red_nest}) {
        WorldView view(game,plane);
        view.spider.reset();
        for (unsigned colour = 0; colour < 3; ++colour) {
            for (unsigned row = 0; row < 15; ++row) {
                for (unsigned d = 0; d < 8; ++d) {
                    auto& c = view.plane.cells.at((colour*15+row)*unsigned(view.plane.width)+d);
                    c.terrain_variant = plane == Plane::surface ? 10 : 0;
                    c.occupant.reset();
                    if ((row == 0 && !d) || row == 11) continue;
                    Occupant a{};
                    a.controlled = colour == 2;
                    a.colony = colour == 1 ? Side::red : Side::black;
                    a.caste = rows[row];
                    if (row == 0) a.brood_phase = static_cast<int>(d);
                    else a.heading = static_cast<Heading>(d);
                    if (row == 1) a.load = Load::egg;
                    if (row == 3 || row == 7) a.load = Load::food;
                    if (row == 5 || row == 9) a.load = a.controlled ? Load::pebble : Load::dirt;
                    if (row == 12 || row == 13) a.part = row == 12 ? Segment::head : Segment::tail;
                    c.occupant = a;
                }
            }
        }
        std::vector<Pixel> pixels(128*720);
        art.draw({128,720,pixels},view,0,0,0);
        emit(pixels);

        // Move the first worker out of a neighbouring cell into a narrow
        // crop. The terrain texture stays fixed under transparent pixels.
        auto& ant = view.plane.cells.at(2*unsigned(view.plane.width)).occupant.value();
        view.plane.cells.at(2*unsigned(view.plane.width)+1).occupant.reset();
        ant.id = IndividualId{1};
        const Offset motion[]{ {ant.id, 8, 0} };
        std::vector<Pixel> crop(5*9), background(5*9);
        art.draw({5,9,background},view,16,35,0);
        art.draw({5,9,crop},view,16,35,0,motion);
        const auto& bank = std::get<resources::Tiles>(db.at(9,plane == Plane::surface ? 15 : 18).value);
        for (unsigned i = 0; i < crop.size(); ++i) {
            const bool replace = bank.tiles[16].replace[(3+i/5)*16+8+i%5] != 0;
            if (crop[i] != (replace ? pixels[(35+i/5)*128+8+i%5] : background[i]))
                throw std::logic_error("Incorrect interpolated Life crop");
        }
    }

    // Same 7x7 arrangement as render.Original.spider, with crosswise Life.
    WorldView view(game,Plane::surface);
    for (auto& c : view.plane.cells) {
        c.occupant.reset();
        if (c.at.x >= 7 || c.at.y >= 7) continue;
        c.terrain_variant = static_cast<std::uint8_t>(7*c.at.x+c.at.y);
        if (c.at.y == 3) {
            Occupant a{};
            a.caste = worker;
            a.heading = Heading::east;
            c.occupant = a;
        }
    }
    auto& s = view.spider.value();
    s.x_sixteenths = s.y_sixteenths = 48;
    auto& body = view.spider_body.value();
    std::vector<Pixel> pixels(112*112);
    auto draw = [&](unsigned tick) {
        art.draw({112,112,pixels},view,0,0,tick);
        emit(pixels);
    };
    for (int dir = 0; dir < 8; ++dir) {
        body.direction = static_cast<Heading>(dir);
        body.activity = Activity::pursuing;
        for (int phase = 0; phase < 8; ++phase) {
            s.motion_phase = phase;
            body.controlled = phase % 2 != 0;
            for (auto tick : {1u,15u,0u,20u}) draw(tick); // first S(4) values 0,1,2,3 at these ticks
        }
    }
    body.activity = Activity::dying;
    for (int phase = 0; phase < 4; ++phase) {
        s.motion_phase = phase;
        draw(0);
    }
}
} // namespace

int main(int argc, char** argv) try {
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    if (argc != 3) throw std::invalid_argument("Expected asset directory and comparison case");
    const auto graphics = resources::read_database(argv[1], "HCEGANT");
    const std::string mode = argv[2];
    if (mode == "banks") {
        banks(graphics);
        return 0;
    }
    const resources::Artwork pictures(argv[1]);
    const WorldArt art(pictures);
    const auto sine = resources::decode_sine(resources::read_database(argv[1], "SHARED"));
    if (mode == "poses") {
        poses(pictures, Engine(GameType::quick, {2,12345,305419896}, sine),art,graphics);
        return 0;
    }
    std::vector<std::byte> bytes(48386);
    std::ifstream input(mode, std::ios::binary);
    if (!input.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size())))
        throw std::runtime_error("Cannot read DOS save " + mode);
    auto result = import_dos(bytes,sine);
    if (auto* error = std::get_if<LoadError>(&result))
        throw std::runtime_error("DOS import error " + std::to_string(int(*error)) + " in " + mode);
    const auto& game = std::get<Engine>(result);
    const auto before = game.state_hash();
    for (auto plane : {Plane::surface,Plane::black_nest,Plane::red_nest}) {
        const WorldView view(game,plane);
        const int w = view.plane.width*16;
        std::vector<Pixel> pixels(static_cast<std::size_t>(w)*1024);
        art.draw({w,1024,pixels},view,0,0,0);
        emit(pixels);
    }
    if (before != game.state_hash()) throw std::logic_error("Drawing changed the game");
} catch (const std::exception& e) {
    std::fprintf(stderr,"%s\n",e.what());
    return 1;
}
