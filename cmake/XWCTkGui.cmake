# XWCTkGui.cmake: build Qt GUIs on XWCToolkit's GUI harness.
#
# The harness is MagAOX's GUI library (gui/lib: Qt <-> INDI), its generic widgets (gui/widgets/xWidgets), the
# widgets for the core's device classes (gui/widgets/: camera, psfAcq, roi, stage, pwr, dmCtrl, timing) and the
# style sheets (gui/resources, gui/vendor). XWCToolkit builds and installs it only with -DXWCTK_BUILD_GUI=ON.
# GUIs need Qt 5 and Qwt (Ubuntu: qtbase5-dev qtbase5-dev-tools libqwt-qt5-dev).
#
#   xwctk_add_gui(<target> MAIN <main .cpp>
#                 [SOURCES <more .cpp>...]        e.g. the harness's widgets/timing/timingPanel.cpp
#                 [HEADERS <your Q_OBJECT headers>...]
#                 [FORMS <your .ui files>...]
#                 [RESOURCES <your .qrc files>...]
#                 [TEST] [NO_INSTALL])
#
# As in MagAOX, a GUI is mostly one translation unit: a widget header ends with #include "moc_<header>.cpp", and
# its form is "ui_<form>.h". This function runs moc and uic on the harness's headers and forms and on yours, into
# the build folder. The harness's style sheets are always compiled in. The GUI installs to <prefix>/bin, where
# MagAOX installs GUIs. With TEST it becomes a test instead, run with Qt's offscreen platform.

include_guard(GLOBAL)

function(xwctk_add_gui target)
    cmake_parse_arguments(G "TEST;NO_INSTALL" "MAIN" "SOURCES;HEADERS;FORMS;RESOURCES" ${ARGN})

    if(NOT XWCTk_GUI_DIR OR NOT EXISTS "${XWCTk_GUI_DIR}/widgets/xWidgets/xWidget.hpp")
        message(FATAL_ERROR "xwctk_add_gui(${target}): XWCToolkit was built without its GUI harness "
                            "(build and install it with -DXWCTK_BUILD_GUI=ON)")
    endif()
    if(NOT G_MAIN)
        message(FATAL_ERROR "xwctk_add_gui(${target}): MAIN is required")
    endif()

    find_package(Qt5 REQUIRED COMPONENTS Widgets)
    # Qwt (Ubuntu's libqwt-qt5-dev); found directly, as its pkg-config file needs Qt modules the GUIs don't use
    find_path(XWCTK_QWT_INCLUDE_DIR qwt.h PATH_SUFFIXES qwt qwt-qt5 REQUIRED)
    find_library(XWCTK_QWT_LIBRARY NAMES qwt-qt5 qwt REQUIRED)
    if(TARGET XWCTk::XWCTk)
        set(xwctk_lib XWCTk::XWCTk)
    else()
        set(xwctk_lib XWCTk)
    endif()

    set(gen "${CMAKE_CURRENT_BINARY_DIR}/${target}_qt")
    file(MAKE_DIRECTORY "${gen}")
    file(GLOB_RECURSE harness_headers CONFIGURE_DEPENDS "${XWCTk_GUI_DIR}/*.hpp")
    file(GLOB_RECURSE harness_forms CONFIGURE_DEPENDS "${XWCTk_GUI_DIR}/*.ui")

    set(included "")  # generated files the headers include
    set(compiled "")  # moc output of headers that do not include it
    foreach(h IN LISTS harness_headers G_HEADERS)
        get_filename_component(h "${h}" ABSOLUTE)
        file(STRINGS "${h}" qobject REGEX "Q_OBJECT")
        if(NOT qobject)
            continue()
        endif()
        get_filename_component(n "${h}" NAME_WE)
        set(out "${gen}/moc_${n}.cpp")
        add_custom_command(OUTPUT "${out}" COMMAND Qt5::moc -o "${out}" "${h}" DEPENDS "${h}" VERBATIM)
        file(STRINGS "${h}" includes_moc REGEX "#include \"moc_${n}.cpp\"")
        if(includes_moc)
            list(APPEND included "${out}")
        else()
            list(APPEND compiled "${out}")
        endif()
    endforeach()
    foreach(f IN LISTS harness_forms G_FORMS)
        get_filename_component(f "${f}" ABSOLUTE)
        get_filename_component(n "${f}" NAME_WE)
        set(out "${gen}/ui_${n}.h")
        add_custom_command(OUTPUT "${out}" COMMAND Qt5::uic -o "${out}" "${f}" DEPENDS "${f}" VERBATIM)
        list(APPEND included "${out}")
    endforeach()
    set_source_files_properties(${included} PROPERTIES HEADER_FILE_ONLY TRUE)

    set(qrc
        "${XWCTk_GUI_DIR}/resources/magaox.qrc"
        "${XWCTk_GUI_DIR}/resources/MagAOXStyleSheets/MagAOXStyle.qrc"
        ${G_RESOURCES})

    # Each widget folder is on the include path, as MagAOX's GUIs add the ones they use (#include "pwr.hpp")
    file(GLOB entries LIST_DIRECTORIES true "${XWCTk_GUI_DIR}/widgets/*")
    set(widget_dirs "")
    foreach(d IN LISTS entries)
        if(IS_DIRECTORY "${d}")
            list(APPEND widget_dirs "${d}")
        endif()
    endforeach()

    add_executable(${target} ${G_MAIN} ${G_SOURCES} ${compiled} ${included} ${qrc})
    target_include_directories(${target} PRIVATE
        "${gen}" "${CMAKE_CURRENT_SOURCE_DIR}"
        "${XWCTk_GUI_DIR}/lib" "${XWCTk_GUI_DIR}/widgets" ${widget_dirs}
        "${XWCTK_QWT_INCLUDE_DIR}")
    target_link_libraries(${target} PRIVATE Qt5::Widgets "${XWCTK_QWT_LIBRARY}" ${xwctk_lib})
    set_target_properties(${target} PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC ON) # AUTORCC: style sheets

    if(G_TEST)
        add_test(NAME ${target} COMMAND ${target})
        set_tests_properties(${target} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    elseif(NOT G_NO_INSTALL)
        install(TARGETS ${target} RUNTIME DESTINATION bin COMPONENT gui)
    endif()
endfunction()
