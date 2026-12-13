add_library(simant_resources
    src/database.cpp
    src/session_resources.cpp
    src/graphics.cpp
    src/records.cpp
    src/canonical.cpp)
target_link_libraries(simant_resources PUBLIC simant_reference)
target_include_directories(simant_resources PUBLIC include)
target_compile_features(simant_resources PUBLIC cxx_std_20)
simant_warnings(simant_resources PUBLIC)
