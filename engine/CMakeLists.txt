add_library(simant_engine src/engine.cpp src/hash.cpp)
target_include_directories(simant_engine PUBLIC include)
target_link_libraries(simant_engine PUBLIC simant_core)
simant_warnings(simant_engine PUBLIC)
