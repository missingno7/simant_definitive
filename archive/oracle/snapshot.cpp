#include "simant/oracle/snapshot.hpp"

#include "simant/binding.hpp"
#include "simant/num.hpp"

#include <charconv>
#include <string_view>
#include <utility>

namespace simant::oracle {
namespace {
using std::string_view;
using Value = std::int64_t;

// oracle/snapshot.py in simant_recon. Keys and string values below are all
// fixed schema literals. The two-dimensional shapes retain DOS storage order.
struct Writer {
    const Game& game;
    std::string out;

    void number(Value n) {
        char buf[24];
        out.append(buf, std::to_chars(buf, buf + sizeof buf, n).ptr);
    }
    void quoted(string_view s) {
        out += '"';
        out += s;
        out += '"';
    }
    void key(string_view name) {
        if (out.back() != '{') out += ',';
        quoted(name);
        out += ':';
    }
    void group(string_view name) {
        key(name);
        out += '{';
    }
    void end() { out += '}'; }
    void group(string_view name, auto members) {
        group(name);
        members();
        end();
    }
    void text(string_view name, string_view value) {
        key(name);
        quoted(value);
    }
    void integer(string_view name, Value n) {
        key(name);
        number(n);
    }
    void maybe(string_view name, bool present, Value n) {
        key(name);
        if (present) number(n);
        else out += "null";
    }
    Value get(string_view name) const { return binding(name).get(game, 0); }

    // Some SaveRec fields are word views over byte owners. Others span
    // disjoint owners (OptionStates, red population). Use only named bindings.
    enum class View { native, signed_byte, signed_word, unsigned_word, unsigned_long };
    void field(string_view name, string_view symbol, std::size_t rows = 0, std::size_t cols = 0,
               View view = View::native, std::size_t offset = 0) {
        const auto& b = binding(symbol);
        const auto* tail = symbol == "YMapPopR" ? &binding("red_yard_population_tail") : nullptr;
        std::size_t index = offset;
        auto element = [&] {
            auto i = index++;
            if (tail && i >= b.count) return tail->get(game, i - b.count);
            if (view == View::signed_word || view == View::unsigned_word) {
                auto word = b.get(game, 2 * i) | (b.get(game, 2 * i + 1) << 8);
                return view == View::signed_word ? Value(i16::wrap(word).raw()) : word;
            }
            auto n = b.get(game, i);
            if (view == View::signed_byte) return Value(i8::wrap(n).raw());
            if (view == View::unsigned_long) return Value(u32::wrap(n).raw());
            return n;
        };
        key(name);
        if (!rows) return number(element());
        out += '[';
        for (std::size_t row = 0; row < rows; ++row) {
            if (row) out += ',';
            if (!cols) number(element());
            else {
                out += '[';
                for (std::size_t col = 0; col < cols; ++col) {
                    if (col) out += ',';
                    number(element());
                }
                out += ']';
            }
        }
        out += ']';
    }

