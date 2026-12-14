#pragma once

#include <optional>
#include <variant>
#include <vector>
#include "simant/game.hpp"

namespace simant {

struct NewGame { GameType type; EngineSeeds seeds; };
struct Pause { bool paused; };
enum class Intent { travel, interact };
struct Walk { Location to; };
struct Stop {};
struct PickUp { Location at; }; // includes eating when hungry
struct Drop { Location at; };
struct Dig { Location at; };
struct Attack { IndividualId enemy; };
struct RequestFood { IndividualId donor; };
enum class RecruitCount { five, ten, all };
struct Recruit { RecruitCount count; };
enum class ReleaseCount { half, all };
struct Release { ReleaseCount count; };
struct SetAlarm { bool enabled; };
struct QueenDropOrLift {};
struct FoundNest {};
// Selection temporarily pauses play. Exchange and TargetPrey also work directly.
enum class Selection { none, body, prey };
struct SelectTarget { Selection mode; };
// An exchange can reach the spider from an empty neighbouring cell
// even when an ant stands directly under it. Default to the body cell.
struct Exchange { IndividualId body; std::optional<Location> at{}; };
struct SpiderWalk { Location to; bool fast = false; };
struct TargetPrey { IndividualId prey; };
enum class SpiderAbility { hunt, laser };
struct ToggleSpider { SpiderAbility ability; };

enum class HealthSubject { player, black_colony };
struct SetWarning { HealthSubject subject; int percent; }; // 0..100
enum class Notification { pictures, advice, chatter, music, effects };
struct SetNotification { Notification channel; bool enabled; };
struct SetAutomatic { AllocationKind group; bool enabled; };
struct SetPreset { AllocationKind group; int preset; }; // 0..2
// Shares use a denominator of 65535. Caste also accepts the original
// rounded preset (32767, 16383, 16383), which totals 65533.
struct SetBehavior { std::uint16_t forage, dig, nurse; };
struct SetCaste { std::uint16_t reproductive, worker, soldier; };

struct Patch { int x, y; }; // 12 by 16, zero based
struct Transfer { Patch patch; };
struct MatingFlight {};
struct SetDispersal { bool automatic; };
struct BeginPlacement {};
struct PlaceQueen { Patch patch; };
struct Relocate { std::uint64_t decision; Patch patch; };
struct Acknowledge { std::uint64_t decision; };
// Report a tutorial exercise. Simulation objectives are evaluated automatically.
// Report the latest condition until the next poll. Completed gestures latch.
struct LessonAction { LessonGoal action; bool active = true; };

struct EnterExperiment {};
struct LeaveExperiment {};
// Ordered cells of one stroke on a single plane. Repeats matter for scent and kill.
// In a continuation the first cell is the previous sample, already processed.
using Stroke = std::vector<Location>;
enum class Barrier { wall, rock, erase };
struct PaintWall { Stroke cells; Barrier material; bool continuation{}; };
struct Excavate { Stroke cells; bool fill; bool continuation{}; };
struct PlaceAnt { Stroke cells; Side colony; bool continuation{}; };
struct PaintFood { Stroke cells; bool scatter, remove; bool continuation{}; };
struct PaintScent { Stroke cells; Scent field; bool decrease; bool continuation{}; };
struct Kill { Stroke cells; bool scatter; bool continuation{}; };
struct Special { SpecialAction action; Side colony = Side::black; }; // colony for add/remove ants

using Command = std::variant<NewGame, Pause, Walk, Stop, PickUp, Drop, Dig, Attack, RequestFood,
    Recruit, Release, SetAlarm, QueenDropOrLift, FoundNest, SelectTarget, Exchange, SpiderWalk,
    TargetPrey, ToggleSpider, SetWarning, SetNotification, SetAutomatic, SetPreset, SetBehavior,
    SetCaste, Transfer, MatingFlight, SetDispersal, BeginPlacement, PlaceQueen, Relocate, Acknowledge, LessonAction,
    EnterExperiment, LeaveExperiment, PaintWall, Excavate, PlaceAnt, PaintFood, PaintScent, Kill,
    Special>;

enum class Admission {
    allowed, invalid_parameter, outside_world, wrong_plane, game_over, decision_pending,
    stale_decision, wrong_decision, no_player, requires_ant, requires_spider, requires_founder,
    requires_surface, requires_deeper_nest, targeting, already_here, idle, wrong_action,
    already_carrying, empty_handed, missing_individual, ineligible_individual, no_room,
    requires_full, colony_too_small, no_black_colony, no_reproductives, no_queens,
    beyond_range, wrong_lesson, requires_quick, requires_experiment
};

}  // namespace simant
