#pragma once

#include <variant>
#include "simant/game.hpp"

namespace simant {

enum class DeathCause {
    combat, spider, antlion, spider_overwhelmed, spider_left_patch, foot,
    mower, drowning, starvation, spray, electrocution
};
// Keys into the decoded prompt, picture, text and human speech tables.
enum class PromptKey { entered_red_nest = 4, fed = 11, food_donation = 12, ate_brood = 13 };
enum class PictureKey : int {
    none = 0,
    yellow_death_dialog = 9100,
    yellow_birth_dialog = 9101,
    death_drowned = 9150,
    death_insecticide = 9151,
    death_mower = 9152,
    death_starved = 9154,
    death_foot = 9155,
    death_fight_or_electrocution = 9156
};
enum class TextKey : int {
    transfer_full_game_only = 10000,
    transfer_population_too_low = 10002,
    no_black_colony = 10004,
    transfer_to_yard = 10006,
    transfer_to_house = 10007,
    black_queen_died = 10010,
    defeated_by_reds = 10011,
    red_queen_died = 10012,
    defeated_reds = 10013,
    black_queen_starved = 10015,
    red_queen_starved = 10016,
    money_is_worthless = 10020,
    glen_campbell_riddle = 10022,
    elvis_minus_two = 10024,
    death_ants = 10026,
    death_madness = 10028,
    death_attack_failed = 10030,
    death_enemy_attack = 10032,
    death_foot = 10034,
    death_mower = 10036,
    death_drowned = 10038,
    death_starved = 10040,
    death_insecticide = 10042,
    death_ant_lion = 10044,
    death_electrocuted = 10045,
    spider_killed = 10046,
    death_spider_drained = 10047,
    death_spider_venom = 10048,
    ant_lion_killed = 10050,
    reds_eliminated_from_yard = 10052,
    eliminate_reds_to_win = 10053,
    humans_driven_out = 10054,
    take_house_to_win = 10055,
    no_black_breeders = 10056,
    full_game_won = 10057,
    select_another_colony = 10058,
    transferred_to_existing_ant = 10059
};
enum class SpeechKey : int {}; // offset in the human speech table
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
    int number; TextKey text; PictureKey illustration;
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
