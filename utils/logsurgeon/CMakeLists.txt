# ============================================================================
# logsurgeon - Repair and analyze log files
# ============================================================================

# Needs mxlib and flatbuffers which are dependencies of XWCTk
add_utility(logsurgeon
    SOURCES logsurgeon.cpp
    DEPENDENCIES XWCTk
)

# ============================================================================
# Tests
# ============================================================================

# Tests: registered in tests/CMakeLists.txt from MagAOX's tests/tests.list.