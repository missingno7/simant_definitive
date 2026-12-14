add_library(simant_render render.cpp text.cpp world.cpp spider.cpp)
target_include_directories(simant_render PUBLIC include ../engine/include)
target_link_libraries(simant_render PUBLIC simant_resources)
