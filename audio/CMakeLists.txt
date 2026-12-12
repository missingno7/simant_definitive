add_library(simant_audio STATIC mixer.cpp playback.cpp)
target_include_directories(simant_audio PUBLIC include)
target_link_libraries(simant_audio PUBLIC simant_core simant_resources)
simant_warnings(simant_audio PUBLIC)
