# XWCTkLogPlugin.cmake: build an app package's log types into a plugin that XWCToolkit loads at run time.
#
# An app package keeps its log types like the core keeps its own (see XWCTk/logger):
#
#   <logger folder>/logCodes.dat             one line per type: <type name> <event code> <schema name>
#   <logger folder>/types/<type>.hpp         the type's header (like XWCTk/logger/types/telem_stage.hpp)
#   <logger folder>/types/schemas/<s>.fbs    the flatbuffers schemas
#
# and builds them with one call:
#
#   xwctk_add_log_plugin(<target> NAME <package name> PREFIX <prefix>
#                        [LOGGER_DIR <logger folder>]   default: the current source folder
#                        [VERSION <version>]            default: PROJECT_VERSION
#                        [SOURCES <files>...]           extra sources, e.g. types/telem.cpp defining lastRecord
#                        [NO_INSTALL])
#
# This
#  - stops with an error if a type's event code or name is already a core type (see XWCTk_LOGCODES_FILE);
#  - runs flatlogcodes and flatc into the build folder (nothing is written to the source folder);
#  - builds <target>, a static library for the package's apps: they link it and include "packageLogTypes.hpp",
#    which includes all the package's types;
#  - builds <target>_plugin, the plugin (see XWCTk/logger/plugin.hpp): a module that XWCToolkit loads at run time;
#  - installs the plugin, logCodes.dat and the schemas to <XWCTk_PLUGIN_DIR>/<package name>/.
#
# PREFIX must be a C identifier; it prefixes the functions flatlogcodes generates for the package.
# Event codes: a type that comes from MagAOX keeps MagAOX's code; new types use a range agreed for the package.
# Clashes between packages are reported when the plugins are loaded.

include_guard(GLOBAL)

# Read a logCodes.dat file into lists of codes and names.
function(_xwctk_read_logcodes file codes_var names_var)
    set(codes "")
    set(names "")
    file(STRINGS "${file}" lines)
    foreach(line IN LISTS lines)
        string(REGEX REPLACE "#.*" "" line "${line}")
        if(line MATCHES "^[ \t]*([A-Za-z_][A-Za-z0-9_]*)[ \t]+([0-9]+)[ \t]+([A-Za-z_][A-Za-z0-9_]*)")
            list(APPEND names "${CMAKE_MATCH_1}")
            list(APPEND codes "${CMAKE_MATCH_2}")
        endif()
    endforeach()
    set(${codes_var} "${codes}" PARENT_SCOPE)
    set(${names_var} "${names}" PARENT_SCOPE)
endfunction()

