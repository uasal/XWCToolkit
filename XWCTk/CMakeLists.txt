## Builds:
##   - logger/generated/logTypes.hpp (via flatlogcodes from logCodes.dat + schemas)
##   - logger/generated/binarySchemata.inc (via xxd + cat on .bfbs files)
##   - libMagAOX.hpp.gch (precompiled header)
##   - libMagAOX.a
##

message(STATUS "Starting XWCTk library configuration")

# ============================================================================
# Source Files
# ============================================================================

# Every .cpp of the core library except tests and documentation: the same set MagAOX's libMagAOX/Makefile
# builds, plus XWCToolkit's plugin loader. A glob, so new MagAOX source files are built without CMake changes.
file(GLOB_RECURSE XWCTK_SOURCES CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
list(FILTER XWCTK_SOURCES EXCLUDE REGEX "(^|/)(tests|doc)/")

# ============================================================================
# Generated Code Directories
# ============================================================================

set(LOGGER_SCHEMA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/logger/types/schemas")

# Source tree directories (where relative includes work correctly)
set(SRC_LOGGER_GENERATED_DIR "${CMAKE_CURRENT_SOURCE_DIR}/logger/generated")
set(SRC_TYPES_GENERATED_DIR "${CMAKE_CURRENT_SOURCE_DIR}/logger/types/generated")

# Build tree directories (for out-of-source build support)
set(BUILD_LOGGER_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/logger/generated")
set(BUILD_TYPES_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/logger/types/generated")

file(MAKE_DIRECTORY ${SRC_LOGGER_GENERATED_DIR})
file(MAKE_DIRECTORY ${SRC_TYPES_GENERATED_DIR})
file(MAKE_DIRECTORY ${BUILD_LOGGER_GENERATED_DIR})
file(MAKE_DIRECTORY ${BUILD_TYPES_GENERATED_DIR})

# ============================================================================
# FlatBuffers Schema Generation (.fbs -> _generated.h + .bfbs)
# ============================================================================

find_program(FLATC_EXECUTABLE flatc REQUIRED)

file(GLOB FBS_SCHEMAS "${LOGGER_SCHEMA_DIR}/*.fbs")

foreach(schema ${FBS_SCHEMAS})
    get_filename_component(schema_name ${schema} NAME_WE)
    set(generated_header "${SRC_TYPES_GENERATED_DIR}/${schema_name}_generated.h")
    set(generated_bfbs "${SRC_TYPES_GENERATED_DIR}/${schema_name}.bfbs")
    
    add_custom_command(
        OUTPUT ${generated_header} ${generated_bfbs}
        COMMAND ${FLATC_EXECUTABLE} --cpp --gen-mutable -o ${SRC_TYPES_GENERATED_DIR} ${schema}
        COMMAND ${FLATC_EXECUTABLE} --binary --schema -o ${SRC_TYPES_GENERATED_DIR} ${schema}
        DEPENDS ${schema}
        COMMENT "Generating FlatBuffers header and binary schema for ${schema_name}"
    )
    
    list(APPEND GENERATED_HEADERS ${generated_header})
    list(APPEND GENERATED_BFBS ${generated_bfbs})
endforeach()

# ============================================================================
# Binary Schemata Generation (.bfbs -> binarySchemata.inc via xxd)
# ============================================================================

find_program(XXD_EXECUTABLE xxd REQUIRED)

set(BINARY_SCHEMATA_INC "${SRC_LOGGER_GENERATED_DIR}/binarySchemata.inc")

add_custom_command(
    OUTPUT ${BINARY_SCHEMATA_INC}
    COMMAND ${CMAKE_COMMAND}
        -DBFBS_DIR=${SRC_TYPES_GENERATED_DIR}
        -DOUTPUT_FILE=${BINARY_SCHEMATA_INC}
        -DXXD=${XXD_EXECUTABLE}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/../cmake/generateBinarySchemata.cmake
    DEPENDS ${GENERATED_BFBS}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Generating binarySchemata.inc from .bfbs files"
)

# ============================================================================
# logTypes.hpp Generation (via flatlogcodes)
# ============================================================================

set(LOG_CODES_DAT "${CMAKE_CURRENT_SOURCE_DIR}/logger/logCodes.dat")
set(LOG_TYPES_HPP "${SRC_LOGGER_GENERATED_DIR}/logTypes.hpp")

add_custom_command(
    OUTPUT ${LOG_TYPES_HPP}
    COMMAND flatlogcodes ${CMAKE_CURRENT_SOURCE_DIR}/logger
    DEPENDS ${LOG_CODES_DAT} ${FBS_SCHEMAS} flatlogcodes
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/logger
    COMMENT "Generating logTypes.hpp via flatlogcodes"
)

# Copy generated files to build tree
add_custom_command(
    OUTPUT ${BUILD_LOGGER_GENERATED_DIR}/logTypes.hpp
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${SRC_LOGGER_GENERATED_DIR} ${BUILD_LOGGER_GENERATED_DIR}
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${SRC_TYPES_GENERATED_DIR} ${BUILD_TYPES_GENERATED_DIR}
    DEPENDS ${LOG_TYPES_HPP} ${BINARY_SCHEMATA_INC} ${GENERATED_HEADERS}
    COMMENT "Copying generated files to build tree"
)

# Custom target for all generated code
add_custom_target(generate_logger_code
    DEPENDS ${GENERATED_HEADERS} ${LOG_TYPES_HPP} ${BINARY_SCHEMATA_INC} ${BUILD_LOGGER_GENERATED_DIR}/logTypes.hpp
)

# ============================================================================
# XWCTk Library Target
# ============================================================================

add_library(XWCTk ${XWCTK_SOURCES})

add_dependencies(XWCTk generate_logger_code git_version_header)

# Set library version
set_target_properties(XWCTk PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
)

# ============================================================================
# Precompiled Header (PCH)
# ============================================================================

target_precompile_headers(XWCTk
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/libMagAOX.hpp
)

# ============================================================================
# Include Directories
# ============================================================================

target_include_directories(XWCTk
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/logger>
        $<BUILD_INTERFACE:${SRC_LOGGER_GENERATED_DIR}>
        $<BUILD_INTERFACE:${SRC_TYPES_GENERATED_DIR}>
        $<INSTALL_INTERFACE:include>
        $<INSTALL_INTERFACE:include/XWCTk>
)

# ============================================================================
# Link Libraries
# ============================================================================

target_link_libraries(XWCTk
    PUBLIC
        Eigen3::Eigen
        Threads::Threads
        OpenMP::OpenMP_CXX
        ZLIB::ZLIB
        PkgConfig::LIBUDEV
        ${MXLIB}
        flatlogs
        telnet
        indi_common
        lilxml
        xrif::xrif
        ${FLATBUFFERSLIB}
        PkgConfig::IMAGESTREAMIO
        ${CFITSIO_LIB}
)

# mxlib's headers include <mxlib_uncomp_version.h> from <prefix>/include/mx: pass that directory on to apps too.
target_include_directories(XWCTk PUBLIC ${MXLIB_INCLUDE_DIR})

# ============================================================================
# Compile Definitions
# ============================================================================

target_compile_definitions(XWCTk
    PUBLIC
        XWCTK_PREFIX="${XWCTK_PREFIX}"
        XWCTK_APPS_PATH="${XWCTK_APPS_PATH}"
        MXLIB_MILK  # Enable mxlib milk support (milkImage, etc.)
    PRIVATE
        XWCTK_PLUGIN_PATH="${XWCTK_PLUGIN_PATH}"  # the installed plugin folder, searched by logPluginLoader
        $<$<CONFIG:Debug>:DEBUG>
)

# ============================================================================
# Installation
# ============================================================================

install(TARGETS XWCTk
    EXPORT XWCTkTargets
    LIBRARY DESTINATION lib COMPONENT libraries
    ARCHIVE DESTINATION lib COMPONENT libraries
)

# Install main header
install(FILES libMagAOX.hpp
    DESTINATION include/XWCTk/XWCTk
    COMPONENT headers
)

# Install subdirectory headers
# (Doing in for each dir preserves the directory structure)
install(DIRECTORY app/
    DESTINATION include/XWCTk/XWCTk/app
    COMPONENT headers
    FILES_MATCHING PATTERN "*.hpp" PATTERN "*.h"
    PATTERN "tests" EXCLUDE
)

install(DIRECTORY common/
    DESTINATION include/XWCTk/XWCTk/common
    COMPONENT headers
    FILES_MATCHING PATTERN "*.hpp" PATTERN "*.h"
)

install(DIRECTORY file/
    DESTINATION include/XWCTk/XWCTk/file
    COMPONENT headers
    FILES_MATCHING PATTERN "*.hpp" PATTERN "*.h"
)

install(DIRECTORY ImageStreamIO/
    DESTINATION include/XWCTk/XWCTk/ImageStreamIO
    COMPONENT headers
    FILES_MATCHING PATTERN "*.hpp" PATTERN "*.h"
)

install(DIRECTORY modbus/
    DESTINATION include/XWCTk/XWCTk/modbus
    COMPONENT headers
    FILES_MATCHING PATTERN "*.hpp" PATTERN "*.h"
)

install(DIRECTORY sys/
    DESTINATION include/XWCTk/XWCTk/sys
    COMPONENT headers
    FILES_MATCHING PATTERN "*.hpp" PATTERN "*.h"
)

install(DIRECTORY tty/
    DESTINATION include/XWCTk/XWCTk/tty
    COMPONENT headers
    FILES_MATCHING PATTERN "*.hpp" PATTERN "*.h"
)

# The core's list of log types and their schemas: app packages check their codes against the list
# (xwctk_add_log_plugin), and tools that read logs outside C++ can use both
install(FILES logger/logCodes.dat DESTINATION share/XWCTk/logger)
install(DIRECTORY logger/types/schemas/ DESTINATION share/XWCTk/logger/schemas FILES_MATCHING PATTERN "*.fbs")

# Install logger headers separately (excluding generated subdirectory)
install(DIRECTORY logger/
    DESTINATION include/XWCTk/XWCTk/logger
    COMPONENT headers
    FILES_MATCHING
        PATTERN "*.hpp"
        PATTERN "*.h"
        PATTERN "doc" EXCLUDE
        PATTERN "tests" EXCLUDE
        PATTERN "generated" EXCLUDE
        PATTERN "types" EXCLUDE
)

# Install logger types directory
install(DIRECTORY logger/types/
    DESTINATION include/XWCTk/XWCTk/logger/types
    COMPONENT headers
    FILES_MATCHING
        PATTERN "*.hpp"
        PATTERN "*.h"
        PATTERN "schemas" EXCLUDE
        PATTERN "generated" EXCLUDE
)

# Install logger types generated directory (from source tree)
install(DIRECTORY ${SRC_TYPES_GENERATED_DIR}/
    DESTINATION include/XWCTk/XWCTk/logger/types/generated
    COMPONENT headers
    FILES_MATCHING
        PATTERN "*.bfbs"
        PATTERN "*.h"
)

# Install generated headers (from source tree)
# FlatBuffers generates .h and .inc files
install(DIRECTORY ${SRC_LOGGER_GENERATED_DIR}/
    DESTINATION include/XWCTk/XWCTk/logger/generated
    COMPONENT headers
    FILES_MATCHING
        PATTERN "*.h"
        PATTERN "*.inc"
        PATTERN "*.hpp"
)

# ============================================================================
# Tests
# ============================================================================

# Tests are registered in tests/CMakeLists.txt, from MagAOX's tests/tests.list.

message(STATUS "XWCTk library configuration complete")
