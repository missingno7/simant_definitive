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
target_link_libraries(test_engine PRIVATE simant_engine simant_core)

simant_test(test_regression engine/test_regression.cpp)
target_link_libraries(test_regression PRIVATE simant_engine simant_resources)
target_compile_definitions(test_regression PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
set_tests_properties(test_regression PROPERTIES SKIP_RETURN_CODE 77)

simant_test(test_identity engine/test_identity.cpp)
target_link_libraries(test_identity PRIVATE simant_engine simant_core)

simant_test(test_engine_rules engine/test_rules.cpp)
target_link_libraries(test_engine_rules PRIVATE simant_engine simant_core)

add_executable(engine_soak engine/soak.cpp)
target_link_libraries(engine_soak PRIVATE simant_engine simant_resources)
target_compile_definitions(engine_soak PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
add_test(NAME test_engine_soak COMMAND engine_soak --smoke)
set_tests_properties(test_engine_soak PROPERTIES SKIP_RETURN_CODE 77)

# Trace every descending visit, including holes. Only these test objects
# include the visit probe. Both executables run the same product soak.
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

simant_test(test_rng core/test_rng.cpp)
target_link_libraries(test_rng PRIVATE simant_core)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME test_num_arms
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/test_num_arms.py")
add_subdirectory(resources)
add_subdirectory(clients)

foreach(contract IN ITEMS orders nests creatures sim_base surface_ants yard world_generation)
    simant_test(test_${contract} core/test_${contract}.cpp)
    target_link_libraries(test_${contract} PRIVATE simant_core)
endforeach()
target_include_directories(test_world_generation PRIVATE ../engine/src)
target_link_libraries(test_world_generation PRIVATE simant_engine)

simant_test(test_commands engine/test_commands.cpp)
target_link_libraries(test_commands PRIVATE simant_engine simant_core)

simant_test(test_decisions engine/test_decisions.cpp)
target_link_libraries(test_decisions PRIVATE simant_engine simant_core)

simant_test(test_audio_logic playback.cpp)
target_link_libraries(test_audio_logic PRIVATE simant_audio)

simant_test(test_render render.cpp)
target_link_libraries(test_render PRIVATE simant_render)

# Production consumers get only the engine include directory.
add_executable(test_public_api engine/client.cpp)
target_link_libraries(test_public_api PRIVATE simant_engine)
add_test(NAME test_public_api COMMAND test_public_api)

simant_test(test_persistence engine/test_persistence.cpp)
target_link_libraries(test_persistence PRIVATE simant_engine simant_core simant_resources)

simant_test(test_malformed engine/test_malformed.cpp)
target_link_libraries(test_malformed PRIVATE simant_engine simant_core)

simant_test(test_import engine/test_import.cpp)
target_link_libraries(test_import PRIVATE simant_import simant_core)
target_compile_definitions(test_import PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