function(xwctk_add_log_plugin target)
    cmake_parse_arguments(P "NO_INSTALL" "NAME;PREFIX;LOGGER_DIR;VERSION" "SOURCES" ${ARGN})

    if(NOT P_NAME OR NOT P_PREFIX)
        message(FATAL_ERROR "xwctk_add_log_plugin(${target}): NAME and PREFIX are required")
    endif()
    if(NOT P_LOGGER_DIR)
        set(P_LOGGER_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    endif()
    get_filename_component(P_LOGGER_DIR "${P_LOGGER_DIR}" ABSOLUTE)
    if(NOT P_VERSION)
        set(P_VERSION "${PROJECT_VERSION}")
    endif()

    # XWCToolkit's own build defines the target XWCTk; an installed XWCToolkit defines XWCTk::XWCTk.
    if(TARGET XWCTk::XWCTk)
        set(xwctk_lib XWCTk::XWCTk)
    else()
        set(xwctk_lib XWCTk)
    endif()

    # 1. Event codes and names must not be core types
    set(codes_file "${P_LOGGER_DIR}/logCodes.dat")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${codes_file}" "${XWCTk_LOGCODES_FILE}")
    _xwctk_read_logcodes("${XWCTk_LOGCODES_FILE}" core_codes core_names)
    _xwctk_read_logcodes("${codes_file}" pkg_codes pkg_names)
    foreach(name code IN ZIP_LISTS pkg_names pkg_codes)
        list(FIND core_codes "${code}" i)
        if(NOT i EQUAL -1)
            list(GET core_names ${i} core_name)
            message(FATAL_ERROR "${P_NAME}: log type ${name} uses event code ${code}, which is the core type ${core_name}")
        endif()
        list(FIND core_names "${name}" i)
        if(NOT i EQUAL -1)
            message(FATAL_ERROR "${P_NAME}: log type ${name} has the name of a core type")
        endif()
    endforeach()

    # 2. Generate the headers in the build folder, laid out like the source folder
    set(gen "${CMAKE_CURRENT_BINARY_DIR}/${target}_logger")
    file(GLOB schemas CONFIGURE_DEPENDS "${P_LOGGER_DIR}/types/schemas/*.fbs")
    file(GLOB type_headers CONFIGURE_DEPENDS "${P_LOGGER_DIR}/types/*.hpp")
    foreach(h IN LISTS type_headers)
        get_filename_component(hn "${h}" NAME)
        configure_file("${h}" "${gen}/types/${hn}" COPYONLY) # generated/logTypes.hpp includes ../types/<type>.hpp
    endforeach()

    set(generated
        "${gen}/generated/logCodes.hpp"
        "${gen}/generated/logTypes.hpp"
        "${gen}/generated/logStdFormat.hpp"
        "${gen}/generated/logVerify.hpp"
        "${gen}/generated/logCodeValid.hpp"
        "${gen}/generated/logMemberAccessor.hpp"
        "${gen}/generated/logPluginTypes.hpp"
        "${gen}/generated/binarySchemataDeclarations.inc")
    set(flatlogcodes_deps "")
    if(TARGET flatlogcodes)
        set(flatlogcodes_deps flatlogcodes)
    endif()
    add_custom_command(
        OUTPUT ${generated}
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${gen}/generated" "${gen}/types/generated"
        COMMAND "${XWCTk_FLATLOGCODES}" "${gen}" "${P_PREFIX}"
        WORKING_DIRECTORY "${P_LOGGER_DIR}"
        DEPENDS "${codes_file}" ${schemas} ${flatlogcodes_deps}
        COMMENT "${P_NAME}: generating log type code (flatlogcodes, flatc)"
        VERBATIM)

    find_program(XWCTK_XXD_EXECUTABLE xxd REQUIRED)
    add_custom_command(
        OUTPUT "${gen}/generated/binarySchemata.inc"
        COMMAND "${CMAKE_COMMAND}" -DBFBS_DIR=${gen}/types/generated -DOUTPUT_FILE=${gen}/generated/binarySchemata.inc
                -DXXD=${XWCTK_XXD_EXECUTABLE} -P "${XWCTk_CMAKE_DIR}/generateBinarySchemata.cmake"
        DEPENDS "${gen}/generated/logCodes.hpp"
        COMMENT "${P_NAME}: generating binarySchemata.inc"
        VERBATIM)

    # 3. The plugin itself
    file(CONFIGURE OUTPUT "${gen}/${target}_plugin.cpp" CONTENT [=[
// Generated by xwctk_add_log_plugin() (XWCTkLogPlugin.cmake) for @P_NAME@. Do not edit.
#include <XWCTk/logger/plugin.hpp>
#include "generated/logPluginTypes.hpp"

namespace
{
class plugin : public MagAOX::logger::LogSchemaPluginList
{
  public:
    plugin() : LogSchemaPluginList( "@P_NAME@", "@P_VERSION@" )
    {
        MagAOX::logger::@P_PREFIX@_addPluginTypes( *this );
    }
};
} // namespace

extern "C" MagAOX::logger::LogSchemaPlugin *create_schema_plugin()
{
    return new plugin();
}

extern "C" void destroy_schema_plugin( MagAOX::logger::LogSchemaPlugin *p )
{
    delete p;
}
]=] @ONLY)

    # One header for the package's apps (and its telem.cpp) to include: all of the package's types
    file(CONFIGURE OUTPUT "${gen}/packageLogTypes.hpp" CONTENT [=[
// Generated by xwctk_add_log_plugin() for @P_NAME@: all of the package's log types. Do not edit.
#include "generated/logTypes.hpp"
]=] @ONLY)

    # The types, for the package's apps: a static library, so installed apps need nothing at run time to find it
    file(CONFIGURE OUTPUT "${gen}/${target}_types.cpp" CONTENT [=[
// Generated by xwctk_add_log_plugin() for @P_NAME@: compiles the package's type headers once. Do not edit.
#include "packageLogTypes.hpp"
]=] @ONLY)
    add_library(${target} STATIC "${gen}/${target}_types.cpp" ${P_SOURCES} ${generated}
                "${gen}/generated/binarySchemata.inc")
    set_target_properties(${target} PROPERTIES POSITION_INDEPENDENT_CODE ON)
    target_include_directories(${target} PUBLIC
        "${gen}" "${gen}/generated" "${gen}/types" "${gen}/types/generated"
        "${P_LOGGER_DIR}" "${P_LOGGER_DIR}/types")
    if(XWCTk_INCLUDE_ROOT) # XWCToolkit's own build: <XWCTk/logger/...> from the source folder
        target_include_directories(${target} PUBLIC "${XWCTk_INCLUDE_ROOT}")
    endif()
    target_link_libraries(${target} PUBLIC ${xwctk_lib})
    if(FLATBUFFERSLIB) # for the package's apps; the plugin itself needs only flatbuffers' headers
        target_link_libraries(${target} INTERFACE ${FLATBUFFERSLIB})
    endif()

    # The plugin: a module that XWCToolkit loads at run time (dlopen); nothing links it
    add_library(${target}_plugin MODULE "${gen}/${target}_plugin.cpp")
    target_link_libraries(${target}_plugin PRIVATE ${target})
    set_target_properties(${target}_plugin PROPERTIES
        OUTPUT_NAME "${target}"
        CXX_VISIBILITY_PRESET default
        XWCTK_PLUGIN_NAME "${P_NAME}")

    # 4. Install: the plugin, and the code list and schemas (for tools that read logs outside C++)
    if(NOT P_NO_INSTALL)
        if(NOT XWCTk_PLUGIN_DIR)
            message(FATAL_ERROR "xwctk_add_log_plugin(${target}): XWCTk_PLUGIN_DIR is not set")
        endif()
        install(TARGETS ${target}_plugin LIBRARY DESTINATION "${XWCTk_PLUGIN_DIR}/${P_NAME}")
        install(FILES "${codes_file}" DESTINATION "${XWCTk_PLUGIN_DIR}/${P_NAME}")
        if(schemas)
            install(FILES ${schemas} DESTINATION "${XWCTk_PLUGIN_DIR}/${P_NAME}/schemas")
        endif()
    endif()
endfunction()
