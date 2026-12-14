## Add a utility executable with standard configuration
##
## Usage:
##   add_utility(logdump
##       SOURCES logdump/logdump.cpp
##       DEPENDENCIES XWCTk Curses
##       OPTIONAL
##   )
function(add_utility target_name)
    set(options OPTIONAL)
    set(oneValueArgs)
    set(multiValueArgs SOURCES DEPENDENCIES INCLUDES)
    cmake_parse_arguments(ARG "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    if(NOT ARG_SOURCES)
        message(FATAL_ERROR "add_utility: ${target_name} requires SOURCES")
    endif()

    # Skip if optional and dependencies not found
    if(ARG_OPTIONAL AND ARG_DEPENDENCIES)
        foreach(dep ${ARG_DEPENDENCIES})
            if(NOT TARGET ${dep} AND NOT ${dep}_FOUND)
                message(STATUS "Skipping optional utility ${target_name} (missing ${dep})")
                return()
            endif()
        endforeach()
    endif()

    # Create executable
    add_executable(${target_name} ${ARG_SOURCES})

    # Link dependencies
    if(ARG_DEPENDENCIES)
        target_link_libraries(${target_name} PRIVATE ${ARG_DEPENDENCIES})
    endif()

    # Include directories
    if(ARG_INCLUDES)
        target_include_directories(${target_name} PRIVATE ${ARG_INCLUDES})
    endif()

    # Standard C++17
    target_compile_features(${target_name} PRIVATE cxx_std_17)

    # Install
    install(TARGETS ${target_name}
        RUNTIME DESTINATION bin COMPONENT utilities
    )

    message(STATUS "Added utility: ${target_name}")
endfunction()

