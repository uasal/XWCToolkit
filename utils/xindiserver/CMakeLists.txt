# ============================================================================
# xindiserver - wrapper that starts indiserver and its drivers (a MagAOX app)
# ============================================================================

add_utility(xindiserver
    SOURCES xindiserver.cpp
    DEPENDENCIES XWCTk
)
