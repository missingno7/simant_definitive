find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(art_table "${CMAKE_CURRENT_BINARY_DIR}/art_table.inc")
set(art_palette "${CMAKE_CURRENT_BINARY_DIR}/art_palette.inc")
add_custom_command(OUTPUT "${art_table}" "${art_palette}"
    COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/tools/art_mapping.py" "${art_table}" "${art_palette}"
    DEPENDS ../tools/art_mapping.py ../docs/windows-interface.md
    VERBATIM)
add_library(simant_resources
    "${art_table}" "${art_palette}"
    src/artwork.cpp
    src/windows_art.cpp
    src/database.cpp
    src/content.cpp
    src/winhelp.cpp
    src/graphics.cpp
    src/records.cpp)
target_include_directories(simant_resources PUBLIC include PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_compile_features(simant_resources PUBLIC cxx_std_20)
simant_warnings(simant_resources PUBLIC)

# The parent includes CTest after adding the libraries.
if(NOT DEFINED BUILD_TESTING OR BUILD_TESTING)
    enable_testing()
    add_executable(test_artwork tests/artwork.cpp "${art_table}")
    target_include_directories(test_artwork PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
    target_link_libraries(test_artwork PRIVATE simant_resources)
    if(MSVC)
        target_compile_definitions(simant_resources PRIVATE _CRT_SECURE_NO_WARNINGS)
        target_compile_definitions(test_artwork PRIVATE _CRT_SECURE_NO_WARNINGS)
    endif()
    add_test(NAME test_artwork COMMAND test_artwork)
    set_tests_properties(test_artwork PROPERTIES SKIP_RETURN_CODE 77)
    add_library(test_manifest OBJECT ../tests/resources/canonical.cpp)
    target_include_directories(test_manifest PUBLIC ../tests/resources)
    target_link_libraries(test_manifest PUBLIC simant_resources)
    add_executable(test_winhelp tests/winhelp.cpp)
    target_link_libraries(test_winhelp PRIVATE test_manifest)
    target_compile_definitions(test_winhelp PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
    add_test(NAME test_winhelp COMMAND test_winhelp "${PROJECT_SOURCE_DIR}/assets/windows")
    set_tests_properties(test_winhelp PROPERTIES SKIP_RETURN_CODE 77)
endif()
