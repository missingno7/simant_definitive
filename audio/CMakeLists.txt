add_library(simant_audio STATIC mixer.cpp playback.cpp)
target_include_directories(simant_audio PUBLIC include ../engine/include)
target_link_libraries(simant_audio PRIVATE simant_core PUBLIC simant_resources)
simant_warnings(simant_audio PUBLIC)
