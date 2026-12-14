# ============================================================================
# xrif2shmim - Stream xrif images to shared memory
# ============================================================================

add_utility(xrif2shmim
    SOURCES xrif2shmim.cpp
    DEPENDENCIES XWCTk ${CFITSIO_LIB}
    INCLUDES ${CFITSIO_INCLUDE_DIR}
)

# ============================================================================
# Tests
# ============================================================================

# Tests: registered in tests/CMakeLists.txt from MagAOX's tests/tests.list.
