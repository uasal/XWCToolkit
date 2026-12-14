# The GUI harness (MagAOX's gui/lib, gui/widgets, gui/resources, gui/vendor): built only with -DXWCTK_BUILD_GUI=ON.
# Installs the harness for app packages' GUIs (cmake/XWCTkGui.cmake: xwctk_add_gui) and runs its widget tests.

set(XWCTk_GUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}" PARENT_SCOPE)
set(XWCTk_GUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
include(XWCTkGui)

if(BUILD_TESTING)
    # MagAOX's tests of the harness (their qmake files are not taken), each its own program with its own main
    xwctk_add_gui(test_gui_multiIndiPublisher TEST MAIN lib/tests/multiIndiPublisher_test.cpp)
    xwctk_add_gui(test_gui_camera TEST MAIN widgets/camera/tests/camera_test.cpp)
    xwctk_add_gui(test_gui_psfAcq TEST MAIN widgets/psfAcq/tests/psfAcq_test.cpp)
    xwctk_add_gui(test_gui_pwr TEST MAIN widgets/pwr/tests/pwr_test.cpp)
    xwctk_add_gui(test_gui_roi TEST MAIN widgets/roi/tests/roi_test.cpp)
    xwctk_add_gui(test_gui_timingPanel TEST MAIN widgets/timing/tests/timingPanel_test.cpp
                  SOURCES widgets/timing/timingPanel.cpp)
endif()

# Headers, forms, sources (widgets/timing/timingPanel.cpp) and style sheets, in MagAOX's layout: the harness's
# relative includes reach XWCToolkit's installed headers (include/XWCTk/XWCTk, include/XWCTk/lib, include/XWCTk/tests)
install(DIRECTORY ./ DESTINATION include/XWCTk/gui COMPONENT gui
        PATTERN "tests" EXCLUDE
        PATTERN "CMakeLists.txt" EXCLUDE)
