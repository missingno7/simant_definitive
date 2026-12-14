add_library(simant_import src/dos.cpp)
target_include_directories(simant_import PUBLIC include PRIVATE ../engine/src)
target_link_libraries(simant_import PUBLIC simant_engine PRIVATE simant_core)
simant_warnings(simant_import PUBLIC)
