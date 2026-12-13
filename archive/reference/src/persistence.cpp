#include "simant/persistence.hpp"
#include <utility>

#include <string>

#include "session_view.hpp"
#include "simant/binding.hpp"
#include "simant/life_tiles.hpp"
#include "simant/map_patches.hpp"
#include "simant/world_generation.hpp"

namespace simant {
namespace {

// recon: save_record_table (src/ui/save_load.c)
// Each SaveRec transfers size * count bytes. No framing or terminator on disk.
struct Record {
    std::string_view name;
    std::size_t bytes;
    std::size_t first = 0;
};

constexpr Record records[] = {
    {"MapA", 8192}, {"MapB", 4096}, {"MapR", 4096}, {"ExitMapB", 4096}, {"ExitMapR", 4096},
    {"AlistX", 1000}, {"AlistY", 1000}, {"AlistM", 1000}, {"AlistT", 1000}, {"AlistS", 1000},
    {"BlistX", 500}, {"BlistY", 500}, {"BlistM", 500}, {"BlistT", 500}, {"BlistS", 500},
    {"RlistX", 500}, {"RlistY", 500}, {"RlistM", 500}, {"RlistT", 500}, {"RlistS", 500},
    {"PherMapA", 2048}, {"PherMapBN", 2048}, {"PherMapBT", 2048}, {"PherMapRN", 2048},
    {"PherMapRT", 2048}, {"HoleMapB", 64}, {"HoleMapR", 64}, {"YMapPopB", 192},
    {"YMapPopR", 192}, {"YMapSeeds", 384},
    {"BAntsEaten", 4}, {"BAntsExpired", 4}, {"BAntsKilled", 4}, {"BirdDelay", 4},
    {"BoyMsgCnt", 4}, {"CatDelay", 4}, {"DogBarkDelay", 4}, {"GameTime", 4},
    {"OverallScore", 4}, {"RAntsEaten", 4}, {"RAntsExpired", 4}, {"RAntsKilled", 4},
    {"TileTotXB", 4}, {"TileTotXR", 4}, {"TileTotYB", 4}, {"TileTotYR", 4},
    {"TotalEggsDiedB", 4}, {"TotalEggsLaidB", 4},
    {"AMapPnt", 4}, {"BMapPnt", 4}, {"CurYardPnt", 4}, {"LastBlackEgg", 4}, {"LastFoodDrop", 4},
    {"LastNewExitB", 4}, {"LastNewExitR", 4}, {"LastNewHoleB", 4}, {"LastNewHoleR", 4},
    {"LastRedEgg", 4}, {"MapPnt", 4}, {"RMapPnt", 4}, {"YMapPnt", 4},
    {"SwarmXB", 50}, {"SwarmXR", 50}, {"SwarmYB", 50}, {"SwarmYR", 50}, {"DeadX", 100},
    {"DeadY", 100}, {"LionListM", 10}, {"LionListS", 10}, {"LionListT", 10}, {"LionListX", 10},
    {"LionListY", 10}, {"RxTab", 100}, {"RyTab", 100},
    {"casteLevels", 6}, {"casteSetLevels", 24}, {"modeLevels", 6}, {"modeSetLevels", 24},
    {"CastePopB", 12}, {"CastePopR", 12}, {"GrassMap", 24},
    {"H_ADead", 128}, {"H_BFood", 128}, {"H_BHeal", 128}, {"H_BPop", 128}, {"H_FDead", 128},
    {"H_FoodA", 128}, {"H_PDead", 128}, {"H_RFood", 128}, {"H_RHeal", 128}, {"H_RPop", 128},
    {"IdealCaste", 8}, {"ModePopB", 12}, {"ModePopR", 12}, {"PillarMap", 12}, {"SowDir", 6},
    {"SowSave", 6}, {"SowX", 6}, {"SowY", 6},
    {"HistGraphColors", 20, 20}, {"OptionStates", 12},
    {"AntsEatenByLions", 2}, {"BColoniesKilled", 2}, {"BColoniesStarted", 2}, {"Barrier", 2},
    {"BirdFrame", 2}, {"BirdGoalX", 2}, {"BirdGoalY", 2}, {"BirdOn", 2}, {"BirdX", 2},
    {"BirdY", 2}, {"BlackLost", 2}, {"BlkQueens", 2}, {"BlkWarnHealth", 2}, {"BoyDir", 2},
    {"BoyFrame", 2}, {"BoyHere", 2}, {"BoyMessOn", 2}, {"BoyMsgOffset", 2}, {"BoyPx", 2},
    {"BoyPy", 2}, {"BoyStandCnt", 2}, {"BoyTurnCnt", 2}, {"BoyWait", 2}, {"BoyX", 2},
    {"BoyY", 2}, {"BpopT", 2}, {"CatCycle", 2}, {"CatDir", 2}, {"CatFrame", 2}, {"CatOn", 2},
    {"CatX", 2}, {"CatY", 2}, {"ChaseSpid", 2}, {"ClearRainFlag", 2}, {"ColonyTotalBlack", 2},
    {"ColonyTotalRed", 2}, {"ColonyUpdateFlag", 2}, {"CurEditMode", 2}, {"CurExpTool", 2},
    {"CurGameTool", 2}, {"CurGameType", 2}, {"Cycle", 2}, {"DdPtr", 2}, {"DeathCnt", 2},
    {"DogDir", 2}, {"DogFrame", 2}, {"DogPx", 2}, {"DogPy", 2}, {"DogTurnCnt", 2}, {"DogX", 2},
    {"DogY", 2}, {"EatCnt", 2}, {"EatCountB", 2}, {"EatCountR", 2}, {"FlyAwayB", 2},
    {"FlyAwayR", 2}, {"FoodA", 2}, {"FoodB", 2}, {"FoodR", 2}, {"FootHere", 2}, {"FootX", 2},
    {"FootY", 2}, {"FuzLocX", 2}, {"FuzLocY", 2}, {"GamePaused", 2}, {"GameSpeed", 2},
    {"HealthB", 2}, {"HealthR", 2}, {"HistCnt", 2}, {"HistStart", 2}, {"HouseColonies", 2},
    {"InitialLions", 2}, {"JustToBeMean", 2}, {"LastMowX", 2}, {"LastMowY", 2},
    {"LastThemeSong", 2}, {"LayDownQueenMode", 2}, {"LessonTemp", 2}, {"LionIndex", 2},
    {"ListIndexA", 2}, {"ListIndexB", 2}, {"ListIndexR", 2}, {"MakeMe", 2}, {"MapMode", 2},
    {"MapPlane", 2}, {"MeBase", 2}, {"MeCmd", 2}, {"MeColor", 2}, {"MeCrazyCnt", 2},
    {"MeCrazyDir", 2}, {"MeCrazyRot", 2}, {"MeDir", 2}, {"MeDis", 2}, {"MeEgg", 2},
    {"MeEggCarried", 2}, {"MeFoodInType", 2}, {"MeGoalPlane", 2}, {"MeGoalX", 2},
    {"MeGoalY", 2}, {"MeHealth", 2}, {"MeHealthCntDwn", 2}, {"MeLastX", 2}, {"MeLastY", 2},
    {"MeLocX", 2}, {"MeLocY", 2}, {"MeMode", 2}, {"MeMoveMe", 2}, {"MeNestStarted", 2},
    {"MePlane", 2}, {"MePrevDis", 2}, {"MeSMode", 2}, {"MeScent", 2}, {"MeSteps", 2},
    {"MeTargIndex", 2}, {"MeTargLife", 2}, {"MeTargLifePlane", 2}, {"MeTargLifeX", 2},
    {"MeTargLifeY", 2}, {"MeType", 2}, {"MeWarnHealth", 2}, {"ModeMe", 2}, {"MowX", 2},
    {"MowY", 2}, {"NextFeed", 2}, {"NodeCnt", 2}, {"NodeNum", 2}, {"OldMapPlane", 2},
    {"PillDir", 2}, {"PillarSeg", 2}, {"PillarState", 2}, {"PillarX", 2}, {"PillarY", 2},
    {"QueenStorageB", 2}, {"QueenStorageR", 2}, {"RColoniesKilled", 2}, {"RColoniesStarted", 2},
    {"RainCnt", 2}, {"RainOn", 2}, {"RebornX", 2}, {"RebornY", 2}, {"RedDestX", 2},
    {"RedDestY", 2}, {"RedLocX", 2}, {"RedLocY", 2}, {"RedLost", 2}, {"RedPlane", 2},
    {"RedQueens", 2}, {"RedTask", 2}, {"RpopT", 2}, {"SCorpseBase", 2}, {"SMode", 2},
    {"Scycle2", 2}, {"Scycle", 2}, {"SpidBurpCnt", 2}, {"SpidDir", 2}, {"SpidOn", 2},
    {"SpidRevenge", 2}, {"SpidX", 2}, {"SpidY", 2}, {"Starg", 2}, {"StargLife", 2},
    {"StrategicModeB", 2}, {"StrategicModeR", 2}, {"SuserX", 2}, {"SuserY", 2},
    {"SwarmCentX", 2}, {"SwarmCentY", 2}, {"SwarmCntB", 2}, {"SwarmCntR", 2},
    {"SwarmDelayB", 2}, {"SwarmDelayR", 2}, {"TERRAINset", 2}, {"TileMassXB", 2},
    {"TileMassXR", 2}, {"TileMassYB", 2}, {"TileMassYR", 2}, {"TilesDugB", 2}, {"TilesDugR", 2},
    {"TutGiven", 2}, {"TutHowLong", 2}, {"TutLesson", 2}, {"TutorCnt", 2}, {"WaterTable", 2},
    {"YardCycle", 2}, {"YardMode", 2}, {"YellowDied", 2}, {"casteButtonState", 2},
    {"modeButtonState", 2}, {"AlwaysHealthy", 2}, {"BoyIsMowing", 2}, {"BlackWon", 2},
    {"CasteAuto", 2}, {"FootTog", 2}, {"ForSaleState", 2}, {"IsGameOver", 2}, {"Invincible", 2},
    {"JustXfered", 2}, {"MeDropAlarm", 2}, {"MeStartedFight", 2}, {"MeWantFood", 2},
    {"ModeAuto", 2}, {"NeverHungry", 2}, {"RedInitOn", 2}, {"RevSpider", 2},
    {"ShowPercentCaste", 2}, {"ShowPercentMode", 2},
};
static_assert(std::size(records) == 307);

constexpr std::size_t stream_size() {
    std::size_t total = 0;
    for (auto r : records) total += r.bytes;
    return total;
}
static_assert(stream_size() == 48386);

std::size_t width(ElementType type) {
    switch (type) {
    case ElementType::I8:
    case ElementType::U8: return 1;
    case ElementType::I16:
    case ElementType::U16: return 2;
    case ElementType::I32:
    case ElementType::U32: return 4;
    }
    // stop: invalid
    throw Fault("SaveRec: unknown binding type");
}

// recon: SaveGame (src/ui/save_load.c)
// recon: LoadGame (src/ui/save_load.c)
// Visit the little-endian bytes of each binding. Two records span multiple
// owners, and a four-byte point is two words, in x then y order.
template <class Transfer>
void transfer(Record r, Transfer byte) {
    auto part = [&](Record field) {
        const auto& b = binding(field.name);
        const auto size = width(b.type);
        for (std::size_t i = field.first; i < field.first + field.bytes; ++i)
            byte(b, i / size, 8 * (i % size));
    };
    if (r.name == "YMapPopR") {
        part({r.name, 32});
        part({"red_yard_population_tail", r.bytes - 32});
    } else if (r.name == "OptionStates") {
        part({r.name, 2});
        part({"MusicAndEffectsOptions", 4});
        part({"PictureDialogsEnabled", 2});
        part({"AdviceFeedbackEnabled", 2});
        part({"SillySoundsOptionStorage", r.bytes - 10});
    } else {
        part(r);
    }
}

// recon: DoPreLoadInits (src/ui/save_load.c)
void pre_load(Game& g) {
    g.just_transferred = 1;
    g.view.last_theme_time = 0;
    g.lesson_threshold = 300;
    g.view.message_delay = 0;
    rand_yard(g);
}

// recon: DoLoadInitializations (src/ui/save_load.c)
// Inclusive descending walk, even for an empty list. At capacity the first
// X/Y/T triple belongs to the recipient (D02611), including on a second load.
template <std::size_t N>
void rebuild(Game& g, const AntList<N>& ants, char list) {
    if (ants.end > i16::wrap(N))
        // stop: invalid
        throw Fault(std::string("DoLoadInitializations: ListIndex") + list);
    for (i16 i = ants.end; i >= 0; --i) {
        const u8 x = ants.x[i], y = ants.y[i];
        if (list == 'A') {
            // Displaced records can have moved since the last queen stamp.
            // Every byte pair is addressable, including the inactive tail.
            surface_life_byte(g, x, y) = ants.type[i];
            continue;
        }
        if (x > 129 || y >= 64)
            // stop: invalid
            throw Fault(std::string("DoLoadInitializations: ") + list +
                        (x > 129 ? "listX[" : "listY[") + std::to_string(i.raw()) + "]");
        nest_life_byte(g, list == 'B' ? Side::black : Side::red, x, y) = ants.type[i];
        if (list == 'R' && x >= 64 && i < ants.end && ants.mode[i] == ant_ids::queen_mode)
            track_queen_stamp(g.surface, x, y, ants.type[i]);
    }
}

// recon: DoLoadInitializations (src/ui/save_load.c)
void post_load(Game& g, i16 cached_terrain) {
    auto& surface = g.surface;
    surface.tileset_id = surface.terrain_set == 1 ? i16{1001} : i16{1000};
    // edit_load_terrain_tiles skips the TERRAINset store on a cache hit.
    const i16 saved = surface.terrain_set;
    select_terrain(g, surface.tileset_id);
    if (surface.terrain_set == cached_terrain) surface.terrain_set = saved;

    auto& black = g.black.nest;
    auto& red = g.red.nest;
    surface.displaced = {};
    surface.life = {};
    black.life = {};
    red.life = {};
    rebuild(g, surface.ants, 'A');
    rebuild(g, black.ants, 'B');
    rebuild(g, red.ants, 'R');
    const auto& p = g.player;
    if (!p.mode) {
        if (p.type == 0x60 && valid_location(p.plane, p.x, p.y) &&
            (p.direction < 0 || p.direction >= 8))
            // stop: invalid
            throw Fault("SetQueenTail: MeDir outside direction table");
        set_player_life(g, p.plane, p.x, p.y, p.type, p.direction, 255);
    }
    finish_load(g);
}

}  // namespace

// recon: SaveGame (src/ui/save_load.c)
SaveBytes save(const Game& g) {
    if (g.trail_neighbours && g.trail_neighbours->changed)
        // stop: excluded DoAntSimA.queen-machine-bytes
        throw Fault("DoAntSimA.queen-machine-bytes: changed save_record_table");
    SaveBytes result;
    result.reserve(stream_size());
    for (auto r : records) {
        transfer(r, [&](const Binding& b, std::size_t i, std::size_t shift) {
            const auto bits = static_cast<std::uint32_t>(b.get(g, i));
            result.push_back(static_cast<std::uint8_t>(bits >> shift));
        });
    }
    return result;
}

// recon: LoadGame (src/ui/save_load.c)
void load(Game& g, std::span<const std::uint8_t> bytes) {
    if (g.trail_neighbours && g.trail_neighbours->changed)
        // stop: excluded DoAntSimA.queen-machine-bytes
        throw Fault("DoAntSimA.queen-machine-bytes: changed save_record_table");
    g.dirty = 0;
    // DoPreLoadInits builds a scratch world, never a playable generation.
    auto identities = std::move(g.identities);
    g.identities = {};
    pre_load(g);
    const i16 cached_terrain = g.surface.terrain_set;
    std::size_t pos = 0;
    for (auto r : records) {
        // read() can replace just the low byte of a word before reporting EOF.
        transfer(r, [&](const Binding& b, std::size_t i, std::size_t shift) {
            if (pos == bytes.size()) {
                g.type = -1;
                // stop: invalid
                throw Fault("LoadGame: short read at " + std::string(r.name));
            }
            const auto bits = static_cast<std::uint32_t>(b.get(g, i));
            b.set(g, i, (bits & ~(0xffu << shift)) | (std::uint32_t(bytes[pos++]) << shift));
        });
    }
    edit_message(g, 0, -2, 1, 0, 0);
    effect(g, "SetMenuEntries");
    pause_game(g, 1);
    post_load(g, cached_terrain);
    g.identities = std::move(identities);
    identity::import_world(g);
    if (!g.controls.music) effect(g, "StopSong");
}

}  // namespace simant
