add_library(simant_core STATIC
    src/ant_lists.cpp
    src/black_nest.cpp
    src/controls.cpp
    src/creatures.cpp
    src/digging.cpp
    src/experiment.cpp
    src/food_water_counts.cpp
    src/game.cpp
    src/identity.cpp
    src/lessons.cpp
    src/life_tiles.cpp
    src/map_patches.cpp
    src/observations.cpp
    src/orders.cpp
    src/pheromones.cpp
    src/red_initiator.cpp
    src/red_nest.cpp
    src/special.cpp
    src/spider.cpp
    src/step.cpp
    src/strategy.cpp
    src/surface_ants.cpp
    src/text.cpp
    src/world.cpp
    src/world_generation.cpp
    src/yard.cpp
    src/yellow_ant.cpp
)
target_compile_definitions(simant_core PRIVATE SIMANT_BUILDING_CORE)
simant_warnings(simant_core PUBLIC)
target_include_directories(simant_core PUBLIC include ../engine/include)
