# XWCTkPython.cmake: the Python harness, and Python apps of app packages.
#
# The harness is MagAOX's Python package (magaox-python/: the base class of Python apps, camera and shared-memory
# helpers, the telemetry database, quicklook, spoken alerts) and scripts/write_magaox_pidfile. XWCToolkit installs
# it only with -DXWCTK_BUILD_PYTHON=ON, into the conda environment whose Python is XWCTK_PYTHON (default
# /opt/conda/envs/xwctk/bin/python; sync/env/install_xwctk_deps_ubuntu24.sh --python creates it, with the
# dependencies that are not on PyPI). The test checks the modules Python apps use. The tools db, quicklook and tts
# need more packages, as in MagAO-X: lark (db); zarr, numcodecs, fsspec, fixr (quicklook); librosa, piper-tts (tts).
#
# App packages install a Python app (a folder with a pyproject.toml, laid out like MagAOX's apps/pythonIndiExample)
# with
#
#   xwctk_add_python_app(<command name> [DIR <app folder>])     DIR defaults to the current source folder
#
# which, at install time, pip-installs the app into the environment and links <XWCTk bin>/<command name> to the
# command pip made, so xctrl starts it like any other app. As MagAOX's Python apps do, the base class registers the
# app with 'sudo write_magaox_pidfile': the user that runs apps needs a sudoers rule for it (see sync/README.md).

include_guard(GLOBAL)

function(_xwctk_python_check who)
    if(NOT XWCTK_PYTHON OR NOT EXISTS "${XWCTK_PYTHON}")
        message(FATAL_ERROR "${who}: the conda environment's Python XWCTK_PYTHON='${XWCTK_PYTHON}' does not exist. "
                            "Create it (sync/env/install_xwctk_deps_ubuntu24.sh --python) or set -DXWCTK_PYTHON=...")
    endif()
endfunction()

# pip install <folder> into the environment, at install time
function(_xwctk_pip_install folder component)
    install(CODE "
        message(STATUS \"pip install ${folder} into ${XWCTK_PYTHON}\")
        execute_process(COMMAND \"${XWCTK_PYTHON}\" -m pip install --no-input --quiet --root-user-action=ignore \"${folder}\" RESULT_VARIABLE rv)
        if(NOT rv EQUAL 0)
            message(FATAL_ERROR \"pip install ${folder} failed\")
        endif()" COMPONENT ${component})
endfunction()

# XWCToolkit's own build, with XWCTK_BUILD_PYTHON=ON
function(xwctk_python_harness)
    _xwctk_python_check("XWCTK_BUILD_PYTHON")
    set(pkg "${PROJECT_SOURCE_DIR}/magaox-python")
    if(BUILD_TESTING)
        # The package imports, from the source folder, with its dependencies from the environment
        add_test(NAME python_harness_imports
                 COMMAND "${CMAKE_COMMAND}" -E env "PYTHONPATH=${pkg}" PYTHONDONTWRITEBYTECODE=1 "${XWCTK_PYTHON}" -c
                         "import magaox, magaox.indi.device, magaox.camera, magaox.shmim, magaox.state_manager, magaox.commands, magaox.constants, magaox.utils")
    endif()
    _xwctk_pip_install("${pkg}" python)
    install(PROGRAMS "${PROJECT_SOURCE_DIR}/scripts/write_magaox_pidfile" DESTINATION "${XWCTK_BIN_PATH}" COMPONENT python)
endfunction()

# App packages
function(xwctk_add_python_app name)
    cmake_parse_arguments(A "" "DIR" "" ${ARGN})
    if(NOT A_DIR)
        set(A_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    endif()
    get_filename_component(A_DIR "${A_DIR}" ABSOLUTE)
    _xwctk_python_check("xwctk_add_python_app(${name})")
    execute_process(COMMAND "${XWCTK_PYTHON}" -c "import sysconfig; print(sysconfig.get_path('scripts'))"
                    OUTPUT_VARIABLE scripts OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
    _xwctk_pip_install("${A_DIR}" python)
    install(CODE "file(CREATE_LINK \"${scripts}/${name}\" \"\$ENV{DESTDIR}${XWCTk_BIN_DIR}/${name}\" SYMBOLIC)
                  message(STATUS \"Linked ${XWCTk_BIN_DIR}/${name} -> ${scripts}/${name}\")" COMPONENT python)
endfunction()
