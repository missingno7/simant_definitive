# simant_core: the deterministic game. No dependencies, no I/O, no clocks, no globals.
add_library(simant_core STATIC
    src/ant_lists.cpp
    src/availability.cpp
    src/catalogue.cpp
    src/binding.cpp
    src/black_nest.cpp
    src/cheat_commands.cpp
    src/content.cpp
    src/control_commands.cpp
    src/creatures.cpp
    src/digging.cpp
    src/experiment_commands.cpp
    src/food_water_counts.cpp
    src/game.cpp
    src/game_commands.cpp
    src/life_tiles.cpp
    src/map_patches.cpp
    src/new_game.cpp
    src/observe.cpp
    src/persistence.cpp
    src/pheromones.cpp
    src/player_commands.cpp
    src/presentation.cpp
    src/random.cpp
    src/red_initiator.cpp
    src/red_nest.cpp
    src/requests.cpp
    src/scene.cpp
    src/scene_map.cpp
    src/scene_spider.cpp
    src/scene_yard.cpp
    src/session.cpp
    src/spider.cpp
    src/strategy.cpp
    src/surface_ants.cpp
    src/tutorial.cpp
    src/view_commands.cpp
    src/view_commands2.cpp
    src/world_generation.cpp
    src/yard.cpp
    src/yard_commands.cpp
    src/yellow_ant.cpp
)
target_compile_definitions(simant_core PRIVATE SIMANT_BUILDING_CORE)
target_include_directories(simant_core PUBLIC include)
simant_warnings(simant_core PUBLIC)
