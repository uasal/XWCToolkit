# ============================================================================
# xrif2fits - Convert xrif images to FITS
# ============================================================================

add_utility(xrif2fits
    SOURCES xrif2fits.cpp
    DEPENDENCIES XWCTk ${CFITSIO_LIB}
    INCLUDES ${CFITSIO_INCLUDE_DIR}
)

# ============================================================================
# Tests
# ============================================================================

# Tests: registered in tests/CMakeLists.txt from MagAOX's tests/tests.list.
