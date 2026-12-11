# simant_core: the deterministic game. No dependencies, no I/O, no clocks, no globals.
add_library(simant_core INTERFACE)
target_include_directories(simant_core INTERFACE include)
simant_warnings(simant_core INTERFACE)
