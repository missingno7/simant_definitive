# Decode the input once, outside the five clients and their include paths.
add_executable(decode_client_sine ../resources/client_sine.cpp)
target_link_libraries(decode_client_sine PRIVATE simant_resources)
target_compile_definitions(decode_client_sine PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
add_test(NAME client_sine COMMAND decode_client_sine)
set_tests_properties(client_sine PROPERTIES FIXTURES_SETUP samples SKIP_RETURN_CODE 77)

foreach(name IN ITEMS player viewer tracker replay statistics)
    set(sources main.cpp ${name}.cpp)
    if(name STREQUAL player OR name STREQUAL replay)
        list(APPEND sources play.cpp)
    endif()
    add_executable(client_${name} ${sources})
    target_link_libraries(client_${name} PRIVATE simant_engine)
    target_compile_definitions(client_${name} PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
    add_custom_target(check_${name}_includes
        COMMAND "${CMAKE_COMMAND}"
            "-Dincludes=$<TARGET_PROPERTY:client_${name},INCLUDE_DIRECTORIES>"
            "-Dpublic=${PROJECT_SOURCE_DIR}/engine/include"
            "-Dsources=$<TARGET_PROPERTY:client_${name},SOURCES>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/includes.cmake"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" VERBATIM)
    add_dependencies(client_${name} check_${name}_includes decode_client_sine)
    add_test(NAME client_${name} COMMAND client_${name})
    set_tests_properties(client_${name} PROPERTIES FIXTURES_REQUIRED samples SKIP_RETURN_CODE 77)
endforeach()