    void ant_type(Value packed, bool fighting = false) {
        constexpr string_view directions[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
        const auto caste = (packed >> 3) & 15;
        text("colony", packed & 128 ? "red" : "black");
        integer("caste", caste);
        key("direction");
        if (caste && !fighting) quoted(directions[packed & 7]);
        else out += "null";
        maybe("egg_age", !caste, packed & 7);
    }

    void ants(string_view plane, char suffix) {
        const auto limit = get(std::string("ListIndex") + suffix);
        if (limit < 0 || limit > (suffix == 'A' ? 1000 : 500))
            throw Fault("snapshot: invalid ant limit on " + std::string(plane));
        const auto prefix = suffix + std::string("list");
        const auto& x = binding(prefix + "X");
        const auto& y = binding(prefix + "Y");
        const auto& t = binding(prefix + "T");
        const auto& m = binding(prefix + "M");
        const auto& s = binding(prefix + "S");
        key(plane);
        out += '[';
        for (std::size_t i = 0; i < static_cast<std::size_t>(limit); ++i) {
            if (i) out += ',';
            const auto packed = t.get(game, i);
            if (!packed) {
                out += "null";
                continue;
            }
            const auto mode = m.get(game, i);
            const auto raw = s.get(game, i);
            const auto caste = (packed >> 3) & 15;
            const bool fight = mode == 10;
            const bool nesting = suffix == 'B' && mode == 1 && !(packed & 128) &&
                                 (caste == 1 || caste == 2);
            out += '{';
            text("plane", plane);
            integer("x", x.get(game, i));
            integer("y", y.get(game, i));
            integer("mode", mode);
            ant_type(packed, fight);
            maybe("fight_frame", fight, packed & 7);
            group("scratch");
            integer("value", raw);
            string_view meaning = "unresolved";
            if (fight) meaning = "fight_winner";
            else if (nesting) meaning = "black_nesting";
            else if (mode == 6 && suffix != 'R') meaning = "possible_recruitment_cell";
            else if (suffix == 'A' && (mode <= 5 || mode == 14 || mode == 15))
                meaning = "possible_surface_scent";
            text("meaning", meaning);
            if (fight) {
                group("winner");
                ant_type(raw);
                end();
            } else {
                key("winner");
                out += "null";
            }
            maybe("nesting_phase", nesting, raw >> 3);
            maybe("carried_egg_age", nesting && caste == 1, raw & 7);
            end();
            end();
        }
        out += ']';
    }

    void write(std::uint32_t step) {
        out.reserve(160000);
        out += '{';
        text("schema", "simant-snapshot-v1");
        text("phase", "after_step");
        integer("tick", step);

        group("ants", [&] {
            ants("surface", 'A');
            ants("black_nest", 'B');
            ants("red_nest", 'R');
        });

        group("world", [&] {
            group("terrain", [&] {
                field("surface", "MapA", 128, 64);
                field("black_nest", "MapB", 64, 64);
                field("red_nest", "MapR", 64, 64);
            });
            group("life", [&] {
                field("surface", "LifeA", 128, 64);
                field("black_nest", "LifeB", 64, 64);
                field("red_nest", "LifeR", 64, 64);
            });
            group("pheromones", [&] {
                group("surface", [&] {
                    field("alarm", "PherMapA", 64, 32);
                    field("black_homing", "PherMapBN", 64, 32);
                    field("red_homing", "PherMapRN", 64, 32);
                    field("black_trail", "PherMapBT", 64, 32);
                    field("red_trail", "PherMapRT", 64, 32);
                });
            });
            group("nest_exit_distance", [&] {
                field("black_nest", "ExitMapB", 64, 64);
                field("red_nest", "ExitMapR", 64, 64);
            });
            group("nest_holes", [&] {
                field("black_nest", "HoleMapB", 64);
                field("red_nest", "HoleMapR", 64);
            });
            field("terrain_set", "TERRAINset");
            field("surface_food", "FoodA");
            field("water_table", "WaterTable");
            field("barrier_tile", "Barrier");
            field("last_food_drop", "LastFoodDrop", 2, 0, View::signed_word);
            field("next_food_threshold", "NextFeed", 0, 0, View::signed_word);
        });

        group("colonies", [&] {
            group("black", [&] {
                field("population", "BpopT");
                field("health", "HealthB");
                field("food_eaten", "EatCountB");
                field("strategic_mode", "StrategicModeB");
                field("yard_colony_total", "ColonyTotalBlack");
                field("food", "FoodB");
                field("population_by_caste", "CastePopB", 6);
                field("population_by_mode", "ModePopB", 6);
                group("queen_and_eggs", [&] {
                    field("queens", "BlkQueens");
                    field("stored_queens", "QueenStorageB");
                    field("flight_cooldown", "FlyAwayB");
                    field("last_egg_tile", "LastBlackEgg", 2, 0, View::signed_word);
                });
            });
            group("red", [&] {
                field("population", "RpopT");
                field("health", "HealthR");
                field("food_eaten", "EatCountR");
                field("strategic_mode", "StrategicModeR");
                field("yard_colony_total", "ColonyTotalRed");
                field("food", "FoodR");
                field("population_by_caste", "CastePopR", 6);
                field("population_by_mode", "ModePopR", 6);
                group("queen_and_eggs", [&] {
                    field("queens", "RedQueens");
                    field("stored_queens", "QueenStorageR");
                    field("flight_cooldown", "FlyAwayR");
                    field("last_egg_tile", "LastRedEgg", 2, 0, View::signed_word);
                });
            });
            group("defender_target", [&] {
                field("x", "FuzLocX");
                field("y", "FuzLocY");
            });
            group("red_initiator", [&] {
                field("x", "RedLocX");
                field("y", "RedLocY");
                field("plane", "RedPlane");
                field("goal_x", "RedDestX");
                field("goal_y", "RedDestY");
                field("task", "RedTask");
                field("initialized", "RedInitOn");
            });
            group("allocation", [&] {
                field("caste", "casteLevels", 3);
                field("mode", "modeLevels", 3);
                field("caste_presets", "casteSetLevels", 4, 3, View::unsigned_word);
                field("mode_presets", "modeSetLevels", 4, 3, View::unsigned_word);
                field("ideal_caste", "IdealCaste", 4, 0, View::signed_word);
                field("automatic_caste", "CasteAuto");
                field("automatic_mode", "ModeAuto");
            });
        });

        group("player", [&] {
            field("x", "MeLocX");
            field("y", "MeLocY");
            field("plane", "MePlane");
            field("direction", "MeDir");
            integer("caste", (get("MeType") >> 3) & 15);
            text("colony", get("MeColor") & 128 ? "red" : "black");
            field("mode", "MeMode");
            field("command", "MeCmd");
            field("moving", "MeMoveMe");
            field("health", "MeHealth");
            field("health_countdown", "MeHealthCntDwn");
            field("scent", "MeScent");
            field("goal_x", "MeGoalX");
            field("goal_y", "MeGoalY");
            field("goal_plane", "MeGoalPlane");
            field("target_slot", "MeTargIndex");
            field("target_life", "MeTargLife");
            field("target_x", "MeTargLifeX");
            field("target_y", "MeTargLifeY");
            field("target_plane", "MeTargLifePlane");
            field("last_x", "MeLastX");
            field("last_y", "MeLastY");
            field("carrying_egg", "MeEggCarried");
            field("egg", "MeEgg");
            field("nest_started", "MeNestStarted");
            field("steps", "MeSteps");
            field("drop_alarm", "MeDropAlarm");
            field("started_fight", "MeStartedFight");
            field("wants_food", "MeWantFood");
            field("special_mode", "MeSMode");
            field("warning_health", "MeWarnHealth");
            field("died", "YellowDied");
        });

        group("creatures", [&] {
            group("spider", [&] {
                field("x", "SpidX");
                field("y", "SpidY");
                field("direction", "SpidDir");
                field("present", "SpidOn");
                field("mode", "SMode");
                field("animation_phase", "Scycle");
                field("scan_phase", "Scycle2");
                field("target", "Starg");
                field("target_life", "StargLife");
                field("revenge", "SpidRevenge");
                field("chase", "ChaseSpid");
                field("death_count", "DeathCnt");
                field("eat_count", "EatCnt");
                field("burp_count", "SpidBurpCnt");
                field("user_x", "SuserX");
                field("user_y", "SuserY");
                field("reverse", "RevSpider");
            });
            group("bird", [&] {
                field("x", "BirdX");
                field("y", "BirdY");
                field("goal_x", "BirdGoalX");
                field("goal_y", "BirdGoalY");
                field("active", "BirdOn");
                field("frame", "BirdFrame");
                field("deadline", "BirdDelay");
            });
            group("cat", [&] {
                field("x", "CatX");
                field("y", "CatY");
                field("direction", "CatDir");
                field("active", "CatOn");
                field("frame", "CatFrame");
                field("cycle", "CatCycle");
                field("deadline", "CatDelay");
            });
            group("dog", [&] {
                field("x", "DogX");
                field("y", "DogY");
                field("pixel_x", "DogPx");
                field("pixel_y", "DogPy");
                field("direction", "DogDir");
                field("frame", "DogFrame");
                field("turn_count", "DogTurnCnt");
                field("bark_deadline", "DogBarkDelay");
            });
            group("boy", [&] {
                field("x", "BoyX");
                field("y", "BoyY");
                field("pixel_x", "BoyPx");
                field("pixel_y", "BoyPy");
                field("direction", "BoyDir");
                field("frame", "BoyFrame");
                field("present", "BoyHere");
                field("mowing", "BoyIsMowing");
                field("wait", "BoyWait");
                field("turn_count", "BoyTurnCnt");
                field("stand_count", "BoyStandCnt");
                field("script_node", "NodeNum");
                field("script_sample", "NodeCnt");
            });
            group("foot", [&] {
                field("x", "FootX");
                field("y", "FootY");
                field("present", "FootHere");
                field("toggle", "FootTog");
            });
            group("ant_lions", [&] {
                field("limit", "LionIndex");
                field("ants_eaten", "AntsEatenByLions");
                field("x", "LionListX", 10);
                field("y", "LionListY", 10);
                field("mode", "LionListM", 10);
                field("phase", "LionListT", 10);
                field("scratch", "LionListS", 10);
            });
            group("pillar", [&] {
                field("x", "PillarX");
                field("y", "PillarY");
                field("direction", "PillDir");
                field("present", "PillarState");
                field("phase", "PillarSeg");
                field("covered_tiles", "PillarMap", 6);
            });
            group("sow_bugs", [&] {
                field("x", "SowX", 3);
                field("y", "SowY", 3);
                field("direction", "SowDir", 3);
                field("covered_tile", "SowSave", 3);
            });
        });

        group("yard", [&] {
            field("active_patch", "CurYardPnt", 2);
            field("viewed_patch", "YMapPnt", 2);
            field("generation_seeds", "YMapSeeds", 16, 12, View::unsigned_word);
            field("black_populations", "YMapPopB", 12, 16);
            field("red_populations", "YMapPopR", 12, 16);
            field("house_colonies", "HouseColonies");
            field("for_sale", "ForSaleState");
            field("colony_update", "ColonyUpdateFlag");
            field("rain_on", "RainOn");
            field("rain_count", "RainCnt");
            field("mower_x", "MowX");
            field("mower_y", "MowY");
            field("last_mowed_patch_x", "LastMowX");
            field("last_mowed_patch_y", "LastMowY");
            group("swarm", [&] {
                field("center_x", "SwarmCentX");
                field("center_y", "SwarmCentY");
                group("black", [&] {
                    field("count", "SwarmCntB");
                    field("delay", "SwarmDelayB");
                    field("x", "SwarmXB", 50, 0, View::signed_byte);
                    field("y", "SwarmYB", 50, 0, View::signed_byte);
                });
                group("red", [&] {
                    field("count", "SwarmCntR");
                    field("delay", "SwarmDelayR");
                    field("x", "SwarmXR", 50, 0, View::signed_byte);
                    field("y", "SwarmYR", 50, 0, View::signed_byte);
                });
            });
        });

        group("history", [&] {
            field("count", "HistCnt");
            field("next_slot", "HistStart");
            field("black_expired", "H_ADead", 64);
            field("black_food", "H_BFood", 64);
            field("black_health", "H_BHeal", 64);
            field("black_population", "H_BPop", 64);
            field("black_killed", "H_FDead", 64);
            field("surface_food", "H_FoodA", 64);
            field("black_eaten", "H_PDead", 64);
            field("red_food", "H_RFood", 64);
            field("red_health", "H_RHeal", 64);
            field("red_population", "H_RPop", 64);
        });

        group("score", [&] {
            field("overall", "OverallScore");
            group("black", [&] {
                field("colonies_started", "BColoniesStarted");
                field("colonies_killed", "BColoniesKilled");
                field("tiles_dug", "TilesDugB");
                field("ants_eaten", "BAntsEaten");
                field("ants_expired", "BAntsExpired");
                field("ants_killed", "BAntsKilled");
            });
            group("red", [&] {
                field("colonies_started", "RColoniesStarted");
                field("colonies_killed", "RColoniesKilled");
                field("tiles_dug", "TilesDugR");
                field("ants_eaten", "RAntsEaten");
                field("ants_expired", "RAntsExpired");
                field("ants_killed", "RAntsKilled");
            });
            field("black_eggs_laid", "TotalEggsLaidB");
            field("black_eggs_died", "TotalEggsDiedB");
        });

        group("game", [&] {
            field("type", "CurGameType");
            field("edit_mode", "CurEditMode");
            field("tool", "CurGameTool");
            field("experiment_tool", "CurExpTool");
            field("map_mode", "MapMode", 0, 0, View::signed_word);
            field("viewed_plane", "MapPlane");
            field("yard_mode", "YardMode");
            field("over", "IsGameOver");
            field("black_won", "BlackWon");
            field("black_lost", "BlackLost");
            field("red_lost", "RedLost");
            field("patch_transfer", "JustXfered");
            group("tutorial", [&] {
                field("lesson", "TutLesson");
                field("given", "TutGiven");
                field("polls", "TutHowLong");
                field("lesson_state", "LessonTemp");
                field("phase", "TutorCnt");
            });
        });

        group("options", [&] {
            field("paused", "GamePaused");
            field("speed", "GameSpeed", 0, 0, View::signed_word);
            field("always_healthy", "AlwaysHealthy");
            field("never_hungry", "NeverHungry");
            field("invincible", "Invincible");
            field("auto_center", "OptionStates", 0, 0, View::signed_word);
            field("music", "MusicAndEffectsOptions", 0, 0, View::signed_word);
            field("sound_effects", "MusicAndEffectsOptions", 0, 0, View::signed_word, 1);
            field("event_dialogs", "PictureDialogsEnabled", 0, 0, View::signed_word);
            field("feedback", "AdviceFeedbackEnabled");
            field("silly_sounds", "SillySoundsOptionStorage", 0, 0, View::signed_word);
        });

        group("clocks", [&] {
            field("game_time", "GameTime");
            field("cycle", "Cycle");
            field("yard_cycle", "YardCycle");
            field("outer_iteration", "main_iteration_count", 0, 0, View::unsigned_long);
            field("outer_phase", "main_cycle_phase");
            field("software_tick", "software_tick");
            field("bios_tick", "bios_tick");
        });

        group("presentation", [&] {
            field("player_sprite_base", "MeBase");
            field("show_caste_percent", "ShowPercentCaste");
            field("show_mode_percent", "ShowPercentMode");
        });

        group("rng", [&] {
            field("simulation_lfsr", "simulation_lfsr_state");
            field("runtime_lcg", "runtime_lcg");
        });
        end();
    }
};
}  // namespace

std::string snapshot(const Game& game, std::uint32_t step) {
    Writer writer{game, {}};
    writer.write(step);
    return std::move(writer.out);
}

}  // namespace simant::oracle
