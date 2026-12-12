add_library(simant_oracle STATIC catalogue.cpp json.cpp registry.cpp runner.cpp snapshot.cpp scenario.cpp)
target_include_directories(simant_oracle PUBLIC include)
target_link_libraries(simant_oracle PUBLIC simant_core simant_resources)

add_executable(replay replay.cpp)
target_link_libraries(replay PRIVATE simant_oracle simant_resources)
target_compile_definitions(replay PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)

add_executable(soak soak.cpp)
target_link_libraries(soak PRIVATE simant_oracle simant_resources)
target_compile_definitions(soak PRIVATE $<$<CXX_COMPILER_ID:MSVC>:_CRT_SECURE_NO_WARNINGS>)

add_executable(design_export design_export.cpp)
target_link_libraries(design_export PRIVATE simant_oracle simant_render)
simant_warnings(design_export PRIVATE)
