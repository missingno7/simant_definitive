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
    "-Dresources_links=$<TARGET_PROPERTY:simant_resources,LINK_LIBRARIES>"
    "-Dresources_interface=$<TARGET_PROPERTY:simant_resources,INTERFACE_LINK_LIBRARIES>"
    "-Drender_links=$<TARGET_PROPERTY:simant_render,LINK_LIBRARIES>"
    "-Dengine_links=$<TARGET_PROPERTY:simant_engine,LINK_LIBRARIES>"
    "-Dengine_interface=$<TARGET_PROPERTY:simant_engine,INTERFACE_LINK_LIBRARIES>"
    "-Dlinks=$<TARGET_PROPERTY:simant_core,LINK_LIBRARIES>"
    "-Dinterface=$<TARGET_PROPERTY:simant_core,INTERFACE_LINK_LIBRARIES>"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/core/dependencies.cmake")

# Give only the internal tests a mutable fixture. Compile every translation
# unit in these executables against the same class definition, including import.
set(api "${PROJECT_SOURCE_DIR}/engine/include/simant/engine.hpp")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${api}")
file(READ "${api}" engine_header)
if(engine_header MATCHES "friend (class|struct)|EngineTestAccess|fixture_state")
    message(FATAL_ERROR "The public engine must not grant access to client-defined types")
endif()
string(REPLACE "  private:" "    Simulation& fixture_state() { return *game_; }\n  private:"
    fixture_header "${engine_header}")
file(CONFIGURE OUTPUT "fixture/simant/engine.hpp" CONTENT "@fixture_header@" @ONLY)
get_target_property(engine_sources simant_engine SOURCES)
list(TRANSFORM engine_sources PREPEND "../engine/")
add_library(fixture_engine STATIC ${engine_sources})
target_include_directories(fixture_engine PUBLIC "${CMAKE_CURRENT_BINARY_DIR}/fixture" ../engine/include)
target_link_libraries(fixture_engine PRIVATE simant_core)
simant_warnings(fixture_engine PUBLIC)

simant_test(test_engine engine/test_engine.cpp)
target_link_libraries(test_engine PRIVATE fixture_engine simant_core)

