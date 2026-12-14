# Check resolved usage requirements, including transitive exports from audio.
foreach(dir IN LISTS dirs)
    cmake_path(NORMAL_PATH dir)
    cmake_path(RELATIVE_PATH dir BASE_DIRECTORY "${root}" OUTPUT_VARIABLE relative)
    cmake_path(IS_PREFIX root "${dir}" NORMALIZE in_project)
    if(in_project AND NOT relative MATCHES "^((engine|resources|render|audio)/include|app|third_party/clay)/?$")
        message(FATAL_ERROR "Desktop receives a private include path: ${dir}")
    endif()
endforeach()

# A relative path can bypass target_include_directories.
file(GLOB_RECURSE sources "${root}/app/*.hpp" "${root}/app/*.cpp")
foreach(source IN LISTS sources)
    file(STRINGS "${source}" includes REGEX "^ *# *include.*[.][.][/\\\\]")
    if(includes)
        message(FATAL_ERROR "${source} bypasses public includes via ${includes}")
    endif()
endforeach()
