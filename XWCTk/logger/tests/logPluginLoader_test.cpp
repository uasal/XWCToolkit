/** \file logPluginLoader_test.cpp
  * \brief Unit tests of the plugin interface and loader, without loading a library
  * \ingroup logger
  *
  * Loading a real plugin and reading its entries is tested in xwctk_logPlugin_test.cpp.
  */

#include "../../../tests/catch2/catch.hpp"

#include <algorithm>

#include "../plugin.hpp"
#include "../logPluginLoader.hpp"
#include "../types/text_log.hpp"

using namespace MagAOX::logger;

TEST_CASE( "LogSchemaPluginList holds adapters for existing log types", "[logger][plugin]" )
{
    LogSchemaPluginList plugin( "Test Plugin", "1.0.0" );
    plugin.add<text_log>( "text_log" );

    REQUIRE( plugin.version == XWCTK_PLUGIN_VERSION );
    REQUIRE( std::string( plugin.pluginName() ) == "Test Plugin" );
    REQUIRE( std::string( plugin.pluginVersion() ) == "1.0.0" );
    REQUIRE( plugin.numTypes() == 1 );
    REQUIRE( plugin.getType( 1 ) == nullptr );

    const LogSchemaTypeHandler *h = plugin.getType( 0 );
    REQUIRE( h != nullptr );
    REQUIRE( h->logCode() == flatlogs::eventCodeT( text_log::eventCode ) );
    REQUIRE( std::string( h->typeName() ) == "text_log" );

    flatlogs::bufferPtrT buffer;
    REQUIRE( flatlogs::logHeader::createLog<text_log>( buffer, { 1, 2 }, text_log::messageT( "adapter test" ),
                                                       flatlogs::logPrio::LOG_INFO ) == 0 );
    REQUIRE( h->verify( buffer, flatlogs::logHeader::msgLen( buffer ) ) );

    std::stringstream ss;
    h->stdFormat( ss, buffer );
    REQUIRE( ss.str().find( "adapter test" ) != std::string::npos );
}

TEST_CASE( "LogPluginLoader basic operations", "[logger][plugin]" )
{
    LogPluginLoader loader;

    SECTION( "Initial state" )
    {
        REQUIRE( loader.numPlugins() == 0 );
        REQUIRE( loader.numTypes() == 0 );
        REQUIRE( loader.getRegisteredCodes().empty() );
        REQUIRE( loader.getTypeHandler( 30999 ) == nullptr );
        REQUIRE( loader.getTypeHandler( std::string( "no_such_type" ) ) == nullptr );
        REQUIRE_FALSE( loader.hasType( 30999 ) );
    }

    SECTION( "Search paths are listed once" )
    {
        size_t n = loader.searchPaths().size();
        loader.addSearchPath( "/test/path1" );
        loader.addSearchPath( "/test/path1" );
        REQUIRE( loader.searchPaths().size() == n + 1 );
    }

    SECTION( "A missing folder adds nothing" )
    {
        // The default folders may hold installed plugins, so compare with a loader that searches only those.
        LogPluginLoader defaults;
        int             fromDefaults = defaults.loadPlugins();
        loader.addSearchPath( "/nonexistent/path/that/does/not/exist" );
        REQUIRE( loader.loadPlugins() == fromDefaults );
    }

    SECTION( "A file that is not a plugin is refused" )
    {
        REQUIRE( loader.loadPlugin( "/nonexistent/libnothing.so" ) == -1 );
        REQUIRE( loader.numPlugins() == 0 );
    }

    SECTION( "Unload all" )
    {
        loader.unloadAll();
        REQUIRE( loader.numPlugins() == 0 );
        REQUIRE( loader.numTypes() == 0 );
    }
}

TEST_CASE( "Plugin interface version", "[logger][plugin]" )
{
    REQUIRE( XWCTK_PLUGIN_VERSION == 2 );
}
