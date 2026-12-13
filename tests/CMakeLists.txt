function(simant_test name)
    add_executable(${name} ${ARGN})
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

# Link every object so a stray undefined reference fails even on an
# unexercised branch. Also reject adding a dependency to make that link pass.
simant_test(test_simulation core/test_simulation.cpp)
target_link_libraries(test_simulation PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,simant_core>")
add_test(NAME test_core_dependencies COMMAND "${CMAKE_COMMAND}"
    "-Dengine_links=$<TARGET_PROPERTY:simant_engine,LINK_LIBRARIES>"
    "-Dengine_interface=$<TARGET_PROPERTY:simant_engine,INTERFACE_LINK_LIBRARIES>"
    "-Dlinks=$<TARGET_PROPERTY:simant_core,LINK_LIBRARIES>"
    "-Dinterface=$<TARGET_PROPERTY:simant_core,INTERFACE_LINK_LIBRARIES>"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/core/dependencies.cmake")

simant_test(test_engine engine/test_engine.cpp)
target_link_libraries(test_engine PRIVATE simant_engine)

simant_test(test_identity engine/test_identity.cpp)
target_link_libraries(test_identity PRIVATE simant_engine)

simant_test(test_engine_rules engine/test_rules.cpp)
target_link_libraries(test_engine_rules PRIVATE simant_engine simant_reference)

simant_test(test_engine_causal engine/test_causal.cpp)
target_link_libraries(test_engine_causal PRIVATE simant_engine simant_resources)
target_compile_definitions(test_engine_causal PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
set_tests_properties(test_engine_causal PROPERTIES SKIP_RETURN_CODE 77)

add_executable(engine_soak engine/soak.cpp)
target_link_libraries(engine_soak PRIVATE simant_engine simant_resources)
target_compile_definitions(engine_soak PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
add_test(NAME test_engine_soak COMMAND engine_soak --smoke)
set_tests_properties(test_engine_soak PROPERTIES SKIP_RETURN_CODE 77)

# Trace every descending visit, including holes. Only these test objects
# include the visit probe. Both executables run the same paired soak.
add_library(identity_visits OBJECT ../core/src/surface_ants.cpp ../core/src/black_nest.cpp
    ../core/src/red_nest.cpp)
target_link_libraries(identity_visits PRIVATE simant_core)
target_compile_definitions(identity_visits PRIVATE SIMANT_TEST_VISITS)
foreach(peer IN ITEMS tracked untracked)
    add_executable(soak_${peer} engine/soak.cpp $<TARGET_OBJECTS:identity_visits>)
    target_compile_definitions(soak_${peer} PRIVATE SIMANT_TEST_VISITS
        $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
    target_link_libraries(soak_${peer} PRIVATE simant_engine simant_resources)
endforeach()
target_sources(soak_untracked PRIVATE engine/no_identity.cpp)
target_compile_definitions(soak_untracked PRIVATE SIMANT_TEST_NO_IDENTITIES)
add_test(NAME test_engine_equivalence COMMAND "${CMAKE_COMMAND}"
    "-Dtracked=$<TARGET_FILE:soak_tracked>" "-Duntracked=$<TARGET_FILE:soak_untracked>"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/engine/equivalence.cmake")
set_tests_properties(test_engine_equivalence PROPERTIES SKIP_REGULAR_EXPRESSION "Set SIMANT_ASSETS")

simant_test(test_num core/test_num.cpp)
target_link_libraries(test_num PRIVATE simant_core)

simant_test(test_num_compiler core/test_num_compiler.cpp)
target_link_libraries(test_num_compiler PRIVATE simant_core)
set_tests_properties(test_num_compiler PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/core")

simant_test(test_audio_logic playback.cpp)
target_link_libraries(test_audio_logic PRIVATE simant_audio)

simant_test(test_audio audio.cpp)
target_link_libraries(test_audio PRIVATE simant_audio simant_oracle)
target_compile_definitions(test_audio PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
set_tests_properties(test_audio PROPERTIES SKIP_RETURN_CODE 77)

simant_test(test_audio_boundary audio_boundary.cpp)
target_link_libraries(test_audio_boundary PRIVATE simant_audio simant_oracle)
target_compile_definitions(test_audio_boundary PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
set_tests_properties(test_audio_boundary PROPERTIES SKIP_RETURN_CODE 77)

simant_test(test_audio_hits oracle/audio_hits.cpp)
target_link_libraries(test_audio_hits PRIVATE simant_oracle)
target_compile_definitions(test_audio_hits PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
set_tests_properties(test_audio_hits PROPERTIES SKIP_RETURN_CODE 77)

simant_test(test_rng core/test_rng.cpp)
target_link_libraries(test_rng PRIVATE simant_core)

simant_test(test_binding core/test_binding.cpp)
target_link_libraries(test_binding PRIVATE simant_reference)

simant_test(test_world_generation core/test_world_generation.cpp)
target_link_libraries(test_world_generation PRIVATE simant_reference)

simant_test(test_sim_base core/test_sim_base.cpp)
target_link_libraries(test_sim_base PRIVATE simant_reference)

simant_test(test_creatures core/test_creatures.cpp)
target_link_libraries(test_creatures PRIVATE simant_reference)

simant_test(test_nests core/test_nests.cpp)
target_link_libraries(test_nests PRIVATE simant_reference)

simant_test(test_surface_ants core/test_surface_ants.cpp)
target_link_libraries(test_surface_ants PRIVATE simant_reference)

simant_test(test_yard core/test_yard.cpp)
target_link_libraries(test_yard PRIVATE simant_reference)

simant_test(test_observe core/test_observe.cpp)
target_link_libraries(test_observe PRIVATE simant_resources)
target_compile_definitions(test_observe PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
set_tests_properties(test_observe PROPERTIES SKIP_RETURN_CODE 77)

simant_test(test_scene core/test_scene.cpp)
target_link_libraries(test_scene PRIVATE simant_reference)

simant_test(test_session core/test_session.cpp)
target_link_libraries(test_session PRIVATE simant_reference)

simant_test(test_persistence core/test_persistence.cpp)
target_link_libraries(test_persistence PRIVATE simant_reference)
simant_test(test_player_commands core/test_player_commands.cpp)
target_link_libraries(test_player_commands PRIVATE simant_reference)
simant_test(test_game_commands core/test_game_commands.cpp)
target_link_libraries(test_game_commands PRIVATE simant_reference)

simant_test(test_json oracle/test_json.cpp)
target_link_libraries(test_json PRIVATE simant_oracle)

simant_test(test_catalogue oracle/test_catalogue.cpp)
target_link_libraries(test_catalogue PRIVATE simant_oracle)
target_compile_definitions(test_catalogue PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
set_tests_properties(test_catalogue PROPERTIES SKIP_RETURN_CODE 77)

simant_test(test_runner oracle/test_runner.cpp)
target_link_libraries(test_runner PRIVATE simant_oracle)

simant_test(test_snapshot oracle/test_snapshot.cpp)
target_link_libraries(test_snapshot PRIVATE simant_oracle)

simant_test(test_vectors oracle/vectors.cpp)
target_link_libraries(test_vectors PRIVATE simant_oracle)
target_compile_definitions(test_vectors PRIVATE SIMANT_ROOT="${PROJECT_SOURCE_DIR}"
    $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>) # std::getenv
set_tests_properties(test_vectors PROPERTIES SKIP_RETURN_CODE 77)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME test_num_arms
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/test_num_arms.py")
add_test(NAME test_effects
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/test_effects.py")
add_test(NAME test_stops
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/test_stops.py")
add_test(NAME test_inventory
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/test_inventory.py")
add_test(NAME test_audio_sites
    COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tools/audio_sites.py")
set_tests_properties(test_audio_sites PROPERTIES SKIP_RETURN_CODE 77)

add_test(NAME test_compare
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/oracle/test_compare.py")
add_test(NAME test_scenarios
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/oracle/compare.py" $<TARGET_FILE:replay>)
set_tests_properties(test_scenarios PROPERTIES SKIP_RETURN_CODE 77)
add_test(NAME test_soak
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/soak.py" $<TARGET_FILE:soak>
            --seed 30300 --games 224 --passes 48)
set_tests_properties(test_soak PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)

# Only the comparison harness has access to the oracle headers.
add_library(headless_driver STATIC headless.cpp)
target_link_libraries(headless_driver PUBLIC simant_resources)
add_executable(headless_compare oracle/headless_compare.cpp)
target_include_directories(headless_compare PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(headless_compare PRIVATE headless_driver simant_oracle)
target_compile_definitions(headless_compare PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
add_test(NAME test_headless
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/oracle/compare.py" $<TARGET_FILE:headless_compare>)
set_tests_properties(test_headless PROPERTIES SKIP_RETURN_CODE 77)

add_subdirectory(resources)

simant_test(test_render render.cpp)
target_link_libraries(test_render PRIVATE simant_render simant_oracle)
target_compile_definitions(test_render PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
add_test(NAME test_render_original COMMAND test_render original)
set_tests_properties(test_render_original PROPERTIES SKIP_RETURN_CODE 77)

if(TARGET play_screen)
    simant_test(test_game game.cpp)
    target_link_libraries(test_game PRIVATE play_screen simant_oracle simant_audio)
    target_compile_definitions(test_game PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
    set_tests_properties(test_game PROPERTIES SKIP_RETURN_CODE 77)
    add_test(NAME test_game_layout COMMAND "${Python3_EXECUTABLE}" -B
        "${PROJECT_SOURCE_DIR}/tools/game_shots.py" --build-dir "${PROJECT_BINARY_DIR}" --layout)
    set_tests_properties(test_game_layout PROPERTIES SKIP_RETURN_CODE 77)
    if(TARGET simant_game)
        add_test(NAME test_game_sdl COMMAND "${Python3_EXECUTABLE}" -B
            "${CMAKE_CURRENT_SOURCE_DIR}/game_sdl.py" $<TARGET_FILE:simant_game>)
        set_tests_properties(test_game_sdl PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 30)
    endif()
endif()

simant_test(test_app_input app_input.cpp ../app/view.cpp ../app/panels.cpp ../app/menus.cpp)
target_include_directories(test_app_input PRIVATE ../app)
target_link_libraries(test_app_input PRIVATE simant_render simant_oracle)
target_compile_definitions(test_app_input PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
set_tests_properties(test_app_input PROPERTIES SKIP_RETURN_CODE 77)
add_test(NAME test_app_catalogue COMMAND "${Python3_EXECUTABLE}" -B
    "${CMAKE_CURRENT_SOURCE_DIR}/app_catalogue.py" $<TARGET_FILE:test_app_input>)
set_tests_properties(test_app_catalogue PROPERTIES SKIP_RETURN_CODE 77)

if(TARGET simant)
    simant_test(test_app_sound app_sound.cpp)
    target_include_directories(test_app_sound PRIVATE ../app)
    target_link_libraries(test_app_sound PRIVATE simant_audio simant_oracle SDL3::SDL3)
    set_target_properties(test_app_sound PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/app")
    set_tests_properties(test_app_sound PROPERTIES SKIP_RETURN_CODE 77)
    add_test(NAME test_app_scripts COMMAND "${Python3_EXECUTABLE}" -B
        "${CMAKE_CURRENT_SOURCE_DIR}/app_scripts.py" $<TARGET_FILE:simant>)
    set_tests_properties(test_app_scripts PROPERTIES SKIP_RETURN_CODE 77)
    add_test(NAME test_app COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/app.py"
        $<TARGET_FILE:simant> $<TARGET_FILE:replay>)
    set_tests_properties(test_app PROPERTIES SKIP_RETURN_CODE 77
        ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy")
endif()
