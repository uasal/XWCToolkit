add_subdirectory(liblilxml)
add_subdirectory(libcommon)
add_subdirectory(INDI)
add_subdirectory(xindidriver)

# ============================================================================
# INDI interface library
# ============================================================================

add_library(indi INTERFACE)
target_link_libraries(indi INTERFACE indi_common lilxml)
target_include_directories(indi
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/INDI>
        $<INSTALL_INTERFACE:include/XWCTk/lib/INDI>
)

# ============================================================================
# Tests
# ============================================================================

# Tests: registered in tests/CMakeLists.txt from MagAOX's tests/tests.list.
