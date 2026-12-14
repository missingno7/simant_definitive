cmake_minimum_required(VERSION 3.24)
project(simant_definitive LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Warnings are errors: this code is compared bit for bit with a 1991 program, and an
# implicit conversion the compiler noticed is usually a behaviour difference.
function(simant_warnings target scope)
    if(MSVC)
        target_compile_options(${target} ${scope} /W4 /WX /permissive-)
    else()
        target_compile_options(${target} ${scope}
            -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Werror)
    endif()
endfunction()

add_subdirectory(core)
add_subdirectory(engine)
add_subdirectory(import)
add_subdirectory(resources)
add_subdirectory(audio)
add_subdirectory(render)

include(CTest)
find_package(SDL3 3.4 CONFIG QUIET)
find_package(SDL3_ttf 3.2 CONFIG QUIET)
if(SDL3_FOUND AND SDL3_ttf_FOUND)
    enable_language(C)
    add_subdirectory(app)
    add_subdirectory(prototypes/maxis)
else()
    message(STATUS "Skipping simant frontend. Set SDL3_DIR and SDL3_ttf_DIR to the directories containing their Config.cmake files, or put both SDK prefixes on CMAKE_PREFIX_PATH (SDL3 >= 3.4, SDL3_ttf >= 3.2).")
endif()
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
