add_library(clay STATIC ui/clay.c)
target_include_directories(clay SYSTEM PUBLIC ../third_party/clay)
set_target_properties(clay PROPERTIES C_STANDARD 99)

add_library(simant_frontend STATIC
    ui/text.cpp ui/layout.cpp ui/buttons.cpp ui/input.cpp ui/paint.cpp
    assets.cpp game.cpp input.cpp paint.cpp desktop.cpp menu.cpp ribbons.cpp
    camera.cpp edit.cpp orders.cpp map.cpp property.cpp controls.cpp
    statistics.cpp info.cpp dialogs.cpp files.cpp help.cpp tutorial.cpp
    experiment.cpp sound.cpp)
target_link_libraries(simant_frontend PUBLIC clay simant_render simant_engine simant_audio SDL3::SDL3 SDL3_ttf::SDL3_ttf)
target_include_directories(simant_frontend PUBLIC .)
add_executable(simant main.cpp script.cpp)
target_link_libraries(simant PRIVATE simant_frontend)

foreach(lang en cs)
    file(GENERATE OUTPUT "$<TARGET_FILE_DIR:simant>/strings/${lang}.txt"
         INPUT "${CMAKE_CURRENT_SOURCE_DIR}/strings/${lang}.txt")
endforeach()
foreach(font NotoSans-Regular.ttf NotoSans-SemiBold.ttf NotoSans-Bold.ttf OFL.txt)
    configure_file("${PROJECT_SOURCE_DIR}/fonts/${font}" "${CMAKE_CURRENT_BINARY_DIR}/fonts/${font}" COPYONLY)
endforeach()
foreach(target simant simant_frontend)
    simant_warnings(${target} PRIVATE)
    if(MSVC)
        target_compile_options(${target} PRIVATE /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wno-missing-field-initializers)
    endif()
endforeach()

# Limit the COFF debug string table for the large Command variant on MinGW.
if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(simant_frontend PRIVATE "$<$<CONFIG:Debug>:-Og;-g1>")
endif()

if(WIN32)
    add_custom_command(TARGET simant POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:simant> $<TARGET_FILE_DIR:simant>
        COMMAND_EXPAND_LISTS)
endif()
if(BUILD_TESTING)
    add_executable(test_frontend tests/frontend.cpp)
    target_link_libraries(test_frontend PRIVATE simant_frontend)
    simant_warnings(test_frontend PRIVATE)
    if(NOT MSVC)
        target_compile_options(test_frontend PRIVATE -Wno-missing-field-initializers)
    endif()
    add_dependencies(test_frontend simant)
    add_test(NAME frontend_layout COMMAND test_frontend layout)
    add_test(NAME frontend_timeline COMMAND test_frontend timeline)
    add_test(NAME frontend_play COMMAND simant --script "${CMAKE_CURRENT_SOURCE_DIR}/tests/play.txt")
    set_tests_properties(frontend_layout frontend_timeline frontend_play PROPERTIES
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy"
        SKIP_RETURN_CODE 77)
endif()
