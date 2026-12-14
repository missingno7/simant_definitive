cmake_minimum_required(VERSION 3.24)
project(simant_trial LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Trial build type" FORCE)
endif()
if(NOT MINGW OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR
   NOT CMAKE_CXX_COMPILER_VERSION VERSION_EQUAL 13.1 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Use Qt's 64-bit MinGW GCC 13.1 (see common/README.md)")
endif()

set(TRIAL_QT "C:/Qt/6.8.3/mingw_64" CACHE PATH "Qt prefix")
set(TRIAL_SDL "C:/tools/sdl3-3.4.16-mingw/SDL3-3.4.16/x86_64-w64-mingw32" CACHE PATH "SDL3 prefix")
list(PREPEND CMAKE_PREFIX_PATH "${TRIAL_SDL}" "${TRIAL_QT}")
set(FREETYPE_INCLUDE_DIR_ft2build "C:/msys64/mingw64/include/freetype2" CACHE PATH "FreeType headers")
set(FREETYPE_INCLUDE_DIR_freetype2 "${FREETYPE_INCLUDE_DIR_ft2build}" CACHE PATH "FreeType headers")
set(FREETYPE_LIBRARY_RELEASE "C:/msys64/mingw64/lib/libfreetype.dll.a" CACHE FILEPATH "FreeType import library")
set(TRIAL_RMLUI "C:/tools/rmlui-6.3/RmlUi-6.3" CACHE PATH "RmlUi source")
set(TRIAL_CLAY "C:/tools/clay-0.14/clay-0.14/clay.h" CACHE FILEPATH "Clay header")
set(TRIAL_FONT_DIR "C:/Windows/Fonts" CACHE PATH "Directory containing segoeui.ttf and segoeuib.ttf")

# Keep product warnings local so they don't apply to third-party headers.
function(simant_warnings target scope)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endfunction()
set(BUILD_TESTING OFF)
foreach(lib core engine resources render)
    add_subdirectory(../${lib} ${lib})
endforeach()
enable_testing()

add_library(trial_common STATIC common/scenario.cpp common/world.cpp
    common/strings.cpp common/script.cpp common/output.cpp)
target_include_directories(trial_common PUBLIC common)
target_link_libraries(trial_common PUBLIC simant_engine simant_resources simant_render)
target_compile_options(trial_common PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_compile_definitions(trial_common PUBLIC
    TRIAL_FONT_REGULAR="${TRIAL_FONT_DIR}/segoeui.ttf"
    TRIAL_FONT_BOLD="${TRIAL_FONT_DIR}/segoeuib.ttf")

add_subdirectory(sample)
foreach(candidate painter clay rmlui qtquick)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${candidate}/CMakeLists.txt")
        add_subdirectory(${candidate})
    endif()
endforeach()
