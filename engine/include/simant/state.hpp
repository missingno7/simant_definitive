#pragma once

#include "simant/commands.hpp"
#include "simant/events.hpp"

namespace simant {

enum class Terrain {
    ground, house_floor, rock, wall, pit, rain, tunnel, soil, grass, flooded_tunnel,
    flooded_soil, entrance, nest_connection, house_obstacle, live_outlet
};
enum class Segment { whole, head, body, tail };
struct Scents {
    int black_home, black_trail, red_home, red_trail, alarm; // 0..255 per 2 by 2 area
    bool operator==(const Scents&) const = default;
};
struct Entrance {
    Side colony;
    int nest_column;
    std::optional<int> surface_x; // absent if the nest must make an exit
    bool operator==(const Entrance&) const = default;
};
// The two unnamed forms have no established caste in include/ant_ids.h.
enum class AntMark { ordinary, unnamed_a, unnamed_b };
struct Occupant {
    IndividualId id; // sometimes only an occupancy mark remains
    Side colony;
    Caste caste;
    Load load;
    Segment part;
    std::optional<Activity> activity;
    std::optional<Heading> heading;
    std::optional<int> brood_phase;
    bool controlled;
    AntMark mark{}; // a controlled tail can remain after a change of caste
    bool operator==(const Occupant&) const = default;
};
struct CreaturePart {
    Species species;
    IndividualId id;
    Segment part;
    int phase;
    bool operator==(const CreaturePart&) const = default;
};
struct CellInfo {
    Location at;
    Terrain terrain;
    std::uint8_t terrain_variant; // stored ground, including shaped edges and stamped objects
    int food; // 0..4 units
    bool pebble, obstacle, barrier, diggable, liftable, flooded;
    bool tutorial_food_target;
    std::optional<Side> remains;
    std::optional<Entrance> entrance;
    std::optional<Scents> scent;
    std::optional<int> exit_strength;
    std::optional<Occupant> occupant;
    std::optional<CreaturePart> creature;
    bool operator==(const CellInfo&) const = default;
};
struct PlaneSnapshot {
    int width, height;
    std::vector<CellInfo> cells; // rows from top to bottom, x increasing within a row
    bool house; // active terrain family, also applies underground
};

enum class PatchKind { yard, kitchen, sink, tiles, carpet, floor };
struct PatchInfo {
    PatchKind kind;
    int black, red; // independent colony strengths
    bool current, house, counts_for_eviction, uncut_grass;
    bool penny, clip, human, dog;
};
using YardMap = std::array<std::array<PatchInfo, 16>, 12>; // [x][y]

struct Footprint { int left, top, width, height; };
// Motion origins in yard coordinates. The pose is the phase actually reached,
// which can differ from the next heading after a turn or a planted foot.
struct YardPose {
    enum class Family { absent, walking, standing, mowing, indoors, door, running, wagging,
                        stretching, sitting, jumping, flying };
    int x, y;
    Family family;
    int phase; // zero based within the family and facing
    std::optional<Heading> facing{};
    bool operator==(const YardPose&) const = default;
};
enum class HumanTask { inside, walking, fetching_mower, mowing, returning_mower, going_home };
struct YardMotion {
    YardPose human, dog;
    std::optional<YardPose> cat, bird;
    HumanTask task;
    int route, progress; // indoor actions 0..21, exits 30..37, outside 38
    int dog_direction; // 0..3 walk, 4 and 5 run
    bool operator==(const YardMotion&) const = default;
};
struct Environment {
    bool raining;
    int rain_remaining, water_table, surface_food;
    bool mowing;
    std::optional<Footprint> foot;
    std::optional<Location> mower;
    std::optional<SpeechKey> speech;
    std::optional<Location> bird_destination;
    int antlion_retractions;
    YardMotion motion;
    bool pushing_mower() const {
        return motion.task == HumanTask::mowing || motion.task == HumanTask::returning_mower;
    }
};
enum class SpiderOrder { none, target, hunt, laser };
struct SpiderState {
    IndividualId id;
    int x_sixteenths, y_sixteenths;
    SpiderOrder order;
    IndividualId prey;
    int feeding_remaining, dying_remaining;
    bool reversed;
    int motion_phase; // stride phase 0..7, or death pose while dying
};
struct PlayerInfo {
    IndividualId body;
    int health, warning, critical_warning, starvation_countdown;
    bool hungry, depositing_alarm, nest_started;
    int followers, counted_followers, trail_strength;
    std::optional<Location> destination;
    IndividualId target; // current matching body, if any
    bool fast_spider;
    Selection selection;
};
struct Jobs {
    int foraging, digging, nursing, attacking, defending, recruited;
};
struct ColonyInfo {
    int adults, workers, soldiers, males, young_queens, queens;
    int census_brood, eggs, larvae, pupae; // last census, then current development counts
    Jobs jobs;
    int food, health, stored_queens, swarm, flight_remaining, dug;
    int colonies, started, destroyed, lost, eaten, expired, killed;
    std::optional<int> warning;
};
struct Ratios {
    bool automatic;
    int preset;
    // Forage/dig/nurse or reproductive/worker/soldier, as in SetBehavior and SetCaste.
    std::array<std::uint16_t, 3> shares;
    std::array<int, 3> counts;
    std::array<std::array<std::uint16_t, 3>, 3> presets;
};
struct Settings {
    Ratios behavior, caste;
    bool automatic_dispersal;
    bool pictures, advice, chatter, music, effects;
    bool invincible, never_hungry, always_healthy;
};
struct Tutorial {
    int number; // 1..56
    LessonGoal objective;
    int text; // authored lesson text record
    PictureKey illustration;
    bool given;
    int waits;
    std::optional<int> dig_past;
    std::optional<std::int32_t> deadline_ticks;
};
struct HistoryPoint {
    int black_population, red_population, black_food, red_food, black_health, red_health;
    int surface_food, black_eaten, black_expired, black_killed;
};
struct Statistics {
    std::vector<HistoryPoint> history; // scoring and scaling interval, oldest first
    int eggs_laid, eggs_died;
    int score, rating_index;
    int mean_health, food_share, brood_survival, loss_share;
    int colony_share, colony_survival, yard_occupancy, house_occupancy;
    // Entire chronological ring, including leading zeroes before it fills.
    // history is the most recent (at most 63) samples of this sequence.
    std::array<HistoryPoint, 64> retained_history{};
};
struct GameState {
    GameType type;
    std::uint32_t step;
    bool paused;
    std::optional<Side> winner;
    std::optional<Decision> decision;
    Patch patch;
    int house_colonies, eviction_threshold, red_attack_remaining;
    bool evicted, just_transferred;
    PlayerInfo player;
    ColonyInfo black, red;
    Settings settings;
    Environment environment;
    std::optional<SpiderState> spider;
    std::optional<Tutorial> tutorial;
};

}  // namespace simant
