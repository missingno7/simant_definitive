if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    find_package(SDL3 CONFIG QUIET GLOBAL HINTS "${SIMANT_SDL3_SDK}")
endif()
if(NOT TARGET SDL3::SDL3)
    message(STATUS "Skipping simant application (requires GCC and SDL3)")
    return()
endif()

add_executable(simant main.cpp view.cpp panels.cpp menus.cpp)
target_link_libraries(simant PRIVATE simant_render simant_audio simant_oracle SDL3::SDL3)
if(WIN32 AND TARGET SDL3::SDL3-shared)
    add_custom_command(TARGET simant POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3-shared> $<TARGET_FILE_DIR:simant>)
endif()
