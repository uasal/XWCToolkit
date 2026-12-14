/** \file xwctk_logPlugin_test.cpp
  * \brief Entries of an app-package log type are read through the core's log functions, via its plugin
  * \ingroup logger
  *
  * Uses XWCToolkit's test plugin (xwctk_testplugin/, built by xwctk_add_log_plugin() exactly like an app
  * package's plugin). CTest sets XWCTK_PLUGIN_PATH to the folder holding it. The core's log functions are the
  * ones logdump, logsurgeon, logManager, each app's terminal and INDI echo, and xrif2fits (logMeta) use.
  */

#include "../../../tests/testXWC.hpp"

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <sstream>
#include <string>

#include "../logPluginLoader.hpp"
#include "../logMeta.hpp"
#include "../generated/logStdFormat.hpp"
#include "../generated/logVerify.hpp"
#include "../generated/logCodeValid.hpp"
#include "../generated/logMemberAccessor.hpp"

#include "packageLogTypes.hpp" // the test plugin's types

using namespace MagAOX::logger;

namespace
{

flatlogs::bufferPtrT entry( float value, const std::string &label )
{
    flatlogs::bufferPtrT buffer;
    REQUIRE( flatlogs::logHeader::createLog<xwctk_test_telem>(
                 buffer, { 1, 2 }, xwctk_test_telem::messageT( value, label ), flatlogs::logPrio::LOG_TELEM ) == 0 );
    return buffer;
}

} // namespace

TEST_CASE( "The test plugin is found and loaded", "[logger][plugin]" )
{
    REQUIRE( std::getenv( "XWCTK_PLUGIN_PATH" ) != nullptr );
    REQUIRE( getPluginLoader().numPlugins() >= 1 );
    REQUIRE( getPluginLoader().hasType( xwctk_test_telem::eventCode ) );
}

TEST_CASE( "Codes and names of plugin types", "[logger][plugin]" )
{
    REQUIRE( logCodeValid( xwctk_test_telem::eventCode ) );
    REQUIRE_FALSE( logCodeValidCore( xwctk_test_telem::eventCode ) );
    REQUIRE_FALSE( logCodeValid( 30002 ) );

    REQUIRE( eventCodeName( xwctk_test_telem::eventCode ) == "xwctk_test_telem" );
    REQUIRE( eventCode( "xwctk_test_telem" ) == xwctk_test_telem::eventCode );
    REQUIRE( eventCode( "no_such_type" ) == eventCodes::UNKNOWN );

    // core types are unaffected
    REQUIRE( eventCodeName( eventCodes::TEXT_LOG ) == "text_log" );
    REQUIRE( eventCode( "text_log" ) == eventCodes::TEXT_LOG );
}

TEST_CASE( "Text formats of a plugin type show its values", "[logger][plugin]" )
{
    auto buffer = entry( 1.5, "hello" );

    std::stringstream std_ss;
    logStdFormat( std_ss, buffer );
    REQUIRE( std_ss.str().find( "[xwctk test] value: 1.500000 label: hello" ) != std::string::npos );
    REQUIRE( std_ss.str().find( "TELM" ) != std::string::npos );

    std::stringstream short_ss;
    logShortStdFormat( short_ss, "testApp", buffer );
    REQUIRE( short_ss.str().find( "testApp" ) != std::string::npos );
    REQUIRE( short_ss.str().find( "[xwctk test] value: 1.500000 label: hello" ) != std::string::npos );

    std::stringstream min_ss;
    logMinStdFormat( min_ss, buffer );
    REQUIRE( min_ss.str().find( "[xwctk test] value: 1.500000 label: hello" ) != std::string::npos );
}

TEST_CASE( "JSON format of a plugin type shows its values", "[logger][plugin]" )
{
    auto buffer = entry( 2.25, "json" );

    std::stringstream ss;
    logJsonFormat( ss, buffer );
    const std::string json = ss.str();
    INFO( json );
    REQUIRE( json.find( "\"ec\": \"xwctk_test_telem\"" ) != std::string::npos );
    REQUIRE( json.find( "2.25" ) != std::string::npos );
    REQUIRE( json.find( "\"json\"" ) != std::string::npos );
}

TEST_CASE( "Plugin types are verified, and corrupt entries rejected", "[logger][plugin]" )
{
    auto buffer = entry( 3, "verify" );
    auto len    = flatlogs::logHeader::msgLen( buffer );
    REQUIRE( logVerify( xwctk_test_telem::eventCode, buffer, len ) );

    // logMeta (used by xrif2fits) verifies entries with its own switch; plugin types reach their plugin
    REQUIRE( verifyLogEntry( xwctk_test_telem::eventCode, buffer.get() ) );

    std::memset( flatlogs::logHeader::messageBuffer( buffer ), 0xff, 4 );
    REQUIRE_FALSE( logVerify( xwctk_test_telem::eventCode, buffer, len ) );
}

TEST_CASE( "Members of plugin types are reachable through logMemberAccessor", "[logger][plugin]" )
{
    auto buffer = entry( 4.5, "member" );

    auto detail = logMemberAccessor( xwctk_test_telem::eventCode, "value" );
    REQUIRE( detail.accessor != nullptr );
    REQUIRE( detail.keyword == "TEST VALUE" );
    float v = reinterpret_cast<float ( * )( void * )>( detail.accessor )( flatlogs::logHeader::messageBuffer( buffer ) );
    REQUIRE( v == 4.5 );
}

TEST_CASE( "A second plugin with the same code is refused", "[logger][plugin]" )
{
    // Load the test plugin, then a copy of it under another file name: its type's code is taken
    const LogSchemaTypeHandler *h = getPluginLoader().getTypeHandler( xwctk_test_telem::eventCode );
    REQUIRE( h != nullptr );

    std::filesystem::path dir = std::getenv( "XWCTK_PLUGIN_PATH" );
    std::filesystem::path original;
    for( const auto &f : std::filesystem::directory_iterator( dir ) )
    {
        if( f.path().extension() == ".so" )
        {
            original = f.path();
        }
    }
    REQUIRE_FALSE( original.empty() );

    auto copy = std::filesystem::temp_directory_path() / ( "xwctk_plugin_copy_" + std::to_string( getpid() ) + ".so" );
    std::filesystem::copy_file( original, copy, std::filesystem::copy_options::overwrite_existing );

    LogPluginLoader loader;
    REQUIRE( loader.loadPlugin( original.string() ) == 0 );
    REQUIRE( loader.numTypes() == 1 );
    REQUIRE( loader.loadPlugin( copy.string() ) == 0 ); // the plugin loads, its clashing type does not
    REQUIRE( loader.numPlugins() == 2 );
    REQUIRE( loader.numTypes() == 1 );

    loader.unloadAll();
    std::filesystem::remove( copy );
}