simant_test(test_regression engine/test_regression.cpp)
target_link_libraries(test_regression PRIVATE fixture_engine simant_core simant_resources)
target_compile_definitions(test_regression PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
set_tests_properties(test_regression PROPERTIES SKIP_RETURN_CODE 77)

simant_test(test_identity engine/test_identity.cpp)
target_link_libraries(test_identity PRIVATE fixture_engine simant_core)

simant_test(test_engine_rules engine/test_rules.cpp)
target_link_libraries(test_engine_rules PRIVATE fixture_engine simant_core)

add_executable(engine_soak engine/soak.cpp)
target_link_libraries(engine_soak PRIVATE fixture_engine simant_core simant_resources)
target_compile_definitions(engine_soak PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
add_test(NAME test_engine_soak COMMAND engine_soak --smoke)
set_tests_properties(test_engine_soak PROPERTIES SKIP_RETURN_CODE 77)

# Trace every descending visit, including holes. Only these test objects
# include the visit probe. Both executables run the same product soak.
add_library(identity_visits OBJECT)
target_link_libraries(identity_visits PRIVATE simant_core)
foreach(row IN ITEMS surface black red)
    set(unit "${row}_nest")
    if(row STREQUAL "surface")
        set(unit surface_ants)
    endif()
    set(path "${PROJECT_SOURCE_DIR}/core/src/${unit}.cpp")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${path}")
    file(READ "${path}" source)
    string(REGEX MATCHALL "(--g[.]ant_index|g[.]ant_index--)" sites "${source}")
    list(LENGTH sites count)
    string(FIND "${source}" "${sites};" offset)
    if(NOT count EQUAL 1 OR offset LESS 0)
        message(FATAL_ERROR "Expected one descending visit in ${path}")
    endif()
    string(REPLACE "${sites};" "${sites};\n        identity::visit(identity::${row}, g.ant_index);"
        instrumented "${source}")
    file(CONFIGURE OUTPUT "visits/${row}.cpp" CONTENT
        "#include \"simant/num.hpp\"\nnamespace simant::identity { void visit(i16, i16); }\n@instrumented@" @ONLY)
    target_sources(identity_visits PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/visits/${row}.cpp")
endforeach()
foreach(peer IN ITEMS tracked untracked)
    add_executable(soak_${peer} engine/soak.cpp $<TARGET_OBJECTS:identity_visits>)
    target_compile_definitions(soak_${peer} PRIVATE SIMANT_TEST_VISITS
        $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
    target_link_libraries(soak_${peer} PRIVATE fixture_engine simant_core simant_resources)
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

# Reuse the clients' input fixture. Only the decoder needs the resource library.
add_executable(simant_example example/main.cpp)
target_link_libraries(simant_example PRIVATE simant_engine)
target_compile_definitions(simant_example PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
add_dependencies(simant_example decode_client_sine)
add_test(NAME simant_example COMMAND simant_example)
set_tests_properties(simant_example PROPERTIES FIXTURES_REQUIRED samples SKIP_RETURN_CODE 77
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/clients")

foreach(contract IN ITEMS orders nests creatures sim_base surface_ants yard world_generation)
    simant_test(test_${contract} core/test_${contract}.cpp)
    target_link_libraries(test_${contract} PRIVATE simant_core)
endforeach()
target_include_directories(test_world_generation PRIVATE ../engine/src)
target_link_libraries(test_world_generation PRIVATE fixture_engine)

simant_test(test_commands engine/test_commands.cpp)
target_link_libraries(test_commands PRIVATE fixture_engine simant_core)
# Limit the COFF debug string table for the large Command variant on MinGW.
if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    foreach(target test_commands client_replay)
        target_compile_options(${target} PRIVATE "$<$<CONFIG:Debug>:-Og;-g1>")
    endforeach()
endif()

simant_test(test_decisions engine/test_decisions.cpp)
target_link_libraries(test_decisions PRIVATE fixture_engine simant_core)

simant_test(test_audio_logic playback.cpp)
target_link_libraries(test_audio_logic PRIVATE simant_audio simant_core)
target_include_directories(test_audio_logic PRIVATE ../audio)

simant_test(test_render render.cpp)
target_link_libraries(test_render PRIVATE simant_render)

add_executable(world_art world_art.cpp)
target_link_libraries(world_art PRIVATE simant_render simant_import)
add_test(NAME test_world_art COMMAND "${Python3_EXECUTABLE}" -B
    "${CMAKE_CURRENT_SOURCE_DIR}/world_art.py" "$<TARGET_FILE:world_art>")
set_tests_properties(test_world_art PROPERTIES SKIP_RETURN_CODE 77)

# Production consumers get only the engine include directory.
add_executable(test_public_api engine/client.cpp)
target_link_libraries(test_public_api PRIVATE simant_engine)
add_test(NAME test_public_api COMMAND test_public_api)

simant_test(test_persistence engine/test_persistence.cpp)
target_link_libraries(test_persistence PRIVATE fixture_engine simant_core simant_resources)

simant_test(test_malformed engine/test_malformed.cpp)
target_link_libraries(test_malformed PRIVATE fixture_engine simant_core)

simant_test(test_import engine/test_import.cpp)
target_link_libraries(test_import PRIVATE fixture_engine simant_core)
target_sources(test_import PRIVATE ../import/src/dos.cpp)
target_include_directories(test_import PRIVATE ../engine/src)
target_compile_definitions(test_import PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)

simant_test(test_save_v1 engine/test_save_v1.cpp)
target_link_libraries(test_save_v1 PRIVATE simant_engine)
set_tests_properties(test_save_v1 PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/engine")
