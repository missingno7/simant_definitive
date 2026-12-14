if(NOT "${links}${interface}" STREQUAL "")
    message(FATAL_ERROR "simant_core must stand alone. Found links ${links} ${interface}")
endif()

if(NOT "${engine_links}" STREQUAL "simant_core" OR NOT "${engine_interface}" STREQUAL "$<LINK_ONLY:simant_core>")
    message(FATAL_ERROR "simant_engine must link only simant_core. Found ${engine_links} ${engine_interface}")
endif()

if(NOT "${resources_links}${resources_interface}" STREQUAL "" OR NOT "${render_links}" STREQUAL "simant_resources")
    message(FATAL_ERROR "Resources must stand alone and render must link only resources")
endif()

# A relative include could bypass the target's include directories.
file(GLOB_RECURSE sources
    "${CMAKE_CURRENT_LIST_DIR}/../../resources/*.hpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../resources/*.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../audio/*.hpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../audio/*.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../render/*.hpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../render/*.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/.././*.hpp"
    "${CMAKE_CURRENT_LIST_DIR}/.././*.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../core/*.cpp" "${CMAKE_CURRENT_LIST_DIR}/../../core/*.hpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../import/*.cpp" "${CMAKE_CURRENT_LIST_DIR}/../../import/*.hpp"
    "${CMAKE_CURRENT_LIST_DIR}/../../engine/*.cpp" "${CMAKE_CURRENT_LIST_DIR}/../../engine/*.hpp")
foreach(source IN LISTS sources)
    file(STRINGS "${source}" includes REGEX "^ *# *include.*(archive|reference)/")
    if(includes)
        message(FATAL_ERROR "${source} includes archived code via ${includes}")
    endif()
endforeach()

file(GLOB public_files "${CMAKE_CURRENT_LIST_DIR}/../../engine/include/simant/*.hpp")
list(APPEND public_files "${CMAKE_CURRENT_LIST_DIR}/../engine/client.cpp")
foreach(source IN LISTS public_files)
    file(STRINGS "${source}" includes REGEX "^ *# *include.*(core/|[.][.]/)")
    if(includes)
        message(FATAL_ERROR "${source} bypasses the engine include directory via ${includes}")
    endif()
endforeach()
