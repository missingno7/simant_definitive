add_library(simant_render render.cpp text.cpp)
target_include_directories(simant_render PUBLIC include)
target_link_libraries(simant_render PUBLIC simant_core simant_resources)
