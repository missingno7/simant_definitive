if(NOT "${links}${interface}" STREQUAL "")
    message(FATAL_ERROR "simant_core must stand alone. Found links ${links} ${interface}")
endif()

if(NOT "${engine_links}" STREQUAL "simant_core" OR NOT "${engine_interface}" STREQUAL "simant_core")
    message(FATAL_ERROR "simant_engine must link only simant_core. Found ${engine_links} ${engine_interface}")
endif()

# A relative include could bypass the target's include directories.
file(GLOB_RECURSE sources "${CMAKE_CURRENT_LIST_DIR}/../../core/*.cpp" "${CMAKE_CURRENT_LIST_DIR}/../../core/*.hpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../engine/*.cpp" "${CMAKE_CURRENT_LIST_DIR}/../../engine/*.hpp")
foreach(source IN LISTS sources)
    file(STRINGS "${source}" includes REGEX "^ *# *include.*reference/")
    if(includes)
        message(FATAL_ERROR "${source} includes reference code via ${includes}")
    endif()
endforeach()
