## XWCToolkit tests
##
## MagAOX lists its tests in tests/tests.list (one path per line, relative to this folder, without ".cpp").
## XWCToolkit builds every listed test whose source is part of XWCToolkit; the others are tests of MagAOX
## apps, or tests of items XWCToolkit leaves out (sync/exclude.txt). So a test MagAOX adds is built here
## without any change to this file.
##
## XWCToolkit's own tests are added too: the plugin loader test, and files named xwctk_*_test.cpp, which
## replace MagAOX tests that also test left-out log types (sync/replaced-tests.txt).
##
## Like MagAOX's Make build, each test is linked with the shared Catch2 main in testMain.cpp.

add_library(xwctk_test_main OBJECT testMain.cpp)
target_include_directories(xwctk_test_main PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/tests.list TEST_LIST_ENTRIES)
set(TEST_SOURCES)
foreach(entry IN LISTS TEST_LIST_ENTRIES)
    string(STRIP "${entry}" entry)
    if(entry STREQUAL "" OR entry MATCHES "^#")
        continue()
    endif()
    get_filename_component(src "${CMAKE_CURRENT_SOURCE_DIR}/${entry}.cpp" ABSOLUTE)
    if(EXISTS "${src}")
        list(APPEND TEST_SOURCES "${src}")
    endif()
endforeach()

file(GLOB_RECURSE OWN_TEST_SOURCES CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/XWCTk/*/xwctk_*_test.cpp"
    "${PROJECT_SOURCE_DIR}/XWCTk/logger/tests/logPluginLoader_test.cpp"
)
list(APPEND TEST_SOURCES ${OWN_TEST_SOURCES})
list(REMOVE_DUPLICATES TEST_SOURCES)   # tests.list names a few tests twice

# Tests listed in sync/skip-tests.txt are not built (each line gives the reason).
set(SKIPPED_TESTS)
if(EXISTS "${PROJECT_SOURCE_DIR}/sync/skip-tests.txt")
    file(STRINGS "${PROJECT_SOURCE_DIR}/sync/skip-tests.txt" SKIP_LINES REGEX "^[^# ]")
    foreach(line IN LISTS SKIP_LINES)
        string(REGEX MATCH "^[^ ]+" skip "${line}")
        list(APPEND SKIPPED_TESTS "${skip}")
    endforeach()
endif()

# XWCToolkit's test plugin, built like an app package's (cmake/XWCTkLogPlugin.cmake), in a folder of its own
xwctk_add_log_plugin(xwctk_testplugin NAME XWCToolkitTestPlugin PREFIX xwctktest
    LOGGER_DIR "${PROJECT_SOURCE_DIR}/XWCTk/logger/tests/xwctk_testplugin" NO_INSTALL)
set_target_properties(xwctk_testplugin_plugin PROPERTIES LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/testplugins")

set(TEST_COUNT 0)
foreach(src IN LISTS TEST_SOURCES)
    file(RELATIVE_PATH rel "${PROJECT_SOURCE_DIR}" "${src}")
    string(REGEX REPLACE "\\.cpp$" "" name "${rel}")
    if(name IN_LIST SKIPPED_TESTS)
        message(STATUS "Test not built (see sync/skip-tests.txt): ${name}")
        continue()
    endif()
    # Tests of a utility that is not built (XWCTK_BUILD_<utility>=OFF)
    if(name MATCHES "^utils/tests/([A-Za-z0-9]+)_" OR name MATCHES "^utils/([A-Za-z0-9]+)/")
        if(DEFINED XWCTK_BUILD_${CMAKE_MATCH_1} AND NOT XWCTK_BUILD_${CMAKE_MATCH_1})
            continue()
        endif()
    endif()
    string(REGEX REPLACE "[/.]" "_" target "test_${name}")
    add_executable(${target} ${src} $<TARGET_OBJECTS:xwctk_test_main>)
    target_link_libraries(${target} PRIVATE XWCTk)
    if(name MATCHES "cursesINDI")
        target_link_libraries(${target} PRIVATE ${CURSES_LIBRARIES})
        target_include_directories(${target} PRIVATE ${CURSES_INCLUDE_DIRS})
    endif()
    set_target_properties(${target} PROPERTIES DISABLE_PRECOMPILE_HEADERS ON)
    get_filename_component(dir "${src}" DIRECTORY)
    add_test(NAME ${name} COMMAND ${target})
    if(name STREQUAL "XWCTk/logger/tests/xwctk_logPlugin_test")
        target_link_libraries(${target} PRIVATE xwctk_testplugin)
        add_dependencies(${target} xwctk_testplugin_plugin)
        set_tests_properties(${name} PROPERTIES ENVIRONMENT "XWCTK_PLUGIN_PATH=${CMAKE_CURRENT_BINARY_DIR}/testplugins")
    endif()
    math(EXPR TEST_COUNT "${TEST_COUNT} + 1")
endforeach()
message(STATUS "Tests registered: ${TEST_COUNT} (from tests/tests.list and XWCToolkit's own tests)")

# Test support headers for app packages (e.g. ESCapps) that build their tests against an installed XWCToolkit
install(
    DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/catch2/"
    DESTINATION "include/XWCTk/tests/catch2"
    FILES_MATCHING PATTERN "*.hpp" PATTERN "*.h"
)
# Headers that app packages' tests use, as MagAOX's app tests do
install(
    FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/testMacrosINDI.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/testXWC.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/outletAppTest.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/testMain.cpp"
    DESTINATION "include/XWCTk/tests"
)
