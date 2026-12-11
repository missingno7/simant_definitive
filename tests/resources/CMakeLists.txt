simant_test(test_resources synthetic.cpp)
target_link_libraries(test_resources PRIVATE simant_resources)

simant_test(test_resources_original original.cpp)
target_link_libraries(test_resources_original PRIVATE simant_resources)
target_compile_definitions(test_resources_original PRIVATE
    RESOURCE_MANIFEST="${CMAKE_CURRENT_SOURCE_DIR}/manifest.txt"
    $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>) # std::getenv
set_tests_properties(test_resources_original PROPERTIES SKIP_RETURN_CODE 77)
