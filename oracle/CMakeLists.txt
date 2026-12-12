add_library(simant_oracle STATIC json.cpp registry.cpp runner.cpp)
target_include_directories(simant_oracle PUBLIC include)
target_link_libraries(simant_oracle PUBLIC simant_core)
