add_library(simant_engine src/engine.cpp src/commands.cpp src/state.cpp src/persistence.cpp src/validate.cpp)
target_include_directories(simant_engine PUBLIC include)
target_link_libraries(simant_engine PRIVATE simant_core)
simant_warnings(simant_engine PUBLIC)
