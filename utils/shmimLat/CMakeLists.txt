# ============================================================================
# shmimLat - Shared memory image latency utility
# ============================================================================

add_utility(shmimLat
    SOURCES shmimLat.cpp
    DEPENDENCIES XWCTk
)


# ============================================================================
# Tests
# ============================================================================

# Tests: registered in tests/CMakeLists.txt from MagAOX's tests/tests.list.
