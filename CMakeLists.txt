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
add_subdirectory(reference)
add_subdirectory(oracle)
add_subdirectory(resources)
add_subdirectory(audio)
add_subdirectory(render)
add_subdirectory(app)
add_subdirectory(game)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
