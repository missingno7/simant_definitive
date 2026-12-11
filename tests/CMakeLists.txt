function(simant_test name)
    add_executable(${name} ${ARGN})
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

simant_test(test_num core/test_num.cpp)
target_link_libraries(test_num PRIVATE simant_core)

simant_test(test_num_compiler core/test_num_compiler.cpp)
target_link_libraries(test_num_compiler PRIVATE simant_core)
set_tests_properties(test_num_compiler PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/core")

simant_test(test_rng core/test_rng.cpp)
target_link_libraries(test_rng PRIVATE simant_core)

simant_test(test_binding core/test_binding.cpp)
target_link_libraries(test_binding PRIVATE simant_core)

simant_test(test_world_generation core/test_world_generation.cpp)
target_link_libraries(test_world_generation PRIVATE simant_core)

simant_test(test_sim_base core/test_sim_base.cpp)
target_link_libraries(test_sim_base PRIVATE simant_core)

simant_test(test_nests core/test_nests.cpp)
target_link_libraries(test_nests PRIVATE simant_core)

add_subdirectory(resources)
