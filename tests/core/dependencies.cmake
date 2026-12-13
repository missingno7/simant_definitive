if(NOT "${links}${interface}" STREQUAL "")
    message(FATAL_ERROR "simant_core must stand alone. Found links ${links} ${interface}")
endif()

# A relative include could bypass the target's include directories.
file(GLOB_RECURSE sources "${CMAKE_CURRENT_LIST_DIR}/../../core/*.cpp" "${CMAKE_CURRENT_LIST_DIR}/../../core/*.hpp")
foreach(source IN LISTS sources)
    file(STRINGS "${source}" includes REGEX "^ *# *include.*reference/")
    if(includes)
        message(FATAL_ERROR "${source} includes reference code via ${includes}")
    endif()
endforeach()
