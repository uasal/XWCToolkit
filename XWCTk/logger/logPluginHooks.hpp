/** \file logPluginHooks.hpp
  * \brief Where the core's generated log functions hand over to plugins
  * \ingroup logger
  *
  * flatlogcodes generates the core's log functions (logStdFormat, logVerify, eventCodeName, ...) from the core's
  * logCodes.dat. Each ends with a default case for event codes that are not core types. XWCToolkit's patch to
  * flatlogcodes (sync/patches/01-flatlogcodes-plugin-support.patch) makes that default case call the
  * matching function here, which asks the loaded plugins (see plugin.hpp). If no plugin has the code, these
  * functions do what MagAOX's generated default case does: report "Unknown log type".
  *
  * Plugins are loaded the first time one of these functions is called, from the folders listed in
  * logPluginLoader.hpp.
  */

#ifndef XWCTK_LOGGER_LOGPLUGINHOOKS_HPP
#define XWCTK_LOGGER_LOGPLUGINHOOKS_HPP

#include <ostream>
#include <string>

#include <flatlogs/flatlogs.hpp>

namespace MagAOX
{
namespace logger
{

struct logMetaDetail;

/// \name Non-template functions, defined in logPluginLoader.cpp
/// @{
std::ostream &pluginStdFormat( std::ostream &ios, flatlogs::bufferPtrT &buffer );
std::ostream &pluginShortStdFormat( std::ostream &ios, const std::string &appName, flatlogs::bufferPtrT &buffer );
std::ostream &pluginMinStdFormat( std::ostream &ios, flatlogs::bufferPtrT &buffer );

/// For JSON: the name and binary schema of a plugin type. Returns false if no plugin has the code.
bool pluginTypeSchema( flatlogs::eventCodeT ec, std::string &name, const uint8_t *&schema, unsigned int &schemaLen );
/// @}

/// JSON of a type without a message, as empty_log::msgJSON
struct pluginNoMessageJson
{
    static std::string msgJSON( void *, flatlogs::msgLenT, const uint8_t *, const unsigned int )
    {
        return "{}";
    }
};

/// \name Called from the default case of the generated functions
/// @{

template <class iosT>
iosT &logPluginStdFormat( iosT &ios, flatlogs::bufferPtrT &buffer )
{
    pluginStdFormat( ios, buffer );
    return ios;
}

template <class iosT>
iosT &logPluginShortStdFormat( iosT &ios, const std::string &appName, flatlogs::bufferPtrT &buffer )
{
    pluginShortStdFormat( ios, appName, buffer );
    return ios;
}

template <class iosT>
iosT &logPluginMinStdFormat( iosT &ios, flatlogs::bufferPtrT &buffer )
{
    pluginMinStdFormat( ios, buffer );
    return ios;
}

/// JSON of a plugin type, written as the generated logJsonFormat writes core types.
/** Written here, in the calling program, rather than in libXWCTk or the plugin: flatbuffers' schema parser comes
  * from a static library that cannot be linked into shared libraries. fbLogT is flatbuffer_log.
  */
template <class fbLogT, class iosT>
iosT &logPluginJsonFormat( iosT &ios, flatlogs::bufferPtrT &buffer )
{
    flatlogs::eventCodeT ec = flatlogs::logHeader::eventCode( buffer );
    std::string          name;
    const uint8_t       *schema    = nullptr;
    unsigned int         schemaLen = 0;
    if( !pluginTypeSchema( ec, name, schema, schemaLen ) )
    {
        ios << "Unknown log type: " << ec << "\n";
        return ios;
    }
    if( schema == nullptr )
    {
        return flatlogs::jsonFormat<pluginNoMessageJson>( ios, buffer, name, nullptr, 0 );
    }
    return flatlogs::jsonFormat<fbLogT>( ios, buffer, name, schema, schemaLen );
}

/// Verify an entry of a plugin type. Prints "Unknown log type" and returns false if no plugin has the code.
bool logPluginVerify( flatlogs::eventCodeT ec, flatlogs::bufferPtrT &buffer, flatlogs::msgLenT len );

/// True if a loaded plugin has this event code.
bool logPluginCodeValid( flatlogs::eventCodeT ec );

/// The name of a plugin type, or an empty string if no plugin has the code.
std::string logPluginEventCodeName( flatlogs::eventCodeT ec );

/// The event code of a plugin type, or eventCodes::UNKNOWN if no plugin has a type of this name.
flatlogs::eventCodeT logPluginEventCode( const std::string &name );

/// Member access for a plugin type. Prints a message and returns an empty logMetaDetail if no plugin has the code.
logMetaDetail logPluginMemberAccessor( flatlogs::eventCodeT ec, const std::string &memberName );

/// @}

} // namespace logger
} // namespace MagAOX

#endif // XWCTK_LOGGER_LOGPLUGINHOOKS_HPP
