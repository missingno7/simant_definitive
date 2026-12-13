add_library(simant_reference STATIC
    src/adapter.cpp
    src/animation.cpp
    src/availability.cpp
    src/binding.cpp
    src/catalogue.cpp
    src/cheat_commands.cpp
    src/content.cpp
    src/control_commands.cpp
    src/experiment_commands.cpp
    src/game_commands.cpp
    src/new_game.cpp
    src/observe.cpp
    src/persistence.cpp
    src/player_commands.cpp
    src/presentation.cpp
    src/random.cpp
    src/requests.cpp
    src/scene.cpp
    src/scene_map.cpp
    src/scene_spider.cpp
    src/scene_yard.cpp
    src/session.cpp
    src/tutorial.cpp
    src/view_commands.cpp
    src/view_commands2.cpp
    src/yard_commands.cpp
)
target_link_libraries(simant_reference PUBLIC simant_core)
target_include_directories(simant_reference PUBLIC include)
