# ============================================================================
# cursesINDI - Curses-based INDI control interface
# ============================================================================

add_utility(cursesINDI
    SOURCES cursesINDI.cpp
    DEPENDENCIES XWCTk ${CURSES_LIBRARIES}
    INCLUDES ${CURSES_INCLUDE_DIRS}
)

# ============================================================================
# Tests
# ============================================================================

# Tests: registered in tests/CMakeLists.txt from MagAOX's tests/tests.list.
