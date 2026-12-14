#pragma once

#include <variant>
#include "simant/game.hpp"

namespace simant {

enum class DeathCause {
    combat, spider, antlion, spider_overwhelmed, spider_left_patch, foot,
    mower, drowning, starvation, spray, electrocution
};
// recon: include/game_ids.h, PROMPT_* (EatMyFood and EnterNest)
enum class PromptKey {
    entered_red_nest, fed, food_donation, ate_brood
};
// recon: include/pictures_ids.h, PIC_* (YellowBirth, YellowDeath and GiveLesson)
enum class PictureKey {
    none, yellow_death, yellow_birth, death_drowned, death_insecticide, death_mower, death_starved,
    death_foot, death_fight_or_electrocution, lesson_yellow_ant, lesson_go_outside, lesson_food,
    lesson_return_to_nest, lesson_pick_up_rock, lesson_open_yard, lesson_open_house,
    lesson_return_to_patch, lesson_behavior, lesson_help, lesson_colony_bars, lesson_caste,
    lesson_center_on_ant, lesson_health_setpoint, lesson_map_overview
};
// recon: include/strings_ids.h, STR_* (SHARED messages)
enum class TextKey {
    transfer_full_game_only, transfer_population_too_low, no_black_colony, transfer_to_yard,
    transfer_to_house, black_queen_died, defeated_by_reds, red_queen_died, defeated_reds,
    black_queen_starved, red_queen_starved, money_is_worthless, glen_campbell_riddle, elvis_minus_two,
    death_ants, death_madness, death_attack_failed, death_enemy_attack, death_foot, death_mower,
    death_drowned, death_starved, death_insecticide, death_ant_lion, death_electrocuted, spider_killed,
    death_spider_drained, death_spider_venom, ant_lion_killed, reds_eliminated_from_yard,
    eliminate_reds_to_win, humans_driven_out, take_house_to_win, no_black_breeders, full_game_won,
    select_another_colony, transferred_to_existing_ant
};
// recon: include/strings_ids.h, STR_HUMAN_BALLOONS, SHARED list 1200 in SendBoyMsg order
enum class SpeechKey {
    rain, needs_mowing, hungry_from_walking, lawn_care, accident, riding_mower, had_enough, hexapod,
    call_spot, call_rover, llama, suburbia, homework, pacing, time, groceries, eating, starving,
    outdoors, nice_day, dirty_hands, watch_tv, hate_tv
};
enum class AdviceKey { clear = -1, starving, hungry, low_colony_health, start_nest, enlarge_nest };
enum class PlayerNotice { predation, replacement, founding };
enum class BirthStage { founding, hatching };

struct Prompt {
    PromptKey message; int duration_ticks;
    bool operator==(const Prompt&) const = default;
};
struct ColonyAttack {
    bool operator==(const ColonyAttack&) const = default;
};
struct Alarm {
    bool depositing;
    bool operator==(const Alarm&) const = default;
};
struct Meal {
    bool operator==(const Meal&) const = default;
};
struct Death {
    DeathCause cause;
    // At cargo release, before replacement or subsequent list updates.
    // Row-major around the victim, including its own square.
    enum class Passage { blocked, occupied, rough, clear };
    std::optional<std::array<Passage, 9>> surroundings{};
    bool operator==(const Death&) const = default;
};
struct Predator {
    DeathCause cause;
    bool operator==(const Predator&) const = default;
};
struct Notice {
    PlayerNotice message; PictureKey picture;
    bool operator==(const Notice&) const = default;
};
struct Picture {
    TextKey text; PictureKey illustration; bool mandatory;
    bool operator==(const Picture&) const = default;
};
struct BirthSong {
    BirthStage stage;
    bool operator==(const BirthSong&) const = default;
};
struct BroodDevelopment {
    int phase;
    bool operator==(const BroodDevelopment&) const = default;
};
struct Birth {
    Caste caste; bool founded_nest;
    bool operator==(const Birth&) const = default;
};
struct Opponent {
    IndividualId id;
    Side colony;
    Caste caste;
    Load load;
    std::optional<Heading> heading;
    bool operator==(const Opponent&) const = default;
};
struct Fight {
    std::optional<Opponent> opponent{}; // present in player combat
    bool operator==(const Fight&) const = default;
};
struct LessonGiven {
    int number; int text; // authored lesson text record, including the alternate ending
    PictureKey illustration;
    bool operator==(const LessonGiven&) const = default;
};
struct Advice {
    AdviceKey message; bool urgent;
    bool operator==(const Advice&) const = default;
};
struct HumanMessage {
    SpeechKey message;
    bool operator==(const HumanMessage&) const = default;
};
// Keep door crossings observable even when several steps are advanced together.
struct DoorMovement {
    bool opening;
    bool operator==(const DoorMovement&) const = default;
};
struct Resting {
    bool operator==(const Resting&) const = default;
};
struct EggChatter {
    bool operator==(const EggChatter&) const = default;
};
struct QueenChatter {
    bool operator==(const QueenChatter&) const = default;
};
struct LaserHit {
    int x_sixteenths, y_sixteenths; // Spider position at the instant of firing.
    bool operator==(const LaserHit&) const = default;
};
struct SpiderMealCycle {
    bool operator==(const SpiderMealCycle&) const = default;
};
struct DigRefused {
    bool filling;
    bool operator==(const DigRefused&) const = default;
};
// One terminal fact for the active ant order. A non-completed outcome
// identifies the cancellation. The goal follows a moving target.
enum class OrderOutcome {
    completed, target_gone, blocked, refused, stopped, superseded, death, exchange,
    editing, founding, transfer, game_over
};
struct OrderEnded {
    OrderOutcome outcome;
    Location goal;
    bool operator==(const OrderEnded&) const = default;
};
struct PatchLost {
    bool operator==(const PatchLost&) const = default;
};
struct Transferred {
    bool operator==(const Transferred&) const = default;
};
struct Payoff {
    bool operator==(const Payoff&) const = default;
};
struct Result {
    Side winner;
    bool operator==(const Result&) const = default;
};

using EventData = std::variant<Prompt, ColonyAttack, Alarm, Meal, Death, Predator, Notice,
    Picture, BirthSong, BroodDevelopment, Birth, Fight, LessonGiven, Advice, HumanMessage, DoorMovement,
    Resting, EggChatter, QueenChatter, LaserHit, DigRefused, PatchLost, Transferred, Payoff, Result, OrderEnded, SpiderMealCycle>;

struct Event {
    std::uint32_t step;
    IndividualId subject;
    Location place;
    EventData data;
    bool operator==(const Event&) const = default;
};

struct Decision {
    enum class Kind { relocation, payoff, result };
    Kind kind;
    std::uint64_t id;
    IndividualId subject;
    Location place;
    std::optional<DeathCause> cause{}; // relocation
    std::optional<Side> winner{};      // result
};

}  // namespace simant
