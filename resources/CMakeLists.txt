add_library(simant_resources
    src/database.cpp
    src/winhelp.cpp
    src/session_resources.cpp
    src/graphics.cpp
    src/records.cpp
    src/canonical.cpp)
target_link_libraries(simant_resources PUBLIC simant_reference)
target_include_directories(simant_resources PUBLIC include)
target_compile_features(simant_resources PUBLIC cxx_std_20)
simant_warnings(simant_resources PUBLIC)

# The parent includes CTest after adding the libraries.
if(NOT DEFINED BUILD_TESTING OR BUILD_TESTING)
    enable_testing()
    add_executable(test_winhelp tests/winhelp.cpp)
    target_link_libraries(test_winhelp PRIVATE simant_resources)
    target_compile_definitions(test_winhelp PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)
    add_test(NAME test_winhelp COMMAND test_winhelp "${PROJECT_SOURCE_DIR}/assets/windows")
    set_tests_properties(test_winhelp PROPERTIES SKIP_RETURN_CODE 77)
endif()
