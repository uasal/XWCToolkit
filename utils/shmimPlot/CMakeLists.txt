# ============================================================================
# shmimPlot - Shared memory image plotting utility
# ============================================================================

add_utility(shmimPlot
    SOURCES shmimPlot.cpp
    DEPENDENCIES XWCTk
)

# ============================================================================
# Tests
# ============================================================================

# Tests: registered in tests/CMakeLists.txt from MagAOX's tests/tests.list.
