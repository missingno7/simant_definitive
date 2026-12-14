add_executable(simant_maxis main.cpp script.cpp camera.cpp paint.cpp game.cpp play.cpp orders.cpp input.cpp pages.cpp menu.cpp)
target_link_libraries(simant_maxis PRIVATE simant_frontend simant_audio)
simant_warnings(simant_maxis PRIVATE)
if(MSVC)
    target_compile_options(simant_maxis PRIVATE /utf-8)
else()
    target_compile_options(simant_maxis PRIVATE -Wno-missing-field-initializers)
endif()

# Bound the COFF debug string table for the large Command variant on MinGW.
if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set_source_files_properties(orders.cpp input.cpp pages.cpp PROPERTIES COMPILE_OPTIONS "$<$<CONFIG:Debug>:-Og;-g1>")
endif()

foreach(lang en cs)
    set(base "${PROJECT_SOURCE_DIR}/app/strings/${lang}.txt")
    set(extra "${CMAKE_CURRENT_SOURCE_DIR}/${lang}.txt")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${base}" "${extra}")
    file(READ "${base}" shared)
    file(READ "${extra}" local)
    file(GENERATE OUTPUT "$<TARGET_FILE_DIR:simant_maxis>/strings/${lang}.txt" CONTENT "${shared}\n${local}")
endforeach()
foreach(font NotoSans-Regular.ttf NotoSans-SemiBold.ttf NotoSans-Bold.ttf OFL.txt)
    configure_file("${PROJECT_SOURCE_DIR}/fonts/${font}" "${CMAKE_CURRENT_BINARY_DIR}/fonts/${font}" COPYONLY)
endforeach()
if(WIN32)
    add_custom_command(TARGET simant_maxis POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:simant_maxis> $<TARGET_FILE_DIR:simant_maxis>
        COMMAND_EXPAND_LISTS)
endif()

if(BUILD_TESTING)
    add_test(NAME maxis_play COMMAND simant_maxis --script "${CMAKE_CURRENT_SOURCE_DIR}/play.txt")
    set_tests_properties(maxis_play PROPERTIES
        ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIO_DRIVER=dummy"
        SKIP_RETURN_CODE 77)
endif()
