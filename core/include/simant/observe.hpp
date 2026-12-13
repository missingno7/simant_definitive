#pragma once

#include "simant/content.hpp"
#include "simant/scene.hpp"
#include "simant/session.hpp"
#include "simant/tutorial.hpp"

namespace simant {

// Frontend observations. These queries are independent of command dispatch,
// tick advancement, audio requests and both random streams.
struct Progress {
    i16 mode; // game_type
    Text name;
    u32 elapsed_steps, logical_ticks;
    i16 speed;
    bool paused, dirty, over, black_won;
    // Last census and growth check. Only the simulation declares the result.
    bool black_queen, red_queen, transfer_suppression;
    i16 black_colonies, red_colonies, house_colonies, eviction_threshold;
    bool evicted, black_has_queen_brood_or_reproductives;
};
Progress progress(const Game&);

struct PlayerStatus {
    enum class Control { ant, spider, experimental } control;
    i16 plane, x, y, health, warning, starvation_countdown;
    bool hungry, moving, dropping_alarm, nest_started;
    i16 goal_plane, goal_x, goal_y;
    scene::Actor body;
    // Target-free actions. See cell_actions for goals.
    std::vector<Command> actions;
    i16 followers{}; // live black recruits in all three planes
    i16 counted_followers{}; // last TallyModePop, used by lessons
    i16 critical_warning{}; // Feedback checks health strictly below this or warning
};
PlayerStatus player_status(const Game&);

struct ColonyStatus {
    Side side;
    i16 adults, workers, soldiers, males, young_queens, queens;
    i16 food, health, stored_queens, flight_remaining;
    // The census counts all brood together. The age breakdown is live.
    i16 census_brood, eggs{}, larvae{}, pupae{};
    std::optional<i16> warning{}; // Feedback warns below this for the black colony only
};
ColonyStatus colony_status(const Game&, Side);

struct AllocationStatus {
    bool automatic, percent;
    i16 preset;
    Array<u16, 3> shares; // order as in Command::weights
    Array<i32, 3> displayed;
};
AllocationStatus allocation(const Game&, AllocationKind);

struct AllocationDetails {
    Array<i16, 3> counts; // last black census, in share order
    Array<Array<u16, 3>, 3> presets; // values the three preset commands will select
};
AllocationDetails allocation_details(const Game&, AllocationKind);

enum class Series { black_population, red_population, black_food, red_food,
                    black_health, red_health, surface_food, black_eaten, black_expired, black_killed };
enum class Unit { ants, food, percent };
struct HistorySeries {
    Series series;
    Text label;
    Unit unit;
    i16 count; // last count entries are valid, newest at the end
    Array<i16, 64> samples;
    bool shown;
};
HistorySeries history_series(const Game&, Series);
// Compare consecutive passes to date new readings, including after the
// history fills. The token can repeat and is local to the current patch.
i16 history_revision(const Game&);
struct Standing {
    Score score;
    Text rating;
    bool show_score;
    i32 stored_score;
};
Standing standing(const Game&);

enum class PatchFeature { yard, kitchen, sink, tiles, carpet, floor };
struct PatchStatus {
    i16 x, y;
    u8 black, red; // independent strengths, both can occupy a patch
    bool current, selected, house, counts_for_eviction;
    PatchFeature feature;
    bool penny, clip, human, dog;
};
using Overview = Array<Array<PatchStatus, 16>, 12>;
Overview overview(const Game&);

struct InspectionText {
    Text identity, load;
    std::optional<Text> activity;
};
std::optional<InspectionText> last_inspection(const Game&);
struct Passage {
    Side nest;
    i16 column; // nest column and surface row
    std::optional<i16> surface_exit_x; // absent when ExitNest would make a hole
};
struct Cell {
    i16 plane, x, y;
    scene::Ground ground;
    bool diggable, liftable;
    u8 alarm{}, black_home{}, black_trail{}, red_home{}, red_trail{};
    std::optional<scene::Actor> creature{}, occupant{};
    std::optional<InspectionText> description{};
    bool tutorial_food_target{}; // broader than edible food
    std::optional<Passage> passage{}; // on surface entrances and nest exits
};
Cell inspect_cell(const Game&, i16 plane, i16 x, i16 y);

// Current pointer actions with the exact command to submit. Eating uses the
// pickup gesture, and entering a nest uses a walk. These are attempts based
// on the current cell. Movement, hunger and occupancy can change en route.
enum class CellVerb { walk, enter_nest, pick_up, drop, eat, dig, attack, request_food,
                      inspect, exchange, spider_walk, spider_target };
struct CellAction {
    CellVerb verb;
    Command command;
};
std::vector<CellAction> cell_actions(const Game&, i16 plane, i16 x, i16 y);

// Also preview cells a larger physical camera can see before a logical scroll.
std::vector<CellAction> cell_actions(const Game&, i16 plane, i16 x, i16 y, TargetView);

struct ToolStatus {
    bool experimental, exchanging, targeting;
    i16 tool;
    Array<i8, 8> subtypes;
    Point last_cell;
    bool automatic_queen_release;
};
ToolStatus tools(const Game&);

struct Lesson {
    i16 number, waits;
    bool given;
    Text content;
    ContentRef illustration;
    LessonGoal goal;
    // Strict lower bound for digging or Mac tick deadline for movement/scroll.
    // The lesson initializes it when given.
    std::optional<i32> threshold{};
};
std::optional<Lesson> tutorial(const Game&);
// Browse lessons without giving them or evaluating their completion effects.
// Only the current lesson has live waits, given and threshold values.
Lesson tutorial_card(const Game&, i16 number);

struct ArticleLink {
    Command command;
    std::string label;
    std::optional<Text> definition{};
};
struct Information {
    Text title;
    std::vector<Text> paragraphs;
    std::vector<ContentRef> illustrations;
    // Picture links in reading order, then glossary links in the text.
    std::vector<ArticleLink> links;
};
Information information(const Game&, bool introduction = false);
// All cards indexed by link destination, independent of the current logical view.
std::map<i16, Information> information_cards(const Game&);
std::optional<Command> glossary_link(std::string word);

struct Notifications {
    std::optional<Text> local, overview, speech, human;
    i32 local_deadline, overview_deadline;
};
Notifications notifications(const Game&);

}  // namespace simant
